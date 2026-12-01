/*
 * SPDX-License-Identifier: MIT
 *
 * Saves and loads ZeroGM user data as JSON files under one data directory.
 *
 * Root directory, first match wins:
 *   1. $ZEROGM_DATA_DIR (tests, simulator, custom installs)
 *   2. $XDG_DATA_HOME/zerogm
 *   3. $HOME/.local/share/zerogm
 *   4. ./zerogm-data
 *
 * Names are relative paths such as "settings" or "campaigns/greyhawk". The
 * ".json" extension is added when missing. Names that would escape the root
 * are rejected.
 */

#pragma once

#include "json.h"

#include <filesystem>
#include <optional>
#include <utility>
#include <string>
#include <vector>

namespace services {

struct StoreResult {
    bool ok{true};
    std::string error;

    explicit operator bool() const { return ok; }
    static StoreResult success() { return {}; }
    static StoreResult failure(std::string message) { return {false, std::move(message)}; }
};

class DataStore {
public:
    // Uses default_root().
    DataStore();
    explicit DataStore(std::filesystem::path root);

    static std::filesystem::path default_root();

    const std::filesystem::path& root() const { return root_; }

    // Absolute file path for a name, or std::nullopt when the name is invalid.
    std::optional<std::filesystem::path> path_for(const std::string& name) const;

    bool exists(const std::string& name) const;

    // Missing file: returns std::nullopt with an empty error.
    // Unreadable or invalid JSON: returns std::nullopt and sets error. The bad
    // file is copied to "<name>.json.bak" so a later save cannot lose it.
    std::optional<Json> load(const std::string& name, std::string* error = nullptr) const;

    // Writes atomically: a temp file next to the target, then rename.
    StoreResult save(const std::string& name, const Json& value) const;

    StoreResult remove(const std::string& name) const;

    // Names (without ".json") of the files directly inside a folder, sorted.
    std::vector<std::string> list(const std::string& folder = "") const;

private:
    std::filesystem::path root_;
};

} // namespace services
