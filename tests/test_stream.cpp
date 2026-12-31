// =============================================================================
// EH3D-NODE-BUNGARD-AUX - tests/test_stream.cpp
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>
// GPL-3.0-or-later - see LICENSE
// =============================================================================
// EH3D-NODE-BUNGARD-AUX host tests: the video of the node as an IP camera has it: the hashes of the logins, the RTP payload of JPEG, the RTSP session and ONVIF.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D). GPL-3.0-or-later.
#include <cstdio>
#include <string>
#include <vector>

#include "../core/admin_sources.hpp"
#include "../core/api_gate.hpp"
#include "../core/hash.hpp"
#include "../core/improv.hpp"
#include "../core/onvif.hpp"
#include "../core/rtp_jpeg.hpp"
#include "../core/rtsp.hpp"
#include "../core/rtsp_session.hpp"

using namespace bungard_aux;

static int failures = 0;
static int checks = 0;

#define CHECK(cond)                                                     \
    do {                                                                \
        ++checks;                                                       \
        if (!(cond)) {                                                  \
            ++failures;                                                 \
            std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond); \
        }                                                               \
    } while (0)

static bool has(const std::string& s, const std::string& part) { return s.find(part) != std::string::npos; }

static void hashes() {
    CHECK(md5_hex("") == "d41d8cd98f00b204e9800998ecf8427e");
    CHECK(md5_hex("abc") == "900150983cd24fb0d6963f7d28e17f72");
    CHECK(md5_hex("The quick brown fox jumps over the lazy dog") == "9e107d9d372bb6826bd81d3542a419d6");
    auto s = sha1_bytes("abc");
    CHECK(to_hex(s.data(), s.size()) == "a9993e364706816aba3e25717850c26c9cd0d89d");
    auto e = sha1_bytes("");
    CHECK(to_hex(e.data(), e.size()) == "da39a3ee5e6b4b0d3255bfef95601890afd80709");
    CHECK(base64_encode("Man") == "TWFu" && base64_encode("Ma") == "TWE=" && base64_encode("M") == "TQ==" && base64_encode("") == "");
    CHECK(base64_decode("TWFu") == "Man" && base64_decode("TWE=") == "Ma" && base64_decode("TQ==") == "M");
    CHECK(base64_decode("not base64!").empty());
    CHECK(same_secret("abc", "abc") && !same_secret("abc", "abd") && !same_secret("abc", "ab"));
    // the example of RFC 2617 for the Digest login
    CHECK(digest_response("Mufasa", "testrealm@host.com", "Circle Of Life", "GET", "/dir/index.html", "dcd98b7102dd2f0e8b11d0f600bfb0c093", "auth", "00000001", "0a4f113b") ==
          "6629fae49393a05397450978507c4ef1");
}

// The address put in the ONVIF and RTSP answers: the one of the node on its network (cable or Wi-Fi), else the one of its own access point.
static void stream_address() {
    CHECK(stream_ip(true, "192.168.1.40", false) == "192.168.1.40");
    CHECK(stream_ip(true, "192.168.1.40", true) == "192.168.1.40");
    CHECK(stream_ip(false, "", true) == "192.168.4.1");
    CHECK(stream_ip(false, "", false) == "0.0.0.0");
}

static void request_parsing() {
    RtspRequest r;
    CHECK(parse_rtsp_request("DESCRIBE rtsp://10.0.0.5:554/stream1 RTSP/1.0\r\nCSeq: 3\r\nAccept: application/sdp\r\nUser-Agent: VLC\r\n\r\n", r));
    CHECK(r.method == "DESCRIBE" && r.uri == "rtsp://10.0.0.5:554/stream1" && r.cseq == 3 && r.header("accept") == "application/sdp");
    CHECK(!parse_rtsp_request("DESCRIBE rtsp://x RTSP/1.0\r\nUser-Agent: VLC\r\n\r\n", r));  // no CSeq
    CHECK(!parse_rtsp_request("nonsense", r));
    CHECK(!parse_rtsp_request("GET / HTTP/1.1\r\nCSeq: 1\r\n\r\n", r));
    CHECK(auth_param("username=\"a\", realm=\"R x\", nonce=\"n1\", uri=\"/u\", response=\"ff\"", "realm") == "R x");
    CHECK(auth_param("username=\"a\", nc=00000001, qop=auth", "nc") == "00000001" && auth_param("a=\"1\"", "b").empty());
    Transport t = parse_transport("RTP/AVP;unicast;client_port=5000-5001");
    CHECK(t.ok && !t.tcp && t.a == 5000 && t.b == 5001);
    t = parse_transport("RTP/AVP/TCP;unicast;interleaved=2-3");
    CHECK(t.ok && t.tcp && t.a == 2 && t.b == 3);
    t = parse_transport("RTP/AVP;multicast, RTP/AVP/TCP;unicast;interleaved=0-1");
    CHECK(t.ok && t.tcp);  // the first one the node can do
    CHECK(!parse_transport("RTP/AVP;multicast;port=5000-5001").ok && !parse_transport("garbage").ok);
}

static std::string digest_header(const RtspConfig& c, const std::string& nonce, const std::string& method, const std::string& uri) {
    std::string resp = digest_response(c.user, c.realm, c.password, method, uri, nonce);
    return "Digest username=\"" + c.user + "\", realm=\"" + c.realm + "\", nonce=\"" + nonce + "\", uri=\"" + uri + "\", response=\"" + resp + "\"";
}

