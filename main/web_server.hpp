// =============================================================================
// EH3D-NODE-BUNGARD-AUX - main/web_server.hpp
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>
// GPL-3.0-or-later - see LICENSE
// =============================================================================
// EH3D-NODE-BUNGARD-AUX - the node's web panel and its JSON API.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D). GPL-3.0-or-later.
#pragma once
#include <cstddef>
#include <string>

#include "esp_http_server.h"

#include "core/node_config.hpp"

namespace eh3d::web {

// Starts the HTTP server on port 80: the panel (embedded in the firmware) and /api/v1. Every route but the session and the first setup
// needs a login; a node with no user yet answers only the setup.
bool start(const config::Settings& settings);

// What the panel is doing about TLS: the mode of the settings it started with, whether the HTTPS server runs, and the certificate's fingerprint.
struct TlsStatus {
  std::string mode = "both";
  bool running = false;
  std::string fingerprint;
};
TlsStatus tls_status();

// Is the person who sent this request signed in to the panel (for the routes that are not the panel's own, such as the camera of the head)?
bool signed_in(httpd_req_t* r);

// The camera's routes outside /api/v1 (the snapshot, the ONVIF services) and the RTSP port use the same filter as the panel: the IPv4 address a request came from (0 when it is not an
// IPv4 address, and an address that is not readable is never allowed), and whether the networks of the panel's `admin_sources` setting include it.
std::uint32_t request_source(httpd_req_t* r);
bool source_allowed(std::uint32_t address);

// Every handler of the server is registered as bounded<handler>: what it leaves of a request body is read with a limit of time, never for as long as the client cares to send it.
void begin_body();
void finish_body(httpd_req_t* r);
template <esp_err_t (*Handler)(httpd_req_t*)>
esp_err_t bounded(httpd_req_t* r) {
  begin_body();
  const esp_err_t result = Handler(r);
  if (result == ESP_OK) finish_body(r);   // after ESP_FAIL the server closes the connection without reading it
  return result;
}

// The `total` bytes of a request body into `to`, within the limits of core/body_read.hpp; false when the client did not send them in time.
bool take_body(httpd_req_t* r, char* to, std::size_t total);

// Restarts the node after `delay_ms` (the answer that caused it has time to leave).
void restart_after(unsigned delay_ms);
// For the guard when a task hangs: the restart does not wait for the spindle, because what would say that it stopped may be the task that is stuck.
void restart_despite_the_spindle(unsigned delay_ms);

}  // namespace eh3d::web
