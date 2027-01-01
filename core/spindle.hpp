// =============================================================================
// EH3D-NODE-BUNGARD-AUX - core/spindle.hpp
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D) <electrohobby3d@gmail.com>
// GPL-3.0-or-later - see LICENSE
// =============================================================================
// EH3D-NODE-BUNGARD-AUX - core/spindle.hpp
// Copyright (C) 2026 JuanenRac (Electro Hobby 3D). GPL-3.0-or-later.
// The speed and the temperature of the spindle. The speed comes from the time between the pulses of a sensor on the spindle (a hall sensor or a slotted disc); a
// short average smooths the pulses, and no pulse for a while means the spindle stopped. The temperature has a warning and a critical level with a hysteresis, so
// the state does not flicker around a limit. The node opens its protect output when the spindle is too hot or too fast.
#pragma once
#include <string>

#include <algorithm>
#include <cstdint>
#include <deque>
#include <vector>

#include "aux_config.hpp"

namespace bungard_aux {

/// How clean the train of pulses is: nothing yet, good, or noisy (a fifth or more of the last pulses were refused or had to be mended).
enum class RpmQuality { None, Good, Noisy };

inline const char* rpm_quality_text(RpmQuality q) {
    switch (q) {
        case RpmQuality::None: return "none";
        case RpmQuality::Good: return "good";
        case RpmQuality::Noisy: return "noisy";
    }
    return "none";
}

class RpmMeter {
public:
    static constexpr double kLimitFactor = 4.0;

    RpmMeter(std::uint32_t pulses_per_rev, std::uint32_t stale_ms) : ppr_(pulses_per_rev ? pulses_per_rev : 1), stale_us_(static_cast<std::uint64_t>(stale_ms) * 1000) {}

    /// The fastest the pulses can come: a pulse closer than this to the one before it is noise (the variador and the motor make spikes), not a turn. Derived from the speed the spindle
    /// may reach (`rpm_max`, with room above it up to four times, so that an overspeed is still read as an overspeed and can open the protect output) and the pulses of a turn; 0 turns the filter off.
    void set_limit_rpm(std::uint32_t rpm_max) {
        min_gap_us_ = rpm_max ? static_cast<std::uint64_t>(60.0e6 / (static_cast<double>(rpm_max) * kLimitFactor * static_cast<double>(ppr_))) : 0;
    }

    /// A pulse at `t_us` (a clock that only goes up).
    void pulse(std::uint64_t t_us) {
        if (have_last_ && t_us > last_us_) {
            std::uint64_t gap = t_us - last_us_;
            if (gap < min_gap_us_) {  // faster than the spindle can turn: noise
                note(false);
                ++rejected_;
                return;
            }
            const std::uint64_t med = median_gap();
            if (gaps_.size() >= kHistory && med > 0) {
                if (gap * 10 < med * 4) {  // less than 0.4 of the usual gap: a spike in the middle of a turn
                    note(false);
                    ++rejected_;
                    return;
                }
                if (gap * 10 >= med * 17 && gap * 10 <= med * 23) {  // twice the usual gap: a pulse was missed; the two turns are counted as two
                    gaps_.push_back(gap / 2);
                    gaps_.push_back(gap / 2);
                    while (gaps_.size() > kWindow) gaps_.pop_front();
                    ++mended_;
                    note(false);
                    last_us_ = t_us;
                    return;
                }
            }
            gaps_.push_back(gap);
            if (gaps_.size() > kWindow) gaps_.pop_front();
            note(true);
        }
        last_us_ = t_us;
        have_last_ = true;
    }

    /// The turns per minute at `now_us`: zero when no pulse came for the stale time (or none ever did).
    double rpm(std::uint64_t now_us) const {
        if (!have_last_ || gaps_.empty() || now_us < last_us_ || now_us - last_us_ > stale_us_) return 0.0;
        double sum = 0.0;
        for (auto g : gaps_) sum += static_cast<double>(g);
        double mean_us = sum / static_cast<double>(gaps_.size());
        if (mean_us <= 0.0) return 0.0;
        return 60.0e6 / (mean_us * static_cast<double>(ppr_));
    }

