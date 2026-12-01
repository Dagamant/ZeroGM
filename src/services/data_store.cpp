/*
 * SPDX-License-Identifier: MIT
 */

#include "data_store.h"

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <sstream>

namespace services {
namespace fs = std::filesystem;

namespace {

constexpr const char* kAppDir = "zerogm";

std::optional<fs::path> absolute_env_path(const char* name) {
    const char* value = std::getenv(name);
    if (!value || value[0] == '\0') {
        return std::nullopt;
    }
    fs::path path(value);
    if (!path.is_absolute()) {
        return std::nullopt;
    }
    return path;
}

bool is_safe_relative(const fs::path& path) {
    if (path.empty() || path.is_absolute() || path.has_root_name() || path.has_root_directory()) {
        return false;
    }
    for (const auto& part : path) {
        const auto text = part.string();
        if (text == ".." || text == "." || text.empty()) {
            return false;
        }
    }
    return true;
}

} // namespace

DataStore::DataStore() : DataStore(default_root()) {}

DataStore::DataStore(fs::path root) : root_(std::move(root)) {}

fs::path DataStore::default_root() {
    if (const char* custom = std::getenv("ZEROGM_DATA_DIR"); custom && custom[0] != '\0') {
        return fs::path(custom);
    }
    if (auto xdg = absolute_env_path("XDG_DATA_HOME")) {
        return *xdg / kAppDir;
    }
    if (auto home = absolute_env_path("HOME")) {
        return *home / ".local" / "share" / kAppDir;
    }
    return fs::path("zerogm-data");
}

std::optional<fs::path> DataStore::path_for(const std::string& name) const {
    fs::path relative(name);
    if (!is_safe_relative(relative)) {
        return std::nullopt;
    }
    if (relative.extension() != ".json") {
        relative += ".json";
    }
    return root_ / relative;
}

bool DataStore::exists(const std::string& name) const {
    const auto path = path_for(name);
    std::error_code error;
    return path && fs::is_regular_file(*path, error);
}

std::optional<Json> DataStore::load(const std::string& name, std::string* error) const {
    if (error) {
        error->clear();
    }
    const auto path = path_for(name);
    if (!path) {
        if (error) {
            *error = "invalid data name: " + name;
        }
        return std::nullopt;
    }

    std::error_code fs_error;
    if (!fs::exists(*path, fs_error)) {
        return std::nullopt;
    }

    std::ifstream input(*path, std::ios::binary);
    if (!input) {
        if (error) {
            *error = "cannot open " + path->string();
        }
        return std::nullopt;
    }

    Json value = Json::parse(input, nullptr, false);
    if (value.is_discarded()) {
        fs::path backup = *path;
        backup += ".bak";
        fs::copy_file(*path, backup, fs::copy_options::overwrite_existing, fs_error);
        if (error) {
            *error = path->string() + " is not valid JSON";
            if (!fs_error) {
                *error += " (a copy was kept as " + backup.filename().string() + ")";
            }
        }
        return std::nullopt;
    }
    return value;
}

StoreResult DataStore::save(const std::string& name, const Json& value) const {
    const auto path = path_for(name);
    if (!path) {
        return StoreResult::failure("invalid data name: " + name);
    }

    std::error_code fs_error;
    fs::create_directories(path->parent_path(), fs_error);
    if (fs_error) {
        return StoreResult::failure("cannot create " + path->parent_path().string() + ": " +
                                    fs_error.message());
    }

    fs::path temp = *path;
    temp += ".tmp";
    {
        std::ofstream output(temp, std::ios::binary | std::ios::trunc);
        if (!output) {
            return StoreResult::failure("cannot write " + temp.string());
        }
        output << value.dump(2) << '\n';
        output.flush();
        if (!output) {
            fs::remove(temp, fs_error);
            return StoreResult::failure("failed while writing " + temp.string());
        }
    }

    fs::rename(temp, *path, fs_error);
    if (fs_error) {
        fs::remove(temp, fs_error);
        return StoreResult::failure("cannot replace " + path->string() + ": " + fs_error.message());
    }
    return StoreResult::success();
}

StoreResult DataStore::remove(const std::string& name) const {
    const auto path = path_for(name);
    if (!path) {
        return StoreResult::failure("invalid data name: " + name);
    }
    std::error_code fs_error;
    fs::remove(*path, fs_error);
    if (fs_error) {
        return StoreResult::failure("cannot remove " + path->string() + ": " + fs_error.message());
    }
    return StoreResult::success();
}

std::vector<std::string> DataStore::list(const std::string& folder) const {
    std::vector<std::string> names;
    fs::path directory = root_;
    if (!folder.empty()) {
        fs::path relative(folder);
        if (!is_safe_relative(relative)) {
            return names;
        }
        directory /= relative;
    }

    std::error_code fs_error;
    if (!fs::is_directory(directory, fs_error)) {
        return names;
    }
    for (const auto& entry : fs::directory_iterator(directory, fs_error)) {
        if (entry.is_regular_file(fs_error) && entry.path().extension() == ".json") {
            names.push_back(entry.path().stem().string());
        }
    }
    std::sort(names.begin(), names.end());
    return names;
}

} // namespace services
