/*
 * SPDX-License-Identifier: MIT
 *
 * Key helpers shared by ZeroGM screens and widgets.
 *
 * On the Cardputer Zero the arrows and paging keys sit on the Fn layer:
 * Fn+F up, Fn+X down, Fn+Z left, Fn+C right, Fn+K home, Fn+N end,
 * Fn+L page up, Fn+M page down, Fn+H help, Fn+J screenshot.
 * Outside text entry, plain F/X/Z/C also work as arrows (navigation_alias).
 */

#pragma once

#include "lvgl.h"

#include <cstdint>
#include <vector>

namespace view {

struct KeyHint {
    const char* key;
    const char* action;
};

using KeyHints = std::vector<KeyHint>;

namespace keys {

inline bool is_up(uint32_t key) { return key == LV_KEY_UP; }
inline bool is_down(uint32_t key) { return key == LV_KEY_DOWN; }
inline bool is_left(uint32_t key) { return key == LV_KEY_LEFT; }
inline bool is_right(uint32_t key) { return key == LV_KEY_RIGHT; }
inline bool is_enter(uint32_t key) { return key == LV_KEY_ENTER || key == '\r'; }
inline bool is_page_up(uint32_t key) { return key == LV_KEY_PREV; }
inline bool is_page_down(uint32_t key) { return key == LV_KEY_NEXT; }

// Printable text: ASCII 32..126 or a packed UTF-8 sequence from the keypad.
inline bool is_text(uint32_t key) {
    if (key >= 32 && key < 127) {
        return true;
    }
    // Packed multi-byte UTF-8 from the keypad: the first (lowest) byte is a
    // UTF-8 lead byte. Platform special key codes never look like this.
    return (key & 0xFFU) >= 0xC0U && (key & 0xFFU) <= 0xF4U;
}

// When no text field is being typed in, plain F/X/Z/C act as arrow keys,
// like the CardputerZero launcher (they carry the arrow legends).
inline uint32_t navigation_alias(uint32_t key) {
    switch (key) {
        case 'f':
        case 'F':
            return LV_KEY_UP;
        case 'x':
        case 'X':
            return LV_KEY_DOWN;
        case 'z':
        case 'Z':
            return LV_KEY_LEFT;
        case 'c':
        case 'C':
            return LV_KEY_RIGHT;
        default:
            return key;
    }
}

} // namespace keys
} // namespace view
