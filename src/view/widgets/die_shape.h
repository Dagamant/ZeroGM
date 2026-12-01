/*
 * SPDX-License-Identifier: MIT
 *
 * One die drawn as its real outline: d4 triangle, d6 square, d8 diamond,
 * d10 / d100 kite, d12 pentagon, d20 hexagon with a facet triangle, dF square,
 * other sizes as a round die. The outline can be rotated while the number
 * stays upright. Drawn with LVGL draw calls, so no image assets are needed.
 */

#pragma once

#include "base_widget.h"

#include <string>
#include <vector>

namespace view::widgets {

enum class DieKind { D4, D6, D8, D10, D12, D20, Fudge, Round };

DieKind die_kind(int sides, bool fudge);

class DieShape : public BaseWidgets {
public:
    DieShape(lv_obj_t* parent, int32_t size);

    void build() override;

    void set_kind(DieKind kind);
    DieKind kind() const { return kind_; }

    // Rotation of the outline in degrees.
    void set_angle(float degrees);
    float angle() const { return angle_; }

    void set_text(const std::string& text);
    void set_font(const lv_font_t* font);
    void set_colors(lv_color_t fill, lv_color_t outline, lv_color_t text, int32_t outline_width = 2);
    void set_opacity(lv_opa_t opa);

    int32_t size() const { return size_; }

private:
    static void draw_cb(lv_event_t* event);
    void draw(lv_layer_t* layer);
    void place_label();

    int32_t size_;
    DieKind kind_{DieKind::D6};
    float angle_{0.0f};
    lv_color_t fill_{};
    lv_color_t outline_{};
    int32_t outline_width_{2};
    lv_obj_t* label_{nullptr};
};

} // namespace view::widgets
