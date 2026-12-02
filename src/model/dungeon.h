/*
 * SPDX-License-Identifier: MIT
 *
 * M6 dungeon generator. Pure code, no LVGL.
 *
 * Everything it writes comes from content files, through the M3 roll table
 * engine and the M5 generator format:
 *
 *   dungeon/generator.json   type "generator": the options (theme, size,
 *                            difficulty, layout) and the overview fields
 *                            (name, origin, fate, inhabitants, goal...).
 *   dungeon/*.json           option lists. Size, difficulty, layout and
 *                            theme choices carry numbers for the generator:
 *                            room counts and grid size, how rooms are
 *                            stocked, how the map grows, cave shapes.
 *   dungeon/tables/...       type "roll_table": rooms, features, creatures,
 *                            traps, treasure, clues, doors...
 *
 * A dungeon is fully decided by its options and a seed: the same seed and
 * options always build the same map and rooms. Each room is stocked from its
 * own random stream (seed, room number, variant), so rerolling one room
 * leaves the others as they were.
 *
 * Rooms sit on a grid, one per cell, and connect to rooms in the next cell
 * over. Positions are in map units, kCell units per cell, so a screen can
 * draw the map at any zoom.
 */

#pragma once

#include "campaign.h"
#include "content.h"
#include "json.h"
#include "npc.h"
#include "random.h"
#include "roll_tables.h"

#include <cstddef>
#include <cstdint>
#include <deque>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace model::dungeon {

constexpr const char* kGeneratorId = "dungeon.generator";
// Save file for the options and the earlier dungeons in the data store.
constexpr const char* kStore = "dungeon_generator";
// Map units per grid cell.
constexpr int kCell = 10;
// Seeds are 30 bits: six characters of the seed alphabet.
using Seed = std::uint32_t;
constexpr Seed kSeedMask = (1U << 30) - 1;

// "K7Q2M9": six characters without look-alikes (no 0, O, 1, I).
std::string seed_code(Seed seed);
// Reads a seed code (any case, spaces and dashes ignored). Any other text
// becomes a seed too, so "goblin party" always builds the same dungeon.
std::optional<Seed> parse_seed(const std::string& text);

enum class DoorKind { Open = 0, Door, Locked, Secret, Trapped };
const char* door_id(DoorKind kind);        // "locked"
std::optional<DoorKind> parse_door(const std::string& id);

enum class RoomRole { Normal = 0, Entrance, Goal };

// Threat ladder used for encounters: trivial, easy, fair, tough, deadly.
const std::vector<std::string>& threat_ids();
std::string threat_name(const std::string& id);   // "Fair fight"

struct Link {
    int a{0};
    int b{0};
    DoorKind door{DoorKind::Open};
    std::string text;           // "a stout oak door"

    int other(int room) const { return room == a ? b : a; }
};

// One part of a room: Feature, Encounter, Trap, Treasure...
struct Section {
    std::string key;            // "encounter"
    std::string label;          // "Encounter"
    std::string text;
    std::string note;           // short extra, e.g. the threat: "tough"
};

struct Room {
    int gx{0};                  // grid cell
    int gy{0};
    int x{0};                   // map units
    int y{0};
    int w{0};
    int h{0};
    RoomRole role{RoomRole::Normal};
    std::string name;           // "Ossuary"
    std::string description;
    std::vector<Section> sections;
    int variant{0};             // times rerolled
    bool visited{false};

    const Section* section(const std::string& key) const;
    bool has(const std::string& key) const { return section(key) != nullptr; }
};

struct Point {
    int x{0};
    int y{0};
};

struct Dungeon {
    Seed seed{0};
    rolltable::Vars picks;                       // option key -> choice id
    std::map<std::string, std::string> values;   // overview field key -> text
    int grid_w{0};
    int grid_h{0};
    bool round{false};                           // draw rooms as caves
    std::vector<Room> rooms;                     // rooms[0] is the entrance, numbered from 1
    std::vector<Link> links;
    std::vector<std::string> wandering;          // d6 wandering encounters
    std::int64_t time{0};
    std::string saved_id;
    std::string saved_campaign;

