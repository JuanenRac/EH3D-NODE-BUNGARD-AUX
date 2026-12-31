# =============================================================================
# EH3D-NODE-BUNGARD-AUX - tools/test_node_sources.py
# Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>
# GPL-3.0-or-later - see LICENSE
# =============================================================================
"""Rules of the parts of the node a computer cannot run (main/ and panel/), read from their text."""
import re
import unittest
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def read(rel):
    return (ROOT / rel).read_text(encoding="utf-8")


class Pins(unittest.TestCase):
    def test_the_pins_come_from_the_settings_and_not_from_the_build(self):
        for rel in ("main/sensors.cpp", "main/light.cpp"):
            self.assertNotRegex(read(rel), r"CONFIG_AUX_\w+_(GPIO|SDA|SCL)", rel)

    def test_the_pins_of_the_build_are_stored_at_the_first_start(self):
        app = read("main/app_main.cpp")
        self.assertIn('blob_read("config"', app)
        self.assertIn("save_settings", app)

    def test_the_settings_of_the_sensors_are_declared_before_they_are_used(self):
        code = re.sub(r"//.*", "", read("main/sensors.cpp"))
        declared = code.index("bungard_aux::Settings cfg;")
        self.assertLess(declared, re.search(r"\bcfg\.", code).start())


class VideoAddress(unittest.TestCase):
    def test_the_address_of_the_video_is_not_only_the_one_of_the_cable(self):
        stream = read("main/stream.cpp")
        self.assertNotIn('"ETH_DEF"', stream)
        self.assertIn("network::status()", stream)


class PanelHeat(unittest.TestCase):
    def test_the_panel_compares_with_the_words_the_node_sends(self):
        spindle = read("core/spindle.hpp")
        body = spindle[spindle.index("heat_text(Heat h)"):]
        sent = set(re.findall(r'return "(\w+)";', body[:body.index("\n}")]))
        compared = set(re.findall(r'm\.heat === "(\w+)"', read("panel/app.js")))
        self.assertEqual(compared - sent, set())
        self.assertEqual(sent - compared, {"unknown"})

class LaserResolution(unittest.TestCase):
    def test_the_node_says_that_its_readings_are_whole_millimetres(self):
        self.assertIn("lim.resolution_mm = 1.0;", read("main/head.cpp"))


if __name__ == "__main__":
    unittest.main()
