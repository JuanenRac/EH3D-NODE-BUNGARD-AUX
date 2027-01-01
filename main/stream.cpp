// =============================================================================
// EH3D-NODE-BUNGARD-AUX - main/stream.cpp
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>
// GPL-3.0-or-later - see LICENSE
// =============================================================================
// EH3D-NODE-BUNGARD-AUX - main/stream.cpp: the video as an IP camera sends it (RTSP and ONVIF). GPL-3.0-or-later.
// Written against ESP-IDF 5.5 built by GitHub Actions and NOT run on a board: the words (the RTSP requests and answers, the RTP payload of the pictures, the SOAP services and the
// discovery) are in core/ and are tested on a computer; this file only carries them over lwIP sockets.
#include "stream.hpp"

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <ctime>
#include <string>
#include <vector>

#include "esp_app_desc.h"
#include "esp_camera.h"
#include "esp_log.h"
#include "esp_mac.h"
#include "esp_netif.h"
#include "esp_random.h"
#include "esp_timer.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "lwip/inet.h"
#include "lwip/sockets.h"

#include "../core/board.hpp"
#include "../core/onvif.hpp"
#include "../core/rtp_jpeg.hpp"
#include "../core/rtsp.hpp"
#include "../core/rtsp_session.hpp"
#include "../core/web_policy.hpp"
#include "network.hpp"
#include "web_server.hpp"

