/*
 * SPDX-License-Identifier: MIT
 *
 * Reads the accelerometer through the Linux IIO sysfs interface
 * (/sys/bus/iio/devices/iio:deviceN/in_accel_{x,y,z}_raw). Absent on the
 * desktop simulator and on devices without an IIO accelerometer driver, in
 * which case available() is false and read() always fails.
 */

#pragma once

#include <filesystem>
#include <optional>

namespace platform {

struct Acceleration {
    double x{0};
    double y{0};
    double z{0};
};

class MotionSensor {
public:
    MotionSensor();

    bool available() const { return !device_.empty(); }
    const std::filesystem::path& device() const { return device_; }

    std::optional<Acceleration> read() const;

private:
    std::filesystem::path device_;
    double scale_{1.0};
};

} // namespace platform
