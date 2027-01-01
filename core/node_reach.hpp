// =============================================================================
// EH3D-NODE-BUNGARD-AUX - core/node_reach.hpp
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>
// GPL-3.0-or-later - see LICENSE
// =============================================================================
// EH3D-NODE-BUNGARD-AUX - whether the node can be reached, with no hardware.
#pragma once

#include <cstdint>

namespace eh3d::reach {

// Watches whether the node can be reached, for as long as it runs: true once the node has been out of reach for `after_s` seconds in a row (at the start or later).
class RescueWatch {
 public:
  explicit RescueWatch(std::uint32_t after_s) : after_s_(after_s) {}
  bool update(bool reachable, std::uint32_t passed_s) {
    lost_s_ = reachable ? 0 : lost_s_ + passed_s;
    return lost_s_ >= after_s_;
  }

 private:
  std::uint32_t after_s_, lost_s_ = 0;
};

// Whether a new image has been reached well enough to be confirmed: an address of the network, or an access point the settings ask for. The rescue access point does not count: it is
// what a node opens when its own network does not work.
inline bool image_is_reachable(bool has_ip, bool ap_active, bool ap_is_rescue) { return has_ip || (ap_active && !ap_is_rescue); }

}  // namespace eh3d::reach
