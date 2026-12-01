/*
 * SPDX-License-Identifier: MIT
 */

#include "die_shape.h"

#include <cmath>

namespace view::widgets {
namespace {

constexpr float kPi = 3.14159265f;

struct Point {
    float x;
    float y;
};

// Outline vertices on a unit circle (y down), clockwise from the top.
std::vector<Point> regular(int corners, float start_degrees) {
    std::vector<Point> points;
    for (int i = 0; i < corners; ++i) {
        const float a = (start_degrees + 360.0f * static_cast<float>(i) / static_cast<float>(corners)) * kPi / 180.0f;
        points.push_back({std::sin(a), -std::cos(a)});
    }
    return points;
}

std::vector<Point> outline(DieKind kind) {
    switch (kind) {
        case DieKind::D4:
            return {{0.0f, -1.0f}, {0.94f, 0.68f}, {-0.94f, 0.68f}};
        case DieKind::D6:
        case DieKind::Fudge:
            return regular(4, 45.0f);
        case DieKind::D8:
            return {{0.0f, -1.0f}, {0.82f, 0.0f}, {0.0f, 1.0f}, {-0.82f, 0.0f}};
        case DieKind::D10:
            return {{0.0f, -1.0f}, {0.96f, 0.12f}, {0.0f, 0.98f}, {-0.96f, 0.12f}};
        case DieKind::D12:
            return regular(5, 0.0f);
        case DieKind::D20:
            return regular(6, 0.0f);
        case DieKind::Round:
            return regular(14, 0.0f);
    }
    return regular(4, 45.0f);
}

// Facet lines drawn inside the outline, as pairs of points.
std::vector<Point> facets(DieKind kind) {
    switch (kind) {
        case DieKind::D8:
            return {{-0.82f, 0.0f}, {0.82f, 0.0f}};
        case DieKind::D10:
            return {{0.0f, -1.0f}, {-0.42f, 0.42f}, {0.0f, -1.0f}, {0.42f, 0.42f},
                    {-0.42f, 0.42f}, {0.0f, 0.98f}, {0.42f, 0.42f}, {0.0f, 0.98f},
                    {-0.42f, 0.42f}, {0.42f, 0.42f}};
        case DieKind::D12: {
            // Inner pentagon joined to the outer corners.
            const auto outer = regular(5, 0.0f);
            const auto inner = regular(5, 0.0f);
            std::vector<Point> lines;
            for (std::size_t i = 0; i < 5; ++i) {
                const Point a{inner[i].x * 0.55f, inner[i].y * 0.55f};
                const Point b{inner[(i + 1) % 5].x * 0.55f, inner[(i + 1) % 5].y * 0.55f};
                lines.insert(lines.end(), {a, b, a, outer[i]});
            }
            return lines;
        }
        case DieKind::D20: {
            // The classic front triangle, joined to the hexagon corners.
            const auto hex = regular(6, 0.0f);
            const Point t0{0.0f, -0.72f};
            const Point t1{0.76f, 0.48f};
            const Point t2{-0.76f, 0.48f};
            return {t0, t1, t1, t2, t2, t0,
                    t0, hex[5], t0, hex[0], t0, hex[1],
                    t1, hex[1], t1, hex[2], t1, hex[3],
                    t2, hex[3], t2, hex[4], t2, hex[5]};
        }
        default:
            return {};
    }
}

lv_point_precise_t to_screen(Point p, float angle, float cx, float cy, float radius) {
    const float a = angle * kPi / 180.0f;
    const float c = std::cos(a);
    const float s = std::sin(a);
    const float x = p.x * c - p.y * s;
    const float y = p.x * s + p.y * c;
    return {static_cast<lv_value_precise_t>(cx + x * radius), static_cast<lv_value_precise_t>(cy + y * radius)};
}

} // namespace

DieKind die_kind(int sides, bool fudge) {
    if (fudge) {
        return DieKind::Fudge;
    }
    switch (sides) {
        case 4:
            return DieKind::D4;
        case 6:
            return DieKind::D6;
        case 8:
            return DieKind::D8;
        case 10:
        case 100:
            return DieKind::D10;
        case 12:
            return DieKind::D12;
        case 20:
            return DieKind::D20;
        default:
            return DieKind::Round;
    }
}

DieShape::DieShape(lv_obj_t* parent, int32_t size) : BaseWidgets(parent), size_(size) {}

void DieShape::build() {
    if (core_obj_) {
        return;
    }
    core_obj_ = lv_obj_create(parent_);
    lv_obj_remove_style_all(core_obj_);
    lv_obj_set_size(core_obj_, size_, size_);
    lv_obj_clear_flag(core_obj_, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_clear_flag(core_obj_, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_event_cb(core_obj_, draw_cb, LV_EVENT_DRAW_MAIN, this);

    label_ = lv_label_create(core_obj_);
    lv_label_set_text(label_, "");
    place_label();
}

void DieShape::set_kind(DieKind kind) {
    kind_ = kind;
    place_label();
    lv_obj_invalidate(core_obj_);
}

void DieShape::set_angle(float degrees) {
    if (std::fabs(degrees - angle_) < 0.01f) {
        return;
    }
    angle_ = degrees;
    lv_obj_invalidate(core_obj_);
}

void DieShape::set_text(const std::string& text) {
    lv_label_set_text(label_, text.c_str());
    place_label();
}

void DieShape::set_font(const lv_font_t* font) {
    lv_obj_set_style_text_font(label_, font, 0);
    place_label();
}

void DieShape::set_colors(lv_color_t fill, lv_color_t outline_color, lv_color_t text, int32_t outline_width) {
    fill_ = fill;
    outline_ = outline_color;
    outline_width_ = outline_width;
    lv_obj_set_style_text_color(label_, text, 0);
    lv_obj_invalidate(core_obj_);
}

void DieShape::set_opacity(lv_opa_t opa) {
    lv_obj_set_style_opa(core_obj_, opa, 0);
}

void DieShape::place_label() {
    if (!label_) {
        return;
    }
    // The d4's visual centre sits low; the others are centred.
    lv_obj_align(label_, LV_ALIGN_CENTER, 0, kind_ == DieKind::D4 ? size_ / 9 : 0);
}

void DieShape::draw_cb(lv_event_t* event) {
    auto* shape = static_cast<DieShape*>(lv_event_get_user_data(event));
    if (shape) {
        shape->draw(lv_event_get_layer(event));
    }
}

void DieShape::draw(lv_layer_t* layer) {
    lv_area_t area;
    lv_obj_get_coords(core_obj_, &area);
    const float cx = static_cast<float>(area.x1 + area.x2 + 1) / 2.0f;
    const float cy = static_cast<float>(area.y1 + area.y2 + 1) / 2.0f;
    const float radius = static_cast<float>(size_) / 2.0f - static_cast<float>(outline_width_) / 2.0f - 0.5f;
    const lv_opa_t opa = lv_obj_get_style_opa_recursive(core_obj_, LV_PART_MAIN);

    const auto points = outline(kind_);
    std::vector<lv_point_precise_t> screen;
    screen.reserve(points.size());
    for (const auto& p : points) {
        screen.push_back(to_screen(p, angle_, cx, cy, radius));
    }

    // Fill as a fan of triangles from the centre.
    lv_draw_triangle_dsc_t tri;
    lv_draw_triangle_dsc_init(&tri);
    tri.color = fill_;
    tri.opa = opa;
    const lv_point_precise_t centre{static_cast<lv_value_precise_t>(cx), static_cast<lv_value_precise_t>(cy)};
    for (std::size_t i = 0; i < screen.size(); ++i) {
        tri.p[0] = centre;
        tri.p[1] = screen[i];
        tri.p[2] = screen[(i + 1) % screen.size()];
        lv_draw_triangle(layer, &tri);
    }

    lv_draw_line_dsc_t line;
    lv_draw_line_dsc_init(&line);
    line.color = outline_;
    line.round_start = 1;
    line.round_end = 1;

    // Facets: thin and faint, under the number.
    const auto facet_points = facets(kind_);
    line.width = 1;
    line.opa = static_cast<lv_opa_t>(opa * 30 / 100);
    for (std::size_t i = 0; i + 1 < facet_points.size(); i += 2) {
        line.p1 = to_screen(facet_points[i], angle_, cx, cy, radius);
        line.p2 = to_screen(facet_points[i + 1], angle_, cx, cy, radius);
        lv_draw_line(layer, &line);
    }

    line.width = outline_width_;
    line.opa = opa;
    for (std::size_t i = 0; i < screen.size(); ++i) {
        line.p1 = screen[i];
        line.p2 = screen[(i + 1) % screen.size()];
        lv_draw_line(layer, &line);
    }
}

} // namespace view::widgets