    bool turning(std::uint64_t now_us) const { return rpm(now_us) > 0.0; }

    std::uint64_t pulses_rejected() const { return rejected_; }
    std::uint64_t pulses_mended() const { return mended_; }

    RpmQuality quality() const {
        if (recent_.empty()) return RpmQuality::None;
        int bad = 0;
        for (bool ok : recent_) bad += ok ? 0 : 1;
        return bad * 5 >= static_cast<int>(recent_.size()) ? RpmQuality::Noisy : RpmQuality::Good;
    }

private:
    static constexpr std::size_t kWindow = 8;
    static constexpr std::size_t kHistory = 4;  // the gaps needed before a gap is judged against the usual one
    static constexpr std::size_t kRecent = 32;

    std::uint64_t median_gap() const {
        if (gaps_.empty()) return 0;
        std::vector<std::uint64_t> v(gaps_.begin(), gaps_.end());
        std::sort(v.begin(), v.end());
        return v[v.size() / 2];
    }
    void note(bool ok) {
        recent_.push_back(ok);
        if (recent_.size() > kRecent) recent_.pop_front();
    }

    std::uint32_t ppr_;
    std::uint64_t stale_us_;
    std::uint64_t min_gap_us_ = 0;
    std::deque<std::uint64_t> gaps_;
    std::deque<bool> recent_;
    std::uint64_t last_us_ = 0;
    std::uint64_t rejected_ = 0;
    std::uint64_t mended_ = 0;
    bool have_last_ = false;
};

/// The Schmitt trigger of the analogue input of the sensor (the output AO of the TCRT5000 module): two thresholds so that noise around one of them is not a pulse, and, when asked,
/// thresholds that follow the signal (the lowest and the highest level seen in the last turns, 35 % and 65 % of the way between them). Nothing is a pulse while the signal moves
/// less than `kMinSpanMv` (no mark in front of the sensor, or the sensor is off).
class Schmitt {
public:
    static constexpr int kMinSpanMv = 100;

    Schmitt(int hi_mv, int lo_mv, bool automatic) : hi_(hi_mv), lo_(lo_mv), auto_(automatic) {}

    /// One sample in millivolts. +1 when the signal crosses up through the high threshold, -1 down through the low one, 0 otherwise.
    int feed(int mv) {
        if (auto_) {
            if (first_) {
                vmin_ = vmax_ = mv;
                first_ = false;
            }
            vmin_ = std::min(vmin_, static_cast<double>(mv));
            vmax_ = std::max(vmax_, static_cast<double>(mv));
            // the extremes forget slowly, so a change of light or of distance is followed
            const double mid = (vmin_ + vmax_) / 2.0;
            vmin_ += (mid - vmin_) * kForget;
            vmax_ += (mid - vmax_) * kForget;
            const double span = vmax_ - vmin_;
            if (span < kMinSpanMv) return 0;
            hi_ = static_cast<int>(vmin_ + 0.65 * span);
            lo_ = static_cast<int>(vmin_ + 0.35 * span);
        }
        int crossing = 0;
        if (!high_ && mv >= hi_) {
            high_ = true;
            crossing = 1;
        } else if (high_ && mv <= lo_) {
            high_ = false;
            crossing = -1;
        }
        return crossing;
    }

    int high_mv() const { return hi_; }
    int low_mv() const { return lo_; }
    bool is_high() const { return high_; }

private:
    static constexpr double kForget = 0.00002;
    int hi_;
    int lo_;
    bool auto_;
    bool first_ = true;
    bool high_ = false;
    double vmin_ = 0.0;
    double vmax_ = 0.0;
};

enum class Heat { Unknown, Ok, Warm, Hot };

inline const char* heat_text(Heat h) {
    switch (h) {
        case Heat::Unknown: return "unknown";
        case Heat::Ok: return "ok";
        case Heat::Warm: return "warm";
        case Heat::Hot: return "hot";
    }
    return "unknown";
}

class Thermal {
public:
    Thermal(double warn_c, double critical_c, double hysteresis_c) : warn_(warn_c), crit_(critical_c), hyst_(hysteresis_c) {}

