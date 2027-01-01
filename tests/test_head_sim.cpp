// =============================================================================
// EH3D-NODE-BUNGARD-AUX - tests/test_head_sim.cpp
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>
// GPL-3.0-or-later - see LICENSE
// =============================================================================
// EH3D-NODE-BUNGARD-AUX - host tests of the simulated head, of the self-check and of the contract page (docs/CONTRACT.md) against the real answers.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D). GPL-3.0-or-later.
#include <cmath>
#include <cstdio>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "../core/head_sim.hpp"
#include "../core/json.hpp"

using namespace bungard_aux;
static int fails = 0;
static int checks = 0;
#define CHECK(x) do { ++checks; if (!(x)) { std::printf("FAIL line %d: %s\n", __LINE__, #x); ++fails; } } while (0)

static std::string source(const std::string& rel) {
  for (const char* up : {"", "../", "../../", "../../../"}) {
    std::ifstream in(std::string(up) + rel, std::ios::binary);
    if (!in) continue;
    std::ostringstream all;
    all << in.rdbuf();
    return all.str();
  }
  return std::string();
}

// The rows `| `key` | ...` of a section of docs/CONTRACT.md: key -> second column.
static std::map<std::string, std::string> doc_rows(const std::string& section) {
  std::map<std::string, std::string> rows;
  std::istringstream in(source("docs/CONTRACT.md"));
  std::string line;
  bool inside = false;
  while (std::getline(in, line)) {
    if (!line.empty() && line.back() == '\r') line.pop_back();
    if (line.rfind("## ", 0) == 0) { inside = line.find(section) != std::string::npos; continue; }
    if (!inside || line.rfind("| `", 0) != 0) continue;
    const std::size_t a = 3, b = line.find('`', a);
    if (b == std::string::npos) continue;
    const std::size_t c = line.find('|', b);
    const std::size_t d = c == std::string::npos ? c : line.find('|', c + 1);
    rows[line.substr(a, b - a)] = d == std::string::npos ? "" : line.substr(c + 2, d - c - 3);
  }
  return rows;
}

static std::set<std::string> keys_of(const std::string& text) {
  eh3d::json::Value v;
  std::set<std::string> keys;
  if (!eh3d::json::parse(text, v) || !v.is_object()) return keys;
  for (const std::string& n : v.names) keys.insert(n);
  return keys;
}

static eh3d::json::Value parsed(const std::string& text) {
  eh3d::json::Value v;
  CHECK(eh3d::json::parse(text, v));
  return v;
}

static Settings secure() {  // a node that has its token and its stream password, so the only things to say are the real ones
  Settings s;
  s.token = "abcdefgh12";
  s.stream_password = "longpassword";
  return s;
}

// A function switched on with no pin is said: the firmware tells the check, which then raises a fault.
static void unwired_functions() {
    Settings cfg;
    cfg.protect_output = true;
    cfg.rpm_enabled = true;
    Status s;
    s.uptime_s = 3600;
    CHECK(!self_check(s, cfg).has("AUX-P03") && !self_check(s, cfg).has("AUX-R04"));
    s.protect_unwired = true;
    s.rpm_unwired = true;
    const Report r = self_check(s, cfg);
    CHECK(r.has("AUX-P03") && r.has("AUX-R04") && std::string(r.overall()) == "fail");
    cfg.protect_output = false;
    cfg.rpm_enabled = false;
    CHECK(!self_check(s, cfg).has("AUX-P03") && !self_check(s, cfg).has("AUX-R04"));
}

