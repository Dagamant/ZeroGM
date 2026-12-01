/*
 * SPDX-License-Identifier: MIT
 *
 * M4 campaign hub: campaigns full of notes on characters, NPCs, locations,
 * factions, dungeons and sessions.
 *
 * Pure code: no LVGL. Times are wall-clock milliseconds passed in by the
 * caller so tests can drive the clock.
 *
 * Entries have a name, type-specific fields (some of which link to other
 * entries), tags, extra "related" links, free-form notes and, for sessions,
 * a timestamped log. Notes can mention other entries as [[Name]]. Backlinks
 * are worked out from all of these, so a link only needs to be stored once.
 *
 * Other tools add entries through CampaignStore (e.g. the M5 NPC generator
 * saves an NPC, the roll tables save a result to the session log).
 */

#pragma once

#include "data_store.h"
#include "json.h"
#include "random.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace model::campaign {

using Millis = std::int64_t;

// ---------------------------------------------------------------------------
// Entry types and their fields

enum class EntryType { Character = 0, Npc, Location, Faction, Dungeon, Session };

constexpr std::size_t kTypeCount = 6;
const std::array<EntryType, kTypeCount>& all_types();

const char* type_id(EntryType type);       // "npc"
const char* type_name(EntryType type);     // "NPC"
const char* type_plural(EntryType type);   // "NPCs"
// Accepts the id, the name or the plural, in any case.
std::optional<EntryType> parse_type(const std::string& text);

enum class FieldKind {
    Text,   // free text
    Link,   // the id of another entry, or free text when no entry fits
};

struct FieldDef {
    const char* key;          // stored name, e.g. "faction"
    const char* label;        // shown name, e.g. "Faction"
    FieldKind kind;
    EntryType link_type;      // for Link fields: the type offered first
    const char* hint;         // placeholder while typing
};

const std::vector<FieldDef>& fields_for(EntryType type);
const FieldDef* find_field(EntryType type, const std::string& key);

// ---------------------------------------------------------------------------
// Entries

struct LogLine {
    Millis time{0};
    std::string text;
};

struct Entry {
    std::string id;           // "npc-3f2a9c", stable
    EntryType type{EntryType::Npc};
    std::string name;
    std::map<std::string, std::string> fields;
    std::vector<std::string> tags;
    std::vector<std::string> links;   // ids of related entries
    std::string notes;
    std::vector<LogLine> log;         // sessions only
    Millis created{0};
    Millis updated{0};

    std::string field(const std::string& key) const;
    // Sets or (with an empty value) removes a field.
    void set_field(const std::string& key, const std::string& value);
    bool has_tag(const std::string& tag) const;
    // Session number from the "number" field, 0 when missing.
    int session_number() const;
};

// One link as shown on an entry, in either direction.
struct LinkRef {
    const Entry* entry{nullptr};
    std::string label;    // "Faction", "Related", "Mentioned"
    bool incoming{false}; // true: the other entry points here
    std::string field;    // field key for field links, empty otherwise
};

struct SearchHit {
    const Entry* entry{nullptr};
    std::string where;    // "Name", "Notes", a field label, "Tag", "Log"
    std::string snippet;  // short text around the match
    int score{0};
};

// Splits "a, b,  c" into tags. Leading '#' is dropped, duplicates removed.
std::vector<std::string> parse_tags(const std::string& text);
std::string join_tags(const std::vector<std::string>& tags);

// Names inside [[ ]] in a text, in order, without duplicates.
std::vector<std::string> mentions(const std::string& text);

// "2026-12-01" and "19:02" in local time.
std::string format_date(Millis ms);
std::string format_clock(Millis ms);

// Lower-case, dashes for runs of other characters: "The Grey Order" -> "the-grey-order".
std::string slugify(const std::string& text);

// ---------------------------------------------------------------------------
// Campaign

class Campaign {
public:
    std::string id;
    std::string name;
    Millis created{0};
    Millis updated{0};
    std::string active_session;   // id of the running session, empty if none

    // Adds an entry with a new unique id.
    Entry& add(EntryType type, const std::string& name, Millis now, services::Random& random);
    // Adds a prepared entry (from another tool or an import). A missing or
    // clashing id is replaced with a new one. Returns the stored entry.
    Entry& insert(Entry entry, Millis now, services::Random& random);