    /// A new reading; a reading that is not a number (a sensor that failed) leaves the state unknown, which the protect output treats as hot.
    Heat update(double celsius, bool valid, std::uint32_t now_ms = 0) {
        at_ms_ = now_ms;
        if (!valid) {
            state_ = Heat::Unknown;
            return state_;
        }
        last_ = celsius;
        switch (state_) {
            case Heat::Unknown:
            case Heat::Ok:
                state_ = celsius >= crit_ ? Heat::Hot : celsius >= warn_ ? Heat::Warm : Heat::Ok;
                break;
            case Heat::Warm:
                state_ = celsius >= crit_ ? Heat::Hot : celsius < warn_ - hyst_ ? Heat::Ok : Heat::Warm;
                break;
            case Heat::Hot:
                state_ = celsius < crit_ - hyst_ ? (celsius >= warn_ ? Heat::Warm : Heat::Ok) : Heat::Hot;
                break;
        }
        return state_;
    }

    Heat state() const { return state_; }
    /// The state at `now_ms`: a reading older than `stale_ms` (the task that reads the sensor is stuck) is no reading at all, so it is unknown; 0 never goes stale.
    Heat state_at(std::uint32_t now_ms, std::uint32_t stale_ms) const {
        if (stale_ms != 0 && static_cast<std::uint32_t>(now_ms - at_ms_) > stale_ms) return Heat::Unknown;
        return state_;
    }
    double last_c() const { return last_; }

private:
    double warn_, crit_, hyst_;
    Heat state_ = Heat::Unknown;
    double last_ = 0.0;
    std::uint32_t at_ms_ = 0;
};

/// Whether the protect output is open (the spindle must stop): too fast, or too hot. A sensor that is switched on and does not answer counts as hot, so a broken
/// wire never leaves the spindle unwatched; a sensor that is switched off in the settings is never asked.
/// Why the protect output is open: what the status tells next to `protect_open`.
enum class ProtectReason { None, TooFast, Hot, SensorSilent, NoPulses };

/// How long the spindle has been ordered to turn, as the run input says it. `overdue` is true once the order has lasted `start_ms`: from then on a sensor that reads 0 is news.
class RunOrder {
public:
    void update(bool ordered, std::uint32_t now_ms) {
        if (ordered && !on_) since_ms_ = now_ms;
        on_ = ordered;
        if (!ordered) late_ = false;
    }
    bool overdue(std::uint32_t now_ms, std::uint32_t start_ms) {
        if (on_ && static_cast<std::uint32_t>(now_ms - since_ms_) >= start_ms) late_ = true;  // kept, so that the count of milliseconds may wrap
        return late_;
    }
    bool ordered() const { return on_; }

private:
    bool on_ = false;
    bool late_ = false;
    std::uint32_t since_ms_ = 0;
};

/// `before` is what this look found one look ago: after an overspeed the output closes again only when the speed is `rpm_hysteresis` below `rpm_max` (0: as soon as it is not above `rpm_max`).
/// `no_pulses`: the order to turn is older than the time to start and the sensor reads 0 (the caller asks `RunOrder` and the setting `rpm_require_pulses`).
inline ProtectReason protect_reason(const Settings& s, double rpm, Heat heat, ProtectReason before, bool no_pulses = false) {
    if (!s.protect_output) return ProtectReason::None;
    double fast_above = static_cast<double>(s.rpm_max);
    if (before == ProtectReason::TooFast && s.rpm_hysteresis > 0) fast_above = std::max(0.0, fast_above - static_cast<double>(s.rpm_hysteresis));
    if (s.rpm_enabled && rpm > fast_above) return ProtectReason::TooFast;
    if (s.temp_sensor != TempSensor::None && heat == Heat::Hot) return ProtectReason::Hot;
    if (s.temp_sensor != TempSensor::None && heat == Heat::Unknown) return ProtectReason::SensorSilent;
    if (s.rpm_enabled && s.rpm_require_pulses && no_pulses) return ProtectReason::NoPulses;
    return ProtectReason::None;
}

inline ProtectReason protect_reason(const Settings& s, double rpm, Heat heat) { return protect_reason(s, rpm, heat, ProtectReason::None); }

inline bool protect_open(const Settings& s, double rpm, Heat heat) { return protect_reason(s, rpm, heat) != ProtectReason::None; }

inline const char* protect_reason_text(ProtectReason r) {
    switch (r) {
        case ProtectReason::TooFast: return "too_fast";
        case ProtectReason::Hot: return "hot";
        case ProtectReason::SensorSilent: return "sensor_silent";
        case ProtectReason::NoPulses: return "no_pulses";
        case ProtectReason::None: break;
    }
    return "none";
}

/// What an acknowledgement of a held protect output came to.
enum class AckResult { NotHeld, StillActive, Cleared };

inline const char* ack_result_text(AckResult r) {
    switch (r) {
        case AckResult::NotHeld: return "not_held";
        case AckResult::StillActive: return "still_active";
        case AckResult::Cleared: return "cleared";
    }
    return "not_held";
}

/// The reason a stored text names (`protect_reason_text`); anything else is no reason.
inline ProtectReason protect_reason_from(const std::string& text) {
    for (ProtectReason r : {ProtectReason::TooFast, ProtectReason::Hot, ProtectReason::SensorSilent, ProtectReason::NoPulses}) {
        if (text == protect_reason_text(r)) return r;
    }
    return ProtectReason::None;
}

/// A temperature sensor takes a moment to give its first reading: until then its silence opens the output but is not held.
constexpr std::uint32_t kSensorStartMs = 5000;

/// The latch of the protect output (setting `protect_latch`): once the output has opened it stays open, even when the cause has gone, until `acknowledge` is called while no cause
/// is present. With the latch off the output follows the causes, as before, and nothing is held. `apply` is called with each look; it returns what the output must follow.
class ProtectLatch {
public:
    ProtectReason apply(ProtectReason live, bool latch, std::uint32_t since_start_ms = kSensorStartMs) {
        live_ = live;
        if (!latch) {
            held_ = ProtectReason::None;
            return live;
        }
        const bool starting = live == ProtectReason::SensorSilent && since_start_ms < kSensorStartMs;
        if (live != ProtectReason::None && held_ == ProtectReason::None && !starting) held_ = live;
        return held_ != ProtectReason::None ? held_ : live;
    }

