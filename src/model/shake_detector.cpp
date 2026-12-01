/*
 * SPDX-License-Identifier: MIT
 */

#include "shake_detector.h"

#include <cmath>

namespace model {

bool ShakeDetector::add(double x, double y, double z, std::int64_t now_ms) {
    const double magnitude = std::sqrt(x * x + y * y + z * z);
    if (gravity_ <= 0.0) {
        gravity_ = magnitude;
        return false;
    }
    const bool jolt = std::fabs(magnitude - gravity_) > settings_.threshold * gravity_;
    if (!jolt) {
        // Only learn gravity while the device is calm.
        gravity_ += (magnitude - gravity_) * 0.05;
    }
    if (now_ms < quiet_until_ms_) {
        return false;
    }
    if (!jolt) {
        if (jolts_ > 0 && now_ms - first_jolt_ms_ > settings_.window_ms) {
            jolts_ = 0;
        }
        return false;
    }
    // One jolt per 60 ms at most, so a single bump read twice counts once.
    if (now_ms - last_jolt_ms_ < 60) {
        return false;
    }
    last_jolt_ms_ = now_ms;
    if (jolts_ == 0 || now_ms - first_jolt_ms_ > settings_.window_ms) {
        jolts_ = 0;
        first_jolt_ms_ = now_ms;
    }
    if (++jolts_ >= settings_.jolts_needed) {
        jolts_ = 0;
        quiet_until_ms_ = now_ms + settings_.cooldown_ms;
        return true;
    }
    return false;
}

void ShakeDetector::reset() {
    *this = ShakeDetector(settings_);
}

} // namespace model
