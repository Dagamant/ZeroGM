/*
 * SPDX-License-Identifier: MIT
 */

#include "motion_sensor.h"

#include <cstdlib>
#include <fstream>
#include <string>
#include <system_error>

namespace platform {
namespace {

std::optional<double> read_number(const std::filesystem::path& file) {
    std::ifstream in(file);
    double value = 0;
    if (in && (in >> value)) {
        return value;
    }
    return std::nullopt;
}

} // namespace

MotionSensor::MotionSensor() {
    std::filesystem::path root = "/sys/bus/iio/devices";
    if (const char* custom = std::getenv("ZEROGM_IIO_DIR")) {
        root = custom;
    }
    std::error_code error;
    for (const auto& entry : std::filesystem::directory_iterator(root, error)) {
        const auto dir = entry.path();
        if (std::filesystem::exists(dir / "in_accel_x_raw", error) &&
            std::filesystem::exists(dir / "in_accel_y_raw", error) &&
            std::filesystem::exists(dir / "in_accel_z_raw", error)) {
            device_ = dir;
            if (auto scale = read_number(dir / "in_accel_scale")) {
                scale_ = *scale;
            } else if (auto x_scale = read_number(dir / "in_accel_x_scale")) {
                scale_ = *x_scale;
            }
            if (scale_ <= 0.0) {
                scale_ = 1.0;
            }
            break;
        }
    }
}

std::optional<Acceleration> MotionSensor::read() const {
    if (device_.empty()) {
        return std::nullopt;
    }
    const auto x = read_number(device_ / "in_accel_x_raw");
    const auto y = read_number(device_ / "in_accel_y_raw");
    const auto z = read_number(device_ / "in_accel_z_raw");
    if (!x || !y || !z) {
        return std::nullopt;
    }
    return Acceleration{*x * scale_, *y * scale_, *z * scale_};
}

} // namespace platform