static RtspRequest req(const std::string& method, const std::string& uri, int cseq, const std::string& extra = "") {
    RtspRequest r;
    bool ok = parse_rtsp_request(method + " " + uri + " RTSP/1.0\r\nCSeq: " + std::to_string(cseq) + "\r\n" + extra + "\r\n", r);
    (void)ok;
    return r;
}

static void rtsp_flow() {
    RtspConfig cfg;
    cfg.user = "viewer";
    cfg.password = "s3cret-pass";
    cfg.ip = "10.0.0.5";
    cfg.video = {640, 480, 10};
    RtspSession s(cfg, "nonce123", "A1B2C3D4");
    Next next = Next::Nothing;
    const std::string base = "rtsp://10.0.0.5:554/stream1";
    // OPTIONS is open
    std::string a = s.handle(req("OPTIONS", base, 1), next);
    CHECK(has(a, "RTSP/1.0 200 OK") && has(a, "CSeq: 1") && has(a, "Public: OPTIONS, DESCRIBE, SETUP, PLAY"));
    // DESCRIBE without a login: 401 with the two challenges
    a = s.handle(req("DESCRIBE", base, 2), next);
    CHECK(has(a, "401 Unauthorized") && has(a, "WWW-Authenticate: Digest realm=\"EH3D BUNGARD AUX\", nonce=\"nonce123\"") && !has(a, "WWW-Authenticate: Basic"));
    // with a wrong password: 401
    RtspConfig bad = cfg;
    bad.password = "wrong";
    a = s.handle(req("DESCRIBE", base, 3, "Authorization: " + digest_header(bad, "nonce123", "DESCRIBE", base) + "\r\n"), next);
    CHECK(has(a, "401 Unauthorized"));
    // with the right one: the SDP
    a = s.handle(req("DESCRIBE", base, 4, "Authorization: " + digest_header(cfg, "nonce123", "DESCRIBE", base) + "\r\n"), next);
    CHECK(has(a, "200 OK") && has(a, "Content-Type: application/sdp") && has(a, "m=video 0 RTP/AVP 26") && has(a, "a=rtpmap:26 JPEG/90000") && has(a, "a=x-dimensions:640,480") &&
          has(a, "a=framerate:10"));
    // a path that is not there
    a = s.handle(req("DESCRIBE", "rtsp://10.0.0.5:554/other", 5, "Authorization: " + digest_header(cfg, "nonce123", "DESCRIBE", "rtsp://10.0.0.5:554/other") + "\r\n"), next);
    CHECK(has(a, "404 Not Found"));
    // SETUP over UDP
    const std::string track = base + "/track1";
    a = s.handle(req("SETUP", track, 6, "Transport: RTP/AVP;unicast;client_port=5000-5001\r\nAuthorization: " + digest_header(cfg, "nonce123", "SETUP", track) + "\r\n"), next);
    CHECK(has(a, "200 OK") && has(a, "client_port=5000-5001;server_port=6970-6971") && has(a, "Session: A1B2C3D4;timeout=60"));
    CHECK(!s.transport().tcp && s.transport().a == 5000);
    // PLAY with the session
    a = s.handle(req("PLAY", base, 7, "Session: A1B2C3D4\r\nAuthorization: " + digest_header(cfg, "nonce123", "PLAY", base) + "\r\n"), next);
    CHECK(has(a, "200 OK") && has(a, "RTP-Info:") && next == Next::Start && s.playing());
    // a keep-alive
    a = s.handle(req("GET_PARAMETER", base, 8, "Session: A1B2C3D4\r\nAuthorization: " + digest_header(cfg, "nonce123", "GET_PARAMETER", base) + "\r\n"), next);
    CHECK(has(a, "200 OK") && next == Next::Nothing && s.playing());
    // PAUSE and PLAY again
    a = s.handle(req("PAUSE", base, 9, "Session: A1B2C3D4\r\nAuthorization: " + digest_header(cfg, "nonce123", "PAUSE", base) + "\r\n"), next);
    CHECK(next == Next::Pause && !s.playing());
    // another session id
    a = s.handle(req("PLAY", base, 10, "Session: FFFF\r\nAuthorization: " + digest_header(cfg, "nonce123", "PLAY", base) + "\r\n"), next);
    CHECK(has(a, "454 Session Not Found") && next == Next::Nothing);
    // a method the node does not do
    a = s.handle(req("RECORD", base, 11, "Authorization: " + digest_header(cfg, "nonce123", "RECORD", base) + "\r\n"), next);
    CHECK(has(a, "501 Not Implemented"));
    // TEARDOWN
    a = s.handle(req("TEARDOWN", base, 12, "Session: A1B2C3D4\r\nAuthorization: " + digest_header(cfg, "nonce123", "TEARDOWN", base) + "\r\n"), next);
    CHECK(has(a, "200 OK") && next == Next::Stop && s.ended());

    // over TCP, with the login of Basic, and a player that asks for multicast
    RtspConfig cfg_basic = cfg;
    cfg_basic.allow_basic = true;   // Basic is taken only when the setting says so
    RtspSession t(cfg_basic, "n2", "SESSION2");
    std::string basic = "Authorization: Basic " + base64_encode("viewer:s3cret-pass") + "\r\n";
    a = t.handle(req("SETUP", track, 1, "Transport: RTP/AVP/TCP;unicast;interleaved=0-1\r\n" + basic), next);
    CHECK(has(a, "200 OK") && has(a, "interleaved=0-1") && t.transport().tcp);
    a = t.handle(req("SETUP", track, 2, "Transport: RTP/AVP;multicast\r\n" + basic), next);
    CHECK(has(a, "461 Unsupported Transport"));
    // the wrong Basic login
    a = t.handle(req("PLAY", base, 3, "Session: SESSION2\r\nAuthorization: Basic " + base64_encode("viewer:nope") + "\r\n"), next);
    CHECK(has(a, "401 Unauthorized"));

    // a node without a user and a password serves nobody
    RtspConfig open = cfg;
    open.user.clear();
    RtspSession o(open, "n3", "S3");
    a = o.handle(req("DESCRIBE", base, 1), next);
    CHECK(has(a, "401 Unauthorized"));
    a = o.handle(req("DESCRIBE", base, 2, "Authorization: Basic " + base64_encode(":") + "\r\n"), next);
    CHECK(has(a, "401 Unauthorized"));
}

