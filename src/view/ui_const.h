/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */



#pragma once

#include <cstdint>

namespace view {

// some font constants
constexpr const char* ICON_SIGN_OUT           = "\uE42A";
constexpr const char* ICON_TEXT_BOLD          = "\uE5BE";
constexpr const char* ICON_MOON               = "\uE330";
constexpr const char* ICON_SUN                = "\uE474";
constexpr const char* ICON_SQUARE_ARROW_LEFT  = "\uE074";
constexpr const char* ICON_SQUARE_ARROW_RIGHT = "\uE076";
constexpr const char* ICON_MINUS              = "\uE32A";
constexpr const char* ICON_PLUS               = "\uE3D4";
constexpr const char* ICON_INFO               = "\uE2CE";
constexpr const char* ICON_WIFI_NONE          = "\uE4F0";
constexpr const char* ICON_WIFI_LOW           = "\uE4EC";
constexpr const char* ICON_WIFI_MEDIUM        = "\uE4EE";
constexpr const char* ICON_WIFI_HIGH          = "\uE4EA";
constexpr const char* ICON_ETHERNET           = "\uEDDE";
constexpr const char* ICON_BAT_FULL           = "\uE7C4";
constexpr const char* ICON_BAT_HIGH           = "\uE7C2";
constexpr const char* ICON_BAT_MEDIUM         = "\uE7C0";
constexpr const char* ICON_BAT_LOW            = "\uE7BE";
constexpr const char* ICON_BAT_EMPTY          = "\uE7C6";
constexpr const char* ICON_BAT_CHARGING       = "\uE0BC";

// ZeroGM tool and widget icons (Phosphor Fill code points)
constexpr const char* ICON_DICE               = "\uE1EE";
constexpr const char* ICON_HOURGLASS          = "\uE2B8";
constexpr const char* ICON_TABLE              = "\uE476";
constexpr const char* ICON_BOOK               = "\uE8F2";
constexpr const char* ICON_USERS              = "\uE68E";
constexpr const char* ICON_CASTLE             = "\uE9D0";
constexpr const char* ICON_WRENCH             = "\uE5D4";
constexpr const char* ICON_CARET_LEFT         = "\uE138";
constexpr const char* ICON_CARET_RIGHT        = "\uE13A";
constexpr const char* ICON_NOTE_PENCIL        = "\uE34C";
constexpr const char* ICON_WARNING            = "\uE4E0";
constexpr const char* ICON_USER_CIRCLE        = "\uE4C4";
constexpr const char* ICON_MASK               = "\uE9F4";
constexpr const char* ICON_MAP_PIN            = "\uE316";
constexpr const char* ICON_FLAG_BANNER        = "\uE622";
constexpr const char* ICON_SKULL              = "\uE916";
constexpr const char* ICON_CALENDAR           = "\uE10A";
constexpr const char* ICON_SEARCH             = "\uE30C";
constexpr const char* ICON_LINK               = "\uE2E2";
constexpr const char* ICON_TAG                = "\uE478";
constexpr const char* ICON_EXPORT             = "\uEAF0";
constexpr const char* ICON_NOTEBOOK           = "\uE34E";
constexpr const char* ICON_CHAT_TEXT          = "\uE17A";
constexpr const char* ICON_FILE_TEXT          = "\uE23A";
constexpr const char* ICON_ARROW_LEFT         = "\uE058";
constexpr const char* ICON_ARROW_RIGHT        = "\uE06C";
constexpr const char* ICON_PENCIL             = "\uE3B4";
constexpr const char* ICON_TRASH              = "\uE4A6";
constexpr const char* ICON_LOCK               = "\uE2FA";
constexpr const char* ICON_GEAR               = "\uE270";

namespace color {

// Naive UI common color tokens, flattened to solid RGB values for LVGL.
namespace light {
constexpr uint32_t kPrimary      = 0x18a058;
constexpr uint32_t kInfo         = 0x2080f0;
constexpr uint32_t kSuccess      = 0x18a058;
constexpr uint32_t kWarning      = 0xf0a020;
constexpr uint32_t kError        = 0xd03050;
constexpr uint32_t kBody         = 0xffffff;
constexpr uint32_t kCard         = 0xffffff;
constexpr uint32_t kAction       = 0xfafafc;
constexpr uint32_t kButton       = 0xf5f5f5;
constexpr uint32_t kBorder       = 0xe0e0e6;
constexpr uint32_t kTextPrimary  = 0x1f2225;
constexpr uint32_t kTextDisabled = 0xc2c2c2;
} // namespace light

namespace dark {
constexpr uint32_t kPrimary      = 0x63e2b7;
constexpr uint32_t kInfo         = 0x70c0e8;
constexpr uint32_t kSuccess      = 0x63e2b7;
constexpr uint32_t kWarning      = 0xf2c97d;
constexpr uint32_t kError        = 0xe88080;
constexpr uint32_t kBody         = 0x101014;
constexpr uint32_t kCard         = 0x18181c;
constexpr uint32_t kAction       = 0x0f0f0f;
constexpr uint32_t kButton       = 0x141414;
constexpr uint32_t kBorder       = 0x3d3d3d;
constexpr uint32_t kTextPrimary  = 0xe6e6e6;
constexpr uint32_t kTextDisabled = 0x616161;
} // namespace dark

} // namespace color

} // namespace view