namespace stream {

namespace {

const char* TAG = "aux-stream";
bungard_aux::Settings cfg;

// The brake on wrong logins (per source address) and the nonces of the ONVIF tokens that were used: shared by the tasks of RTSP and by the HTTP server, so behind one lock.
std::mutex guard_lock;
bungard_aux::LoginBrake brake;
bungard_aux::NonceMemory nonces;

std::uint32_t now_ms() { return static_cast<std::uint32_t>(esp_timer_get_time() / 1000); }

bool source_locked(std::uint32_t source) {
    std::lock_guard<std::mutex> hold(guard_lock);
    return brake.locked(source, now_ms());
}

// What a request said about the login: a wrong one counts against its source, a right one clears the count.
void note_login(std::uint32_t source, bungard_aux::Login login) {
    std::lock_guard<std::mutex> hold(guard_lock);
    if (login == bungard_aux::Login::Failed) brake.failed(source, now_ms());
    else if (login == bungard_aux::Login::Ok) brake.succeeded(source);
}

// The nonce of the Digest login of the snapshot: one for everybody, changed every minute (a login made for an old one is refused).
std::string snapshot_nonce_text;
std::int64_t snapshot_nonce_us = 0;
std::string snapshot_nonce();

std::string own_ip() {
    const eh3d::network::Status n = eh3d::network::status();
    return bungard_aux::stream_ip(n.has_ip, n.ip, n.ap_active);
}

std::string random_hex(int bytes) {
    std::string s;
    char b[3];
    for (int i = 0; i < bytes; ++i) {
        std::snprintf(b, sizeof b, "%02X", static_cast<unsigned>(esp_random() & 0xFF));
        s += b;
    }
    return s;
}

std::string snapshot_nonce() {
    std::lock_guard<std::mutex> hold(guard_lock);
    const std::int64_t now = esp_timer_get_time();
    if (snapshot_nonce_text.empty() || now - snapshot_nonce_us > 60 * 1000000LL) {
        snapshot_nonce_text = random_hex(12);
        snapshot_nonce_us = now;
    }
    return snapshot_nonce_text;
}

constexpr char kSnapshotRealm[] = "EH3D BUNGARD AUX";

bungard_aux::OnvifConfig onvif_config() {
    bungard_aux::OnvifConfig c;
    c.ip = own_ip();
    c.http_port = eh3d::webpolicy::kHttpPort;   // the HTTP server listens there whatever the settings say
    c.firmware = esp_app_get_description()->version;
    c.hardware = eh3d::board::kId;
    // in the https only mode plain HTTP only redirects: viewers are told the addresses over HTTPS
    if (eh3d::web::tls_status().mode == "https") {
        c.https = true;
        c.http_port = eh3d::webpolicy::kHttpsPort;
    }
    c.rtsp_port = cfg.rtsp_port;
    c.name = cfg.name;
    c.user = cfg.stream_user;
    c.password = cfg.stream_password;
    c.allow_plain = cfg.stream_allow_plain;
    c.video = {cfg.camera_width, cfg.camera_height, cfg.camera_fps_max};
    c.quality = cfg.camera_quality;
    c.sizes = bungard_aux::sizes_of(cfg.camera_model);
    // a side over 2040 points cannot be sent over RTSP: it is not offered
    c.sizes.erase(std::remove_if(c.sizes.begin(), c.sizes.end(), [](const std::pair<int, int>& z) { return z.first > 2040 || z.second > 2040; }), c.sizes.end());
    std::uint8_t mac[6] = {};
    esp_read_mac(mac, ESP_MAC_ETH);
    char id[40];
    std::snprintf(id, sizeof id, "0e3d0b5c-1f2a-4c8e-9b7d-%02x%02x%02x%02x%02x%02x", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    c.uuid = id;
    std::snprintf(id, sizeof id, "AUX-%02X%02X%02X", mac[3], mac[4], mac[5]);
    c.serial = id;
    return c;
}

// ------------------------------------------------------------------------------------------------------------------------------ RTSP

bool send_all(int fd, const void* data, std::size_t n) {
    const char* p = static_cast<const char*>(data);
    while (n > 0) {
        int w = send(fd, p, n, 0);
        if (w <= 0) return false;
        p += w;
        n -= static_cast<std::size_t>(w);
    }
    return true;
}

struct Client {
    int fd;
    sockaddr_in peer;
    std::uint32_t source() const { return ntohl(peer.sin_addr.s_addr); }
};

// Each connection is a task with a buffer of a picture: only a few at a time, and one that has not started to play within a short time (a player that connected
// and said nothing, or never logged in) is dropped.
constexpr int kMaxRtsp = 3;
constexpr std::int64_t kSetupLimitUs = 20 * 1000000;
std::atomic<int> rtsp_open{0};

void rtsp_connection(void* arg) {
    Client cl = *static_cast<Client*>(arg);
    delete static_cast<Client*>(arg);
    const std::int64_t born_us = esp_timer_get_time();
    bungard_aux::RtspConfig rc;
    rc.user = cfg.stream_user;
    rc.password = cfg.stream_password;
    rc.allow_basic = cfg.stream_allow_plain;
    rc.name = cfg.name;
    rc.ip = own_ip();
    rc.video = {cfg.camera_width, cfg.camera_height, cfg.camera_fps_max};
    bungard_aux::RtspSession session(rc, random_hex(8), random_hex(4));
    int udp = -1;
    std::string inbox;
    std::uint16_t seq = static_cast<std::uint16_t>(esp_random());
    std::uint32_t ssrc = esp_random();
    std::int64_t next_frame_us = 0;
    std::int64_t heard_us = born_us;   // when the player last said anything
    bool played = false;               // a session that is paused is not one that never got to play
    bool run = true;
    // a player that is gone is noticed: the connection is probed when it is quiet, and a send it does not take ends it
    {
        int keep = 1, idle = 20, interval = 5, count = 3;
        setsockopt(cl.fd, SOL_SOCKET, SO_KEEPALIVE, &keep, sizeof keep);
        setsockopt(cl.fd, IPPROTO_TCP, TCP_KEEPIDLE, &idle, sizeof idle);
        setsockopt(cl.fd, IPPROTO_TCP, TCP_KEEPINTVL, &interval, sizeof interval);
        setsockopt(cl.fd, IPPROTO_TCP, TCP_KEEPCNT, &count, sizeof count);
        timeval send_limit = {};
        send_limit.tv_sec = 5;
        setsockopt(cl.fd, SOL_SOCKET, SO_SNDTIMEO, &send_limit, sizeof send_limit);
    }
    while (run && !session.ended()) {
        // wait for a request, or for the time of the next picture when one is being sent
        timeval tv = {};
        tv.tv_sec = session.playing() ? 0 : 5;
        tv.tv_usec = session.playing() ? 20 * 1000 : 0;
        fd_set rs;
        FD_ZERO(&rs);
        FD_SET(cl.fd, &rs);
        int ready = select(cl.fd + 1, &rs, nullptr, nullptr, &tv);
        if (ready < 0) break;
        played = played || session.playing();
        if (bungard_aux::rtsp_silent_too_long(played, session.playing() && !session.transport().tcp, esp_timer_get_time(), born_us, heard_us, kSetupLimitUs, rc.timeout_s)) break;
        if (ready > 0) {
            char buf[1024];
            int n = recv(cl.fd, buf, sizeof buf, 0);
            if (n <= 0) break;
            heard_us = esp_timer_get_time();
            inbox.append(buf, static_cast<std::size_t>(n));
            if (inbox.size() > 8192) break;  // a request that never ends
            while (true) {
                // interleaved frames of the player (its RTCP) start with '$' and are dropped
                if (!inbox.empty() && inbox[0] == '$') {
                    if (inbox.size() < 4) break;
                    std::size_t len = (static_cast<unsigned char>(inbox[2]) << 8) | static_cast<unsigned char>(inbox[3]);
                    if (inbox.size() < 4 + len) break;
                    inbox.erase(0, 4 + len);
                    continue;
                }
                std::size_t end = inbox.find("\r\n\r\n");
                if (end == std::string::npos) break;
                std::string text = inbox.substr(0, end + 4);
                inbox.erase(0, end + 4);
                bungard_aux::RtspRequest req;
                if (!bungard_aux::parse_rtsp_request(text, req)) {
                    run = false;
                    break;
                }
                bungard_aux::Next next = bungard_aux::Next::Nothing;
                std::string answer = session.handle(req, next);
                note_login(cl.source(), session.login());
                if (!send_all(cl.fd, answer.data(), answer.size())) {
                    run = false;
                    break;
                }
                // a wrong login that put this address under the brake ends the connection (the answer 401 has gone out)
                if (session.login() == bungard_aux::Login::Failed && source_locked(cl.source())) {
                    run = false;
                    break;
                }
                if (next == bungard_aux::Next::Start && !session.transport().tcp && udp < 0) {
                    udp = socket(AF_INET, SOCK_DGRAM, IPPROTO_IP);
                    sockaddr_in local = {};
                    local.sin_family = AF_INET;
                    local.sin_addr.s_addr = htonl(INADDR_ANY);
                    local.sin_port = htons(static_cast<std::uint16_t>(rc.server_rtp_port));
                    if (udp < 0 || bind(udp, reinterpret_cast<sockaddr*>(&local), sizeof local) != 0) {
                        // the port announced to the player is taken (another session has it): this session cannot send its picture
                        ESP_LOGW(TAG, "RTSP: the port %u for the picture is not free", static_cast<unsigned>(rc.server_rtp_port));
                        if (udp >= 0) close(udp);
                        udp = -1;
                        run = false;
                        break;
                    }
                }
                if (next == bungard_aux::Next::Start) next_frame_us = 0;
            }
        }
        if (session.playing() && esp_timer_get_time() >= next_frame_us) {
            camera_fb_t* fb = esp_camera_fb_get();
            if (fb) {
                auto packets = bungard_aux::rtp_jpeg_packets(fb->buf, fb->len, seq, static_cast<std::uint32_t>(esp_timer_get_time() * 9 / 100), ssrc);
                esp_camera_fb_return(fb);   // the packets are a copy: a slow player does not keep one of the two pictures of the camera
                seq = static_cast<std::uint16_t>(seq + packets.size());
                for (const auto& p : packets) {
                    if (session.transport().tcp) {
                        std::uint8_t head[4] = {'$', static_cast<std::uint8_t>(session.transport().a), static_cast<std::uint8_t>(p.size() >> 8), static_cast<std::uint8_t>(p.size())};
                        if (!send_all(cl.fd, head, 4) || !send_all(cl.fd, p.data(), p.size())) {
                            run = false;
                            break;
                        }
                    } else if (udp >= 0) {
                        sockaddr_in to = cl.peer;
                        to.sin_port = htons(static_cast<std::uint16_t>(session.transport().a));
                        sendto(udp, p.data(), p.size(), 0, reinterpret_cast<sockaddr*>(&to), sizeof to);
                    }
                }
            }
            next_frame_us = esp_timer_get_time() + 1000000 / (cfg.camera_fps_max ? cfg.camera_fps_max : 1);
        }
    }
    if (udp >= 0) close(udp);
    close(cl.fd);
    rtsp_open.fetch_sub(1);
    vTaskDelete(nullptr);
}

void rtsp_server(void*) {
    int srv = socket(AF_INET, SOCK_STREAM, IPPROTO_IP);
    int yes = 1;
    setsockopt(srv, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes);
    sockaddr_in a = {};
    a.sin_family = AF_INET;
    a.sin_addr.s_addr = htonl(INADDR_ANY);
    a.sin_port = htons(cfg.rtsp_port);
    if (bind(srv, reinterpret_cast<sockaddr*>(&a), sizeof a) != 0 || listen(srv, 2) != 0) {
        ESP_LOGE(TAG, "RTSP: the port %u is not free", static_cast<unsigned>(cfg.rtsp_port));
        vTaskDelete(nullptr);
        return;
    }
    while (true) {
        auto* c = new Client();
        socklen_t len = sizeof c->peer;
        c->fd = accept(srv, reinterpret_cast<sockaddr*>(&c->peer), &len);
        if (c->fd < 0) {
            delete c;
            continue;
        }
        if (rtsp_open.load() >= kMaxRtsp) {  // too many: the connection is closed at once
            close(c->fd);
            delete c;
            continue;
        }
        // the same networks as the panel, and an address that is under the brake is not even listened to
        if (!eh3d::web::source_allowed(c->source()) || source_locked(c->source())) {
            close(c->fd);
            delete c;
            continue;
        }
        rtsp_open.fetch_add(1);
        if (xTaskCreate(rtsp_connection, "rtsp", 8192, c, 5, nullptr) != pdPASS) {
            rtsp_open.fetch_sub(1);
            close(c->fd);
            delete c;
        }
    }
}

// ------------------------------------------------------------------------------------------------------------------------------ ONVIF

// The camera's routes outside /api/v1 keep to the networks of the panel and to the brake on wrong logins. True when the request may go on; otherwise the answer has been sent.
bool camera_source_ok(httpd_req_t* req, std::uint32_t source) {
    if (!eh3d::web::source_allowed(source)) {
        httpd_resp_set_status(req, "403 Forbidden");
        httpd_resp_send(req, "", 0);
        return false;
    }
    if (source_locked(source)) {
        httpd_resp_set_status(req, "429 Too Many Requests");
        httpd_resp_send(req, "", 0);
        return false;
    }
    return true;
}

esp_err_t soap_handler(httpd_req_t* req) {
    const std::uint32_t source = eh3d::web::request_source(req);
    if (!camera_source_ok(req, source)) return ESP_OK;
    if (req->content_len == 0 || req->content_len > 16384) {
        httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "bad request");
        return ESP_OK;
    }
    std::string body(req->content_len, '\0');
    if (!eh3d::web::take_body(req, body.data(), body.size())) return ESP_FAIL;   // no login has been asked yet: the body has a limit of time
    char now[24] = {};
    std::time_t t = std::time(nullptr);
    std::tm tmv = {};
    gmtime_r(&t, &tmv);
    if (t > 1700000000) std::strftime(now, sizeof now, "%Y-%m-%d %H:%M:%S", &tmv);
    const bungard_aux::OnvifConfig config = onvif_config();
    bungard_aux::SoapAnswer a;
    {
        std::lock_guard<std::mutex> hold(guard_lock);   // the memory of the nonces is shared by every request
        a = bungard_aux::onvif_handle(config, body, now, &nonces);
    }
    note_login(source, a.login);
    httpd_resp_set_status(req, a.http_status == 200 ? "200 OK" : "400 Bad Request");
    httpd_resp_set_type(req, "application/soap+xml; charset=utf-8");
    httpd_resp_send(req, a.body.c_str(), a.body.size());
    return ESP_OK;
}

esp_err_t snapshot_handler(httpd_req_t* req) {
    const std::uint32_t source = eh3d::web::request_source(req);
    if (!camera_source_ok(req, source)) return ESP_OK;
    // the same login as the stream: Digest with the user and the password of the stream (Basic too only when the setting stream_allow_plain is on)
    char value[512];   // a Digest login is longer than a Basic one
    bool given = false, ok = false;
    if (httpd_req_get_hdr_value_str(req, "Authorization", value, sizeof value) == ESP_OK) {
        given = true;
        ok = bungard_aux::check_authorization(value, "GET", cfg.stream_user, cfg.stream_password, kSnapshotRealm, snapshot_nonce(), cfg.stream_allow_plain);
    }
    if (given) note_login(source, ok ? bungard_aux::Login::Ok : bungard_aux::Login::Failed);
    if (!ok) {
        static std::string challenge;   // httpd serves one request at a time; it keeps a pointer to the header's text until the answer is sent
        challenge = std::string("Digest realm=\"") + kSnapshotRealm + "\", nonce=\"" + snapshot_nonce() + "\"";
        httpd_resp_set_status(req, "401 Unauthorized");
        httpd_resp_set_hdr(req, "WWW-Authenticate", challenge.c_str());
        httpd_resp_send(req, "", 0);
        return ESP_OK;
    }
    camera_fb_t* fb = esp_camera_fb_get();
    if (!fb) {
        httpd_resp_send_err(req, HTTPD_500_INTERNAL_SERVER_ERROR, "no picture");
        return ESP_OK;
    }
    httpd_resp_set_type(req, "image/jpeg");
    httpd_resp_send(req, reinterpret_cast<const char*>(fb->buf), fb->len);
    esp_camera_fb_return(fb);
    return ESP_OK;
}

void discovery_task(void*) {
    int s = socket(AF_INET, SOCK_DGRAM, IPPROTO_IP);
    int yes = 1;
    setsockopt(s, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof yes);
    sockaddr_in a = {};
    a.sin_family = AF_INET;
    a.sin_addr.s_addr = htonl(INADDR_ANY);
    a.sin_port = htons(3702);
    if (bind(s, reinterpret_cast<sockaddr*>(&a), sizeof a) != 0) {
        ESP_LOGE(TAG, "ONVIF discovery: the port 3702 is not free");
        vTaskDelete(nullptr);
        return;
    }
    ip_mreq mreq = {};
    mreq.imr_multiaddr.s_addr = inet_addr("239.255.255.250");
    mreq.imr_interface.s_addr = htonl(INADDR_ANY);
    setsockopt(s, IPPROTO_IP, IP_ADD_MEMBERSHIP, &mreq, sizeof mreq);
    char buf[2048];
    while (true) {
        sockaddr_in from = {};
        socklen_t len = sizeof from;
        int n = recvfrom(s, buf, sizeof buf - 1, 0, reinterpret_cast<sockaddr*>(&from), &len);
        if (n <= 0) continue;
        std::string xml(buf, static_cast<std::size_t>(n));
        if (!bungard_aux::is_discovery_probe(xml)) continue;
        vTaskDelay(pdMS_TO_TICKS(esp_random() % 200));  // the standard asks for a random delay, so that many cameras do not answer in the same instant
        std::string answer = bungard_aux::probe_match(onvif_config(), bungard_aux::probe_message_id(xml), random_hex(8) + "-0000-0000-0000-000000000000");
        sendto(s, answer.data(), answer.size(), 0, reinterpret_cast<sockaddr*>(&from), len);
    }
}

}  // namespace

void register_http(httpd_handle_t h) {
    if (cfg.onvif_enabled) {
        httpd_uri_t device = {"/onvif/device_service", HTTP_POST, eh3d::web::bounded<soap_handler>, nullptr};
        httpd_uri_t media = {"/onvif/media_service", HTTP_POST, eh3d::web::bounded<soap_handler>, nullptr};
        httpd_register_uri_handler(h, &device);
        httpd_register_uri_handler(h, &media);
    }
    if (cfg.onvif_enabled || cfg.rtsp_enabled) {
        httpd_uri_t snap = {"/snapshot.jpg", HTTP_GET, eh3d::web::bounded<snapshot_handler>, nullptr};
        httpd_register_uri_handler(h, &snap);
    }
}

void start(const bungard_aux::Settings& s) {
    cfg = s;
    {
        std::lock_guard<std::mutex> hold(guard_lock);
        bungard_aux::LoginBrake::Rules rules;
        rules.free_tries = cfg.stream_brake_tries;
        rules.first_wait_ms = cfg.stream_brake_first_wait_s * 1000u;
        rules.max_wait_ms = cfg.stream_brake_max_wait_s * 1000u;
        brake = bungard_aux::LoginBrake(rules);
    }
    if (cfg.stream_password.empty()) ESP_LOGW(TAG, "stream_password is empty: RTSP and ONVIF serve nobody until it is set");
    if (cfg.rtsp_enabled) xTaskCreate(rtsp_server, "rtsp-srv", 4096, nullptr, 5, nullptr);
    if (cfg.onvif_enabled) xTaskCreate(discovery_task, "onvif-disc", 6144, nullptr, 4, nullptr);
}

}  // namespace stream
