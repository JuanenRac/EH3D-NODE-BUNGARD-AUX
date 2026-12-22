// =============================================================================
// EH3D-NODE-BUNGARD-AUX - main/web_server.hpp
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>
// GPL-3.0-or-later - see LICENSE
// =============================================================================
// EH3D-NODE-BUNGARD-AUX - the node's web panel and its JSON API.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D). GPL-3.0-or-later.
#pragma once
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

// Restarts the node after `delay_ms` (the answer that caused it has time to leave).
void restart_after(unsigned delay_ms);

}  // namespace eh3d::web