// A JPEG as the camera makes it, with what the payload needs: two quantization tables, the frame header of 3 components and a scan.
static std::vector<std::uint8_t> sample_jpeg(int w, int h, std::uint8_t luma_sampling, std::size_t data_len) {
    std::vector<std::uint8_t> j = {0xFF, 0xD8};
    for (int id = 0; id < 2; ++id) {
        j.insert(j.end(), {0xFF, 0xDB, 0x00, 0x43, static_cast<std::uint8_t>(id)});
        for (int k = 0; k < 64; ++k) j.push_back(static_cast<std::uint8_t>(id * 100 + k + 1));
    }
    j.insert(j.end(), {0xFF, 0xC0, 0x00, 0x11, 0x08, static_cast<std::uint8_t>(h >> 8), static_cast<std::uint8_t>(h), static_cast<std::uint8_t>(w >> 8), static_cast<std::uint8_t>(w), 0x03, 0x01,
                       luma_sampling, 0x00, 0x02, 0x11, 0x01, 0x03, 0x11, 0x01});
    j.insert(j.end(), {0xFF, 0xDA, 0x00, 0x0C, 0x03, 0x01, 0x00, 0x02, 0x11, 0x03, 0x11, 0x00, 0x3F, 0x00});
    for (std::size_t k = 0; k < data_len; ++k) j.push_back(static_cast<std::uint8_t>(k % 200));  // never 0xFF
    j.insert(j.end(), {0xFF, 0xD9});
    return j;
}

static void rtp_payload() {
    auto jpeg = sample_jpeg(640, 480, 0x21, 3000);
    JpegInfo info = parse_jpeg(jpeg.data(), jpeg.size());
    CHECK(info.ok && info.width == 640 && info.height == 480 && info.type == 0 && info.luma.size() == 64 && info.chroma.size() == 64);
    CHECK(info.data_end - info.data_start == 3000 && info.luma[0] == 1 && info.chroma[0] == 101);
    CHECK(parse_jpeg(sample_jpeg(320, 240, 0x22, 500).data(), sample_jpeg(320, 240, 0x22, 500).size()).type == 1);

    auto packets = rtp_jpeg_packets(jpeg.data(), jpeg.size(), 65534, 90000, 0xA1B2C3D4, 1400);
    CHECK(packets.size() == 3);  // the first holds 1400 - 8 - 4 - 128 bytes of data, the next ones 1392
    std::vector<std::uint8_t> data;
    std::size_t offset = 0;
    for (std::size_t i = 0; i < packets.size(); ++i) {
        const auto& p = packets[i];
        CHECK(p[0] == 0x80 && (p[1] & 0x7F) == 26);
        CHECK(((p[1] & 0x80) != 0) == (i + 1 == packets.size()));  // the marker only on the last
        CHECK(static_cast<std::uint16_t>((p[2] << 8) | p[3]) == static_cast<std::uint16_t>(65534 + i));  // the sequence wraps
        CHECK(p[4] == 0 && p[5] == 0x01 && p[6] == 0x5F && p[7] == 0x90);                                 // 90000
        CHECK(p[8] == 0xA1 && p[11] == 0xD4);
        std::size_t frag = (static_cast<std::size_t>(p[13]) << 16) | (static_cast<std::size_t>(p[14]) << 8) | p[15];
        CHECK(frag == offset);
        CHECK(p[16] == 0 && p[17] == 255 && p[18] == 80 && p[19] == 60);  // type 0, Q 255, 640/8 x 480/8
        std::size_t head = 20;
        if (i == 0) {
            CHECK(p[20] == 0 && p[21] == 0 && p[22] == 0 && p[23] == 128 && p[24] == 1 && p[24 + 64] == 101);
            head = 24 + 128;
        }
        CHECK(p.size() <= 12 + 1400);
        data.insert(data.end(), p.begin() + static_cast<long>(head), p.end());
        offset = data.size();
    }
    CHECK(data.size() == 3000 && data[0] == 0 && data[199] == 199 && data[200] == 0);
    // a small picture is one packet with the marker
    auto small = rtp_jpeg_packets(sample_jpeg(160, 120, 0x22, 300).data(), sample_jpeg(160, 120, 0x22, 300).size(), 0, 0, 1);
    CHECK(small.size() == 1 && (small[0][1] & 0x80) && small[0][16] == 1);
    // what cannot be carried gives nothing
    CHECK(rtp_jpeg_packets(jpeg.data(), 10, 0, 0, 1).empty());
    std::vector<std::uint8_t> progressive = jpeg;
    for (std::size_t k = 0; k + 1 < progressive.size(); ++k)
        if (progressive[k] == 0xFF && progressive[k + 1] == 0xC0) progressive[k + 1] = 0xC2;
    CHECK(!parse_jpeg(progressive.data(), progressive.size()).ok);
    CHECK(!parse_jpeg(nullptr, 0).ok);
}

