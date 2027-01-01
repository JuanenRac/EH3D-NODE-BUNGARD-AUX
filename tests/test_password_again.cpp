// =============================================================================
// EH3D-NODE-BUNGARD-AUX - tests/test_password_again.cpp
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>
// GPL-3.0-or-later - see LICENSE
// =============================================================================
// EH3D-NODE-BUNGARD-AUX - tests of core/password_again.hpp: which changes of the settings ask for the password again, and the limit shared with the sign-in.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D). GPL-3.0-or-later.
#include <cstdio>
#include <string>

#include "../core/password_again.hpp"

namespace password_again = eh3d::password_again;
namespace auth = eh3d::auth;

namespace {
int failures = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #x); ++failures; } } while (0)

using eh3d::config::Settings;

void what_asks_for_the_password() {
  Settings base = eh3d::config::default_settings("aabbcc");
  base.sta.enabled = true; base.sta.ssid = "home"; base.sta.password = "home-password";   // a node needs a network to be valid
  CHECK(!password_again::needed(base, base));
  Settings s = base;
  s.head.protect_output = !s.head.protect_output; CHECK(password_again::needed(base, s));
  s = base; s.head.protect_latch = !s.head.protect_latch; CHECK(password_again::needed(base, s));
  s = base; s.head.temp_sensor = bungard_aux::TempSensor::Ntc; CHECK(password_again::needed(base, s));
  s = base; s.head.allow_unsigned_upload = true;
  CHECK(password_again::needed(base, s));
  CHECK(!password_again::needed(s, s));
  CHECK(!password_again::needed(s, base));   // switching it off asks nothing
  s = base; s.head.server_update_enabled = true; CHECK(password_again::needed(base, s) && !password_again::needed(s, base));
  s = base; s.head.aux_token_in_query = true; CHECK(password_again::needed(base, s) && !password_again::needed(s, base));
  s = base; s.head.server_update_key = std::string(64, 'a'); CHECK(password_again::needed(base, s));
  {
    // the key of the server is write-only, is kept when it is sent empty, is erased on request and is 64 lowercase hex characters or nothing
    Settings out;
    eh3d::config::Problems found;
    CHECK(!s.head.server_update_enabled && !s.head.aux_token_in_query);
    CHECK(eh3d::config::to_json(s, false).find("aaaaaaaa") == std::string::npos);
    CHECK(eh3d::config::to_json(s, false).find("\"server_update_key_set\":true") != std::string::npos);
    CHECK(eh3d::config::load(eh3d::config::to_json(s, true), base, out, found) && out.head.server_update_key == s.head.server_update_key);
    CHECK(eh3d::config::load(R"({"head":{"server_update_key":""}})", s, out, found) && out.head.server_update_key == s.head.server_update_key);
    CHECK(eh3d::config::load(R"({"head":{"server_update_key_clear":true}})", s, out, found) && out.head.server_update_key.empty());
    CHECK(!eh3d::config::load(R"({"head":{"server_update_key":"ABC"}})", base, out, found));
  }
  s = base; s.node_name = "other"; s.head.camera_enabled = !s.head.camera_enabled;
  s.head.light_level += 1; s.head.laser_samples += 1;
  CHECK(!password_again::needed(base, s));   // every other setting is saved as before

  // through the documents the panel sends: the head on its own and the whole configuration
  Settings out = base;
  eh3d::config::Problems problems;
  eh3d::json::Value document;
  CHECK(eh3d::json::parse(R"({"protect_latch":true,"password_again":"secret-password"})", document));
  eh3d::config::head_read(document, out.head, problems);
  CHECK(problems.empty() && password_again::needed(base, out));
  CHECK(eh3d::config::to_json(out, true).find("secret-password") == std::string::npos);
  CHECK(eh3d::config::load(eh3d::config::to_json(base, true), base, out, problems) && !password_again::needed(base, out));
  CHECK(eh3d::config::load(R"({"head":{"temp_sensor":"ntc"}})", base, out, problems) && password_again::needed(base, out));
}

// Whatever can undo a protection asks too: what the protect output reads of the spindle, and what keeps strangers from the routes that take a token or a password.
void what_could_undo_a_protection() {
  Settings base = eh3d::config::default_settings("aabbcc");
  Settings s = base;
#define ASKS(change) do { s = base; change; if (!password_again::needed(base, s)) { std::printf("FAIL %s:%d does not ask: %s\n", __FILE__, __LINE__, #change); ++failures; } } while (0)
  ASKS(s.head.temp_critical_c += 1); ASKS(s.head.temp_stale_ms = 0); ASKS(s.head.temp_rom = "28FF0102030405A6");
  ASKS(s.head.ntc_series_ohm += 1); ASKS(s.head.ntc_r25_ohm += 1); ASKS(s.head.ntc_beta += 1);
  ASKS(s.head.temp_warn_c += 1); ASKS(s.head.temp_hysteresis_c += 1); ASKS(s.head.rpm_hysteresis += 100);
  ASKS(s.head.spindle_run_gpio = 14); ASKS(s.head.spindle_run_active_low = true); ASKS(s.head.rpm_require_pulses = true); ASKS(s.head.rpm_start_ms += 100);
  ASKS(s.head.rpm_enabled = !s.head.rpm_enabled); ASKS(s.head.rpm_max += 1); ASKS(s.head.rpm_pulses_per_rev += 1); ASKS(s.head.rpm_stale_ms += 1);
  ASKS(s.head.rpm_input = bungard_aux::RpmInput::Analog); ASKS(s.head.rpm_edge = bungard_aux::RpmEdge::Falling); ASKS(s.head.rpm_auto_threshold = !s.head.rpm_auto_threshold);
  ASKS(s.head.rpm_threshold_hi_mv += 1); ASKS(s.head.rpm_threshold_lo_mv += 1);
  ASKS(s.head.stream_brake_tries = 0); ASKS(s.head.stream_brake_first_wait_s += 1); ASKS(s.head.stream_brake_max_wait_s += 1);
  ASKS(s.head.stream_allow_plain = true); ASKS(s.head.laser_calibration_enabled = true);
#undef ASKS
  base.head.stream_allow_plain = base.head.laser_calibration_enabled = true;
  s = base; s.head.stream_allow_plain = s.head.laser_calibration_enabled = false;
  CHECK(!password_again::needed(base, s));   // switching them off only makes the node safer

}

// Creating a user, changing a password and making somebody an administrator ask too: without that, an open session makes itself a password that answers every other question.
void what_of_the_users_asks() {
  CHECK(password_again::needed_for_user("", "a-new-password"));
  CHECK(password_again::needed_for_user("admin", ""));
  CHECK(password_again::needed_for_user("viewer", "a-new-password"));
  CHECK(!password_again::needed_for_user("viewer", ""));   // taking a right away
  CHECK(!password_again::needed_for_user("", ""));
}

// The network settings ask: every member of the way in, the address, the Wi-Fi, the access point, the names and who may use the panel.
void what_of_the_network_asks() {
  Settings base = eh3d::config::default_settings("aabbcc");
  base.sta.enabled = true; base.sta.ssid = "home"; base.sta.password = "home-password";
  base.sta.backup.push_back({"spare", "spare-password"});
  Settings s = base;
#define ASKS(change) do { s = base; change; if (!password_again::needed(base, s)) { std::printf("FAIL %s:%d does not ask: %s\n", __FILE__, __LINE__, #change); ++failures; } } while (0)
  ASKS(s.node_id = "other-id"); ASKS(s.hostname = "other"); ASKS(s.uplink = s.uplink == eh3d::config::Uplink::kWifi ? eh3d::config::Uplink::kEthernet : eh3d::config::Uplink::kWifi);
  ASKS(s.web = eh3d::config::WebMode::kHttp); ASKS(s.admin_sources = "192.168.1.0/24");
  ASKS(s.ip.dhcp = !s.ip.dhcp); ASKS(s.ip.address = "192.168.1.9"); ASKS(s.ip.netmask = "255.255.0.0"); ASKS(s.ip.gateway = "192.168.1.1"); ASKS(s.ip.dns1 = "1.1.1.1"); ASKS(s.ip.dns2 = "9.9.9.9");
  ASKS(s.ap.enabled = !s.ap.enabled); ASKS(s.ap.ssid = "x"); ASKS(s.ap.security = eh3d::config::WifiSecurity::kOpen); ASKS(s.ap.password = "another-password"); ASKS(s.ap.channel = 3);
  ASKS(s.ap.hidden = !s.ap.hidden); ASKS(s.ap.max_clients -= 1); ASKS(s.ap.tx_power_dbm -= 1); ASKS(s.ap.bandwidth_mhz = 40); ASKS(s.ap.country = "FR");
  ASKS(s.sta.enabled = false); ASKS(s.sta.ssid = "cafe"); ASKS(s.sta.password = "another-password"); ASKS(s.sta.backup.clear()); ASKS(s.sta.backup[0].ssid = "x");
  ASKS(s.sta.backup[0].password = "another-password");
  ASKS(s.head.token = "another-token"); ASKS(s.head.stream_user = "someone"); ASKS(s.head.stream_password = "another-password");
  ASKS(s.head.address = "192.168.1.7"); ASKS(s.head.port += 1); ASKS(s.head.rtsp_port += 1); ASKS(s.head.rtsp_enabled = !s.head.rtsp_enabled); ASKS(s.head.onvif_enabled = !s.head.onvif_enabled);
#undef ASKS
  s = base; s.node_name = "other"; s.language = "es"; s.time.zone = "UTC1"; s.auto_restart_hours = 24;
  CHECK(!password_again::needed(base, s));
}

// The limit is the one of the sign-in: the wrong passwords typed at either place add up.
void the_limit_of_the_sign_in() {
  auth::LoginThrottle address, person;
  const std::uint32_t source = 7, who = auth::user_key("admin");
  std::uint64_t now = 1000;
  for (int i = 0; i < 5; ++i) {
    CHECK(!password_again::before_try(address, person, false, source, who, now).blocked);
    password_again::after_try(address, person, source, who, now, false);
  }
  password_again::Wait wait = password_again::before_try(address, person, false, source, who, now);
  CHECK(wait.blocked && !wait.minute && wait.seconds == 30);
  CHECK(password_again::before_try(address, person, false, source + 1, who, now).blocked);   // the person is blocked from any other address too
  CHECK(!password_again::before_try(address, person, true, source + 1, who, now).blocked);   // except from a place they signed in from lately
  CHECK(password_again::before_try(address, person, true, source, who, now).blocked);
  now += 30000;
  CHECK(!password_again::before_try(address, person, false, source, who, now).blocked);
  password_again::after_try(address, person, source, who, now, true);   // a right password puts the counts back
  password_again::after_try(address, person, source, who, now, false);
  CHECK(!password_again::before_try(address, person, false, source, who, now).blocked);
}

void the_node_as_a_whole_per_minute() {
  auth::LoginThrottle address, person;
  for (std::uint32_t i = 0; i < auth::LoginThrottle::kMinuteFailures; ++i) password_again::after_try(address, person, 100 + i, 200 + i, 5000, false);
  const password_again::Wait wait = password_again::before_try(address, person, false, 999, 999, 5000);
  CHECK(wait.minute && !wait.blocked && wait.seconds == 60);
  CHECK(!password_again::before_try(address, person, false, 999, 999, 65000).minute);
}
}  // namespace

int main() {
  what_asks_for_the_password();
  what_could_undo_a_protection();
  what_of_the_users_asks();
  what_of_the_network_asks();
  the_limit_of_the_sign_in();
  the_node_as_a_whole_per_minute();
  if (failures != 0) return 1;
  std::printf("password_again: OK\n");
  return 0;
}
