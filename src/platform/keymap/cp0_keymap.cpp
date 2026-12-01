/*
 * SPDX-License-Identifier: MIT
 */

#include "cp0_keymap.h"

// Only meaningful on Linux (the device and Linux desktop builds).
#if defined(__linux__)

#include <linux/input-event-codes.h>

#include <fstream>
#include <sstream>

namespace platform::keymap {
namespace {

struct CharKey {
    uint16_t code;
    char base;
    char shifted;
};

// Standard codes read with a US layout. Codes that the keypad re-purposes for
// symbols (see the symbol table) are checked first, so they never reach this.
constexpr CharKey kUsKeys[] = {
    {KEY_A, 'a', 'A'}, {KEY_B, 'b', 'B'}, {KEY_C, 'c', 'C'}, {KEY_D, 'd', 'D'},
    {KEY_E, 'e', 'E'}, {KEY_F, 'f', 'F'}, {KEY_G, 'g', 'G'}, {KEY_H, 'h', 'H'},
    {KEY_I, 'i', 'I'}, {KEY_J, 'j', 'J'}, {KEY_K, 'k', 'K'}, {KEY_L, 'l', 'L'},
    {KEY_M, 'm', 'M'}, {KEY_N, 'n', 'N'}, {KEY_O, 'o', 'O'}, {KEY_P, 'p', 'P'},
    {KEY_Q, 'q', 'Q'}, {KEY_R, 'r', 'R'}, {KEY_S, 's', 'S'}, {KEY_T, 't', 'T'},
    {KEY_U, 'u', 'U'}, {KEY_V, 'v', 'V'}, {KEY_W, 'w', 'W'}, {KEY_X, 'x', 'X'},
    {KEY_Y, 'y', 'Y'}, {KEY_Z, 'z', 'Z'},
    {KEY_1, '1', '!'}, {KEY_2, '2', '@'}, {KEY_3, '3', '#'}, {KEY_4, '4', '$'},
    {KEY_5, '5', '%'}, {KEY_6, '6', '^'}, {KEY_7, '7', '&'}, {KEY_8, '8', '*'},
    {KEY_9, '9', '('}, {KEY_0, '0', ')'},
    {KEY_MINUS, '-', '_'}, {KEY_EQUAL, '=', '+'}, {KEY_LEFTBRACE, '[', '{'},
    {KEY_RIGHTBRACE, ']', '}'}, {KEY_SEMICOLON, ';', ':'}, {KEY_APOSTROPHE, '\'', '"'},
    {KEY_GRAVE, '`', '~'}, {KEY_BACKSLASH, '\\', '|'}, {KEY_COMMA, ',', '<'},
    {KEY_DOT, '.', '>'}, {KEY_SLASH, '/', '?'}, {KEY_SPACE, ' ', ' '},
};

struct NamedChar {
    const char* name;
    char ch;
};

constexpr NamedChar kKeysymNames[] = {
    {"exclam", '!'}, {"at", '@'}, {"numbersign", '#'}, {"dollar", '$'},
    {"percent", '%'}, {"asciicircum", '^'}, {"ampersand", '&'}, {"asterisk", '*'},
    {"parenleft", '('}, {"parenright", ')'}, {"asciitilde", '~'}, {"grave", '`'},
    {"underscore", '_'}, {"minus", '-'}, {"plus", '+'}, {"equal", '='},
    {"bracketleft", '['}, {"bracketright", ']'}, {"braceleft", '{'}, {"braceright", '}'},
    {"semicolon", ';'}, {"colon", ':'}, {"apostrophe", '\''}, {"quotedbl", '"'},
    {"less", '<'}, {"greater", '>'}, {"backslash", '\\'}, {"bar", '|'},
    {"comma", ','}, {"period", '.'}, {"slash", '/'}, {"question", '?'},
    {"space", ' '},
};

} // namespace

const std::vector<SymbolEntry>& default_symbol_table() {
    // Mirrors default_keymap[] in the CardputerZero launcher's
    // cp0_keyboard_keymap.c.
    static const std::vector<SymbolEntry> table = {
        {26, '!'}, {27, '@'}, {39, '#'}, {40, '$'}, {41, '%'}, {43, '^'},
        {51, '&'}, {52, '*'}, {53, '('}, {94, ')'}, {55, '~'}, {69, '`'},
        {70, '_'}, {71, '-'}, {72, '+'}, {73, '='}, {74, '['}, {75, ']'},
        {76, '{'}, {77, '}'}, {79, ';'}, {80, ':'}, {81, '\''}, {82, '"'},
        {83, '<'}, {85, '>'}, {86, '\\'}, {89, '|'}, {90, ','}, {91, '.'},
        {92, '/'}, {93, '?'},
    };
    return table;
}

char keysym_name_to_char(const std::string& name) {
    if (name.size() == 1) {
        const char c = name[0];
        if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) {
            return c;
        }
    }
    for (const auto& entry : kKeysymNames) {
        if (name == entry.name) {
            return entry.ch;
        }
    }
    return 0;
}