static std::string envelope(const std::string& op, const std::string& header = "") {
    return "<?xml version=\"1.0\"?><s:Envelope xmlns:s=\"http://www.w3.org/2003/05/soap-envelope\"><s:Header>" + header + "</s:Header><s:Body><tds:" + op +
           " xmlns:tds=\"http://www.onvif.org/ver10/device/wsdl\"/></s:Body></s:Envelope>";
}

static std::string token_header(const std::string& user, const std::string& password, const std::string& nonce, const std::string& created) {
    return "<wsse:Security xmlns:wsse=\"x\" xmlns:wsu=\"y\"><wsse:UsernameToken><wsse:Username>" + user +
           "</wsse:Username><wsse:Password Type=\"http://docs.oasis-open.org/wss/2004/01/oasis-200401-wss-username-token-profile-1.0#PasswordDigest\">" + token_digest(nonce, created, password) +
           "</wsse:Password><wsse:Nonce>" + nonce + "</wsse:Nonce><wsu:Created>" + created + "</wsu:Created></wsse:UsernameToken></wsse:Security>";
}

static void onvif() {
    OnvifConfig c;
    c.ip = "10.0.0.5";
    c.user = "viewer";
    c.password = "userpassword";
    // the example of the ONVIF core specification for the digest of the token
    CHECK(token_digest("LKqI6G/AikKCQrN0zqZFlg==", "2010-09-16T07:50:45Z", "userpassword") == "tuOSpGlFlIXsozq4HFNeeGeFLEI=");

    // discovery
    std::string probe =
        "<s:Envelope xmlns:s=\"http://www.w3.org/2003/05/soap-envelope\" xmlns:a=\"http://schemas.xmlsoap.org/ws/2004/08/addressing\"><s:Header><a:MessageID>uuid:1234</a:MessageID>"
        "<a:Action>http://schemas.xmlsoap.org/ws/2005/04/discovery/Probe</a:Action></s:Header><s:Body><Probe xmlns=\"http://schemas.xmlsoap.org/ws/2005/04/discovery\"><d:Types>dn:NetworkVideoTransmitter</d:Types></Probe></s:Body></s:Envelope>";
    CHECK(is_discovery_probe(probe) && probe_message_id(probe) == "uuid:1234");
    CHECK(!is_discovery_probe("<s:Envelope>hello</s:Envelope>"));
    std::string other = probe;
    other.replace(other.find("dn:NetworkVideoTransmitter"), 26, "dn:PrinterService");
    CHECK(!is_discovery_probe(other));
    std::string match = probe_match(c, probe_message_id(probe), "abc");
    CHECK(has(match, "<d:XAddrs>http://10.0.0.5:80/onvif/device_service</d:XAddrs>") && has(match, "RelatesTo>uuid:1234<") && has(match, "NetworkVideoTransmitter") &&
          has(match, "onvif://www.onvif.org/name/bungard-aux"));

    // the calls that are open
    SoapAnswer a = onvif_handle(c, envelope("GetSystemDateAndTime"), "2026-10-30 14:05:09");
    CHECK(a.http_status == 200 && has(a.body, "<tt:Hour>14</tt:Hour>") && has(a.body, "<tt:Year>2026</tt:Year>"));
    a = onvif_handle(c, envelope("GetCapabilities"), "");
    CHECK(a.http_status == 200 && has(a.body, "http://10.0.0.5:80/onvif/media_service") && has(a.body, "RTP_RTSP_TCP"));
    CHECK(has(onvif_handle(c, envelope("GetServices"), "").body, "ver10/media/wsdl"));
    // everything else asks for the user token
    a = onvif_handle(c, envelope("GetProfiles"), "");
    CHECK(a.http_status == 400 && has(a.body, "ter:NotAuthorized"));
    a = onvif_handle(c, envelope("GetProfiles", token_header("viewer", "wrong", "LKqI6G/AikKCQrN0zqZFlg==", "2010-09-16T07:50:45Z")), "");
    CHECK(a.http_status == 400);
    std::string good = token_header("viewer", "userpassword", "LKqI6G/AikKCQrN0zqZFlg==", "2010-09-16T07:50:45Z");
    a = onvif_handle(c, envelope("GetProfiles", good), "");
    CHECK(a.http_status == 200 && has(a.body, "token=\"profile1\"") && has(a.body, "<tt:Encoding>JPEG</tt:Encoding>") && has(a.body, "<tt:Width>640</tt:Width>"));
    a = onvif_handle(c, envelope("GetStreamUri", good), "");
    CHECK(has(a.body, "<tt:Uri>rtsp://10.0.0.5:554/stream1</tt:Uri>"));
    a = onvif_handle(c, envelope("GetSnapshotUri", good), "");
    CHECK(has(a.body, "http://10.0.0.5:80/snapshot.jpg"));
    // in the https only mode plain HTTP gives nothing: the addresses told are the ones over HTTPS
    OnvifConfig secure = c;
    secure.https = true;
    secure.http_port = 443;
    CHECK(device_url(secure) == "https://10.0.0.5:443/onvif/device_service" && media_url(secure) == "https://10.0.0.5:443/onvif/media_service" &&
          snapshot_url(secure) == "https://10.0.0.5:443/snapshot.jpg");
    a = onvif_handle(c, envelope("GetVideoEncoderConfigurationOptions", good), "");
    CHECK(has(a.body, "<tt:Width>1600</tt:Width>") && has(a.body, "<tt:Width>160</tt:Width>") && has(a.body, "<tt:Max>30</tt:Max>"));
    a = onvif_handle(c, envelope("GetDeviceInformation", good), "");
    CHECK(has(a.body, "BUNGARD-AUX") && has(a.body, "ESP32-S3-ETH"));
    a = onvif_handle(c, envelope("GetScopes", good), "");
    CHECK(has(a.body, "onvif://www.onvif.org/type/video_encoder"));
    for (const char* op : {"GetVideoSources", "GetVideoSourceConfigurations", "GetVideoEncoderConfigurations", "GetProfile", "GetHostname", "GetNetworkInterfaces", "GetAudioSources"}) {
        CHECK(onvif_handle(c, envelope(op, good), "").http_status == 200);
    }
    // a call the node does not do
    a = onvif_handle(c, envelope("ContinuousMove", good), "");
    CHECK(a.http_status == 400 && has(a.body, "ter:ActionNotSupported"));
    CHECK(onvif_handle(c, "nothing", "").http_status == 400);
    // a node without a password: every call that needs the token is refused, whatever it carries
    OnvifConfig nopass = c;
    nopass.password.clear();
    CHECK(onvif_handle(nopass, envelope("GetProfiles", good), "").http_status == 400);
    CHECK(onvif_handle(nopass, envelope("GetSystemDateAndTime"), "").http_status == 200);
}

