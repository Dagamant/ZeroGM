/*
 * SPDX-License-Identifier: MIT
 */

#include "content.h"

#include <algorithm>
#include <fstream>
#include <regex>

namespace services {
namespace fs = std::filesystem;

namespace {

bool matches(const Json& value, JsonKind kind) {
    switch (kind) {
        case JsonKind::String:
            return value.is_string();
        case JsonKind::NonEmptyString:
            return value.is_string() && !value.get_ref<const std::string&>().empty();
        case JsonKind::Integer:
            return value.is_number_integer();
        case JsonKind::PositiveInteger:
            return value.is_number_integer() && value.get<long long>() > 0;
        case JsonKind::Number:
            return value.is_number();
        case JsonKind::Boolean:
            return value.is_boolean();
        case JsonKind::Array:
            return value.is_array();
        case JsonKind::NonEmptyArray:
            return value.is_array() && !value.empty();
        case JsonKind::Object:
            return value.is_object();
    }
    return false;
}

std::string relative_label(const fs::path& folder, const fs::path& file) {
    std::error_code error;
    auto relative = fs::relative(file, folder, error);
    if (error || relative.empty()) {
        return file.filename().generic_string();
    }
    return relative.generic_string();
}

} // namespace

std::string ContentIssue::to_string() const {
    std::string text = file;
    if (!path.empty()) {
        text += ": " + path;
    }
    text += " " + message;
    return text;
}

const char* describe(JsonKind kind) {
    switch (kind) {
        case JsonKind::String:
            return "a string";
        case JsonKind::NonEmptyString:
            return "a non-empty string";
        case JsonKind::Integer:
            return "a whole number";
        case JsonKind::PositiveInteger:
            return "a positive whole number";
        case JsonKind::Number:
            return "a number";
        case JsonKind::Boolean:
            return "true or false";
        case JsonKind::Array:
            return "a list";
        case JsonKind::NonEmptyArray:
            return "a non-empty list";
        case JsonKind::Object:
            return "an object";
    }
    return "a value";
}

Validator::Validator(std::string file) : file_(std::move(file)) {}

const Json* Validator::require(const Json& obj, const std::string& path, const char* key, JsonKind kind) {
    const auto field_path = join(path, key);
    if (!obj.is_object() || !obj.contains(key)) {
        fail(field_path, std::string("is missing (must be ") + describe(kind) + ")");
        return nullptr;
    }
    const Json& value = obj.at(key);
    return expect(value, field_path, kind) ? &value : nullptr;
}

const Json* Validator::optional(const Json& obj, const std::string& path, const char* key, JsonKind kind) {
    if (!obj.is_object() || !obj.contains(key)) {
        return nullptr;
    }
    const Json& value = obj.at(key);
    return expect(value, join(path, key), kind) ? &value : nullptr;
}

bool Validator::expect(const Json& value, const std::string& path, JsonKind kind) {
    if (matches(value, kind)) {
        return true;
    }
    fail(path, std::string("must be ") + describe(kind));
    return false;
}

void Validator::fail(const std::string& path, const std::string& message) {
    issues_.push_back({file_, path, message});
}

std::string Validator::join(const std::string& path, const std::string& key) {
    return path.empty() ? key : path + "." + key;
}

std::string Validator::join(const std::string& path, std::size_t index) {
    return path + "[" + std::to_string(index) + "]";
}

void ContentLibrary::add_source(fs::path folder, bool user_source) {
    sources_.push_back({std::move(folder), user_source});
}

void ContentLibrary::register_schema(const std::string& type, ContentSchema schema) {
    schemas_[type] = std::move(schema);
}

bool ContentLibrary::validate(const Json& root,
                              const std::string& file_label,
                              std::vector<ContentIssue>& issues) const {
    Validator validator(file_label);
    if (!root.is_object()) {
        validator.fail("", "must be a JSON object with id, type and version");
    }
    else {
        static const std::regex kIdPattern("^[a-z0-9_]+(\\.[a-z0-9_]+)*$");
        if (const auto* id = validator.require(root, "", "id", JsonKind::NonEmptyString)) {
            if (!std::regex_match(id->get<std::string>(), kIdPattern)) {
                validator.fail("id", "must be lower case words separated by dots, e.g. \"tables.city\"");
            }
        }
        validator.require(root, "", "version", JsonKind::PositiveInteger);
        if (const auto* type = validator.require(root, "", "type", JsonKind::NonEmptyString)) {
            const auto schema = schemas_.find(type->get<std::string>());
            if (schema == schemas_.end()) {
                validator.fail("type", "\"" + type->get<std::string>() + "\" is not a known content type");
            }
            else if (validator.ok()) {
                schema->second(root, validator);
            }
        }
    }

    issues.insert(issues.end(), validator.issues().begin(), validator.issues().end());
    return validator.ok();
}

std::size_t ContentLibrary::load() {
    files_.clear();
    issues_.clear();

    for (const auto& source : sources_) {
        std::error_code error;
        if (!fs::is_directory(source.folder, error)) {
            continue;
        }

        std::vector<fs::path> json_files;
        for (fs::recursive_directory_iterator it(source.folder,
                                                 fs::directory_options::skip_permission_denied,
                                                 error),
             end;
             it != end;
             it.increment(error)) {
            if (error) {
                break;
            }
            if (it->is_regular_file(error) && it->path().extension() == ".json") {
                json_files.push_back(it->path());
            }
        }
        // Stable order so overrides inside one folder are predictable.
        std::sort(json_files.begin(), json_files.end());
        for (const auto& file : json_files) {
            load_file(source, file);
        }
    }
    return files_.size();
}

void ContentLibrary::load_file(const Source& source, const fs::path& file) {
    const auto label = relative_label(source.folder, file);

    std::ifstream input(file, std::ios::binary);
    if (!input) {
        issues_.push_back({label, "", "cannot be opened"});
        return;
    }

    Json root;
    try {
        root = Json::parse(input);
    }
    catch (const Json::parse_error& error) {
        std::string message = "is not valid JSON";
        // nlohmann messages look like "[json.exception.parse_error.101] parse error at line 3, column 5: ..."
        const std::string detail = error.what();
        const auto at = detail.find(" at line ");
        if (at != std::string::npos) {
            message += detail.substr(at);
        }
        issues_.push_back({label, "", message});
        return;
    }

    if (!validate(root, label, issues_)) {
        return;
    }

    ContentFile content;
    content.id = root.at("id").get<std::string>();
    content.type = root.at("type").get<std::string>();
    content.version = root.at("version").get<int>();
    content.path = file;
    content.user_override = source.user;
    content.data = std::move(root);

    const auto existing = files_.find(content.id);
    if (existing != files_.end() && existing->second.user_override == source.user) {
        issues_.push_back({label, "id",
                           "\"" + content.id + "\" is also used by " + existing->second.path.filename().string() +
                               "; this file wins"});
    }
    files_[content.id] = std::move(content);
}

const ContentFile* ContentLibrary::find(const std::string& id) const {
    const auto it = files_.find(id);
    return it == files_.end() ? nullptr : &it->second;
}

std::vector<const ContentFile*> ContentLibrary::of_type(const std::string& type) const {
    std::vector<const ContentFile*> result;
    for (const auto& [id, file] : files_) {
        if (file.type == type) {
            result.push_back(&file);
        }
    }
    return result;
}

void register_core_schemas(ContentLibrary& library) {
    // A named list of choices for an option picker, e.g. dungeon themes.
    //   "label": "Theme",
    //   "options": ["Crypt", {"name": "Cave", "description": "..."}]
    library.register_schema("option_list", [](const Json& root, Validator& v) {
        v.require(root, "", "label", JsonKind::NonEmptyString);
        const auto* options = v.require(root, "", "options", JsonKind::NonEmptyArray);
        if (!options) {
            return;
        }
        for (std::size_t i = 0; i < options->size(); ++i) {
            const auto& option = (*options)[i];
            const auto path = Validator::join("options", i);
            if (option.is_string()) {
                v.expect(option, path, JsonKind::NonEmptyString);
            }
            else if (option.is_object()) {
                v.require(option, path, "name", JsonKind::NonEmptyString);
                v.optional(option, path, "description", JsonKind::String);
                // Used by generators (M5): a short id, how often "Any" picks it,
                // and hints for other options left on "Any".
                v.optional(option, path, "id", JsonKind::NonEmptyString);
                v.optional(option, path, "weight", JsonKind::PositiveInteger);
                if (const auto* sets = v.optional(option, path, "sets", JsonKind::Object)) {
                    for (const auto& [key, value] : sets->items()) {
                        const auto set_path = Validator::join(Validator::join(path, "sets"), key);
                        if (value.is_array()) {
                            for (std::size_t j = 0; j < value.size(); ++j) {
                                v.expect(value[j], Validator::join(set_path, j), JsonKind::NonEmptyString);
                            }
                        } else {
                            v.expect(value, set_path, JsonKind::NonEmptyString);
                        }
                    }
                }
            }
            else {
                v.fail(path, "must be a string or an object with a name");
            }
        }
    });
}

std::vector<std::string> option_names(const ContentFile& file) {
    std::vector<std::string> names;
    const auto options = file.data.find("options");
    if (options == file.data.end() || !options->is_array()) {
        return names;
    }
    for (const auto& option : *options) {
        if (option.is_string()) {
            names.push_back(option.get<std::string>());
        }
        else if (option.is_object() && option.contains("name") && option["name"].is_string()) {
            names.push_back(option["name"].get<std::string>());
        }
    }
    return names;
}

} // namespace services
