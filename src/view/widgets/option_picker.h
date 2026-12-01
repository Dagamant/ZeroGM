/*
 * SPDX-License-Identifier: MIT
 *
 * A labelled setting that cycles through options with Left/Right (or Enter),
 * e.g. "Theme   < Crypt >". Used for generator settings.
 */

#pragma once

#include "base_widget.h"
#include "base_viewmodel.h"

#include <functional>
#include <string>
#include <vector>

namespace app {
class AssetManager;
}

namespace view::widgets {

class OptionPicker : public BaseWidgets {
public:
    using ChangeCallback = std::function<void(std::size_t index, const std::string& value)>;

    OptionPicker(lv_obj_t* parent, viewmodel::BaseViewModel& view_model, app::AssetManager& assets);

    void build() override;

    void set_label(const std::string& label);
    void set_options(std::vector<std::string> options);
    void set_index(std::size_t index);
    std::size_t index() const { return index_; }
    std::string value() const;
    const std::vector<std::string>& options() const { return options_; }

    void set_focused(bool focused);
    bool focused() const { return focused_; }
    void set_on_change(ChangeCallback callback) { on_change_ = std::move(callback); }

    bool handle_key(uint32_t key);

private:
    void step(int delta);
    void refresh();
    void apply_theme();
    static void theme_cb(lv_observer_t* observer, lv_subject_t* subject);
    static void clicked_cb(lv_event_t* event);

    viewmodel::BaseViewModel& view_model_;
    app::AssetManager& assets_;
    lv_obj_t* label_{nullptr};
    lv_obj_t* left_{nullptr};
    lv_obj_t* value_{nullptr};
    lv_obj_t* right_{nullptr};
    std::vector<std::string> options_;
    std::size_t index_{0};
    bool focused_{false};
    ChangeCallback on_change_;
};

} // namespace view::widgets
