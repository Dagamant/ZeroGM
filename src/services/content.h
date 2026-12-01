/*
 * SPDX-License-Identifier: MIT
 *
 * Data-driven content for ZeroGM: roll tables, name lists, themes, generator
 * options. Content lives in JSON files so it can be edited without rebuilding.
 *
 * Every content file is a JSON object with a common header:
 *
 *   {
 *     "id": "dungeon.themes",     // unique, dotted, lower case
 *     "type": "option_list",      // decides which schema validates the rest
 *     "version": 1,               // schema version of this file
 *     ...type specific fields...
 *   }
 *
 * Files are read from one or more source folders. Built-in content ships in
 * assets/data/; users can add or override files in <data dir>/content/. A
 * later source wins when two files share an id.
 *
 * Bad files never stop the app: they are skipped and reported as issues that
 * name the file, the JSON path and the problem.
 */

#pragma once

#include "json.h"

#include <filesystem>
#include <functional>
#include <map>
#include <string>
#include <vector>

namespace services {

struct ContentIssue {
    std::string file;     // path relative to its source folder
    std::string path;     // JSON path inside the file, e.g. "options[2].name"
    std::string message;

    std::string to_string() const;
};

enum class JsonKind {
    String,
    NonEmptyString,
    Integer,
    PositiveInteger,
    Number,
    Boolean,
    Array,
    NonEmptyArray,
    Object,
};

const char* describe(JsonKind kind);

// Collects validation problems for one file. Schemas use it to check fields.
class Validator {
public:
    explicit Validator(std::string file);

    // Checks obj[key] exists and has the given kind. Returns the value or
    // nullptr (and records an issue).
    const Json* require(const Json& obj, const std::string& path, const char* key, JsonKind kind);
    // Like require, but a missing key is fine. A present key of the wrong kind is an issue.
    const Json* optional(const Json& obj, const std::string& path, const char* key, JsonKind kind);
    // Checks a value already in hand, e.g. an array element.
    bool expect(const Json& value, const std::string& path, JsonKind kind);
    void fail(const std::string& path, const std::string& message);

    bool ok() const { return issues_.empty(); }
    const std::vector<ContentIssue>& issues() const { return issues_; }

    // Path helpers: join("options", 2) -> "options[2]", join("a", "b") -> "a.b".
    static std::string join(const std::string& path, const std::string& key);
    static std::string join(const std::string& path, std::size_t index);

private:
    std::string file_;
    std::vector<ContentIssue> issues_;
};

struct ContentFile {
    std::string id;
    std::string type;
    int version{1};
    std::filesystem::path path;   // absolute file path
    bool user_override{false};    // came from a user source folder
    Json data;                    // the whole file
};

// Validates the type-specific part of a file. The header is already checked.
using ContentSchema = std::function<void(const Json& root, Validator& validator)>;

class ContentLibrary {
public:
    // Sources are read in the order added; later ones override earlier ids.
    void add_source(std::filesystem::path folder, bool user_source = false);
    void register_schema(const std::string& type, ContentSchema schema);

    // Clears and reloads all sources. Returns the number of files loaded.
    std::size_t load();

    const ContentFile* find(const std::string& id) const;
    std::vector<const ContentFile*> of_type(const std::string& type) const;
    std::size_t size() const { return files_.size(); }

    const std::vector<ContentIssue>& issues() const { return issues_; }

    // Validates a parsed document as if it were a file, without storing it.
    // Useful for tests and for checking user files before saving them.
    bool validate(const Json& root, const std::string& file_label, std::vector<ContentIssue>& issues) const;

private:
    struct Source {
        std::filesystem::path folder;
        bool user{false};
    };

    void load_file(const Source& source, const std::filesystem::path& file);

    std::vector<Source> sources_;
    std::map<std::string, ContentSchema> schemas_;
    std::map<std::string, ContentFile> files_;
    std::vector<ContentIssue> issues_;
};

// Schemas for content types defined in M0 (currently "option_list").
void register_core_schemas(ContentLibrary& library);

// Reads an option_list file into display strings ("name" or plain strings).
std::vector<std::string> option_names(const ContentFile& file);

} // namespace services