// words from the network that are cut, strange or hostile never open a protected call
static void onvif_refuses_hostile_words() {
    OnvifConfig c;
    c.ip = "10.0.0.5";
    c.user = "viewer";
    c.password = "userpassword";
    const std::string nonce = "LKqI6G/AikKCQrN0zqZFlg==", created = "2010-09-16T07:50:45Z";
    const std::string good = token_header("viewer", "userpassword", nonce, created);

    // a request cut at any place before the end of the tag of its operation is refused, whatever it already carries
    const std::string whole = envelope("GetStreamUri", good);
    const std::size_t op_end = whole.find('>', whole.find("<tds:GetStreamUri")) + 1;
    bool cut_refused = true;
    for (std::size_t n = 0; n < op_end; ++n) {
        const SoapAnswer cut = onvif_handle(c, whole.substr(0, n), "");
        if (cut.http_status != 400 || has(cut.body, "rtsp://")) cut_refused = false;
    }
    CHECK(cut_refused);
    CHECK(onvif_handle(c, whole, "").http_status == 200);

    // a token with a part changed or missing
    const auto status = [&c](const std::string& header) { return onvif_handle(c, envelope("GetStreamUri", header), "").http_status; };
    const auto with = [&good](const std::string& from, const std::string& to) {
        std::string h = good;
        h.replace(h.find(from), from.size(), to);
        return h;
    };
    CHECK(status(good) == 200);
    CHECK(status(with(">viewer<", ">viewer2<")) == 400);
    CHECK(status(with(">viewer<", "><")) == 400);
    CHECK(status(with(created, "2010-09-16T07:50:46Z")) == 400);
    CHECK(status(with(nonce, "AAAAAAAAAAAAAAAAAAAAAA==")) == 400);
    CHECK(status(with("<wsse:Nonce>" + nonce + "</wsse:Nonce>", "<wsse:Nonce/>")) == 400);
    CHECK(status(with("<wsu:Created>" + created + "</wsu:Created>", "")) == 400);

    // the plain text password of the standard, right and wrong
    const auto plain = [](const std::string& password) {
        return "<wsse:UsernameToken><wsse:Username>viewer</wsse:Username><wsse:Password Type=\"x#PasswordText\">" + password + "</wsse:Password></wsse:UsernameToken>";
    };
    // refused unless the setting allows it: the plain text password is the password itself
    CHECK(status(plain("userpassword")) == 400);
    OnvifConfig clear = c;
    clear.allow_plain = true;
    const auto status_clear = [&clear](const std::string& header) { return onvif_handle(clear, envelope("GetStreamUri", header), "").http_status; };
    CHECK(status_clear(plain("userpassword")) == 200);
    CHECK(status_clear(plain("userpasswor")) == 400);
    CHECK(status_clear(plain("")) == 400);
    OnvifConfig nouser = c;
    nouser.user.clear();
    CHECK(onvif_handle(nouser, envelope("GetStreamUri", good), "").http_status == 400);

    // the name, the firmware and the serial of the node cannot add elements to an answer
    OnvifConfig odd = c;
    odd.name = "a<b>&\"c";
    odd.firmware = "<f>";
    odd.serial = "&s";
    const SoapAnswer host = onvif_handle(odd, envelope("GetHostname", good), "");
    CHECK(has(host.body, "<tt:Name>a&lt;b&gt;&amp;&quot;c</tt:Name>") && !has(host.body, "<b>"));
    const SoapAnswer info = onvif_handle(odd, envelope("GetDeviceInformation", good), "");
    CHECK(has(info.body, "&lt;f&gt;") && has(info.body, "&amp;s") && !has(info.body, "<f>"));
    CHECK(!has(probe_match(odd, "", "abc"), "<b>") && !has(probe_match(odd, "", "abc"), "RelatesTo"));

    // the small reader of elements
    using onvif_detail::body_operation;
    using onvif_detail::element_text;
    CHECK(element_text("<a:Name> spaced \r\n</a:Name>", "Name") == "spaced");
    CHECK(element_text("<Name>never closed", "Name").empty() && element_text("<Name", "Name").empty() && element_text("", "Name").empty());
    CHECK(element_text("<Name/><x:Name>second</x:Name>", "Name") == "second");
    CHECK(body_operation("<s:Body>words only</s:Body>").empty() && body_operation("<s:Body").empty() && body_operation("").empty());
    CHECK(is_discovery_probe("<x><a:Action>http://schemas.xmlsoap.org/ws/2005/04/discovery/Probe</a:Action></x>"));  // no types asked: anything
    // a clock that cannot be read answers the first day of 1970
    const SoapAnswer clock = onvif_handle(c, envelope("GetSystemDateAndTime"), "not a time");
    CHECK(clock.http_status == 200 && has(clock.body, "<tt:Year>1970</tt:Year>") && has(clock.body, "<tt:Hour>0</tt:Hour>"));
}

