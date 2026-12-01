/*
 * SPDX-License-Identifier: MIT
 *
 * Turns accelerometer samples into "the device was shaken" events. Works in
 * any unit: it compares each sample's magnitude with a slow running average
 * (gravity at rest), so no calibration is needed.
 */

#pragma once

#include <cstdint>

namespace model {

class ShakeDetector {
public:
    struct Settings {
        double threshold{0.75};        // jolt size, as a fraction of gravity
        int jolts_needed{3};           // jolts inside the window
        std::int64_t window_ms{700};
        std::int64_t cooldown_ms{1500};
    };

    ShakeDetector() = default;
    explicit ShakeDetector(Settings settings) : settings_(settings) {}

    // Feed one sample. Returns true once per shake.
    bool add(double x, double y, double z, std::int64_t now_ms);
    void reset();

private:
    Settings settings_;
    double gravity_{0.0};
    int jolts_{0};
    std::int64_t first_jolt_ms_{0};
    std::int64_t last_jolt_ms_{-1000000};
    std::int64_t quiet_until_ms_{0};
};

} // namespace model
