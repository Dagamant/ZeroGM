/*
 * SPDX-License-Identifier: MIT
 *
 * Small helpers shared by the campaign hub source files.
 */

#pragma once

#include "campaign.h"
#include "ui_const.h"

#include "lvgl.h"

#include <cctype>
#include <cstring>
#include <string>

namespace screen::campaign_ui {

inline const char* type_icon(model::campaign::EntryType type) {
    using model::campaign::EntryType;
    switch (type) {
        case EntryType::Character: return view::ICON_USER_CIRCLE;
        case EntryType::Npc: return view::ICON_MASK;
        case EntryType::Location: return view::ICON_MAP_PIN;
        case EntryType::Faction: return view::ICON_FLAG_BANNER;
        case EntryType::Dungeon: return view::ICON_SKULL;
        case EntryType::Session: return view::ICON_CALENDAR;
    }
    return view::ICON_NOTE_PENCIL;
}

inline void show(lv_obj_t* obj, bool visible) {
    if (visible) {
        lv_obj_remove_flag(obj, LV_OBJ_FLAG_HIDDEN);
    } else {
        lv_obj_add_flag(obj, LV_OBJ_FLAG_HIDDEN);
    }
}

inline void set_label(lv_obj_t* label, const std::string& text) {
    const char* current = lv_label_get_text(label);
    if (!current || std::strcmp(current, text.c_str()) != 0) {
        lv_label_set_text(label, text.c_str());
    }
}

inline std::string first_line(const std::string& text) {
    const auto newline = text.find('\n');
    return newline == std::string::npos ? text : text.substr(0, newline) + " ...";
}

inline std::string lower_copy(std::string text) {
    for (auto& ch : text) {
        ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    }
    return text;
}

inline std::string trim_copy(const std::string& text) {
    const auto begin = text.find_first_not_of(" \t\r\n");
    if (begin == std::string::npos) {
        return "";
    }
    const auto end = text.find_last_not_of(" \t\r\n");
    return text.substr(begin, end - begin + 1);
}

} // namespace screen::campaign_ui
