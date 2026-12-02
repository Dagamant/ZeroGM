/*
 * SPDX-License-Identifier: MIT
 *
 * The pages of ZeroGM and the catalog of tools shown on the home launcher.
 */

#pragma once

#include <cstddef>
#include <vector>

namespace model {

enum class AppPage {
    Home = 0,
    Dice,
    Tables,
    Campaign,
    Npcs,
    Dungeons,
    Timers,
    Settings,
    Gallery,  // widget test bench, only when ZEROGM_DEV_TOOLS is on
};

struct ToolInfo {
    AppPage page;
    const char* name;         // launcher and title bar
    const char* summary;      // one line under the name on the launcher
    const char* milestone;    // roadmap milestone that delivers it, e.g. "M1"
    bool available;           // false: opens a "coming soon" page
    char shortcut;            // launcher hot key
};

// Tools in launcher order. Gallery is included only when include_dev_tools is true.
const std::vector<ToolInfo>& tool_catalog(bool include_dev_tools);
const ToolInfo* find_tool(AppPage page);

} // namespace model