    std::string value(const std::string& key) const;
    std::string pick(const std::string& key) const;
    int goal() const;                            // index of the goal room, -1 if none
    std::size_t visited_count() const;
    // Links touching a room.
    std::vector<const Link*> exits(int room) const;
    // The linked room in a grid direction (dx, dy), else the nearest room
    // that way (linked or not), else -1.
    int step(int room, int dx, int dy) const;
    // Corridor between the two rooms of a link, as a polyline in map units,
    // from the edge of a to the edge of b.
    std::vector<Point> corridor(const Link& link) const;
    // "north", "east"... from room a towards room b.
    std::string direction(int from, int to) const;

    services::Json to_json() const;
    static std::optional<Dungeon> from_json(const services::Json& json);
};

// Numbers read from the option lists.
struct SizeParams {
    int rooms_min{8};
    int rooms_max{11};
    int grid_w{6};
    int grid_h{4};
};
struct DifficultyParams {
    std::map<std::string, int> stock;            // section key -> percent chance
    std::map<std::string, int> threat;           // threat id -> weight
    std::map<std::string, int> doors;            // door id -> weight
};
struct LayoutParams {
    std::string grow{"random"};                  // random, newest, hub
    int loops{8};                                // percent chance per extra link
};

using Settings = npc::Settings;

class Engine {
public:
    void load(const services::ContentLibrary& content);

    bool ready() const { return overview_.ready(); }
    const npc::Generator& generator() const { return overview_.generator(); }
    const rolltable::Library& tables() const { return overview_.tables(); }
    std::vector<services::ContentIssue> issues() const;

    // A new dungeon from the options and a seed.
    Dungeon generate(const Settings& settings, Seed seed) const;
    // Rolls a room's contents again (layout and exits stay).
    void reroll_room(Dungeon& dungeon, int room) const;
    // One of the d6 wandering encounters: returns its index (0..5).
    std::size_t roll_wandering(const Dungeon& dungeon, services::Random& random) const;

    std::string name(const Dungeon& dungeon) const;
    // "Crypt, medium, tough"
    std::string summary(const Dungeon& dungeon) const;
    std::string choice_name(const std::string& option_key, const std::string& id) const;
    // "3  Ossuary"
    std::string room_title(const Dungeon& dungeon, int room) const;
    // "Encounter (tough), trap"
    std::string room_summary(const Dungeon& dungeon, int room) const;
    // The whole room as text: description, exits, sections.
    std::string room_text(const Dungeon& dungeon, int room) const;
    // Overview fields and the wandering table.
    std::string overview_text(const Dungeon& dungeon) const;
    std::string to_text(const Dungeon& dungeon) const;
    // A campaign hub Dungeon entry: fields, theme tag, everything else in the notes.
    campaign::Entry to_entry(const Dungeon& dungeon) const;

    SizeParams size_params(const std::string& id) const;
    DifficultyParams difficulty_params(const std::string& id) const;
    LayoutParams layout_params(const std::string& id) const;

private:
    void build_layout(Dungeon& dungeon, services::Random& random) const;
    void stock_room(Dungeon& dungeon, int room) const;
    std::string roll(const std::string& table_id, const rolltable::Vars& vars, services::Random& random) const;
    DoorKind roll_door(const Dungeon& dungeon, services::Random& random) const;

    npc::Engine overview_;
    npc::Engine npcs_;
    std::map<std::string, SizeParams> sizes_;
    std::map<std::string, DifficultyParams> difficulties_;
    std::map<std::string, LayoutParams> layouts_;
    std::map<std::string, bool> round_themes_;
    std::vector<services::ContentIssue> issues_;
};

// Earlier dungeons, newest first.
class History {
public:
    static constexpr std::size_t kMaxDungeons = 12;

    void add(Dungeon dungeon);
    bool empty() const { return dungeons_.empty(); }
    std::size_t size() const { return dungeons_.size(); }
    Dungeon& at(std::size_t index) { return dungeons_.at(index); }
    const Dungeon& at(std::size_t index) const { return dungeons_.at(index); }
    void erase(std::size_t index);

    services::Json to_json() const;
    static History from_json(const services::Json& json);

private:
    std::deque<Dungeon> dungeons_;
};

struct State {
    Settings settings;
    History history;

    services::Json to_json() const;
    static State from_json(const services::Json& json);
};

} // namespace model::dungeon
