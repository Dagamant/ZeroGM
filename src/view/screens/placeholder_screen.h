/*
 * SPDX-License-Identifier: MIT
 *
 * Stand-in for a tool that is not built yet: says which milestone delivers it
 * and what it will do. Keeps navigation working end to end.
 */

#pragma once

#include "base_screen.h"
#include "detail_view.h"
#include "tools.h"

#include <memory>

namespace screen {

class PlaceholderScreen : public BaseScreen {
public:
    PlaceholderScreen(model::AppPage page,
                      viewmodel::BaseViewModel& view_model,
                      app::AssetManager& assets,
                      services::Services& services);

    bool handle_key(uint32_t key, bool long_pressed) override;
    view::KeyHints hints() const override;
    std::string help_badge() const override { return "SOON"; }

private:
    void build_content(lv_obj_t* content) override;

    model::AppPage page_;
    std::unique_ptr<view::widgets::DetailView> detail_;
};

} // namespace screen
