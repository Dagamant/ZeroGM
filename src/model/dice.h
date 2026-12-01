/*
 * SPDX-License-Identifier: MIT
 *
 * Dice notation parser and roll engine. Pure code: no LVGL.
 *
 * A formula is one or more terms joined by + or -. A term is a number or a
 * dice group. Letters are case-insensitive and spaces are ignored.
 *
 *   NdX       N dice with X sides (N defaults to 1)    3d6, d20
 *   d%        percentile die, same as d100              d%
 *   dF        Fudge die: -1, 0 or +1                    4dF
 *   khN klN   keep the N highest / lowest               4d6kh3, 2d20kl1
 *   kN        same as khN                               4d6k3
 *   dhN dlN   drop the N highest / lowest               4d6dl1
 *   !         exploding: a max roll adds another die    3d6!
 *   !>=N      explode on N or more (also !>N, !N)        d10!>=9
 *   rN  r<N   reroll once when the die matches          2d6r1, d20r<3
 *   >=N >N    count successes instead of adding         6d10>=8
 *   <=N <N =N                                           5d6<=2
 *
 * Example: "2d20kh1+5", "4d6dl1", "8d6", "d%", "4dF+1", "6d10>=8".
 */

#pragma once

#include "random.h"

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

namespace model::dice {

// Safety limits so a typo cannot freeze the device.
constexpr int kMaxCount = 100;          // dice in one group
constexpr int kMaxSides = 1000;
constexpr int kMaxTotalDice = 300;      // dice in a whole formula, before explosions
constexpr int kMaxExplosions = 100;     // extra dice per group
constexpr int kMaxConstant = 100000;

enum class Compare { None, Equal, Greater, GreaterEqual, Less, LessEqual };

struct Condition {
    Compare compare{Compare::None};
    int value{0};

    bool active() const { return compare != Compare::None; }
    bool matches(int roll) const;
    std::string to_string() const;   // ">=8", "<3", "=1", "" when inactive
};

enum class KeepRule { All, KeepHighest, KeepLowest, DropHighest, DropLowest };

struct DiceGroup {
    int count{1};
    int sides{6};            // 100 for d%, 3 for dF (faces -1, 0, +1)
    bool fudge{false};
    bool percentile{false};  // written as d%
    KeepRule keep{KeepRule::All};
    int keep_count{0};
    Condition explode;       // active when the group explodes
    Condition reroll;        // active when the group rerolls once
    Condition success;       // active when the group counts successes

    int max_face() const { return fudge ? 1 : sides; }
    int min_face() const { return fudge ? -1 : 1; }
    std::string to_string() const;   // canonical notation, e.g. "4d6kh3"
};

struct Term {
    int sign{1};                     // +1 or -1
    std::optional<DiceGroup> dice;   // empty: a plain number
    int constant{0};
};

struct Formula {
    std::vector<Term> terms;

    bool empty() const { return terms.empty(); }
    int dice_count() const;
    std::string to_string() const;   // canonical notation, e.g. "2d6+1d4+3"
};

struct ParseResult {
    std::optional<Formula> formula;
    std::string error;               // empty when ok
    std::size_t position{0};         // character index of the problem

    bool ok() const { return formula.has_value(); }
};

ParseResult parse(const std::string& text);

struct Die {
    int value{0};
    int sides{6};
    bool fudge{false};
    bool kept{true};                 // false: dropped by keep/drop
    bool exploded{false};            // this die triggered an extra die
    bool bonus{false};               // this die came from an explosion
    std::optional<int> rerolled_from;
    bool success{false};             // counted as a success

    bool is_max() const { return value == (fudge ? 1 : sides); }
    bool is_min() const { return value == (fudge ? -1 : 1); }
    // Worth highlighting as a natural max / min: kept, and not a d1 or d2,
    // which would light up on almost every roll.
    bool notable() const { return kept && (fudge || sides > 2); }
    std::string face() const;        // "17", "+", "-", " " (blank fudge)
};

struct TermResult {
    int sign{1};
    bool is_dice{false};
    std::string notation;            // "4d6kh3" or "3"
    std::vector<Die> dice;
    bool counts_successes{false};
    int value{0};                    // signed contribution to the total
};

struct RollResult {
    std::string formula;             // canonical notation
    std::vector<TermResult> terms;
    int total{0};

    // Kept dice with natural max / min, for highlights. Single d2s, constant
    // terms and success counts are left out of these.
    bool has_dice() const;
    bool any_natural_max() const;
    bool any_natural_min() const;
    // "4d6kh3 [6, 5, 4, ~2] + 3", with ~ for dropped, ! for exploded,
    // ^ for a reroll and * for a success.
    std::string breakdown() const;
};

RollResult roll(const Formula& formula, services::Random& random);

// Parses then rolls. Returns std::nullopt and sets error on a bad formula.
std::optional<RollResult> roll(const std::string& text, services::Random& random, std::string* error = nullptr);

// Formula for N dice with the given sides, e.g. quick_formula(3, 6) = "3d6",
// quick_formula(1, 100) = "d%".
std::string quick_formula(int count, int sides);

// Advantage / disadvantage forms of a formula. The first d20 term becomes
// 2d20kh1 / 2d20kl1 ("d20+5" -> "2d20kh1+5"). A formula without a d20 keeps
// only its flat modifiers ("2d6+3" -> "2d20kh1+3"); a bad one gives "2d20kh1".
std::string with_advantage(const std::string& formula, bool advantage);

} // namespace model::dice
