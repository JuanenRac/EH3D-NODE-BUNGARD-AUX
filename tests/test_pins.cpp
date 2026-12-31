// =============================================================================
// EH3D-NODE-BUNGARD-AUX - tests/test_pins.cpp
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>
// GPL-3.0-or-later - see LICENSE
// =============================================================================
// EH3D-NODE-BUNGARD-AUX host tests: the pins of the head are settings of the node, kept in flash, so that an update to an image built for no wiring keeps them.
#include <cstdio>
#include <string>

// an image built for a wired node: what the build says is what a node that has stored nothing about a pin starts with
#define CONFIG_AUX_PROTECT_GPIO 21

#include "../core/node_config.hpp"

using namespace eh3d;
static int fails = 0;
#define CHECK(x) do { if (!(x)) { std::printf("FAIL line %d: %s\n", __LINE__, #x); ++fails; } } while (0)

static bool has(const std::string& s, const std::string& part) { return s.find(part) != std::string::npos; }

int main() {
  config::Settings base = config::default_settings("a1b2c3");
  base.sta.enabled = true; base.sta.ssid = "home"; base.sta.password = "home-password";
  const std::string first = config::to_json(base, true);
  CHECK(has(first, "\"protect_gpio\":21"));
  for (const char* key : {"\"rpm_gpio\":-1", "\"rpm_analog_gpio\":-1", "\"light_gpio\":-1", "\"i2c_sda_gpio\":-1", "\"i2c_scl_gpio\":-1", "\"onewire_gpio\":-1", "\"ntc_gpio\":-1"})
    CHECK(has(first, key));

  // the pins given in the panel are read, kept and written
  config::Settings out;
  config::Problems problems;
  CHECK(config::load("{\"head\":{\"protect_gpio\":14,\"rpm_gpio\":15,\"light_gpio\":16,\"i2c_sda_gpio\":17,\"i2c_scl_gpio\":18,\"onewire_gpio\":38,\"ntc_gpio\":2,\"rpm_analog_gpio\":1}}", base, out, problems));
  const std::string wired = config::to_json(out, true);
  CHECK(has(wired, "\"protect_gpio\":14") && has(wired, "\"rpm_gpio\":15") && has(wired, "\"light_gpio\":16") && has(wired, "\"i2c_sda_gpio\":17"));
  CHECK(has(wired, "\"i2c_scl_gpio\":18") && has(wired, "\"onewire_gpio\":38") && has(wired, "\"ntc_gpio\":2") && has(wired, "\"rpm_analog_gpio\":1"));

  // an image built with other pins, or with none, reads the stored ones
  config::Settings other = base;
  config::Problems none;
  config::Settings again;
  CHECK(config::load(wired, other, again, none));
  CHECK(config::to_json(again, true) == wired);

  // a pin the board has taken, one that does not exist, an ADC input that is none and one pin used twice are refused
  for (const char* bad : {"{\"head\":{\"protect_gpio\":19}}", "{\"head\":{\"light_gpio\":30}}", "{\"head\":{\"rpm_gpio\":49}}", "{\"head\":{\"rpm_gpio\":-2}}",
                          "{\"head\":{\"rpm_analog_gpio\":11}}", "{\"head\":{\"ntc_gpio\":38}}", "{\"head\":{\"light_gpio\":21}}", "{\"head\":{\"onewire_gpio\":4,\"rpm_gpio\":4}}"}) {
    config::Problems refused;
    config::Settings unused;
    CHECK(!config::load(bad, base, unused, refused));
  }
  // two pins may be swapped in one save
  config::Problems swapped_problems;
  config::Settings swapped;
  CHECK(config::load("{\"head\":{\"protect_gpio\":15,\"rpm_gpio\":14}}", out, swapped, swapped_problems));

  std::printf("%s\n", fails == 0 ? "pins: all checks passed" : "pins: FAILED");
  return fails == 0 ? 0 : 1;
}
