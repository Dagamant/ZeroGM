/*
 * SPDX-License-Identifier: MIT
 */

#include "alarm_spool.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <unistd.h>

namespace model::table {
namespace fs = std::filesystem;

namespace {

// FNV-1a: stable across runs and builds, unlike std::hash.
std::uint32_t fnv1a(const std::string& text) {
    std::uint32_t hash = 2166136261u;
    for (const unsigned char c : text) {
        hash ^= c;
        hash *= 16777619u;
    }
    return hash;
}

bool write_atomically(const fs::path& target, const std::string& content) {
    const fs::path temp = target.string() + ".tmp";
    {
        std::ofstream out(temp, std::ios::binary | std::ios::trunc);
        if (!out) {
            return false;
        }
        out << content;
        if (!out) {
            return false;
        }
    }
    std::error_code ec;
    fs::rename(temp, target, ec);
    if (ec) {
        fs::remove(temp, ec);
        return false;
    }
    return true;
}

} // namespace

fs::path alarm_spool_dir() {
    if (const char* env = std::getenv("ZEROGM_ALARM_SPOOL"); env && *env) {
        return env;
    }
    return kAlarmSpoolDir;
}

std::string alarm_spool_stem(const fs::path& data_dir) {
    std::error_code ec;
    auto absolute = fs::absolute(data_dir, ec);
    if (ec) {
        absolute = data_dir;
    }
    auto normal = absolute.lexically_normal();
    if (!normal.has_filename() && normal.has_parent_path()) {
        normal = normal.parent_path();  // "/a/b/" and "/a/b" are one folder
    }
    char hash[9];
    std::snprintf(hash, sizeof(hash), "%08x", static_cast<unsigned>(fnv1a(normal.string())));
    return "u" + std::to_string(static_cast<long>(::getuid())) + "-" + hash;
}

bool publish_timers(const fs::path& spool, const std::string& stem, const fs::path& timers_file) {
    std::error_code ec;
    if (!fs::is_directory(spool, ec)) {
        return false;
    }
    std::ifstream in(timers_file, std::ios::binary);
    if (!in) {
        // No timers saved: nothing for the service to ring.
        fs::remove(spool / (stem + ".json"), ec);
        return true;
    }
    const std::string content((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    return write_atomically(spool / (stem + ".json"), content);
}

bool publish_pid(const fs::path& spool, const std::string& stem, long pid) {
    std::error_code ec;
    if (!fs::is_directory(spool, ec)) {
        return false;
    }
    return write_atomically(spool / (stem + ".pid"), std::to_string(pid) + "\n");
}

void withdraw_pid(const fs::path& spool, const std::string& stem) {
    std::error_code ec;
    fs::remove(spool / (stem + ".pid"), ec);
}

std::vector<std::string> spool_stems(const fs::path& spool) {
    std::vector<std::string> stems;
    std::error_code ec;
    for (const auto& entry : fs::directory_iterator(spool, ec)) {
        const auto& path = entry.path();
        if (path.extension() == ".json" && entry.is_regular_file(ec)) {
            stems.push_back(path.stem().string());
        }
    }
    std::sort(stems.begin(), stems.end());
    return stems;
}

} // namespace model::table