    /// A person acknowledges the opening. Refused while a cause is still present (it would open again at the next look).
    AckResult acknowledge() {
        if (held_ == ProtectReason::None) return AckResult::NotHeld;
        if (live_ != ProtectReason::None) return AckResult::StillActive;
        held_ = ProtectReason::None;
        return AckResult::Cleared;
    }

    bool held() const { return held_ != ProtectReason::None; }
    /// Why it is held (none when it is not): the node keeps it through a restart and hands it back with `restore`.
    ProtectReason held_reason() const { return held_; }
    void restore(ProtectReason reason) { held_ = reason; }
    /// What the last look found, whether it is held or not (the hysteresis of the speed needs it).
    ProtectReason live() const { return live_; }

private:
    ProtectReason held_ = ProtectReason::None;
    ProtectReason live_ = ProtectReason::None;
};

/// What the node remembers about the protect output: how many times it has opened since the start, why it opened last and when (seconds of running time, -1 when it has not).
/// `update` is called with the reason of each look; a trip is a change from closed to open.
struct ProtectLog {
    ProtectReason now = ProtectReason::None;
    ProtectReason last = ProtectReason::None;
    unsigned trips = 0;
    long last_s = -1;

    void update(ProtectReason reason, long uptime_s) {
        if (reason != ProtectReason::None && now == ProtectReason::None) {
            ++trips;
            last_s = uptime_s;
        }
        if (reason != ProtectReason::None) last = reason;
        now = reason;
    }
};

}  // namespace bungard_aux
