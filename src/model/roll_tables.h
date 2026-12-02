/*
 * SPDX-License-Identifier: MIT
 *
 * M3 roll tables: a table engine plus the history of results. Pure code, no
 * LVGL. The NPC and dungeon generators reuse the same engine.
 *
 * Tables are content files of type "roll_table" (see assets/data/README.md):
 *
 *   {
 *     "id": "tables.encounters.city", "type": "roll_table", "version": 1,
 *     "name": "City", "category": "Encounters",
 *     "description": "Busy streets, markets and alleys",
 *     "entries": [
 *       "A plain entry, weight 1",
 *       { "text": "A common entry", "weight": 3 },
 *       { "text": "Two things at once", "roll_again": 2 }
 *     ]
 *   }
 *
 * A table with "dice": "2d6" uses "range": "2-4" (or 7) on each entry
 * instead of weights. Entry text can hold:
 *
 *   {1d6}                inline dice, replaced by the total
 *   {a lantern|a torch}  one of the choices
 *   {@tables.weather}    a roll on another table
 *
 * A table id in {@...} can hold variables such as $people. Generators (the
 * M5 NPC generator) fill them in: {@npc.looks.$people} rolls on
 * npc.looks.dwarf for a dwarf. When that table does not exist, or no value is
 * given, the variable becomes "any" (npc.looks.any), so every id with a
 * variable needs an ".any" table to fall back on.
 */

#pragma once

#include "content.h"
#include "json.h"
#include "random.h"

#include <cstddef>
#include <cstdint>
#include <deque>
#include <functional>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace model::rolltable {

constexpr const char* kContentType = "roll_table";
// Save file for the result history in the data store.
constexpr const char* kHistoryStore = "roll_history";
// Nested rolls deeper than this are left as text, so loops cannot hang.
constexpr int kMaxDepth = 6;
constexpr int kMaxRollAgain = 5;
// Category used when a table does not name one.
constexpr const char* kDefaultCategory = "Other";

struct Entry {
    std::string text;
    int weight{1};
    int low{0};          // dice tables: lowest roll for this entry
    int high{0};         // dice tables: highest roll for this entry
    int roll_again{0};   // > 0: roll this many more times and combine
};

struct Table {
    std::string id;
    std::string name;
    std::string category{kDefaultCategory};
    std::string description;
    std::string dice;    // empty: a weighted table
    bool hidden{false};  // only used by other tables, not listed
    bool user{false};    // came from the user content folder
    std::vector<Entry> entries;

    bool uses_dice() const { return !dice.empty(); }
    int total_weight() const;
    // "d20", "2d6" or "6 entries".
    std::string summary() const;
};

// Reads a validated roll_table file. Returns std::nullopt if it does not fit
// the schema (call register_schema first so the library rejects such files).
std::optional<Table> table_from_json(const services::Json& root);

// Adds the "roll_table" schema to a content library.
void register_schema(services::ContentLibrary& library);

// Lowest and highest total of a dice formula usable for a dice table (plain
// dice and numbers, keep / drop allowed). std::nullopt for anything else.
std::optional<std::pair<int, int>> dice_bounds(const std::string& formula, std::string* error = nullptr);

// Table ids named by {@id} in a piece of text.
std::vector<std::string> references(const std::string& text);

struct Result {
    std::string table_id;
    std::string table_name;
    std::string roll;           // "d20: 14", empty for weighted tables
    std::string text;           // the result, may hold several lines
    std::int64_t time{0};       // wall clock ms

    services::Json to_json() const;
    static std::optional<Result> from_json(const services::Json& json);
};

using Lookup = std::function<const Table*(const std::string& id)>;

// Values for $variables in table ids, e.g. {"people": "dwarf"}.
using Vars = std::map<std::string, std::string>;

// True when the id holds a $variable.
bool has_vars(const std::string& id);
// Names of the $variables in an id, in order.
std::vector<std::string> var_names(const std::string& id);
// Fills in $variables. Variables without a value become "any".
std::string substitute(const std::string& id, const Vars& vars);
// Every $variable replaced by "any": the fallback table.
std::string any_id(const std::string& id);
// A lookup that fills in variables, trying the exact table first, then the
// ".any" fallback.
Lookup with_vars(Lookup base, Vars vars);

// Rolls once on a table, expanding inline dice, choices and nested tables.
Result roll(const Table& table, services::Random& random, const Lookup& lookup);

// Expands {..} in a text. Unknown tables become "(no table <id>)".
std::string expand(const std::string& text, services::Random& random, const Lookup& lookup, int depth = 0);

// All loaded tables, by id, with categories in a friendly order.
class Library {
public:
    // Reads every roll_table file and checks references between tables.
    void load(const services::ContentLibrary& content);

    const Table* find(const std::string& id) const;
    std::size_t size() const { return tables_.size(); }

    // Categories of the listed (not hidden) tables: the built-in order first,
    // then any others alphabetically.
    std::vector<std::string> categories() const;
    // Listed tables in a category, sorted by name.
    std::vector<const Table*> in_category(const std::string& category) const;

    std::optional<Result> roll(const std::string& id, services::Random& random) const;
    Lookup lookup() const;
    Lookup lookup(const Vars& vars) const;
    // Every table, sorted by id (hidden ones too).
    const std::vector<Table>& all() const { return tables_; }

    // Problems found while linking tables, e.g. a reference to a missing table.
    const std::vector<services::ContentIssue>& issues() const { return issues_; }

private:
    std::vector<Table> tables_;
    std::vector<services::ContentIssue> issues_;
};

// Most recent results first.
class History {
public:
    static constexpr std::size_t kMaxResults = 100;

    void add(Result result);
    void clear() { results_.clear(); }
    bool empty() const { return results_.empty(); }
    std::size_t size() const { return results_.size(); }
    const Result& at(std::size_t index) const { return results_.at(index); }
    const std::deque<Result>& results() const { return results_; }

    services::Json to_json() const;
    static History from_json(const services::Json& json);

private:
    std::deque<Result> results_;
};

} // namespace model::rolltable
