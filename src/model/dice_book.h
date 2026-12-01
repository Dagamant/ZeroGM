/*
 * SPDX-License-Identifier: MIT
 *
 * The dice roller's saved state: roll history and named presets.
 * Pure code: converts to and from JSON, the screen saves it in the data store.
 */

#pragma once

#include "dice.h"
#include "json.h"

#include <cstddef>
#include <cstdint>
#include <deque>
#include <string>
#include <vector>

namespace model::dice {

struct HistoryEntry {
    std::string label;       // preset name, "Advantage", ... may be empty
    std::string formula;
    int total{0};
    std::string breakdown;
    bool natural_max{false};
    bool natural_min{false};
    std::int64_t time{0};    // seconds since the epoch

    static HistoryEntry from_roll(const RollResult& roll, std::string label, std::int64_t time);
};

struct Preset {
    std::string name;
    std::string formula;
};

class DiceBook {
public:
    static constexpr std::size_t kMaxHistory = 100;
    static constexpr std::size_t kMaxPresets = 60;

    // Newest first.
    const std::deque<HistoryEntry>& history() const { return history_; }
    void add(HistoryEntry entry);
    void clear_history() { history_.clear(); }

    const std::vector<Preset>& presets() const { return presets_; }
    // Returns false when the list is full or the formula does not parse.
    bool add_preset(Preset preset);
    bool update_preset(std::size_t index, Preset preset);
    void remove_preset(std::size_t index);
    // Moves a preset up (-1) or down (+1). Returns its new index.
    std::size_t move_preset(std::size_t index, int delta);

    // Formula typed last, restored when the roller opens.
    const std::string& last_formula() const { return last_formula_; }
    void set_last_formula(std::string formula) { last_formula_ = std::move(formula); }

    // Count used by the quick-roll keys.
    int quick_count() const { return quick_count_; }
    void set_quick_count(int count);

    bool muted() const { return muted_; }
    void set_muted(bool muted) { muted_ = muted; }

    bool shake_to_roll() const { return shake_to_roll_; }
    void set_shake_to_roll(bool enabled) { shake_to_roll_ = enabled; }

    services::Json to_json() const;
    // Unknown or bad fields are skipped. Missing presets get the defaults.
    static DiceBook from_json(const services::Json& json);
    static DiceBook with_defaults();

private:
    std::deque<HistoryEntry> history_;
    std::vector<Preset> presets_;
    std::string last_formula_{"1d20"};
    int quick_count_{1};
    bool muted_{false};
    bool shake_to_roll_{true};
};

} // namespace model::dice