// ---- the brake on wrong logins of the camera, the passwords that are not sent as they are, and the user tokens that are good once --------------------------------------
static void the_brake_locks_a_source_after_its_free_tries_and_doubles_the_wait() {
    LoginBrake::Rules rules;
    rules.free_tries = 3;
    rules.first_wait_ms = 1000;
    rules.max_wait_ms = 4000;
    LoginBrake brake(rules);
    const std::uint32_t a = 0xC0A80101u, b = 0xC0A80102u;
    brake.failed(a, 0);
    brake.failed(a, 0);
    CHECK(!brake.locked(a, 0) && brake.failures(a) == 2);   // the free tries
    brake.failed(a, 0);
    CHECK(brake.locked(a, 0) && brake.locked(a, 999) && !brake.locked(a, 1000));   // the first wait
    CHECK(!brake.locked(b, 0));                                                    // another source is not touched
    brake.failed(a, 2000);
    CHECK(brake.locked(a, 3999) && !brake.locked(a, 4000));                        // doubled: 2000 ms
    brake.failed(a, 5000);
    CHECK(brake.locked(a, 8999) && !brake.locked(a, 9000));                        // doubled again to the longest: 4000 ms
    brake.failed(a, 10000);
    CHECK(brake.locked(a, 13999) && !brake.locked(a, 14000));                      // and no longer than that
    brake.succeeded(a);
    CHECK(!brake.locked(a, 10001) && brake.failures(a) == 0);                      // a right login puts it back
    // the clock of 32 bits may wrap
    brake.failed(b, 0xFFFFFF00u);
    brake.failed(b, 0xFFFFFF00u);
    brake.failed(b, 0xFFFFFF00u);
    CHECK(brake.locked(b, 0xFFFFFF10u) && brake.locked(b, 0xFFFFFFFFu) && !brake.locked(b, 0x000002E8u));
    // no free tries: no brake
    LoginBrake off(LoginBrake::Rules{0, 1000, 4000});
    for (int i = 0; i < 50; ++i) off.failed(a, 0);
    CHECK(!off.locked(a, 0));
    // eight sources are kept: a ninth does not make a locked one forgotten
    LoginBrake many(rules);
    for (int i = 0; i < 3; ++i) many.failed(1, 0);
    for (std::uint32_t s = 2; s <= 12; ++s) many.failed(s, 0);
    CHECK(many.locked(1, 500));
}

static void the_password_is_not_taken_as_it_is_unless_the_setting_says_so() {
    RtspConfig cfg;
    cfg.user = "viewer";
    cfg.password = "s3cret-pass";
    cfg.ip = "10.0.0.5";
    const std::string base = "rtsp://10.0.0.5:554/stream1";
    const std::string basic = "Authorization: Basic " + base64_encode("viewer:s3cret-pass") + "\r\n";
    Next next = Next::Nothing;
    // by default Basic is refused whatever it carries, and is counted as a wrong login
    RtspSession s(cfg, "n1", "S1");
    std::string a = s.handle(req("DESCRIBE", base, 1, basic), next);
    CHECK(has(a, "401 Unauthorized") && !has(a, "WWW-Authenticate: Basic") && s.login() == Login::Failed);
    CHECK(!check_authorization("Basic " + base64_encode("viewer:s3cret-pass"), "DESCRIBE", "viewer", "s3cret-pass", "r", "n"));
    CHECK(check_authorization("Basic " + base64_encode("viewer:s3cret-pass"), "DESCRIBE", "viewer", "s3cret-pass", "r", "n", true));
    // the first request with no login is only the challenge: it counts as nothing; a wrong digest is a wrong login; a right one is a login
    a = s.handle(req("DESCRIBE", base, 2), next);
    CHECK(has(a, "401 Unauthorized") && has(a, "WWW-Authenticate: Digest") && s.login() == Login::None);
    RtspConfig wrong = cfg;
    wrong.password = "other-pass-1";
    a = s.handle(req("DESCRIBE", base, 3, "Authorization: " + digest_header(wrong, "n1", "DESCRIBE", base) + "\r\n"), next);
    CHECK(has(a, "401 Unauthorized") && s.login() == Login::Failed);
    a = s.handle(req("DESCRIBE", base, 4, "Authorization: " + digest_header(cfg, "n1", "DESCRIBE", base) + "\r\n"), next);
    CHECK(has(a, "200 OK") && s.login() == Login::Ok);
    a = s.handle(req("OPTIONS", base, 5), next);
    CHECK(has(a, "200 OK") && s.login() == Login::None);
    // with the setting on, Basic is offered and taken
    RtspConfig clear = cfg;
    clear.allow_basic = true;
    RtspSession c(clear, "n2", "S2");
    a = c.handle(req("DESCRIBE", base, 1, basic), next);
    CHECK(has(a, "200 OK") && c.login() == Login::Ok);
    a = c.handle(req("DESCRIBE", base, 2), next);
    CHECK(has(a, "WWW-Authenticate: Basic"));
}