std::vector<SymbolEntry> parse_symbol_map(const std::string& text) {
    std::vector<SymbolEntry> table;
    std::istringstream lines(text);
    std::string line;
    while (std::getline(lines, line)) {
        if (const auto hash = line.find('#'); hash != std::string::npos) {
            line.erase(hash);
        }
        std::istringstream words(line);
        std::string keyword;
        unsigned code = 0;
        std::string equals;
        std::string name;
        if (!(words >> keyword >> code >> equals >> name) || keyword != "keycode" || equals != "=") {
            continue;
        }
        if (const char ch = keysym_name_to_char(name); ch != 0 && code <= 0xFFFF) {
            table.push_back({static_cast<uint16_t>(code), ch});
        }
    }
    return table;
}

Cp0Keymap::Cp0Keymap() : symbols_(default_symbol_table()) {}

void Cp0Keymap::set_symbol_table(std::vector<SymbolEntry> table) {
    symbols_ = std::move(table);
}

bool Cp0Keymap::load_symbol_map_file(const std::string& path) {
    std::ifstream input(path);
    if (!input) {
        return false;
    }
    std::stringstream buffer;
    buffer << input.rdbuf();
    auto table = parse_symbol_map(buffer.str());
    if (table.empty()) {
        return false;
    }
    set_symbol_table(std::move(table));
    return true;
}

KeyResult Cp0Keymap::feed(uint16_t code, bool pressed) {
    switch (code) {
        case KEY_LEFTSHIFT:
            left_shift_ = pressed;
            return {};
        case KEY_RIGHTSHIFT:
            right_shift_ = pressed;
            return {};
        case KEY_CAPSLOCK:
            if (pressed) {
                caps_lock_ = !caps_lock_;
            }
            return {};
        case KEY_FN:
            fn_ = pressed;
            return {};
        case KEY_LEFTCTRL:
        case KEY_RIGHTCTRL:
        case KEY_LEFTALT:
        case KEY_RIGHTALT:
        case KEY_LEFTMETA:
        case KEY_RIGHTMETA:
            return {};
        default:
            break;
    }
    return map_press(code);
}

KeyResult Cp0Keymap::map_press(uint16_t code) const {
    // Fn layer, as printed on the keyboard.
    if (fn_) {
        switch (code) {
            case KEY_F: return {KeyKind::Up, 0};
            case KEY_X: return {KeyKind::Down, 0};
            case KEY_Z: return {KeyKind::Left, 0};
            case KEY_C: return {KeyKind::Right, 0};
            case KEY_K: return {KeyKind::Home, 0};
            case KEY_N: return {KeyKind::End, 0};
            case KEY_L: return {KeyKind::PageUp, 0};
            case KEY_M: return {KeyKind::PageDown, 0};
            case KEY_H: return {KeyKind::Help, 0};
            case KEY_J: return {KeyKind::PrintScreen, 0};
            case KEY_BACKSPACE: return {KeyKind::Delete, 0};
            default: break;
        }
    }

    switch (code) {
        case KEY_ESC: return {KeyKind::Esc, 0};
        case KEY_UP: return {KeyKind::Up, 0};
        case KEY_DOWN: return {KeyKind::Down, 0};
        case KEY_LEFT: return {KeyKind::Left, 0};
        case KEY_RIGHT: return {KeyKind::Right, 0};
        case KEY_ENTER:
        case KEY_KPENTER: return {KeyKind::Enter, 0};
        case KEY_BACKSPACE: return {KeyKind::Backspace, 0};
        case KEY_DELETE: return {KeyKind::Delete, 0};
        case KEY_TAB: return {shift() ? KeyKind::BackTab : KeyKind::Tab, 0};
        case KEY_HOME: return {KeyKind::Home, 0};
        case KEY_END: return {KeyKind::End, 0};
        case KEY_PAGEUP: return {KeyKind::PageUp, 0};
        case KEY_PAGEDOWN: return {KeyKind::PageDown, 0};
        case KEY_SYSRQ: return {KeyKind::PrintScreen, 0};
        case KEY_HELP: return {KeyKind::Help, 0};
        default: break;
    }

    // Re-purposed symbol codes win over the US layout.
    for (const auto& entry : symbols_) {
        if (entry.code == code) {
            return {KeyKind::Char, entry.ch};
        }
    }

    for (const auto& entry : kUsKeys) {
        if (entry.code != code) {
            continue;
        }
        const bool is_letter = entry.base >= 'a' && entry.base <= 'z';
        const bool upper = is_letter ? (shift() != caps_lock_) : shift();
        return {KeyKind::Char, upper ? entry.shifted : entry.base};
    }
    return {};
}

} // namespace platform::keymap

#endif // __linux__
