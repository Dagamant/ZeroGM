/*
 * SPDX-License-Identifier: MIT
 */

#include "tools.h"

namespace model {
namespace {

const std::vector<ToolInfo>& all_tools() {
    static const std::vector<ToolInfo> tools = {
        {AppPage::Dice, "Dice roller", "Roll any dice formula", "M1", true, '1'},
        {AppPage::Timers, "Timers & counters", "Countdowns, trackers, initiative", "M2", true, '2'},
        {AppPage::Tables, "Roll tables", "Encounters, events, rumours, loot", "M3", true, '3'},
        {AppPage::Campaign, "Campaign hub", "Characters, NPCs, places, sessions", "M4", true, '4'},
        {AppPage::Npcs, "NPC generator", "Names, looks, motives, secrets", "M5", true, '5'},
        {AppPage::Dungeons, "Dungeon generator", "Rooms, threats and treasure", "M6", true, '6'},
        {AppPage::Settings, "Settings", "Theme, sounds, dice, reset data", "M7", true, '7'},
        {AppPage::Gallery, "Widget gallery", "Developer test bench", "M0", true, '0'},
    };
    return tools;
}

} // namespace

const std::vector<ToolInfo>& tool_catalog(bool include_dev_tools) {
    static const std::vector<ToolInfo> user_tools = [] {
        std::vector<ToolInfo> tools;
        for (const auto& tool : all_tools()) {
            if (tool.page != AppPage::Gallery) {
                tools.push_back(tool);
            }
        }
        return tools;
    }();
    return include_dev_tools ? all_tools() : user_tools;
}

const ToolInfo* find_tool(AppPage page) {
    for (const auto& tool : all_tools()) {
        if (tool.page == page) {
            return &tool;
        }
    }
    return nullptr;
}

} // namespace model