// The latch is handed back after a restart, and the silence of a sensor that is still starting is not held.
static void latch_through_a_restart() {
    ProtectLatch latch;
    CHECK(latch.apply(ProtectReason::SensorSilent, true, 100) == ProtectReason::SensorSilent && !latch.held());
    CHECK(latch.apply(ProtectReason::None, true, 200) == ProtectReason::None);
    CHECK(latch.apply(ProtectReason::TooFast, true, 300) == ProtectReason::TooFast && latch.held());
    ProtectLatch after;
    after.restore(protect_reason_from(protect_reason_text(latch.held_reason())));
    CHECK(after.apply(ProtectReason::None, true) == ProtectReason::TooFast);
    CHECK(after.acknowledge() == AckResult::Cleared && !after.held());
    CHECK(protect_reason_from("none") == ProtectReason::None && protect_reason_from("") == ProtectReason::None);
    CHECK(protect_reason_from("no_pulses") == ProtectReason::NoPulses);
    {   // an order to turn with no pulse opens the output only when it is asked for, and only after the time to start
        std::vector<Problem> problems;
        const Settings asked = parse_settings("spindle_run_gpio = 14\nrpm_require_pulses = on\n", problems);
        CHECK(problems.empty() && asked.rpm_require_pulses);
        CHECK(!parse_settings("rpm_require_pulses = on\n", problems).rpm_require_pulses && problems.size() == 1);
        RunOrder order;
        order.update(true, 1000);
        CHECK(!order.overdue(3999, 3000));
        CHECK(order.overdue(4000, 3000));
        CHECK(protect_reason(asked, 0.0, Heat::Ok, ProtectReason::None, true) == ProtectReason::NoPulses);
        CHECK(protect_reason(Settings{}, 0.0, Heat::Ok, ProtectReason::None, true) == ProtectReason::None);
        order.update(false, 5000);
        CHECK(!order.overdue(9000, 3000));
    }
}

static std::string codes_of(const HeadSim& sim) { return parsed(json_status(sim.status())).string_or("selfcheck_codes", "?"); }
static std::string overall_of(const HeadSim& sim) { return parsed(json_status(sim.status())).string_or("selfcheck", "?"); }
static bool has_code(const HeadSim& sim, const char* code) { return self_check(sim.status(), sim.settings()).has(code); }