    Entry* find(const std::string& id);
    const Entry* find(const std::string& id) const;
    // Case-insensitive name lookup. With a type, entries of that type win.
    const Entry* find_by_name(const std::string& name, std::optional<EntryType> prefer = std::nullopt) const;

    // Removes an entry and every link that pointed at it. Field links to it
    // turn into plain text (its name) so no information is lost.
    bool remove(const std::string& id);

    const std::vector<Entry>& entries() const { return entries_; }
    std::size_t size() const { return entries_.size(); }
    std::size_t count(EntryType type) const;
    // Entries of a type, by name; sessions newest first.
    std::vector<const Entry*> of_type(EntryType type) const;

    // Display text of a field: the linked entry's name, or the text itself.
    std::string field_display(const Entry& entry, const FieldDef& field) const;
    std::string field_display(const Entry& entry, const std::string& key) const;

    // Outgoing links first (fields, related, mentions), then incoming ones.
    std::vector<LinkRef> links_of(const std::string& id) const;
    // Adds a "related" link from a to b. False if it exists or ids are bad.
    bool add_link(const std::string& from, const std::string& to);
    // Removes a related link in either direction.
    bool remove_link(const std::string& a, const std::string& b);

    // Sessions
    Entry& start_session(Millis now, services::Random& random);
    void end_session() { active_session.clear(); }
    Entry* running_session();
    const Entry* running_session() const;
    int next_session_number() const;
    // Adds a timestamped line to the running session, starting one if none.
    Entry& log(const std::string& text, Millis now, services::Random& random);

    // All words must match. "#word" matches tags. Best matches first.
    std::vector<SearchHit> search(const std::string& query, std::size_t limit = 50) const;

    services::Json to_json() const;
    // Lenient: skips bad entries and lists them in warnings.
    static Campaign from_json(const services::Json& json, std::vector<std::string>* warnings = nullptr);

private:
    std::string new_entry_id(EntryType type, services::Random& random) const;

    std::vector<Entry> entries_;
};

// Readable Markdown that can be edited on a computer and imported again.
std::string to_markdown(const Campaign& campaign);
std::optional<Campaign> from_markdown(const std::string& text, std::string* error = nullptr);

// ---------------------------------------------------------------------------
// Saving

struct CampaignSummary {
    std::string id;
    std::string name;
    std::size_t entries{0};
    Millis updated{0};
};

struct ImportFile {
    std::filesystem::path path;
    std::string label;   // file name
};

class CampaignStore {
public:
    static constexpr const char* kFolder = "campaigns";
    static constexpr const char* kSettings = "campaign_hub";
    static constexpr const char* kExportFolder = "export";
    static constexpr const char* kImportFolder = "import";

    explicit CampaignStore(const services::DataStore& store);

    std::vector<CampaignSummary> list() const;
    std::optional<Campaign> load(const std::string& id, std::string* error = nullptr) const;
    services::StoreResult save(Campaign& campaign, Millis now) const;
    // A new campaign with a unique id, saved.
    Campaign create(const std::string& name, Millis now, services::Random& random) const;
    // Moves the file to campaigns/deleted/ rather than erasing it.
    services::StoreResult remove(const std::string& id) const;
    bool exists(const std::string& id) const;

    // The campaign the hub opens. Falls back to the newest one, or creates
    // "My campaign" when there are none.
    Campaign open_current(Millis now, services::Random& random) const;
    std::string current_id() const;
    void set_current(const std::string& id) const;

    // Writes <data dir>/export/<slug>.md or .json. Returns the path.
    std::optional<std::filesystem::path> export_markdown(const Campaign& campaign, std::string* error = nullptr) const;
    std::optional<std::filesystem::path> export_json(const Campaign& campaign, std::string* error = nullptr) const;

    std::filesystem::path import_folder() const;
    std::filesystem::path export_folder() const;
    // .md and .json files in the import folder, by name.
    std::vector<ImportFile> import_files() const;
    std::optional<Campaign> read_import(const std::filesystem::path& path, std::string* error = nullptr) const;

    // For other tools: adds an entry to the current campaign and saves it.
    std::optional<std::string> add_to_current(Entry entry, Millis now, services::Random& random,
                                              std::string* campaign_name = nullptr) const;
    // For other tools: adds a line to the current campaign's running session
    // (starting one if needed). Returns the session's name.
    std::optional<std::string> log_to_current(const std::string& text, Millis now, services::Random& random) const;

private:
    const services::DataStore& store_;
};

} // namespace model::campaign
