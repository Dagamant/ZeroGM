/*
 * SPDX-License-Identifier: MIT
 */

#include "text_input.h"

#include "asset_manager.h"
#include "bindings.h"
#include "keys.h"
#include "theme.h"

namespace view::widgets {
namespace {
constexpr int32_t kSingleLineHeight = 26;
constexpr int32_t kLabelWidth = 84;
}

TextInput::TextInput(lv_obj_t* parent,
                     viewmodel::BaseViewModel& view_model,
                     app::AssetManager& assets,
                     bool multi_line)
    : BaseWidgets(parent), view_model_(view_model), assets_(assets), multi_line_(multi_line) {}

void TextInput::build() {
    if (core_obj_) {
        return;
    }
    core_obj_ = lv_obj_create(parent_);
    lv_obj_remove_style_all(core_obj_);
    lv_obj_set_size(core_obj_, LV_PCT(100), multi_line_ ? 72 : kSingleLineHeight);
    lv_obj_clear_flag(core_obj_, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_pad_hor(core_obj_, multi_line_ ? 0 : 6, 0);

    auto* text_font = assets_.load_standard_font(12, app::StandardFontWeight::Regular);

    label_ = lv_label_create(core_obj_);
    lv_obj_set_style_text_font(label_, text_font ? text_font : &lv_font_montserrat_12, 0);
    lv_obj_align(label_, LV_ALIGN_LEFT_MID, 0, 0);
    lv_label_set_text(label_, "");
    lv_obj_add_flag(label_, LV_OBJ_FLAG_HIDDEN);

    textarea_ = lv_textarea_create(core_obj_);
    // Keys come from handle_key(); keep LVGL's own keypad routing away.
    if (lv_obj_get_group(textarea_)) {
        lv_group_remove_obj(textarea_);
    }
    lv_textarea_set_one_line(textarea_, !multi_line_);
    lv_textarea_set_cursor_click_pos(textarea_, true);
    lv_obj_set_style_text_font(textarea_, text_font ? text_font : &lv_font_montserrat_12, 0);
    lv_obj_set_style_radius(textarea_, 4, 0);
    lv_obj_set_style_border_width(textarea_, 1, 0);
    lv_obj_set_style_pad_hor(textarea_, 6, 0);
    lv_obj_set_style_pad_ver(textarea_, multi_line_ ? 4 : 3, 0);
    lv_obj_set_style_bg_opa(textarea_, LV_OPA_COVER, 0);
    // Cursor: a thin bar in the primary colour, only while focused.
    lv_obj_set_style_border_side(textarea_, LV_BORDER_SIDE_LEFT, LV_PART_CURSOR);
    lv_obj_set_style_bg_opa(textarea_, LV_OPA_TRANSP, LV_PART_CURSOR);
    lv_obj_set_style_pad_left(textarea_, 0, LV_PART_CURSOR);
    lv_obj_set_size(textarea_, LV_PCT(100), LV_PCT(100));
    lv_obj_align(textarea_, LV_ALIGN_RIGHT_MID, 0, 0);
    lv_obj_set_scrollbar_mode(textarea_, multi_line_ ? LV_SCROLLBAR_MODE_AUTO : LV_SCROLLBAR_MODE_OFF);

    reactive::observe_obj(core_obj_, view_model_.dark_mode_subject(), theme_cb, this);
    apply_theme();
}

void TextInput::set_label(const std::string& label) {
    if (!core_obj_) {
        build();
    }
    lv_label_set_text(label_, label.c_str());
    if (label.empty() || multi_line_) {
        lv_obj_add_flag(label_, LV_OBJ_FLAG_HIDDEN);
        lv_obj_set_width(textarea_, LV_PCT(100));
    }
    else {
        lv_obj_remove_flag(label_, LV_OBJ_FLAG_HIDDEN);
        lv_obj_update_layout(core_obj_);
        lv_obj_set_width(textarea_, lv_obj_get_content_width(core_obj_) - kLabelWidth);
    }
}

void TextInput::set_text(const std::string& text) {
    if (!core_obj_) {
        build();
    }
    lv_textarea_set_text(textarea_, text.c_str());
    lv_textarea_set_cursor_pos(textarea_, LV_TEXTAREA_CURSOR_LAST);
}

std::string TextInput::text() const {
    return textarea_ ? std::string(lv_textarea_get_text(textarea_)) : std::string();
}

void TextInput::set_placeholder(const std::string& text) {
    if (!core_obj_) {
        build();
    }
    lv_textarea_set_placeholder_text(textarea_, text.c_str());
}

void TextInput::set_max_length(uint32_t max_length) {
    if (!core_obj_) {
        build();
    }
    lv_textarea_set_max_length(textarea_, max_length);
}

void TextInput::set_height(int32_t height) {
    if (!core_obj_) {
        build();
    }
    lv_obj_set_height(core_obj_, height);
}

void TextInput::set_focused(bool focused) {
    focused_ = focused;
    if (!textarea_) {
        return;
    }
    if (focused) {
        lv_obj_add_state(textarea_, LV_STATE_FOCUSED);
    }
    else {
        lv_obj_remove_state(textarea_, LV_STATE_FOCUSED);
    }
    apply_theme();
}

void TextInput::notify_change() {
    if (on_change_) {
        on_change_(text());
    }
}

bool TextInput::handle_key(uint32_t key) {
    if (!textarea_) {
        return false;
    }
    if (key == LV_KEY_ESC) {
        if (on_cancel_) {
            on_cancel_();
            return true;
        }
        return false;
    }
    if (keys::is_enter(key)) {
        if (multi_line_) {
            lv_textarea_add_char(textarea_, '\n');
            notify_change();
        }
        else if (on_submit_) {
            on_submit_(text());
        }
        return true;
    }
    if (key == LV_KEY_NEXT && multi_line_) {
        if (on_submit_) {
            on_submit_(text());
        }
        return true;
    }
    if (key == LV_KEY_BACKSPACE) {
        lv_textarea_delete_char(textarea_);
        notify_change();
        return true;
    }
    if (key == LV_KEY_DEL) {
        lv_textarea_delete_char_forward(textarea_);
        notify_change();
        return true;
    }
    if (key == LV_KEY_LEFT) {
        lv_textarea_cursor_left(textarea_);
        return true;
    }
    if (key == LV_KEY_RIGHT) {
        lv_textarea_cursor_right(textarea_);
        return true;
    }
    if (key == LV_KEY_HOME) {
        lv_textarea_set_cursor_pos(textarea_, 0);
        return true;
    }
    if (key == LV_KEY_END) {
        lv_textarea_set_cursor_pos(textarea_, LV_TEXTAREA_CURSOR_LAST);
        return true;
    }
    if (multi_line_ && key == LV_KEY_UP) {
        lv_textarea_cursor_up(textarea_);
        return true;
    }
    if (multi_line_ && key == LV_KEY_DOWN) {
        lv_textarea_cursor_down(textarea_);
        return true;
    }
    if (keys::is_text(key)) {
        lv_textarea_add_char(textarea_, key);
        notify_change();
        return true;
    }
    return false;
}

void TextInput::apply_theme() {
    if (!textarea_) {
        return;
    }
    const auto colors = view::palette(view_model_.is_dark_mode());
    lv_obj_set_style_text_color(label_, colors.text, 0);
    lv_obj_set_style_bg_color(textarea_, colors.background, 0);
    lv_obj_set_style_text_color(textarea_, colors.text, 0);
    lv_obj_set_style_border_color(textarea_, focused_ ? colors.primary : colors.border, 0);
    lv_obj_set_style_border_width(textarea_, focused_ ? 2 : 1, 0);
    lv_obj_set_style_text_color(textarea_, colors.text, LV_PART_TEXTAREA_PLACEHOLDER);
    lv_obj_set_style_text_opa(textarea_, LV_OPA_50, LV_PART_TEXTAREA_PLACEHOLDER);
    lv_obj_set_style_border_color(textarea_, colors.primary, LV_PART_CURSOR);
    lv_obj_set_style_border_width(textarea_, focused_ ? 2 : 0, LV_PART_CURSOR);
}

void TextInput::theme_cb(lv_observer_t* observer, lv_subject_t*) {
    auto* input = static_cast<TextInput*>(lv_observer_get_user_data(observer));
    if (input) {
        input->apply_theme();
    }
}

} // namespace view::widgets