int main() {
    unwired_functions();
    latch_through_a_restart();
  // ---- the contract page and the answers say the same ---------------------------------------------------------------------
  {
    HeadSim sim(secure());
    sim.advance(1000);
    const std::string status = json_status(sim.status());
    const auto want = doc_rows("GET /api/status");
    std::set<std::string> doc_keys;
    for (const auto& r : want) doc_keys.insert(r.first);
    CHECK(keys_of(status) == doc_keys);
    CHECK(doc_keys.size() > 30);
    for (const std::string& k : keys_of(status)) if (doc_keys.count(k) == 0) std::printf("  answer key not in the page: %s\n", k.c_str());
    for (const std::string& k : doc_keys) if (keys_of(status).count(k) == 0) std::printf("  page key not in the answer: %s\n", k.c_str());

    HeadSim m(secure());
    std::set<std::string> measure_doc;
    for (const auto& r : doc_rows("POST /api/measure")) measure_doc.insert(r.first);
    CHECK(keys_of(m.answer("POST /api/measure?samples=5")) == measure_doc);

    // the keys the server cannot do without are in the answer with the right type
    const eh3d::json::Value v = parsed(status);
    CHECK(v.get("node") != nullptr && v.get("node")->is_string());
    for (const char* k : {"camera", "laser", "rpm_sensor", "protect_open"}) CHECK(v.get(k) != nullptr && v.get(k)->is_bool());

    // the codes of the page are the codes of the firmware, with the same severity
    const auto codes = doc_rows("The self-check");
    CHECK(codes.size() == self_check_catalog().size());
    for (const Finding& f : self_check_catalog()) {
      CHECK(codes.count(f.code) == 1);
      CHECK(codes.count(f.code) == 0 || codes.at(f.code) == severity_text(f.severity));
    }
    std::set<std::string> unique;
    for (const Finding& f : self_check_catalog()) CHECK(unique.insert(f.code).second);
  }

  // ---- the answers are the same for the same seed, and a request the simulator does not play is not answered ------------------
  {
    HeadSim a(secure(), SimWorld{}, 7), b(secure(), SimWorld{}, 7);
    CHECK(a.answer("POST /api/measure?samples=9") == b.answer("POST /api/measure?samples=9"));
    CHECK(a.answer("GET /nowhere").empty() && a.answer("garbage").empty() && a.answer("GET /api/light").empty());
    CHECK(a.answer("POST /api/measure?samples=5").find("\"asked\":5") != std::string::npos);
    CHECK(a.answer("POST /api/measure?samples=99").find("\"asked\":7") != std::string::npos);  // out of range: the setting is used
  }

  // ---- the table is not flat and the measure sees it ---------------------------------------------------------------------------
  {
    HeadSim sim(secure());
    sim.advance(1000);
    sim.move_to(0, 0);
    const Measure at0 = sim.measure(9);
    sim.move_to(500, 0);
    const Measure at500 = sim.measure(9);
    CHECK(at0.ok && at500.ok);
    CHECK(std::fabs(at0.distance_mm - 120.0) < 0.05);
    CHECK(std::fabs((at500.distance_mm - at0.distance_mm) - 0.4) < 0.05);  // 0.8 mm per metre over half a metre
    CHECK(at0.sigma_mm > 0.0 && at0.sigma_mm < 0.1);
    CHECK(std::fabs(parsed(sim.answer("POST /api/measure")).number_or("distance_mm", -1) - at500.distance_mm) < 0.05);
  }

  // ---- a node with its token and its password, healthy ---------------------------------------------------------------------------
  {
    HeadSim sim(secure());
    sim.advance(1000);
    CHECK(overall_of(sim) == "ok");  // inside the grace time nothing that has not arrived yet counts
    CHECK(codes_of(sim).empty());
    sim.advance(40000);
    CHECK(has_code(sim, "AUX-L01") && overall_of(sim) == "ok");  // no reading yet: said, but only as information
    sim.move_to(100, 100);
    sim.measure(7);
    CHECK(!has_code(sim, "AUX-L01"));
    sim.advance(601000);
    CHECK(has_code(sim, "AUX-L03") && overall_of(sim) == "warn");
    sim.measure(7);
    CHECK(!has_code(sim, "AUX-L03") && overall_of(sim) == "ok");
  }

  // ---- the defaults of a fresh node: no token and no password ---------------------------------------------------------------------
  {
    HeadSim sim{Settings{}};
    sim.advance(1000);
    CHECK(has_code(sim, "AUX-S02") && has_code(sim, "AUX-S03") && overall_of(sim) == "warn");
    CHECK(codes_of(sim) == "AUX-S02,AUX-S03");
  }

  // ---- the faults are said, once the grace time is over --------------------------------------------------------------------------
  {
    HeadSim sim(secure());
    sim.faults().camera_down = true;
    sim.faults().light_missing = true;
    sim.advance(5000);
    CHECK(!has_code(sim, "AUX-C01") && !has_code(sim, "AUX-S01"));  // the start is not a fault
    sim.advance(30000);
    CHECK(has_code(sim, "AUX-C01") && has_code(sim, "AUX-S01") && overall_of(sim) == "fail");
    sim.faults().camera_down = false;
    sim.faults().light_missing = false;
    CHECK(!has_code(sim, "AUX-C01") && !has_code(sim, "AUX-S01") && overall_of(sim) == "ok");

    sim.faults().laser_fault = true;
    CHECK(!sim.measure(7).ok);
    CHECK(has_code(sim, "AUX-L02") && overall_of(sim) == "fail");
    CHECK(sim.status().laser_last_status == "sensor_fault");
    sim.faults().laser_fault = false;
    sim.faults().laser_weak = true;
    CHECK(!sim.measure(7).ok);
    CHECK(has_code(sim, "AUX-L04") && !has_code(sim, "AUX-L02") && overall_of(sim) == "warn");
    sim.faults().laser_weak = false;
    CHECK(sim.measure(7).ok && overall_of(sim) == "ok");
  }

  // ---- a sensor that glitches: the odd readings are thrown away, the measure stays right, and it is the same with the same seed ------------------------------
  {
    HeadSim sim(secure());
    sim.advance(31000);
    const double truth = sim.table_distance_at(0.0, 0.0) + sim.settings().laser_offset_mm + sim.settings().laser_cal_offset_mm;
    sim.faults().laser_spikes = true;
    const Measure m = sim.measure(9);
    CHECK(m.ok && m.asked == 9 && m.rejected == 3 && m.used == 6);  // readings 3, 6 and 9 are 3 mm too far
    CHECK(std::fabs(m.distance_mm - truth) < 0.05);
    CHECK(overall_of(sim) == "ok");
    HeadSim again(secure());
    again.advance(31000);
    again.faults().laser_spikes = true;
    CHECK(std::fabs(again.measure(9).distance_mm - m.distance_mm) < 1e-9);  // the same seed gives the same measure
    sim.faults().laser_spikes = false;
    const Measure clean = sim.measure(9);
    CHECK(clean.ok && clean.rejected == 0 && std::fabs(clean.distance_mm - truth) < 0.05);  // the sensor is fine again
  }

  // ---- the spindle: noisy pulses, too fast ---------------------------------------------------------------------------------------
  {
    HeadSim sim(secure());
    sim.advance(31000);
    sim.set_spindle_target(24000);
    sim.advance(4000);
    CHECK(std::fabs(sim.status().rpm - 24000.0) < 1.0 && sim.status().rpm_quality == "good" && overall_of(sim) == "ok");
    sim.faults().rpm_noise = true;
    CHECK(has_code(sim, "AUX-R01") && overall_of(sim) == "warn");
    sim.faults().rpm_noise = false;
    sim.set_spindle_target(70000);  // above rpm_max
    sim.advance(10000);
    CHECK(has_code(sim, "AUX-R02") && overall_of(sim) == "fail");
    sim.set_spindle_target(0);
    sim.advance(20000);
    CHECK(!has_code(sim, "AUX-R02"));
    // a spindle that is ordered to turn and stalls reads 0 rpm: a failure of its own, and the way back is to stop the order or free the spindle
    sim.settings().rpm_enabled = true;
    sim.set_spindle_target(0);
    sim.advance(20000);
    CHECK(!has_code(sim, "AUX-R03") && overall_of(sim) == "ok");  // no order, no stall
    sim.set_spindle_target(24000);
    sim.faults().spindle_stalled = true;
    sim.advance(4000);
    CHECK(sim.status().rpm == 0.0 && sim.status().spindle_ordered);
    CHECK(has_code(sim, "AUX-R03") && overall_of(sim) == "fail");
    sim.faults().spindle_stalled = false;  // freed
    sim.advance(4000);
    CHECK(!has_code(sim, "AUX-R03") && std::fabs(sim.status().rpm - 24000.0) < 1.0);
    sim.faults().spindle_stalled = true;
    sim.set_spindle_target(0);  // the order is withdrawn: nothing is stalled any more
    sim.advance(1000);
    CHECK(!has_code(sim, "AUX-R03"));
    sim.faults().spindle_stalled = false;
    // with the speed sensor off in the settings the speed is never judged
    sim.settings().rpm_enabled = false;
    sim.set_spindle_target(70000);
    sim.advance(20000);
    CHECK(!has_code(sim, "AUX-R02"));
  }

  // ---- the temperature: warm, hot (the protect output opens), a sensor that goes silent ---------------------------------------------------
  {
    Settings cfg = secure();
    cfg.temp_sensor = TempSensor::Ds18b20;
    SimWorld world;
    world.heat_c_per_s_at_max = 0.2;  // a spindle that heats fast, so the test is short
    HeadSim sim(cfg, world);
    sim.advance(31000);
    sim.set_spindle_target(65000);
    bool warm = false, hot = false;
    for (int i = 0; i < 4000 && !hot; ++i) {
      sim.advance(1000);
      const Heat h = sim.status().heat;
      if (h == Heat::Warm && !warm) {
        warm = true;
        CHECK(has_code(sim, "AUX-T02") && !has_code(sim, "AUX-T03") && overall_of(sim) == "warn");
        CHECK(!sim.status().protect_open);
      }
      if (h == Heat::Hot) hot = true;
    }
    CHECK(warm && hot);
    CHECK(has_code(sim, "AUX-T03") && overall_of(sim) == "fail" && sim.status().protect_open && has_code(sim, "AUX-P02"));
    sim.set_spindle_target(0);
    bool cool = false;
    for (int i = 0; i < 4000 && !cool; ++i) { sim.advance(1000); cool = sim.status().heat == Heat::Ok; }
    CHECK(cool && !has_code(sim, "AUX-T03") && !has_code(sim, "AUX-T02") && !sim.status().protect_open);
    sim.faults().temp_missing = true;
    sim.advance(1000);
    CHECK(has_code(sim, "AUX-T01") && overall_of(sim) == "fail" && sim.status().protect_open);  // a sensor that is on and silent counts as hot
    CHECK(parsed(json_status(sim.status())).get("temp_c")->type == eh3d::json::Type::kNull);
  }

  // ---- a temperature task that hangs after a good reading does not leave the last "ok" in charge ---------------------------------------------
  {
    Settings cfg = secure();
    cfg.temp_sensor = TempSensor::Ds18b20;
    HeadSim sim(cfg);
    sim.advance(31000);
    CHECK(sim.status().heat == Heat::Ok && !sim.status().protect_open);
    sim.faults().temp_task_stuck = true;
    sim.advance(1500);
    CHECK(sim.status().heat == Heat::Ok && !sim.status().protect_open);   // still inside the 2 s of a reading
    sim.advance(1500);
    CHECK(sim.status().heat == Heat::Unknown && sim.status().protect_open && has_code(sim, "AUX-T01"));
    sim.faults().temp_task_stuck = false;   // the task comes back: the reading is fresh again
    sim.advance(100);
    CHECK(sim.status().heat == Heat::Ok && !sim.status().protect_open);
    cfg.temp_stale_ms = 0;                  // 0 never goes stale: the behaviour of before
    HeadSim never(cfg);
    never.advance(31000);
    never.faults().temp_task_stuck = true;
    never.advance(60000);
    CHECK(never.status().heat == Heat::Ok);
  }

  // ---- the settings change what is said, and they are never in the code ------------------------------------------------------------------
  {
    Settings cfg = secure();
    cfg.protect_output = false;
    cfg.laser_calibration_enabled = true;
    HeadSim sim(cfg);
    sim.advance(1000);
    CHECK(has_code(sim, "AUX-P01") && has_code(sim, "AUX-L05") && overall_of(sim) == "warn");
    CHECK(!has_code(sim, "AUX-U01"));
    {
        // the bench switch that lets an unsigned or older image in is always said
        auto bench = cfg;
        bench.allow_unsigned_upload = true;
        HeadSim open_to_images(bench);
        open_to_images.advance(1000);
        CHECK(has_code(open_to_images, "AUX-U01") && overall_of(open_to_images) == "warn");
    }
    cfg.selfcheck_laser_age_max_s = 10;
    cfg.selfcheck_grace_s = 0;
    HeadSim quick(cfg);
    quick.advance(500);
    quick.measure(5);
    quick.advance(11000);
    CHECK(has_code(quick, "AUX-L03"));
    cfg.selfcheck_enabled = false;
    HeadSim off(cfg);
    off.advance(1000);
    CHECK(overall_of(off) == "off" && codes_of(off).empty());
    // the limits are settings of the file, with a range
    std::vector<Problem> problems;
    Settings read = parse_settings("selfcheck_laser_age_max_s = 5\nselfcheck_grace_s = 601\nselfcheck_enabled = maybe\n", problems);
    CHECK(problems.size() == 3 && read.selfcheck_laser_age_max_s == 600 && read.selfcheck_grace_s == 30 && read.selfcheck_enabled);
    read = parse_settings("selfcheck_laser_age_max_s = 60\nselfcheck_grace_s = 0\nselfcheck_enabled = off\n", problems);
    CHECK(read.selfcheck_laser_age_max_s == 60 && read.selfcheck_grace_s == 0 && !read.selfcheck_enabled);
  }

  // ---- the protect output can be held open until a person acknowledges it, and an overspeed has a hysteresis ----------------------------------
  {
    // off by default: the output follows the cause, as before, and there is nothing to acknowledge
    CHECK(!Settings{}.protect_latch && Settings{}.rpm_hysteresis == 0);
    Settings cfg = secure();
    cfg.rpm_max = 10000;
    HeadSim plain(cfg);
    plain.advance(1000);
    plain.set_spindle_target(12000);
    plain.advance(2000);
    CHECK(plain.status().protect_open && !plain.status().protect_latched);
    plain.set_spindle_target(0);
    plain.advance(3000);
    CHECK(!plain.status().protect_open);
    CHECK(plain.protect_ack() == AckResult::NotHeld);

    // the latch on: the output stays open after the cause has gone, and acknowledging while the cause is there is refused
    cfg.protect_latch = true;
    HeadSim sim(cfg);
    sim.advance(1000);
    CHECK(!sim.status().protect_open);
    sim.set_spindle_target(12000);
    sim.advance(2000);
    CHECK(sim.status().protect_open && sim.status().protect_latched && sim.status().protect_reason == "too_fast");
    CHECK(sim.protect_ack() == AckResult::StillActive);
    CHECK(sim.status().protect_open);
    sim.set_spindle_target(0);
    sim.advance(3000);
    const Status held = sim.status();
    CHECK(held.protect_open && held.protect_latched && held.protect_trips == 1);   // the cause is gone and the output is still open
    CHECK(parsed(json_status(held)).get("protect_latched")->type == eh3d::json::Type::kBool);
    const std::string accepted = sim.answer("POST /api/protect/ack");
    CHECK(parsed(accepted).string_or("result", "?") == "cleared");   // the cause is gone, so this acknowledgement is accepted
    CHECK(!sim.status().protect_open && !sim.status().protect_latched);
    CHECK(sim.protect_ack() == AckResult::NotHeld);
    sim.set_spindle_target(12000);                                // it opens again, and again stays
    sim.advance(2000);
    CHECK(sim.status().protect_open && sim.status().protect_trips == 2);
    const std::string still = sim.answer("POST /api/protect/ack");
    CHECK(parsed(still).string_or("result", "?") == "still_active" && sim.status().protect_open);
    CHECK(sim.answer("GET /api/protect/ack").empty());            // only POST

    // turning the latch off lets go of what is held
    sim.set_spindle_target(0);
    sim.advance(3000);
    CHECK(sim.status().protect_open);
    sim.settings().protect_latch = false;
    CHECK(!sim.status().protect_open && !sim.status().protect_latched);

    // the hysteresis: after an overspeed the output closes only when the speed is that far below the limit
    Settings h = secure();
    h.rpm_max = 10000;
    h.rpm_hysteresis = 1000;
    HeadSim fast(h);
    fast.advance(1000);
    fast.set_spindle_target(10500);
    fast.advance(2000);
    CHECK(fast.status().protect_open);
    fast.set_spindle_target(9500);                                // below the limit, not yet 1000 below it
    fast.advance(500);
    CHECK(fast.status().protect_open);
    fast.set_spindle_target(8900);
    fast.advance(500);
    CHECK(!fast.status().protect_open);
    fast.set_spindle_target(9500);                                // and a speed under the limit does not open it from closed
    fast.advance(500);
    CHECK(!fast.status().protect_open);
    // a hysteresis larger than the limit never holds a stopped spindle open
    h.rpm_hysteresis = 50000;
    HeadSim huge(h);
    huge.advance(1000);
    huge.set_spindle_target(12000);
    huge.advance(2000);
    CHECK(huge.status().protect_open);
    huge.set_spindle_target(0);
    huge.advance(3000);
    CHECK(!huge.status().protect_open);

    // the settings have a range
    std::vector<Problem> problems;
    Settings read = parse_settings("protect_latch = on\nrpm_hysteresis = 50001\n", problems);
    CHECK(problems.size() == 1 && read.protect_latch && read.rpm_hysteresis == 0);
    read = parse_settings("rpm_hysteresis = 300\n", problems);
    CHECK(read.rpm_hysteresis == 300 && !read.protect_latch);
  }

  std::printf("%d checks, %d failed\n", checks, fails);
  return fails == 0 ? 0 : 1;
}
