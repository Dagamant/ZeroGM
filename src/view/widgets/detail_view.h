/*
 * SPDX-License-Identifier: MIT
 *
 * Scrollable read-only panel: a title and a wrapped body text.
 * Up/Down scroll a line, PgUp/PgDn a page, Home/End jump to the ends.
 */

#pragma once

#include "base_widget.h"
#include "base_viewmodel.h"

#include <string>

namespace app {
class AssetManager;
}

namespace view::widgets {

class DetailView : public BaseWidgets {
public:
    DetailView(lv_obj_t* parent, viewmodel::BaseViewModel& view_model, app::AssetManager& assets);

    void build() override;
    void set_title(const std::string& title);
    void set_body(const std::string& body);
    bool handle_key(uint32_t key);

private:
    void apply_theme();
    void scroll_by(int32_t dy);
    static void theme_cb(lv_observer_t* observer, lv_subject_t* subject);

    viewmodel::BaseViewModel& view_model_;
    app::AssetManager& assets_;
    lv_obj_t* title_{nullptr};
    lv_obj_t* body_{nullptr};
};

} // namespace view::widgets