static void a_user_token_is_good_once_and_only_when_it_is_fresh() {
    OnvifConfig c;
    c.ip = "10.0.0.5";
    c.user = "viewer";
    c.password = "userpassword";
    const std::string nonce = "LKqI6G/AikKCQrN0zqZFlg==", created = "2010-09-16T07:50:45Z";
    const std::string good = token_header("viewer", "userpassword", nonce, created);
    // with no memory of nonces and no clock the token is taken as before
    CHECK(onvif_handle(c, envelope("GetStreamUri", good), "").http_status == 200);
    CHECK(onvif_handle(c, envelope("GetStreamUri", good), "").login == Login::Ok);
    // a token that was captured is good once
    NonceMemory memory;
    CHECK(onvif_handle(c, envelope("GetStreamUri", good), "2010-09-16 07:50:50", &memory).http_status == 200);
    SoapAnswer again = onvif_handle(c, envelope("GetStreamUri", good), "2010-09-16 07:50:51", &memory);
    CHECK(again.http_status == 400 && has(again.body, "ter:NotAuthorized") && again.login == Login::Failed);
    CHECK(onvif_handle(c, envelope("GetStreamUri", token_header("viewer", "userpassword", "AAAAAAAAAAAAAAAAAAAAAA==", created)), "2010-09-16 07:50:52", &memory).http_status == 200);
    // the memory keeps the last 32 nonces: the first is forgotten after 32 others, and then only the clock refuses it
    NonceMemory full;
    CHECK(onvif_handle(c, envelope("GetStreamUri", good), "2010-09-16 07:50:50", &full).http_status == 200);
    for (int i = 0; i < 32; ++i) {
        const std::string other = base64_encode(std::string(16, static_cast<char>('a' + i)));
        CHECK(onvif_handle(c, envelope("GetStreamUri", token_header("viewer", "userpassword", other, created)), "2010-09-16 07:50:50", &full).http_status == 200);
    }
    CHECK(onvif_handle(c, envelope("GetStreamUri", good), "2010-09-16 07:50:50", &full).http_status == 200);   // forgotten, and the clock still says it is fresh
    CHECK(onvif_handle(c, envelope("GetStreamUri", good), "2010-09-16 07:56:00", nullptr).http_status == 400);   // 315 s later: too old
    // five minutes either way
    CHECK(onvif_handle(c, envelope("GetStreamUri", good), "2010-09-16 07:55:45").http_status == 200);   // 300 s after
    CHECK(onvif_handle(c, envelope("GetStreamUri", good), "2010-09-16 07:55:46").http_status == 400);   // 301 s after
    CHECK(onvif_handle(c, envelope("GetStreamUri", good), "2010-09-16 07:45:45").http_status == 200);   // 300 s before
    CHECK(onvif_handle(c, envelope("GetStreamUri", good), "2010-09-16 07:45:44").http_status == 400);   // 301 s before
    // a time that cannot be read is not fresh when the node knows the time, and is not looked at when it does not
    const std::string odd = token_header("viewer", "userpassword", nonce, "yesterday");
    CHECK(onvif_handle(c, envelope("GetStreamUri", odd), "2010-09-16 07:50:50").http_status == 400);
    CHECK(onvif_handle(c, envelope("GetStreamUri", odd), "").http_status == 200);
    // the plain password: refused by default, taken with the setting; a wrong token counts as a wrong login and no token at all counts as nothing
    const std::string plain = "<wsse:UsernameToken><wsse:Username>viewer</wsse:Username><wsse:Password Type=\"x#PasswordText\">userpassword</wsse:Password></wsse:UsernameToken>";
    SoapAnswer refused = onvif_handle(c, envelope("GetStreamUri", plain), "");
    CHECK(refused.http_status == 400 && refused.login == Login::Failed);
    CHECK(onvif_handle(c, envelope("GetStreamUri"), "").login == Login::None);
    CHECK(onvif_handle(c, envelope("GetSystemDateAndTime"), "").login == Login::None);
}

// ---- the camera takes the source the way the panel does, and the cable gives the network only to a node with no user ------------------------------------------------------
static void only_the_mapped_form_of_ipv6_is_an_ipv4_source() {
    std::uint8_t mapped[16] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0xFF, 0xFF, 192, 168, 1, 1};
    CHECK(eh3d::adminsrc::source_from_ipv6(mapped) == 0xC0A80101u && eh3d::adminsrc::allowed(eh3d::adminsrc::source_from_ipv6(mapped), ""));
    const std::uint8_t global[16] = {0x20, 0x01, 0x0d, 0xb8, 0, 0, 0, 0, 0, 0, 0, 0, 0xC0, 0xA8, 0x01, 0x01};   // 2001:db8::c0a8:101
    CHECK(eh3d::adminsrc::source_from_ipv6(global) == 0 && !eh3d::adminsrc::allowed(eh3d::adminsrc::source_from_ipv6(global), ""));
    const std::uint8_t compat[16] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 10, 0, 0, 1};
    const std::uint8_t shifted[16] = {0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0xFF, 0xFF, 10, 0, 0, 1};
    const std::uint8_t link[16] = {0xFE, 0x80, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 192, 168, 0, 5};
    CHECK(eh3d::adminsrc::source_from_ipv6(compat) == 0 && eh3d::adminsrc::source_from_ipv6(shifted) == 0 && eh3d::adminsrc::source_from_ipv6(link) == 0);
    CHECK(eh3d::improv::wifi_rpc_allowed(true, false) && !eh3d::improv::wifi_rpc_allowed(false, false) && !eh3d::improv::wifi_rpc_allowed(true, true));
}

