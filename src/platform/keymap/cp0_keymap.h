/*
 * SPDX-License-Identifier: MIT
 *
 * Turns Cardputer Zero evdev key codes into characters and navigation keys.
 * No LVGL dependency so it can be unit tested.
 *
 * How the Cardputer Zero keyboard reports keys (from the CardputerZero
 * UserDemo APPLaunch keyboard code, ext_components/cp0_lvgl):
 *
 * - The TCA8418 keypad driver sends standard Linux codes for letters, digits,
 *   space, Enter, Backspace, Tab, Esc and the modifiers, read with a US layout.
 * - Symbols from the Sym layer arrive as *re-purposed* key codes listed in
 *   /usr/share/keymaps/tca8418_keypad_m5stack_keymap.map ("keycode 26 =
 *   exclam"). Code 26 is KEY_LEFTBRACE in a normal layout but "!" here, so
 *   those codes must be looked up in that map, not a US table. The built-in
 *   table below matches the launcher's defaults and is replaced by the map
 *   file when the file exists.
 * - Fn is its own key (KEY_FN). The arrow layer is Fn+F up, Fn+X down,
 *   Fn+Z left, Fn+C right. The launcher also treats plain F/X/Z/C as arrows
 *   whenever no text field is being typed in; ZeroGM does that in the app
 *   layer (see view/keys.h).
 */

#pragma once

#include <cstdint>
#include <string>
#include <vector>

namespace platform::keymap {

enum class KeyKind {
    None,      // modifier or unknown key: nothing to deliver
    Char,      // printable character in `ch`
    Up,
    Down,
    Left,
    Right,
    Home,
    End,
    PageUp,
    PageDown,
    Enter,
    Backspace,
    Delete,
    Tab,
    BackTab,
    Esc,
    Help,
    PrintScreen,
};

struct KeyResult {
    KeyKind kind{KeyKind::None};
    char ch{0};

    bool operator==(const KeyResult& other) const { return kind == other.kind && ch == other.ch; }
};

struct SymbolEntry {
    uint16_t code;
    char ch;
};

// Default re-purposed symbol codes (the launcher's built-in table).
const std::vector<SymbolEntry>& default_symbol_table();

// Parses a tca8418 map file's text ("keycode N = keysym_name" lines).
// Unknown keysym names are skipped.
std::vector<SymbolEntry> parse_symbol_map(const std::string& text);

// Character for an XKB keysym name such as "exclam" or "a", or 0.
char keysym_name_to_char(const std::string& name);

class Cp0Keymap {
public:
    Cp0Keymap();

    // Replaces the symbol table, e.g. with parse_symbol_map(file contents).
    void set_symbol_table(std::vector<SymbolEntry> table);
    // Loads /usr/share/keymaps/tca8418_keypad_m5stack_keymap.map when present.
    // Returns true if the file was used.
    bool load_symbol_map_file(const std::string& path = kDefaultMapPath);

    // Feeds one key event (value: 1 press, 0 release; callers drop repeats).
    // Modifiers update internal state and return KeyKind::None.
    KeyResult feed(uint16_t code, bool pressed);

    bool shift() const { return left_shift_ || right_shift_; }
    bool fn() const { return fn_; }
    bool caps_lock() const { return caps_lock_; }

    static constexpr const char* kDefaultMapPath = "/usr/share/keymaps/tca8418_keypad_m5stack_keymap.map";

private:
    KeyResult map_press(uint16_t code) const;

    std::vector<SymbolEntry> symbols_;
    bool left_shift_{false};
    bool right_shift_{false};
    bool caps_lock_{false};
    bool fn_{false};
};

} // namespace platform::keymap
