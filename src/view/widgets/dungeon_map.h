/*
 * SPDX-License-Identifier: MIT
 *
 * Draws a generated dungeon (model::dungeon::Dungeon) with LVGL draw calls:
 * rooms, corridors, door marks, the way out, the goal, visited rooms and the
 * selected room. Three zoom levels: the whole map, near and close. When
 * zoomed in, the view glides to keep the selected room in the middle.
 *
 * reveal() draws the rooms in one after another from the entrance, as if the
 * map were being explored.
 */

#pragma once

#include "base_widget.h"
#include "dungeon.h"

namespace view::widgets {

struct DungeonMapColors {
    lv_color_t background;
    lv_color_t room;
    lv_color_t outline;
    lv_color_t corridor;
    lv_color_t text;
    lv_color_t selected;
    lv_color_t visited;
    lv_color_t goal;
    lv_color_t locked;
    lv_color_t danger;
    lv_color_t treasure;
};

class DungeonMap : public BaseWidgets {
public:
    static constexpr int kZoomLevels = 3;

    explicit DungeonMap(lv_obj_t* parent);
    ~DungeonMap() override;

    void build() override;

    // The dungeon must stay alive until the next set_dungeon (or nullptr).
    void set_dungeon(const model::dungeon::Dungeon* dungeon);
    void set_selected(int room, bool glide = true);
    int selected() const { return selected_; }
    // 0 = whole map, 1 = near, 2 = close.
    void set_zoom(int level);
    int zoom() const { return zoom_; }
    static const char* zoom_name(int level);

    void set_colors(const DungeonMapColors& colors);
    void set_font(const lv_font_t* font);
    // Call after the dungeon changed (visited, rerolled...).
    void refresh();
    void reveal();

private:
    static void draw_cb(lv_event_t* event);
    static void timer_cb(lv_timer_t* timer);
    void draw(lv_layer_t* layer);
    void tick();
    void ensure_timer();
    struct Bounds {
        int x0;
        int y0;
        int x1;
        int y1;
    };
    Bounds bounds() const;
    float scale() const;
    float fit_scale() const;
    void target_camera(float& x, float& y) const;

    const model::dungeon::Dungeon* dungeon_{nullptr};
    int selected_{0};
    int zoom_{0};
    float cam_x_{0};
    float cam_y_{0};
    float reveal_{1e9f};
    uint32_t reveal_start_{0};
    bool revealing_{false};
    lv_timer_t* timer_{nullptr};
    DungeonMapColors colors_{};
    const lv_font_t* font_{nullptr};
};

} // namespace view::widgets
