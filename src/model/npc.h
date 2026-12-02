/*
 * SPDX-License-Identifier: MIT
 *
 * M5 NPC generator. Pure code, no LVGL.
 *
 * Everything it rolls comes from content files, through the M3 roll table
 * engine:
 *
 *   npc/generator.json   type "generator": the options (people, role, age,
 *                        disposition, naming style, tone, detail...) and the
 *                        fields to roll (name, role, looks, voice, trait,
 *                        wants, secret, hook...).
 *   npc/options/*.json   type "option_list": the choices for each option.
 *   npc/tables/...       type "roll_table": what each field rolls on.
 *
 * The choice made for each option becomes a variable in table ids, so a
 * field with "table": "npc.looks.$people" rolls on npc.looks.dwarf for a
 * dwarf and on npc.looks.any when there is no dwarf table.
 *
 * An option left on "Any" is picked at random, following hints from earlier
 * picks ("sets" on a choice, e.g. dwarves get dwarvish names). A field can
 * own an option (the Role field owns the role group): rerolling the field
 * picks the option again, and locking the field keeps it.
 */

#pragma once

#include "campaign.h"
#include "content.h"
#include "json.h"
#include "random.h"
#include "roll_tables.h"

#include <cstddef>
#include <cstdint>
#include <deque>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <vector>

namespace model::npc {

constexpr const char* kGeneratorType = "generator";
constexpr const char* kGeneratorId = "npc.generator";
// Save file for the options and the earlier NPCs in the data store.
constexpr const char* kStore = "npc_generator";
// The choice id that means "pick one at random".
constexpr const char* kAny = "any";

struct Choice {
    std::string id;            // used in table ids, e.g. "dwarf"
    std::string name;          // shown, e.g. "Dwarf"
    std::string description;
    int weight{1};             // how often "Any" picks it
    // Hints for options left on "Any": option key -> choice ids.
    std::map<std::string, std::vector<std::string>> sets;
};

struct Option {
    std::string key;           // "people", the $variable name
    std::string label;         // "People"
    std::string list;          // id of the option_list file
    bool any{true};            // "Any" is allowed (and the default)
    std::string fallback;      // default choice when "Any" is not allowed
    bool tag{false};           // the pick becomes a tag when saved
    std::vector<Choice> choices;

    const Choice* find(const std::string& id) const;
    std::string default_id() const;   // kAny, or the fallback choice
};

struct Field {
    std::string key;           // "looks"
    std::string label;         // "Looks"
    std::string table;         // may hold $variables; empty: shows the option's pick
    std::string option;        // option this field owns, may be empty
    std::string hub;           // campaign NPC field ("name" for the entry name), empty: notes
    // Only shown when each named option has one of the listed choices.
    std::map<std::string, std::vector<std::string>> when;

    bool shows_option() const { return table.empty(); }
};

struct Generator {
    std::string id;
    std::string name;
    std::vector<Option> options;
    std::vector<Field> fields;

    const Option* option(const std::string& key) const;
    const Field* field(const std::string& key) const;
};

// Adds the "generator" schema to a content library.
void register_schema(services::ContentLibrary& library);

// Reads a generator and its option lists. Problems are added to issues.
std::optional<Generator> load_generator(const services::ContentLibrary& content, const std::string& id,
                                        std::vector<services::ContentIssue>& issues);

// The user's options: option key -> choice id. Missing or "any" means Any.
using Settings = std::map<std::string, std::string>;

struct Npc {
    rolltable::Vars picks;                       // option key -> choice id
    std::map<std::string, std::string> values;   // field key -> text
    std::set<std::string> locked;                // field keys
    std::int64_t time{0};                        // wall clock ms
    std::string saved_id;                        // campaign entry id once saved
    std::string saved_campaign;                  // campaign name it went to

    std::string value(const std::string& key) const;
    bool is_locked(const std::string& key) const { return locked.count(key) > 0; }

    services::Json to_json() const;
    static std::optional<Npc> from_json(const services::Json& json);
};

class Engine {
public:
    // Loads the tables and the NPC generator from the content library.
    void load(const services::ContentLibrary& content, const std::string& generator_id = kGeneratorId);

    bool ready() const { return generator_.has_value(); }
    const Generator& generator() const { return *generator_; }
    const rolltable::Library& tables() const { return tables_; }
    const std::vector<services::ContentIssue>& issues() const { return issues_; }

    // A new NPC. Locked fields of keep (and the options they own) stay.
    Npc generate(const Settings& settings, services::Random& random, const Npc* keep = nullptr) const;

    // Rerolls one field. If it owns an option that is on "Any", the option is
    // picked again, with any options it hints at, and unlocked fields that
    // use those options are rerolled too. False when nothing could change:
    // the field is locked, or it only shows an option set in the settings.
    bool reroll(Npc& npc, const std::string& field_key, const Settings& settings, services::Random& random) const;

    // True when the field is shown at the NPC's options (e.g. detail level).
    bool visible(const Npc& npc, const Field& field) const;
    std::vector<const Field*> visible_fields(const Npc& npc) const;
    // Field text, or the name of the picked choice for option fields.
    std::string display(const Npc& npc, const Field& field) const;
    std::string display(const Npc& npc, const std::string& field_key) const;
    std::string name(const Npc& npc) const;
    // Short line such as "Dwarf, old, female" from the option fields.
    std::string summary(const Npc& npc) const;
    // All visible fields as readable text, one block per field.
    std::string to_text(const Npc& npc) const;
    // A campaign hub NPC entry: mapped fields, the rest in the notes.
    campaign::Entry to_entry(const Npc& npc) const;

    // Name generator: count different names in a style and gender.
    std::vector<std::string> names(const std::string& style, const std::string& gender, std::size_t count,
                                   services::Random& random) const;

    // Option keys a field's tables use, directly or through nested tables,
    // plus the option it owns.
    std::set<std::string> depends_on(const std::string& field_key) const;

private:
    std::string pick(const Option& option, const Settings& settings, const rolltable::Vars& picks,
                     services::Random& random, const std::string& avoid = {}) const;
    std::string roll_field(const Field& field, const rolltable::Vars& picks, services::Random& random) const;
    void collect_vars(const std::string& table_id, std::set<std::string>& seen, std::set<std::string>& vars) const;
    bool locked_owner(const Npc& npc, const std::string& option_key) const;

    rolltable::Library tables_;
    std::optional<Generator> generator_;
    std::vector<services::ContentIssue> issues_;
    std::map<std::string, std::set<std::string>> depends_;
};

// Earlier NPCs, newest first.
class History {
public:
    static constexpr std::size_t kMaxNpcs = 40;

    void add(Npc npc);
    bool empty() const { return npcs_.empty(); }
    std::size_t size() const { return npcs_.size(); }
    Npc& at(std::size_t index) { return npcs_.at(index); }
    const Npc& at(std::size_t index) const { return npcs_.at(index); }
    void clear() { npcs_.clear(); }

    services::Json to_json() const;
    static History from_json(const services::Json& json);

private:
    std::deque<Npc> npcs_;
};

// What the generator screen saves: options, earlier NPCs, name screen picks.
struct State {
    Settings settings;
    History history;
    std::string name_style;
    std::string name_gender;

    services::Json to_json() const;
    static State from_json(const services::Json& json);
};

} // namespace model::npc
