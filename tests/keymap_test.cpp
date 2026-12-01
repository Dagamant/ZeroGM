#include "cp0_keymap.h"

#include <doctest/doctest.h>

#include <linux/input-event-codes.h>

using platform::keymap::Cp0Keymap;
using platform::keymap::KeyKind;
using platform::keymap::KeyResult;

namespace {
KeyResult tap(Cp0Keymap& map, uint16_t code) {
    const auto result = map.feed(code, true);
    map.feed(code, false);
    return result;
}
KeyResult ch(char c) { return {KeyKind::Char, c}; }
} // namespace

TEST_CASE("letters, digits and space use the US layout") {
    Cp0Keymap map;
    CHECK(tap(map, KEY_A) == ch('a'));
    CHECK(tap(map, KEY_Z) == ch('z'));
    CHECK(tap(map, KEY_7) == ch('7'));
    CHECK(tap(map, KEY_SPACE) == ch(' '));
}

TEST_CASE("shift and caps lock change letters") {
    Cp0Keymap map;
    map.feed(KEY_LEFTSHIFT, true);
    CHECK(tap(map, KEY_G) == ch('G'));
    CHECK(tap(map, KEY_1) == ch('!'));
    map.feed(KEY_LEFTSHIFT, false);
    CHECK(tap(map, KEY_G) == ch('g'));

    tap(map, KEY_CAPSLOCK);
    CHECK(tap(map, KEY_G) == ch('G'));
    CHECK(tap(map, KEY_1) == ch('1'));
    map.feed(KEY_RIGHTSHIFT, true);
    CHECK(tap(map, KEY_G) == ch('g'));
}

TEST_CASE("re-purposed symbol codes follow the Cardputer Zero map, not US") {
    Cp0Keymap map;
    CHECK(tap(map, 26) == ch('!'));   // KEY_LEFTBRACE in a US layout
    CHECK(tap(map, 39) == ch('#'));   // KEY_SEMICOLON in a US layout
    CHECK(tap(map, 52) == ch('*'));   // KEY_DOT in a US layout
    CHECK(tap(map, 94) == ch(')'));
    CHECK(tap(map, 91) == ch('.'));
    CHECK(tap(map, 93) == ch('?'));
    CHECK(tap(map, 82) == ch('"'));
}

TEST_CASE("control keys") {
    Cp0Keymap map;
    CHECK(tap(map, KEY_ENTER).kind == KeyKind::Enter);
    CHECK(tap(map, KEY_BACKSPACE).kind == KeyKind::Backspace);
    CHECK(tap(map, KEY_ESC).kind == KeyKind::Esc);
    CHECK(tap(map, KEY_TAB).kind == KeyKind::Tab);
    CHECK(tap(map, KEY_UP).kind == KeyKind::Up);
    CHECK(tap(map, KEY_RIGHT).kind == KeyKind::Right);
    map.feed(KEY_LEFTSHIFT, true);
    CHECK(tap(map, KEY_TAB).kind == KeyKind::BackTab);
}

TEST_CASE("Fn layer gives arrows, paging, help and screenshot") {
    Cp0Keymap map;
    map.feed(KEY_FN, true);
    CHECK(tap(map, KEY_F).kind == KeyKind::Up);
    CHECK(tap(map, KEY_X).kind == KeyKind::Down);
    CHECK(tap(map, KEY_Z).kind == KeyKind::Left);
    CHECK(tap(map, KEY_C).kind == KeyKind::Right);
    CHECK(tap(map, KEY_L).kind == KeyKind::PageUp);
    CHECK(tap(map, KEY_M).kind == KeyKind::PageDown);
    CHECK(tap(map, KEY_H).kind == KeyKind::Help);
    CHECK(tap(map, KEY_J).kind == KeyKind::PrintScreen);
    CHECK(tap(map, KEY_BACKSPACE).kind == KeyKind::Delete);
    map.feed(KEY_FN, false);
    CHECK(tap(map, KEY_F) == ch('f'));
}

TEST_CASE("modifiers produce nothing") {
    Cp0Keymap map;
    CHECK(map.feed(KEY_LEFTSHIFT, true).kind == KeyKind::None);
    CHECK(map.feed(KEY_FN, true).kind == KeyKind::None);
    CHECK(map.feed(KEY_LEFTCTRL, true).kind == KeyKind::None);
}

TEST_CASE("map file replaces the built-in symbol table") {
    const auto table = platform::keymap::parse_symbol_map(
        "# comment\n"
        "keycode 26 = exclam\n"
        "keycode 30 = at   # trailing comment\n"
        "keycode 31 = not_a_keysym\n"
        "garbage line\n");
    REQUIRE(table.size() == 2);
    Cp0Keymap map;
    map.set_symbol_table(table);
    CHECK(tap(map, 26) == ch('!'));
    CHECK(tap(map, KEY_A) == ch('@'));          // code 30 re-purposed by the file
    CHECK(tap(map, 39) == ch(';'));             // no longer in the table: US layout
    CHECK(platform::keymap::keysym_name_to_char("quotedbl") == '"');
    CHECK(platform::keymap::keysym_name_to_char("Q") == 'Q');
    CHECK(platform::keymap::keysym_name_to_char("Return") == 0);
}
