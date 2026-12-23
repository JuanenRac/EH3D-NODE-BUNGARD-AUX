// =============================================================================
// EH3D-NODE-BUNGARD-AUX - core/password_again.hpp
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>
// GPL-3.0-or-later - see LICENSE
// =============================================================================
// EH3D-NODE-BUNGARD-AUX - what done in the panel asks for the password again, and the limit on wrong passwords that this question shares with the sign-in.
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D). GPL-3.0-or-later.
//
// An open session is not enough to change what protects the machine, to create a user, to set a password, to make an administrator or to reset the node: the node asks for the password of the person signed in and checks it itself.
// Wrong passwords are counted in the same places as those of the sign-in, so guessing here is slowed down exactly as guessing there. Every other setting is saved as before.
// The password is only compared: it is never stored and never written to the log. Nothing here touches hardware, so all of it is tested on a computer.
#pragma once
#include <cstdint>
#include <string_view>

#include "auth.hpp"
#include "node_config.hpp"

namespace eh3d::password_again {

// The member of the request's body that carries the password.
constexpr const char* kField = "password_again";

// True when saving `after` over `before` needs the password. The values are compared: the panel sends whole sections, so a member that is merely present means nothing.
//
// What asks is whatever can undo a protection: the protect output, everything it reads of the temperature and the speed of the spindle, and what keeps strangers from the routes that
// take a token or a password. A value asks on any change. A switch that only loosens (a password in the clear, the calibration of the laser, unsigned firmware) asks to be switched
// on: switching it off only makes the node safer.
inline bool needed(const config::Settings& before, const config::Settings& after) {
  const auto &b = before.head, &a = after.head;
  const auto on = [](bool was, bool is) { return is && !was; };
  if (a.protect_output != b.protect_output || a.protect_latch != b.protect_latch) return true;
  if (a.temp_sensor != b.temp_sensor || a.temp_rom != b.temp_rom || a.temp_critical_c != b.temp_critical_c || a.temp_stale_ms != b.temp_stale_ms || a.ntc_series_ohm != b.ntc_series_ohm ||
      a.ntc_r25_ohm != b.ntc_r25_ohm || a.ntc_beta != b.ntc_beta) return true;
  if (a.rpm_enabled != b.rpm_enabled || a.rpm_max != b.rpm_max || a.rpm_pulses_per_rev != b.rpm_pulses_per_rev || a.rpm_stale_ms != b.rpm_stale_ms || a.rpm_input != b.rpm_input ||
      a.rpm_edge != b.rpm_edge || a.rpm_auto_threshold != b.rpm_auto_threshold || a.rpm_threshold_hi_mv != b.rpm_threshold_hi_mv || a.rpm_threshold_lo_mv != b.rpm_threshold_lo_mv) return true;
  if (a.stream_brake_tries != b.stream_brake_tries || a.stream_brake_first_wait_s != b.stream_brake_first_wait_s || a.stream_brake_max_wait_s != b.stream_brake_max_wait_s) return true;
  return on(b.stream_allow_plain, a.stream_allow_plain) || on(b.laser_calibration_enabled, a.laser_calibration_enabled) || on(b.allow_unsigned_upload, a.allow_unsigned_upload);
}

// The users: a new one (an empty `role` here when the request names none), a new password for anybody and making somebody an administrator ask; taking a right away does not.
inline bool needed_for_user(std::string_view role, std::string_view new_password) { return role == "admin" || !new_password.empty(); }

// The limit of the sign-in, asked before a password is looked at. `known` is true for a place this person signed in from lately, where a block of the person does not apply.
struct Wait {
  bool blocked = false;   // this address, or this person, has too many wrong passwords
  bool minute = false;    // the node as a whole has seen too many this minute
  unsigned seconds = 0;
};

inline Wait before_try(const auth::LoginThrottle& by_address, const auth::LoginThrottle& by_person, bool known, std::uint32_t source, std::uint32_t person, std::uint64_t now_ms) {
  Wait wait;
  const bool address_ok = by_address.allowed(source, now_ms), person_ok = known || by_person.allowed(person, now_ms);
  if (!address_ok || !person_ok) {
    const unsigned a = address_ok ? 0u : by_address.wait_s(source, now_ms), p = person_ok ? 0u : by_person.wait_s(person, now_ms);
    wait.blocked = true;
    wait.seconds = a > p ? a : p;
  } else if (!by_address.minute_allowed(now_ms)) {
    wait.minute = true;
    wait.seconds = by_address.minute_wait_s(now_ms);
  }
  return wait;
}

inline void after_try(auth::LoginThrottle& by_address, auth::LoginThrottle& by_person, std::uint32_t source, std::uint32_t person, std::uint64_t now_ms, bool right) {
  if (right) {
    by_address.success(source);
    by_person.success(person);
    return;
  }
  by_address.failure(source, now_ms);
  by_address.minute_failure(now_ms);
  by_person.failure(person, now_ms);
}

}  // namespace eh3d::password_again