// ---- the routes of the programs: the networks of the panel, the brake on wrong tokens, then the token ------------------------------------------------------------------
static void the_routes_of_the_programs_filter_the_source_and_brake_wrong_tokens() {
    Settings s;
    s.token = "a-long-token-of-the-programs";
    Request r;
    r.method = "GET";
    r.path = "/api/snapshot";
    LoginBrake::Rules rules;
    rules.free_tries = 3;
    rules.first_wait_ms = 1000;
    rules.max_wait_ms = 8000;
    LoginBrake brake(rules);
    const std::uint32_t a = 0xC0A80101u, b = 0xC0A80102u;
    auto no_session = [] { return false; };
    auto session = [] { return true; };
    // a source outside the networks is refused before the token is looked at, even with the right one
    CHECK(gate_request(s, Route::Snapshot, s.token, r, false, a, 0, brake, no_session) == Gate::SourceRefused);
    CHECK(gate_status(Gate::SourceRefused) == 403 && gate_status(Gate::Locked) == 429 && gate_status(Gate::Unauthorized) == 401);
    // a request with no token is only a first try: it counts as nothing
    for (int i = 0; i < 10; ++i) CHECK(gate_request(s, Route::Snapshot, "", r, true, a, 0, brake, no_session) == Gate::Unauthorized);
    CHECK(brake.failures(a) == 0);
    // wrong tokens count; after the free tries the source is locked, and the right token does not open it while it waits
    CHECK(gate_request(s, Route::Snapshot, "wrong-1", r, true, a, 0, brake, no_session) == Gate::Unauthorized);
    CHECK(gate_request(s, Route::Snapshot, "wrong-2", r, true, a, 0, brake, no_session) == Gate::Unauthorized);
    CHECK(gate_request(s, Route::Snapshot, "wrong-3", r, true, a, 0, brake, no_session) == Gate::Unauthorized);
    CHECK(gate_request(s, Route::Snapshot, s.token, r, true, a, 500, brake, no_session) == Gate::Locked);
    CHECK(gate_request(s, Route::Snapshot, s.token, r, true, b, 500, brake, no_session) == Gate::Go);   // another source is not touched
    CHECK(gate_request(s, Route::Snapshot, s.token, r, true, a, 1000, brake, no_session) == Gate::Go);   // the wait is over
    CHECK(brake.failures(a) == 0);                                                                        // and the right token puts the count back
    // with the setting off the token in the query is not looked at: the right one opens nothing and counts nothing
    r.query = "token=" + s.token;
    CHECK(gate_request(s, Route::Snapshot, "", r, true, b, 2000, brake, no_session) == Gate::Unauthorized && brake.failures(b) == 0);
    // with it on, the token in the query counts like the one in the header
    s.aux_token_in_query = true;
    r.query = "token=wrong";
    CHECK(gate_request(s, Route::Snapshot, "", r, true, b, 2000, brake, no_session) == Gate::Unauthorized && brake.failures(b) == 1);
    r.query = "";
    // the status is open to a source inside the networks and a wrong token on it is no guess
    r.path = "/api/status";
    CHECK(gate_request(s, Route::Status, "wrong", r, true, b, 2000, brake, no_session) == Gate::Go && brake.failures(b) == 1);
    CHECK(gate_request(s, Route::Status, "", r, false, b, 2000, brake, no_session) == Gate::SourceRefused);
    // a person signed in to the panel is let in without the token, but not to calibrate
    CHECK(gate_request(s, Route::Snapshot, "", r, true, b, 2000, brake, session) == Gate::Go);
    CHECK(gate_request(s, Route::Calibrate, "", r, true, b, 2000, brake, session) == Gate::Unauthorized);
    // a node without a token refuses every route that measures, and a token it was never given is a wrong one
    Settings none;
    CHECK(gate_request(none, Route::Measure, "x", r, true, 0xC0A80109u, 0, brake, no_session) == Gate::Unauthorized);
}

int main() {
    {
        constexpr std::int64_t s = 1000000;
        CHECK(!rtsp_silent_too_long(false, false, 20 * s, 0, 0, 20 * s, 60) && rtsp_silent_too_long(false, false, 21 * s, 0, 0, 20 * s, 60));
        CHECK(!rtsp_silent_too_long(true, true, 100 * s, 0, 10 * s, 20 * s, 60) && rtsp_silent_too_long(true, true, 101 * s, 0, 10 * s, 20 * s, 60));
        CHECK(!rtsp_silent_too_long(true, false, 1000 * s, 0, 0, 20 * s, 60));   // paused, or by TCP
    }
    the_brake_locks_a_source_after_its_free_tries_and_doubles_the_wait();
    the_password_is_not_taken_as_it_is_unless_the_setting_says_so();
    a_user_token_is_good_once_and_only_when_it_is_fresh();
    only_the_mapped_form_of_ipv6_is_an_ipv4_source();
    the_routes_of_the_programs_filter_the_source_and_brake_wrong_tokens();
    hashes();
    stream_address();
    request_parsing();
    rtsp_flow();
    rtp_payload();
    onvif();
    onvif_refuses_hostile_words();
    std::printf("%d checks, %d failed\n", checks, failures);
    return failures == 0 ? 0 : 1;
}
