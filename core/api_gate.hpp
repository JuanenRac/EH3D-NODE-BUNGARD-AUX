// =============================================================================
// EH3D-NODE-BUNGARD-AUX - core/api_gate.hpp
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>
// GPL-3.0-or-later - see LICENSE
// =============================================================================
// EH3D-NODE-BUNGARD-AUX - core/api_gate.hpp: who may use the routes of the programs (/api/*, /stream) that take the access token.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D). GPL-3.0-or-later.
//
// Three things are asked in this order: is the source inside the networks of the panel (`admin_sources`), is the source under the brake on wrong logins (the same brake as the camera's
// routes, with the same settings), and does the request carry the access token (or belong to a person signed in to the panel). A wrong token counts against its source; a right one puts
// the count back. A request that carries no token at all is only a first try and counts as nothing. The clock and the session are passed in, so it is all tested without a network.
#pragma once
#include <cstdint>
#include <string>

#include "protocol.hpp"
#include "rtsp.hpp"

namespace bungard_aux {

enum class Gate { Go, SourceRefused, Locked, Unauthorized };

/// The answer of the HTTP status for a refused request: 403 for a source outside the networks, 429 under the brake, 401 for a missing or wrong token.
inline int gate_status(Gate g) { return g == Gate::SourceRefused ? 403 : g == Gate::Locked ? 429 : g == Gate::Unauthorized ? 401 : 200; }

/// `signed_in` is called only when the token did not open the route (it asks the panel's session).
template <class SignedIn>
inline Gate gate_request(const Settings& s, Route route, const std::string& bearer, const Request& r, bool source_ok, std::uint32_t source,
                         std::uint32_t now_ms, LoginBrake& brake, SignedIn signed_in) {
    if (!source_ok) return Gate::SourceRefused;
    if (brake.locked(source, now_ms)) return Gate::Locked;
    const bool offered = !bearer.empty() || (s.aux_token_in_query && !query_value(r.query, "token").empty());
    if (authorized(s, route, bearer, r)) {
        if (offered && route != Route::Status) brake.succeeded(source);
        return Gate::Go;
    }
    // a person signed in to the panel sees the camera and measures without the access token of the programs (the picture of the panel cannot carry a header)
    if (session_may(route) && signed_in()) return Gate::Go;
    if (offered) brake.failed(source, now_ms);
    return Gate::Unauthorized;
}

}  // namespace bungard_aux
