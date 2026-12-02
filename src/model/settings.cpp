/*
 * SPDX-License-Identifier: MIT
 */

#include "settings.h"

#include "campaign.h"
#include "dungeon.h"
#include "npc.h"
#include "roll_tables.h"
#include "table_tools.h"

#include <algorithm>

namespace model::settings {
namespace {

constexpr const char* kDiceStore = "dice";

bool bool_field(const services::Json& obj, const char* key, bool fallback) {
    if (!obj.is_object()) {
        return fallback;
    }
    const auto it = obj.find(key);
    return it != obj.end() && it->is_boolean() ? it->get<bool>() : fallback;
}

std::string string_field(const services::Json& obj, const char* key) {
    if (!obj.is_object()) {
        return {};
    }
    const auto it = obj.find(key);
    return it != obj.end() && it->is_string() ? it->get<std::string>() : std::string();
}

bool remove_if_there(const services::DataStore& store, const char* name, std::string* error) {
    if (!store.exists(name)) {
        return false;
    }
    if (auto result = store.remove(name); !result) {
        if (error) {
            *error = result.error;
        }
        return false;
    }
    return true;
}

} // namespace

services::Json Settings::to_json() const {
    return services::Json{
        {"roll_sound", roll_sound},
        {"start_formula", start_formula},
    };
}

Settings Settings::from_json(const services::Json& json) {
    Settings settings;
    settings.roll_sound = bool_field(json, "roll_sound", true);
    settings.start_formula = string_field(json, "start_formula");
    return settings;
}

const std::vector<std::string>& start_formulas() {
    static const std::vector<std::string> formulas = {
        "", "1d20", "2d20kh1", "1d6", "2d6", "3d6", "4d6kh3", "1d100", "4dF",
    };
    return formulas;
}

Settings load(const services::DataStore& store) {
    if (const auto json = store.load(kStore)) {
        return Settings::from_json(*json);
    }
    // First run with settings: keep the sound off if it was off in either tool.
    Settings settings;
    const auto dice = store.load(kDiceStore);
    const auto tables = store.load(model::rolltable::kHistoryStore);
    const bool dice_muted = dice && bool_field(*dice, "muted", false);
    const bool tables_muted = tables && bool_field(*tables, "muted", false);
    settings.roll_sound = !(dice_muted || tables_muted);
    return settings;
}

services::StoreResult save(const services::DataStore& store, const Settings& settings) {
    return store.save(kStore, settings.to_json());
}

bool toggle_roll_sound(const services::DataStore& store) {
    auto settings = load(store);
    settings.roll_sound = !settings.roll_sound;
    save(store, settings);
    return settings.roll_sound;
}

const std::vector<ResetTargetInfo>& reset_targets() {
    static const std::vector<ResetTargetInfo> targets = {
        {ResetTarget::Dice, "dice history", "Presets go back to the starter set",
         "erase the dice history and presets"},
        {ResetTarget::RollLog, "roll table log", "Earlier table results", "erase the roll table log"},
        {ResetTarget::Timers, "timers, counters", "Rounds too; back to the starter set",
         "erase all timers and counters"},
        {ResetTarget::Generators, "generator history", "Earlier NPCs, dungeons, options",
         "erase the generator history"},
        {ResetTarget::Campaigns, "all campaigns", "Moved to campaigns/deleted",
         "remove every campaign"},
        {ResetTarget::Everything, "everything", "All above; your own tables stay",
         "erase everything"},
    };
    return targets;
}

std::size_t reset(const services::DataStore& store, ResetTarget target, std::string* error) {
    std::size_t count = 0;
    auto drop = [&](const char* name) {
        if (remove_if_there(store, name, error)) {
            ++count;
        }
    };
    const bool all = target == ResetTarget::Everything;
    if (all || target == ResetTarget::Dice) {
        drop(kDiceStore);
    }
    if (all || target == ResetTarget::RollLog) {
        drop(model::rolltable::kHistoryStore);
    }
    if (all || target == ResetTarget::Timers) {
        drop(model::table::kStoreName);
    }
    if (all || target == ResetTarget::Generators) {
        drop(model::npc::kStore);
        drop(model::dungeon::kStore);
    }
    if (all || target == ResetTarget::Campaigns) {
        const model::campaign::CampaignStore campaigns(store);
        for (const auto& summary : campaigns.list()) {
            if (auto result = campaigns.remove(summary.id); result) {
                ++count;
            } else if (error) {
                *error = result.error;
            }
        }
        drop(model::campaign::CampaignStore::kSettings);
    }
    if (all) {
        drop(kStore);
    }
    return count;
}

} // namespace model::settings
