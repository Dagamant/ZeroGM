/*
 * SPDX-License-Identifier: MIT
 */

#include "option_picker.h"

#include "asset_manager.h"
#include "bindings.h"
#include "keys.h"
#include "theme.h"
#include "ui_const.h"

namespace view::widgets {

OptionPicker::OptionPicker(lv_obj_t* parent, viewmodel::BaseViewModel& view_model, app::AssetManager& assets)
    : BaseWidgets(parent), view_model_(view_model), assets_(assets) {}

void OptionPicker::build() {
    if (core_obj_) {
        return;
    }
    core_obj_ = lv_obj_create(parent_);
    lv_obj_remove_style_all(core_obj_);
    lv_obj_set_size(core_obj_, LV_PCT(100), 24);
    lv_obj_set_style_radius(core_obj_, 4, 0);
    lv_obj_set_style_pad_hor(core_obj_, 6, 0);
    lv_obj_clear_flag(core_obj_, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_flag(core_obj_, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(core_obj_, clicked_cb, LV_EVENT_CLICKED, this);

    auto* text_font = assets_.load_standard_font(12, app::StandardFontWeight::Regular);
    auto* value_font = assets_.load_standard_font(12);
    auto* icon_font = assets_.load_font("Phosphor-Fill.ttf", 12);

    label_ = lv_label_create(core_obj_);
    lv_obj_set_style_text_font(label_, text_font ? text_font : &lv_font_montserrat_12, 0);
    lv_obj_align(label_, LV_ALIGN_LEFT_MID, 0, 0);
    lv_label_set_text(label_, "");

    right_ = lv_label_create(core_obj_);
    lv_obj_set_style_text_font(right_, icon_font ? icon_font : &lv_font_montserrat_12, 0);
    lv_label_set_text(right_, icon_font ? ICON_CARET_RIGHT : ">");
    lv_obj_align(right_, LV_ALIGN_RIGHT_MID, 0, 0);

    value_ = lv_label_create(core_obj_);
    lv_obj_set_style_text_font(value_, value_font ? value_font : &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_align(value_, LV_TEXT_ALIGN_CENTER, 0);
    lv_label_set_long_mode(value_, LV_LABEL_LONG_DOT);
    lv_obj_set_width(value_, 130);
    lv_obj_align(value_, LV_ALIGN_RIGHT_MID, -16, 0);

    left_ = lv_label_create(core_obj_);
    lv_obj_set_style_text_font(left_, icon_font ? icon_font : &lv_font_montserrat_12, 0);
    lv_label_set_text(left_, icon_font ? ICON_CARET_LEFT : "<");
    lv_obj_align(left_, LV_ALIGN_RIGHT_MID, -150, 0);

    reactive::observe_obj(core_obj_, view_model_.dark_mode_subject(), theme_cb, this);
    refresh();
}

void OptionPicker::set_label(const std::string& label) {
    if (!core_obj_) {
        build();
    }
    lv_label_set_text(label_, label.c_str());
}

void OptionPicker::set_options(std::vector<std::string> options) {
    options_ = std::move(options);
    if (index_ >= options_.size()) {
        index_ = 0;
    }
    refresh();
}

void OptionPicker::set_index(std::size_t index) {
    if (options_.empty()) {
        index_ = 0;
    }
    else {
        index_ = index < options_.size() ? index : options_.size() - 1;
    }
    refresh();
}

std::string OptionPicker::value() const {
    return index_ < options_.size() ? options_[index_] : std::string();
}

void OptionPicker::set_focused(bool focused) {
    focused_ = focused;
    apply_theme();
}

void OptionPicker::step(int delta) {
    if (options_.empty()) {
        return;
    }
    const auto count = static_cast<int>(options_.size());
    const int next = ((static_cast<int>(index_) + delta) % count + count) % count;
    index_ = static_cast<std::size_t>(next);
    refresh();
    if (on_change_) {
        on_change_(index_, value());
    }
}

bool OptionPicker::handle_key(uint32_t key) {
    if (keys::is_left(key)) {
        step(-1);
        return true;
    }
    if (keys::is_right(key) || keys::is_enter(key)) {
        step(1);
        return true;
    }
    return false;
}

void OptionPicker::refresh() {
    if (!core_obj_) {
        return;
    }
    lv_label_set_text(value_, options_.empty() ? "-" : options_[index_].c_str());
    apply_theme();
}

void OptionPicker::apply_theme() {
    if (!core_obj_) {
        return;
    }
    const auto colors = view::palette(view_model_.is_dark_mode());
    lv_obj_set_style_bg_color(core_obj_, colors.primary, 0);
    lv_obj_set_style_bg_opa(core_obj_, focused_ ? LV_OPA_20 : LV_OPA_TRANSP, 0);
    lv_obj_set_style_border_side(core_obj_, LV_BORDER_SIDE_LEFT, 0);
    lv_obj_set_style_border_color(core_obj_, colors.primary, 0);
    lv_obj_set_style_border_width(core_obj_, focused_ ? 3 : 0, 0);
    lv_obj_set_style_text_color(label_, colors.text, 0);
    lv_obj_set_style_text_color(value_, focused_ ? colors.primary : colors.text, 0);
    const lv_opa_t arrow_opa = focused_ ? LV_OPA_COVER : LV_OPA_40;
    lv_obj_set_style_text_color(left_, colors.primary, 0);
    lv_obj_set_style_text_color(right_, colors.primary, 0);
    lv_obj_set_style_text_opa(left_, arrow_opa, 0);
    lv_obj_set_style_text_opa(right_, arrow_opa, 0);
}

void OptionPicker::theme_cb(lv_observer_t* observer, lv_subject_t*) {
    auto* picker = static_cast<OptionPicker*>(lv_observer_get_user_data(observer));
    if (picker) {
        picker->apply_theme();
    }
}

void OptionPicker::clicked_cb(lv_event_t* event) {
    auto* picker = static_cast<OptionPicker*>(lv_event_get_user_data(event));
    if (picker) {
        picker->step(1);
    }
}

} // namespace view::widgets
