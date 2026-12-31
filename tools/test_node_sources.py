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

class RestartsAndTheSpindle(unittest.TestCase):
    def test_every_restart_looks_at_the_spindle(self):
        web = read("main/web_server.cpp")
        for handler in ("post_reboot", "post_ota_switch", "post_factory_reset", "post_ota", "post_ota_install"):
            body = web.split(f"esp_err_t {handler}(httpd_req_t* r) {{", 1)[1].split("\n}", 1)[0]
            self.assertIn("head::update_blocked()", body, handler)
        timer = web.split("void restart_now(void*) {", 1)[1].split("\n}", 1)[0]
        self.assertIn("head::update_blocked()", timer)
        self.assertRegex(web, r'head::update_blocked\(\)\) return \{409, "spindle_busy"\};\s+if \(esp_ota_set_boot_partition\(target_\)')
        self.assertRegex(read("main/github_update.cpp"), r"head::update_blocked\(\)[^\n]*\n\s+if \(esp_ota_set_boot_partition\(target\)")

class UnwiredFunctions(unittest.TestCase):
    def test_the_node_tells_the_check_which_functions_have_no_pin(self):
        head = read("main/head.cpp")
        self.assertLess(head.index("s.protect_unwired ="), head.index("apply_self_check(s, settings)"))
        self.assertLess(head.index("s.rpm_unwired ="), head.index("apply_self_check(s, settings)"))

    def test_the_hardware_note_does_not_say_the_spindle_was_seen(self):
        self.assertNotIn("only after the node has seen the spindle", read("docs/HARDWARE.md"))

class LatchThroughARestart(unittest.TestCase):
    def test_the_latch_is_read_at_the_start_and_saved_when_it_changes(self):
        head = read("main/head.cpp")
        self.assertIn("protect_latch.restore(", head)
        self.assertIn("blob_write(kLatchKey", head)
        self.assertLess(head.index("sensors::protect_set(open);"), head.index("blob_write(kLatchKey"))

class VideoClientsThatVanish(unittest.TestCase):
    def test_the_connection_is_probed_and_the_picture_given_back_before_it_is_sent(self):
        stream = read("main/stream.cpp")
        for word in ("SO_KEEPALIVE", "SO_SNDTIMEO", "rtsp_silent_too_long("):
            self.assertIn(word, stream)
        sending = stream.split("auto packets = bungard_aux::rtp_jpeg_packets(", 1)[1]
        self.assertLess(sending.index("esp_camera_fb_return(fb);"), sending.index("for (const auto& p : packets)"))

class HttpsOnlyMode(unittest.TestCase):
    """In https mode no route of a program that asks for a token or a key answers over plain HTTP."""

    def test_the_plain_port_only_redirects(self):
        web = read("main/web_server.cpp")
        body = web.split("esp_err_t redirect_handler(httpd_req_t* r) {", 1)[1].split("\n}", 1)[0]
        self.assertNotIn("api_handler", body)
        self.assertNotIn("plain_http_serves", body)

    def test_without_the_https_server_the_routes_of_programs_stay_closed(self):
        web = read("main/web_server.cpp")
        self.assertIn("if (programs) head::register_routes(server);", web)
        self.assertIn("register_handlers(g_server, redirect && tls_ok, !redirect);", web)
        api = web.split("esp_err_t api_handler(httpd_req_t* r) {", 1)[1].split("\n}", 1)[0]
        refusal = api.index('"https_required"')
        self.assertIn("webpolicy::http_redirects(g_started_with.web) && !is_tls(r)", api[:refusal])
        self.assertLess(refusal, api.index("return get_server_update(r);"))
        self.assertLess(refusal, api.index("return post_server_update(r);"))

    def test_onvif_is_told_to_give_https_addresses(self):
        stream = read("main/stream.cpp")
        self.assertIn('eh3d::web::tls_status().mode == "https"', stream)
        self.assertIn("eh3d::webpolicy::kHttpsPort", stream)


if __name__ == "__main__":
    unittest.main()
