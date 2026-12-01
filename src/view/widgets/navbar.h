/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "base_widget.h"
#include "base_viewmodel.h"
#include "keys.h"

#include <vector>

namespace app {
class AssetManager;
}

namespace view::widgets {

// Bottom bar showing the key hints of the current screen, e.g. "ENT Open".
class NavBar : public BaseWidgets {
public:
    NavBar(lv_obj_t* parent, viewmodel::BaseViewModel& view_model, app::AssetManager& assets);

    void build() override;
    void set_hints(const KeyHints& hints);

private:
    void apply_theme();
    static void theme_cb(lv_observer_t* observer, lv_subject_t* subject);

    viewmodel::BaseViewModel& view_model_;
    app::AssetManager& assets_;
    std::vector<lv_obj_t*> key_labels_;
    std::vector<lv_obj_t*> action_labels_;
};

} // namespace view::widgets
