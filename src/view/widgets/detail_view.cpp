/*
 * SPDX-License-Identifier: MIT
 */

#include "detail_view.h"

#include "asset_manager.h"
#include "bindings.h"
#include "keys.h"
#include "theme.h"

namespace view::widgets {
namespace {
constexpr int32_t kLineStep = 18;
}

DetailView::DetailView(lv_obj_t* parent, viewmodel::BaseViewModel& view_model, app::AssetManager& assets)
    : BaseWidgets(parent), view_model_(view_model), assets_(assets) {}

void DetailView::build() {
    if (core_obj_) {
        return;
    }
    core_obj_ = lv_obj_create(parent_);
    lv_obj_remove_style_all(core_obj_);
    lv_obj_set_size(core_obj_, LV_PCT(100), LV_PCT(100));
    lv_obj_set_flex_flow(core_obj_, LV_FLEX_FLOW_COLUMN);
    lv_obj_set_style_pad_hor(core_obj_, 10, 0);
    lv_obj_set_style_pad_ver(core_obj_, 6, 0);
    lv_obj_set_style_pad_row(core_obj_, 4, 0);
    lv_obj_set_scroll_dir(core_obj_, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(core_obj_, LV_SCROLLBAR_MODE_AUTO);

    title_ = lv_label_create(core_obj_);
    lv_obj_set_width(title_, LV_PCT(100));
    lv_label_set_long_mode(title_, LV_LABEL_LONG_WRAP);
    auto* title_font = assets_.load_standard_font(16);
    lv_obj_set_style_text_font(title_, title_font ? title_font : &lv_font_montserrat_16, 0);
    lv_label_set_text(title_, "");

    body_ = lv_label_create(core_obj_);
    lv_obj_set_width(body_, LV_PCT(100));
    lv_label_set_long_mode(body_, LV_LABEL_LONG_WRAP);
    auto* body_font = assets_.load_standard_font(12, app::StandardFontWeight::Regular);
    lv_obj_set_style_text_font(body_, body_font ? body_font : &lv_font_montserrat_12, 0);
    lv_obj_set_style_text_line_space(body_, 2, 0);
    lv_label_set_text(body_, "");

    reactive::observe_obj(core_obj_, view_model_.dark_mode_subject(), theme_cb, this);
    apply_theme();
}

void DetailView::set_title(const std::string& title) {
    if (!core_obj_) {
        build();
    }
    lv_label_set_text(title_, title.c_str());
    if (title.empty()) {
        lv_obj_add_flag(title_, LV_OBJ_FLAG_HIDDEN);
    }
    else {
        lv_obj_remove_flag(title_, LV_OBJ_FLAG_HIDDEN);
    }
}

void DetailView::set_body(const std::string& body) {
    if (!core_obj_) {
        build();
    }
    lv_label_set_text(body_, body.c_str());
    lv_obj_scroll_to_y(core_obj_, 0, LV_ANIM_OFF);
}

void DetailView::scroll_by(int32_t dy) {
    // Positive dy reveals content further down.
    lv_obj_scroll_by_bounded(core_obj_, 0, -dy, LV_ANIM_ON);
}

bool DetailView::handle_key(uint32_t key) {
    if (!core_obj_) {
        return false;
    }
    const int32_t page = lv_obj_get_content_height(core_obj_) - kLineStep;
    if (keys::is_up(key)) {
        scroll_by(-kLineStep);
        return true;
    }
    if (keys::is_down(key)) {
        scroll_by(kLineStep);
        return true;
    }
    if (keys::is_page_up(key)) {
        scroll_by(-page);
        return true;
    }
    if (keys::is_page_down(key)) {
        scroll_by(page);
        return true;
    }
    if (key == LV_KEY_HOME) {
        lv_obj_scroll_to_y(core_obj_, 0, LV_ANIM_ON);
        return true;
    }
    if (key == LV_KEY_END) {
        lv_obj_scroll_to_y(core_obj_, LV_COORD_MAX, LV_ANIM_ON);
        return true;
    }
    return false;
}

void DetailView::apply_theme() {
    const auto colors = view::palette(view_model_.is_dark_mode());
    lv_obj_set_style_text_color(title_, colors.primary, 0);
    lv_obj_set_style_text_color(body_, colors.text, 0);
}

void DetailView::theme_cb(lv_observer_t* observer, lv_subject_t*) {
    auto* view = static_cast<DetailView*>(lv_observer_get_user_data(observer));
    if (view) {
        view->apply_theme();
    }
}

} // namespace view::widgets
