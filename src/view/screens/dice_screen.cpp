/*
 * SPDX-License-Identifier: MIT
 */

#include "dice_screen.h"

#include "asset_manager.h"
#include "bindings.h"
#include "logger.h"
#include "theme.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <ctime>

namespace screen {
namespace {

using model::dice::DiceBook;
using model::dice::Die;
using model::dice::HistoryEntry;
using model::dice::RollResult;
using view::widgets::ToastTone;

constexpr const char* kStateName = "dice";
constexpr const char* kRollSound = "audio/click.wav";

// Layout of the 320 x 110 content area.
constexpr int32_t kPad = 4;
constexpr int32_t kFormulaHeight = 24;
constexpr int32_t kTrayY = 30;
constexpr int32_t kTrayWidth = 212;
constexpr int32_t kTrayHeight = 56;
constexpr int32_t kTileSize = 26;
constexpr int32_t kTileGap = 3;
constexpr int32_t kStatusY = 91;

// Animation timing (ms).
constexpr uint32_t kTickMs = 16;
constexpr uint32_t kFirstSettle = 380;
constexpr uint32_t kSettleStep = 35;
constexpr uint32_t kLastSettle = 820;

// Quick-roll keys 1..8.
constexpr std::array<int, 8> kQuickSides = {4, 6, 8, 10, 12, 20, 100, 0};  // 0 = Fudge

const lv_font_t* or_default(const lv_font_t* font, const lv_font_t* fallback) {
    return font ? font : fallback;
}

std::int64_t now_seconds() {
    return static_cast<std::int64_t>(std::time(nullptr));
}

std::string clock_text(std::int64_t seconds) {
    if (seconds <= 0) {
        return {};
    }
    const std::time_t t = static_cast<std::time_t>(seconds);
    const std::tm* local = std::localtime(&t);
    if (!local) {
        return {};
    }
    char text[8];
    std::strftime(text, sizeof(text), "%H:%M", local);
    return text;
}

int random_face(const Die& die, services::Random& random) {
    return die.fudge ? random.range(-1, 1) : random.roll(die.sides);
}

std::string face_text(const Die& die, int value) {
    Die copy = die;
    copy.value = value;
    return copy.face();
}

void anim_scale_cb(void* obj, int32_t value) {
    lv_obj_set_style_transform_scale(static_cast<lv_obj_t*>(obj), value, 0);
}

void pop(lv_obj_t* obj, int32_t from, uint32_t time_ms, lv_anim_path_cb_t path) {
    lv_obj_set_style_transform_pivot_x(obj, LV_PCT(50), 0);
    lv_obj_set_style_transform_pivot_y(obj, LV_PCT(50), 0);
    lv_anim_t anim;
    lv_anim_init(&anim);
    lv_anim_set_var(&anim, obj);
    lv_anim_set_exec_cb(&anim, anim_scale_cb);
    lv_anim_set_values(&anim, from, LV_SCALE_NONE);
    lv_anim_set_duration(&anim, time_ms);
    lv_anim_set_path_cb(&anim, path);
    lv_anim_start(&anim);
}

} // namespace

DiceScreen::DiceScreen(viewmodel::BaseViewModel& view_model,
                       app::AssetManager& assets,
                       services::Services& services)
    : BaseScreen(view_model, assets, services) {
    std::string error;
    const auto state = this->services().store.load(kStateName, &error);
    if (!error.empty()) {
        LOG_WARN("dice: {}", error);
    }
    book_ = state ? DiceBook::from_json(*state) : DiceBook::with_defaults();
    init();

    if (motion_.available()) {
        LOG_INFO("dice: accelerometer at {}", motion_.device().string());
        motion_timer_ = lv_timer_create(motion_timer_cb, 40, this);
    }
}

DiceScreen::~DiceScreen() {
    for (auto** timer : {&anim_timer_, &motion_timer_, &defer_timer_}) {
        if (*timer) {
            lv_timer_delete(*timer);
            *timer = nullptr;
        }
    }
}

// ---------------------------------------------------------------------------
// Building

void DiceScreen::build_content(lv_obj_t* content) {
    tile_font_ = or_default(assets().load_standard_font(14), &lv_font_montserrat_14);
    tile_font_small_ = or_default(assets().load_standard_font(11), &lv_font_montserrat_10);

    roller_ = lv_obj_create(content);
    lv_obj_remove_style_all(roller_);
    lv_obj_set_size(roller_, LV_PCT(100), LV_PCT(100));
    lv_obj_clear_flag(roller_, LV_OBJ_FLAG_SCROLLABLE);
    build_roller(roller_);

    list_ = std::make_unique<view::widgets::ListView>(content, view_model(), assets());
    list_->build();
    lv_obj_add_flag(list_->root(), LV_OBJ_FLAG_HIDDEN);

    auto* screen_root = lv_obj_get_screen(content);
    prompt_ = std::make_unique<view::widgets::TextPrompt>(screen_root, view_model(), assets());
    prompt_->build();
    toast_ = std::make_unique<view::widgets::Toast>(screen_root, view_model(), assets());
    toast_->build();

    reactive::observe_obj(roller_, view_model().dark_mode_subject(), theme_cb, this);
    apply_theme();
    update_status();
}

void DiceScreen::build_roller(lv_obj_t* parent) {
    formula_ = std::make_unique<view::widgets::TextInput>(parent, view_model(), assets());
    formula_->build();
    formula_->set_label("");
    formula_->set_placeholder("Type a formula, e.g. 2d6+3");
    formula_->set_max_length(80);
    formula_->set_text(book_.last_formula());
    lv_obj_set_width(formula_->root(), view::kScreenWidth - 2 * kPad);
    formula_->set_height(kFormulaHeight);
    lv_obj_align(formula_->root(), LV_ALIGN_TOP_LEFT, kPad, 2);
    formula_->set_on_submit([this](const std::string&) { end_edit(true); });
    formula_->set_on_cancel([this]() { end_edit(false); });
    formula_->set_on_change([this](const std::string& text) {
        const auto parsed = model::dice::parse(text);
        if (parsed.ok()) {
            set_status("ENTER rolls " + parsed.formula->to_string());
        } else {
            set_status(parsed.error, true);
        }
    });

    tray_ = lv_obj_create(parent);
    lv_obj_remove_style_all(tray_);
    lv_obj_set_pos(tray_, kPad, kTrayY);
    lv_obj_set_size(tray_, kTrayWidth, kTrayHeight);
    lv_obj_clear_flag(tray_, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_flex_flow(tray_, LV_FLEX_FLOW_ROW_WRAP);
    lv_obj_set_flex_align(tray_, LV_FLEX_ALIGN_START, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_START);
    lv_obj_set_style_pad_column(tray_, kTileGap, 0);
    lv_obj_set_style_pad_row(tray_, kTileGap, 0);
    lv_obj_set_style_pad_top(tray_, 1, 0);
    // Tumbling tiles may rotate past the tray edge.
    lv_obj_add_flag(tray_, LV_OBJ_FLAG_OVERFLOW_VISIBLE);

    for (auto& tile : tiles_) {
        tile.obj = lv_obj_create(tray_);
        lv_obj_remove_style_all(tile.obj);
        lv_obj_set_size(tile.obj, kTileSize, kTileSize);
        lv_obj_clear_flag(tile.obj, LV_OBJ_FLAG_SCROLLABLE);
        lv_obj_set_style_radius(tile.obj, 5, 0);
        lv_obj_set_style_bg_opa(tile.obj, LV_OPA_COVER, 0);
        lv_obj_set_style_border_width(tile.obj, 1, 0);
        lv_obj_set_style_transform_pivot_x(tile.obj, kTileSize / 2, 0);
        lv_obj_set_style_transform_pivot_y(tile.obj, kTileSize / 2, 0);
        tile.label = lv_label_create(tile.obj);
        lv_obj_center(tile.label);
        lv_obj_add_flag(tile.obj, LV_OBJ_FLAG_HIDDEN);
    }

    total_box_ = lv_obj_create(parent);
    lv_obj_remove_style_all(total_box_);
    const int32_t box_x = kPad + kTrayWidth + 4;
    lv_obj_set_pos(total_box_, box_x, kTrayY);
    lv_obj_set_size(total_box_, view::kScreenWidth - box_x - kPad, kTrayHeight);
    lv_obj_clear_flag(total_box_, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_radius(total_box_, 6, 0);
    lv_obj_set_style_bg_opa(total_box_, LV_OPA_COVER, 0);
    lv_obj_set_style_border_width(total_box_, 1, 0);

    caption_ = lv_label_create(total_box_);
    lv_obj_set_width(caption_, LV_PCT(100));
    lv_label_set_long_mode(caption_, LV_LABEL_LONG_DOT);
    lv_obj_set_style_text_align(caption_, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_set_style_text_font(caption_, or_default(assets().load_standard_font(11), &lv_font_montserrat_10), 0);
    lv_obj_align(caption_, LV_ALIGN_TOP_MID, 0, 3);
    lv_label_set_text(caption_, "READY");

    total_ = lv_label_create(total_box_);
    lv_obj_set_style_text_font(total_, or_default(assets().load_standard_font(32), &lv_font_montserrat_28), 0);
    lv_obj_align(total_, LV_ALIGN_CENTER, 0, 6);
    lv_label_set_text(total_, "-");

    status_ = lv_label_create(parent);
    lv_obj_set_pos(status_, kPad, kStatusY);
    lv_obj_set_size(status_, 252, 16);
    lv_label_set_long_mode(status_, LV_LABEL_LONG_SCROLL_CIRCULAR);
    lv_obj_set_style_text_font(status_, or_default(assets().load_standard_font(12, app::StandardFontWeight::Regular),
                                                   &lv_font_montserrat_12), 0);

    count_ = lv_label_create(parent);
    lv_obj_set_size(count_, 56, 16);
    lv_obj_set_pos(count_, view::kScreenWidth - kPad - 56, kStatusY);
    lv_obj_set_style_text_align(count_, LV_TEXT_ALIGN_RIGHT, 0);
    lv_obj_set_style_text_font(count_, or_default(assets().load_standard_font(12), &lv_font_montserrat_12), 0);
}

// ---------------------------------------------------------------------------
// Rolling

std::string DiceScreen::current_formula() const {
    return formula_ ? formula_->text() : std::string();
}

bool DiceScreen::roll(const std::string& formula, const std::string& label) {
    const auto parsed = model::dice::parse(formula);
    if (!parsed.ok()) {
        set_status(parsed.error, true);
        return false;
    }
    if (animating()) {
        finish_animation();
    }

    const std::string canonical = parsed.formula->to_string();
    result_ = model::dice::roll(*parsed.formula, services().random);
    result_label_ = label;

    // Show the formula the way it was typed when it came from the input,
    // otherwise the canonical form.
    if (formula_ && formula_->text() != formula) {
        formula_->set_text(formula);
    }
    book_.set_last_formula(formula);
    book_.add(HistoryEntry::from_roll(*result_, label, now_seconds()));
    save();

    start_animation();
    return true;
}

void DiceScreen::quick_roll(int sides) {
    const std::string formula = sides == 0 ? std::to_string(book_.quick_count()) + "dF"
                                           : model::dice::quick_formula(book_.quick_count(), sides);
    roll(formula);
}

void DiceScreen::start_animation() {
    // Assign dice to tiles; the last tile becomes "+N" when they do not fit.
    std::vector<const Die*> dice;
    for (const auto& term : result_->terms) {
        for (const auto& die : term.dice) {
            dice.push_back(&die);
        }
    }
    const bool overflow = dice.size() > kMaxTiles;
    tile_count_ = std::min(dice.size(), kMaxTiles);
    const uint32_t settle_span = tile_count_ > 1 ? (kLastSettle - kFirstSettle) / static_cast<uint32_t>(tile_count_ - 1) : 0;
    const uint32_t step = std::min(kSettleStep, settle_span);

    for (std::size_t i = 0; i < tiles_.size(); ++i) {
        auto& tile = tiles_[i];
        lv_anim_delete(tile.obj, nullptr);
        if (i >= tile_count_) {
            tile.die = nullptr;
            lv_obj_add_flag(tile.obj, LV_OBJ_FLAG_HIDDEN);
            continue;
        }
        lv_obj_remove_flag(tile.obj, LV_OBJ_FLAG_HIDDEN);
        const bool last_overflow = overflow && i == tile_count_ - 1;
        tile.die = last_overflow ? nullptr : dice[i];
        tile.overflow = last_overflow ? static_cast<int>(dice.size() - (kMaxTiles - 1)) : 0;
        tile.settled = false;
        tile.settle_at = kFirstSettle + static_cast<uint32_t>(i) * step;
        tile.next_face_at = 0;
        lv_obj_set_style_transform_scale(tile.obj, LV_SCALE_NONE, 0);
    }

    lv_label_set_text(caption_, result_label_.empty() ? "ROLLING" : result_label_.c_str());
    lv_label_set_text(total_, "?");
    lv_anim_delete(total_, nullptr);
    lv_obj_set_style_transform_scale(total_, LV_SCALE_NONE, 0);
    set_status(result_->formula);

    if (tile_count_ == 0) {
        // Only constants, e.g. "5": nothing to tumble.
        show_total(true);
        return;
    }
    anim_start_ = lv_tick_get();
    if (!anim_timer_) {
        anim_timer_ = lv_timer_create(anim_timer_cb, kTickMs, this);
    }
    apply_theme();  // after the timer exists, so the total shows as rolling
    tick_animation();
}

void DiceScreen::tick_animation() {
    const uint32_t elapsed = lv_tick_elaps(anim_start_);
    auto& random = services().random;
    bool all_settled = true;

    for (std::size_t i = 0; i < tile_count_; ++i) {
        auto& tile = tiles_[i];
        if (tile.settled) {
            continue;
        }
        if (elapsed >= tile.settle_at) {
            settle_tile(tile, true);
            continue;
        }
        all_settled = false;
        // Ease out: faces change quickly at first, then slow down.
        const float progress = static_cast<float>(elapsed) / static_cast<float>(tile.settle_at);
        const float calm = 1.0f - progress;
        if (elapsed >= tile.next_face_at) {
            if (tile.die) {
                lv_label_set_text(tile.label, face_text(*tile.die, random_face(*tile.die, random)).c_str());
            } else {
                lv_label_set_text(tile.label, "?");
            }
            tile.next_face_at = elapsed + 35 + static_cast<uint32_t>(200.0f * progress * progress);
            const int32_t wobble = static_cast<int32_t>(7.0f * calm);
            const int32_t spin = static_cast<int32_t>(300.0f * calm);
            lv_obj_set_style_translate_y(tile.obj, wobble > 0 ? random.range(-wobble, wobble) : 0, 0);
            lv_obj_set_style_transform_rotation(tile.obj, spin > 0 ? random.range(-spin, spin) : 0, 0);
        }
    }

    if (all_settled) {
        if (anim_timer_) {
            lv_timer_delete(anim_timer_);
            anim_timer_ = nullptr;
        }
        show_total(true);
    }
}

void DiceScreen::settle_tile(Tile& tile, bool animate) {
    tile.settled = true;
    lv_obj_set_style_translate_y(tile.obj, 0, 0);
    lv_obj_set_style_transform_rotation(tile.obj, 0, 0);
    if (tile.die) {
        lv_label_set_text(tile.label, tile.die->face().c_str());
    } else {
        lv_label_set_text_fmt(tile.label, "+%d", tile.overflow);
    }
    style_tile(tile);
    if (animate) {
        pop(tile.obj, 330, 160, lv_anim_path_ease_out);
    }
}

void DiceScreen::finish_animation() {
    if (!animating()) {
        return;
    }
    lv_timer_delete(anim_timer_);
    anim_timer_ = nullptr;
    for (std::size_t i = 0; i < tile_count_; ++i) {
        if (!tiles_[i].settled) {
            settle_tile(tiles_[i], false);
        }
    }
    show_total(false);
}

void DiceScreen::show_total(bool animate) {
    if (!result_) {
        return;
    }
    lv_label_set_text_fmt(total_, "%d", result_->total);

    bool counts_successes = false;
    for (const auto& term : result_->terms) {
        counts_successes = counts_successes || term.counts_successes;
    }

    std::string caption = result_label_;
    if (caption.empty()) {
        // A single d20 gets the classic call-out.
        const auto& terms = result_->terms;
        const bool single_d20 = !terms.empty() && terms[0].is_dice && terms[0].dice.size() <= 2 &&
                                !terms[0].dice.empty() && terms[0].dice[0].sides == 20 && !terms[0].dice[0].fudge;
        if (single_d20 && result_->any_natural_max()) {
            caption = "NATURAL 20";
        } else if (single_d20 && result_->any_natural_min()) {
            caption = "NATURAL 1";
        } else if (counts_successes) {
            caption = result_->total == 1 ? "HIT" : "HITS";
        } else {
            caption = "TOTAL";
        }
    }
    lv_label_set_text(caption_, caption.c_str());
    set_status(result_->breakdown());
    apply_theme();
    if (animate) {
        pop(total_, 520, 320, lv_anim_path_overshoot);
    }
    play_sound();
}

// ---------------------------------------------------------------------------
// Modes

void DiceScreen::set_mode(Mode mode) {
    mode_ = mode;
    const bool list_mode = mode == Mode::History || mode == Mode::Presets;
    if (list_mode) {
        lv_obj_add_flag(roller_, LV_OBJ_FLAG_HIDDEN);
        lv_obj_remove_flag(list_->root(), LV_OBJ_FLAG_HIDDEN);
        if (mode == Mode::History) {
            refresh_history();
            list_->set_selected(0);
        } else {
            refresh_presets();
        }
    } else {
        lv_obj_add_flag(list_->root(), LV_OBJ_FLAG_HIDDEN);
        lv_obj_remove_flag(roller_, LV_OBJ_FLAG_HIDDEN);
    }
    formula_->set_focused(mode == Mode::Editing);
    pending_confirm_.clear();
    refresh_hints();
}

void DiceScreen::begin_edit() {
    finish_animation();
    edit_backup_ = current_formula();
    set_mode(Mode::Editing);
    formula_->set_text(edit_backup_);
    set_status("Type a formula: 2d6+3, 4d6kh3, d6!, 4dF, d%");
}

void DiceScreen::end_edit(bool roll_it) {
    if (roll_it) {
        const auto text = current_formula();
        const auto parsed = model::dice::parse(text);
        if (!parsed.ok()) {
            set_status(parsed.error, true);
            return;  // stay in the editor
        }
        set_mode(Mode::Roller);
        roll(text);
        return;
    }
    formula_->set_text(edit_backup_);
    set_mode(Mode::Roller);
    update_status();
}

void DiceScreen::refresh_history() {
    std::vector<view::widgets::ListItem> items;
    for (const auto& entry : book_.history()) {
        view::widgets::ListItem item;
        item.title = std::to_string(entry.total) + "   " +
                     (entry.label.empty() ? entry.formula : entry.label + "  (" + entry.formula + ")");
        item.subtitle = entry.breakdown;
        if (entry.natural_max && !entry.natural_min) {
            item.badge = "MAX";
        } else if (entry.natural_min && !entry.natural_max) {
            item.badge = "MIN";
        } else {
            item.badge = clock_text(entry.time);
        }
        items.push_back(std::move(item));
    }
    list_->set_empty_text("No rolls yet");
    list_->set_items(std::move(items));
    list_->set_on_activate([this](std::size_t index) {
        if (index < book_.history().size()) {
            const auto entry = book_.history()[index];
            set_mode(Mode::Roller);
            roll(entry.formula, entry.label);
        }
    });
}

void DiceScreen::refresh_presets() {
    std::vector<view::widgets::ListItem> items;
    for (const auto& preset : book_.presets()) {
        view::widgets::ListItem item;
        item.title = preset.name;
        item.subtitle = preset.formula;
        items.push_back(std::move(item));
    }
    list_->set_empty_text("No presets. Press N to add one");
    list_->set_items(std::move(items));
    list_->set_on_activate([this](std::size_t index) {
        if (index < book_.presets().size()) {
            const auto preset = book_.presets()[index];
            set_mode(Mode::Roller);
            roll(preset.formula, preset.name);
        }
    });
}

void DiceScreen::new_preset(const std::string& formula) {
    if (book_.presets().size() >= DiceBook::kMaxPresets) {
        message("Preset list is full", ToastTone::Warning);
        return;
    }
    view::widgets::TextPromptOptions name_options;
    name_options.title = "Preset name";
    name_options.placeholder = formula.empty() ? "e.g. Fireball" : formula;
    name_options.max_length = 32;
    prompt_->open(name_options, [this, formula](const std::string& typed_name) {
        defer([this, formula, typed_name]() {
            view::widgets::TextPromptOptions formula_options;
            formula_options.title = "Formula for " + (typed_name.empty() ? std::string("preset") : typed_name);
            formula_options.text = formula;
            formula_options.placeholder = "e.g. 8d6";
            formula_options.max_length = 80;
            prompt_->open(formula_options, [this, typed_name](const std::string& typed_formula) {
                const auto parsed = model::dice::parse(typed_formula);
                if (!parsed.ok()) {
                    message(parsed.error, ToastTone::Error);
                    return;
                }
                const std::string name = typed_name.empty() ? typed_formula : typed_name;
                if (book_.add_preset({name, typed_formula})) {
                    save();
                    if (mode_ == Mode::Presets) {
                        refresh_presets();
                        list_->set_selected(book_.presets().size() - 1);
                    }
                    message("Saved preset " + name, ToastTone::Success);
                }
            });
        });
    });
}

void DiceScreen::edit_preset_formula(std::size_t index) {
    if (index >= book_.presets().size()) {
        return;
    }
    view::widgets::TextPromptOptions options;
    options.title = "Formula for " + book_.presets()[index].name;
    options.text = book_.presets()[index].formula;
    options.max_length = 80;
    prompt_->open(options, [this, index](const std::string& text) {
        const auto parsed = model::dice::parse(text);
        if (!parsed.ok()) {
            message(parsed.error, ToastTone::Error);
            return;
        }
        auto preset = book_.presets()[index];
        preset.formula = text;
        book_.update_preset(index, preset);
        save();
        refresh_presets();
        list_->set_selected(index);
    });
}

void DiceScreen::rename_preset(std::size_t index) {
    if (index >= book_.presets().size()) {
        return;
    }
    view::widgets::TextPromptOptions options;
    options.title = "Rename preset";
    options.text = book_.presets()[index].name;
    options.max_length = 32;
    prompt_->open(options, [this, index](const std::string& text) {
        if (text.empty()) {
            return;
        }
        auto preset = book_.presets()[index];
        preset.name = text;
        book_.update_preset(index, preset);
        save();
        refresh_presets();
        list_->set_selected(index);
    });
}

bool DiceScreen::confirm(const char* what) {
    const uint32_t now = lv_tick_get();
    if (pending_confirm_ == what && lv_tick_elaps(pending_confirm_at_) < 3000) {
        pending_confirm_.clear();
        return true;
    }
    pending_confirm_ = what;
    pending_confirm_at_ = now;
    message(std::string("Press again to ") + what, ToastTone::Warning);
    return false;
}

void DiceScreen::defer(std::function<void()> action) {
    deferred_ = std::move(action);
    if (!defer_timer_) {
        defer_timer_ = lv_timer_create(defer_timer_cb, 0, this);
        lv_timer_set_repeat_count(defer_timer_, 1);
    }
}

// ---------------------------------------------------------------------------
// Keys

bool DiceScreen::text_entry_active() const {
    return mode_ == Mode::Editing || (prompt_ && prompt_->is_open());
}

bool DiceScreen::handle_key(uint32_t key, bool long_pressed) {
    if (long_pressed) {
        return false;
    }
    if (prompt_ && prompt_->is_open()) {
        return prompt_->handle_key(key);
    }

    if (mode_ == Mode::Editing) {
        formula_->handle_key(key);
        return true;  // the editor owns every key, ESC cancels it
    }

    const bool lower_ascii = key < 128;
    const char c = lower_ascii ? static_cast<char>(std::tolower(static_cast<int>(key))) : '\0';

    if (mode_ == Mode::History || mode_ == Mode::Presets) {
        if (key == LV_KEY_ESC) {
            set_mode(Mode::Roller);
            return true;
        }
        if (list_->handle_key(key)) {
            return true;
        }
        if (mode_ == Mode::History) {
            if (key == LV_KEY_BACKSPACE || key == LV_KEY_DEL) {
                if (!book_.history().empty() && confirm("clear history")) {
                    book_.clear_history();
                    save();
                    refresh_history();
                    message("History cleared");
                }
                return true;
            }
            if (c == 'p') {
                set_mode(Mode::Presets);
                return true;
            }
            return c == 'h';
        }
        // Presets
        const std::size_t index = list_->selected();
        const bool has_preset = index < book_.presets().size();
        switch (c) {
            case 'n':
                new_preset(current_formula());
                return true;
            case 'e':
                edit_preset_formula(index);
                return true;
            case 'r':
                rename_preset(index);
                return true;
            case ',':
            case '<':
            case '.':
            case '>': {
                if (has_preset) {
                    const auto moved = book_.move_preset(index, (c == ',' || c == '<') ? -1 : 1);
                    save();
                    refresh_presets();
                    list_->set_selected(moved);
                }
                return true;
            }
            case 'h':
                set_mode(Mode::History);
                return true;
            case 'p':
                return true;
            default:
                break;
        }
        if ((key == LV_KEY_BACKSPACE || key == LV_KEY_DEL) && has_preset) {
            if (confirm("delete preset")) {
                const auto name = book_.presets()[index].name;
                book_.remove_preset(index);
                save();
                refresh_presets();
                message("Deleted " + name);
            }
            return true;
        }
        return false;
    }

    // Roller: any key ends a running animation first.
    if (animating()) {
        finish_animation();
        if (view::keys::is_enter(key) || key == ' ') {
            return true;
        }
    }

    if (c >= '1' && c <= '8') {
        quick_roll(kQuickSides[static_cast<std::size_t>(c - '1')]);
        return true;
    }
    if (c == '-' || c == '_' || view::keys::is_left(key)) {
        book_.set_quick_count(book_.quick_count() - 1);
        save();
        update_status();
        return true;
    }
    if (c == '=' || c == '+' || view::keys::is_right(key)) {
        book_.set_quick_count(book_.quick_count() + 1);
        save();
        update_status();
        return true;
    }
    if (c == '0') {
        book_.set_quick_count(1);
        save();
        update_status();
        return true;
    }
    if (view::keys::is_enter(key) || c == ' ' || c == 'r') {
        roll(current_formula());
        return true;
    }
    switch (c) {
        case 'a':
            roll(model::dice::with_advantage(current_formula(), true), "ADVANTAGE");
            return true;
        case 'd':
            roll(model::dice::with_advantage(current_formula(), false), "DISADVANTAGE");
            return true;
        case 'e':
            begin_edit();
            return true;
        case 'h':
            finish_animation();
            set_mode(Mode::History);
            return true;
        case 'p':
            finish_animation();
            set_mode(Mode::Presets);
            return true;
        case 's':
            new_preset(current_formula());
            return true;
        case 'm':
            book_.set_muted(!book_.muted());
            save();
            update_status();
            message(book_.muted() ? "Sound off" : "Sound on");
            return true;
        case 'k':
            if (!motion_.available()) {
                message("No motion sensor found", ToastTone::Warning);
                return true;
            }
            book_.set_shake_to_roll(!book_.shake_to_roll());
            save();
            message(book_.shake_to_roll() ? "Shake to roll on" : "Shake to roll off");
            return true;
        default:
            break;
    }
    if (key == LV_KEY_NEXT) {  // Tab
        begin_edit();
        return true;
    }
    return false;
}

view::KeyHints DiceScreen::hints() const {
    switch (mode_) {
        case Mode::Editing:
            return {{"ENT", "Roll"}, {"ESC", "Cancel"}, {"FN+Z/C", "Move"}};
        case Mode::History:
            return {{"ENT", "Reroll"}, {"BKSP", "Clear"}, {"P", "Presets"}, {"ESC", "Back"}};
        case Mode::Presets:
            return {{"ENT", "Roll"}, {"N", "New"}, {"E/R", "Edit/Name"}, {"ESC", "Back"}};
        case Mode::Roller:
            break;
    }
    return {{"1-8", "Quick"}, {"ENT", "Roll"}, {"E", "Edit"}, {"H/P", "Hist/Saved"}};
}

view::KeyHints DiceScreen::help() const {
    switch (mode_) {
        case Mode::Editing:
            return {
                {"ENTER", "Roll the formula"},
                {"ESC", "Cancel editing"},
                {"FN + Z / C", "Move the cursor"},
                {"2d6+3  4d6kh3", "Keep highest / lowest: kh kl"},
                {"d6!  6d10>=8", "Explode, count hits, r1 reroll"},
            };
        case Mode::History:
            return {
                {"F / X", "Scroll the history"},
                {"ENTER", "Roll that formula again"},
                {"BKSP twice", "Clear the history"},
                {"P", "Presets"},
                {"ESC", "Back to the roller"},
            };
        case Mode::Presets:
            return {
                {"ENTER", "Roll the preset"},
                {"N", "New preset from the formula"},
                {"E / R", "Edit formula / rename"},
                {", / .", "Move up / down"},
                {"BKSP twice", "Delete the preset"},
            };
        case Mode::Roller:
            break;
    }
    return {
        {"1 - 8", "d4 d6 d8 d10 d12 d20 d100 dF"},
        {"Z / C  - / =", "Dice count for 1-8 (0 resets)"},
        {"A / D", "Advantage / disadvantage"},
        {"E  ENTER", "Type a formula / roll again"},
        {"H P S M", "History, presets, save, sound"},
    };
}

// ---------------------------------------------------------------------------
// Display

void DiceScreen::set_status(const std::string& text, bool error) {
    status_error_ = error;
    lv_label_set_text(status_, text.c_str());
    const auto colors = view::palette(view_model().is_dark_mode());
    lv_obj_set_style_text_color(status_, error ? colors.error : colors.text, 0);
}

void DiceScreen::update_status() {
    std::string count = "x" + std::to_string(book_.quick_count());
    if (book_.muted()) {
        count = "mute " + count;
    }
    lv_label_set_text(count_, count.c_str());
    if (mode_ == Mode::Roller && !result_) {
        set_status("1-8 quick roll, E to type a formula");
    }
}

void DiceScreen::style_tile(Tile& tile) {
    const auto colors = view::palette(view_model().is_dark_mode());
    lv_color_t bg = colors.button;
    lv_color_t border = colors.border;
    lv_color_t text = colors.text;
    lv_opa_t opa = LV_OPA_COVER;
    int32_t border_width = 1;
    const lv_font_t* font = tile_font_;

    if (!tile.settled) {
        border = colors.primary;
    } else if (!tile.die) {
        bg = colors.surface;
        text = colors.text_disabled;
        border_width = 0;
        font = tile_font_small_;
    } else {
        const Die& die = *tile.die;
        if (!die.kept) {
            bg = colors.surface;
            text = colors.text_disabled;
            border = colors.text_disabled;
            opa = LV_OPA_60;
        } else if (die.success) {
            bg = colors.primary;
            text = colors.background;
            border = colors.primary;
        } else if (die.notable() && die.is_max()) {
            bg = colors.success;
            text = colors.background;
            border = colors.success;
        } else if (die.notable() && die.is_min()) {
            bg = colors.error;
            text = colors.background;
            border = colors.error;
        }
        if (die.bonus) {
            border = colors.warning;
            border_width = 2;
        }
        if (die.rerolled_from && die.kept) {
            border = colors.info;
            border_width = 2;
        }
        if (die.face().size() >= 3) {
            font = tile_font_small_;
        }
    }
    lv_obj_set_style_bg_color(tile.obj, bg, 0);
    lv_obj_set_style_border_color(tile.obj, border, 0);
    lv_obj_set_style_border_width(tile.obj, border_width, 0);
    lv_obj_set_style_opa(tile.obj, opa, 0);
    lv_obj_set_style_text_color(tile.label, text, 0);
    lv_obj_set_style_text_font(tile.label, font, 0);
}

void DiceScreen::apply_theme() {
    const auto colors = view::palette(view_model().is_dark_mode());
    for (std::size_t i = 0; i < tile_count_; ++i) {
        style_tile(tiles_[i]);
    }
    lv_obj_set_style_bg_color(total_box_, colors.button, 0);
    lv_obj_set_style_border_color(total_box_, colors.border, 0);
    lv_obj_set_style_text_color(caption_, colors.text_disabled, 0);

    lv_color_t total_color = colors.text;
    if (result_ && !animating()) {
        const bool max = result_->any_natural_max();
        const bool min = result_->any_natural_min();
        if (max && !min) {
            total_color = colors.success;
        } else if (min && !max) {
            total_color = colors.error;
        }
        if (max != min) {
            lv_obj_set_style_text_color(caption_, total_color, 0);
        }
    }
    lv_obj_set_style_text_color(total_, total_color, 0);
    lv_obj_set_style_text_color(status_, status_error_ ? colors.error : colors.text, 0);
    lv_obj_set_style_text_color(count_, colors.text_disabled, 0);
}

void DiceScreen::message(const std::string& text, ToastTone tone) {
    if (toast_) {
        toast_->show(text, tone, 1800);
    }
}

void DiceScreen::save() {
    if (auto result = services().store.save(kStateName, book_.to_json()); !result) {
        LOG_WARN("dice: save failed: {}", result.error);
    }
}

void DiceScreen::play_sound() {
    if (!book_.muted()) {
        services().sound.play(assets().resolve(kRollSound));
    }
}

void DiceScreen::poll_motion() {
    if (!book_.shake_to_roll() || mode_ != Mode::Roller || (prompt_ && prompt_->is_open())) {
        return;
    }
    const auto sample = motion_.read();
    if (!sample) {
        return;
    }
    if (shake_.add(sample->x, sample->y, sample->z, static_cast<std::int64_t>(lv_tick_get())) && !animating()) {
        roll(current_formula());
    }
}

// ---------------------------------------------------------------------------
// Callbacks

void DiceScreen::anim_timer_cb(lv_timer_t* timer) {
    auto* screen = static_cast<DiceScreen*>(lv_timer_get_user_data(timer));
    if (screen) {
        screen->tick_animation();
    }
}

void DiceScreen::motion_timer_cb(lv_timer_t* timer) {
    auto* screen = static_cast<DiceScreen*>(lv_timer_get_user_data(timer));
    if (screen) {
        screen->poll_motion();
    }
}

void DiceScreen::defer_timer_cb(lv_timer_t* timer) {
    auto* screen = static_cast<DiceScreen*>(lv_timer_get_user_data(timer));
    if (!screen) {
        return;
    }
    // A repeat-count-1 timer deletes itself after this call.
    screen->defer_timer_ = nullptr;
    auto action = std::move(screen->deferred_);
    screen->deferred_ = nullptr;
    if (action) {
        action();
    }
}

void DiceScreen::theme_cb(lv_observer_t* observer, lv_subject_t*) {
    auto* screen = static_cast<DiceScreen*>(lv_observer_get_user_data(observer));
    if (screen) {
        screen->apply_theme();
    }
}

} // namespace screen
