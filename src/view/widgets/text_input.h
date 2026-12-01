/*
 * SPDX-License-Identifier: MIT
 *
 * Keyboard text entry, single line or multi-line, built on the LVGL textarea.
 *
 * Keys (when focused):
 *   printable     insert at the cursor
 *   Backspace/Del delete before/after the cursor
 *   Left/Right    move the cursor; Home/End jump to the start/end
 *   Up/Down       move between lines (multi-line only)
 *   Enter         submit (single line) or new line (multi-line)
 *   Tab           submit (multi-line)
 *   Esc           cancel, when a cancel callback is set
 *
 * The screen feeds keys in through handle_key(); the textarea is kept out of
 * LVGL input groups so keys are never inserted twice.
 */

#pragma once

#include "base_widget.h"
#include "base_viewmodel.h"

#include <cstdint>
#include <functional>
#include <string>

namespace app {
class AssetManager;
}

namespace view::widgets {

class TextInput : public BaseWidgets {
public:
    using SubmitCallback = std::function<void(const std::string& text)>;
    using CancelCallback = std::function<void()>;

    TextInput(lv_obj_t* parent,
              viewmodel::BaseViewModel& view_model,
              app::AssetManager& assets,
              bool multi_line = false);

    void build() override;

    // Optional label shown to the left (single line only).
    void set_label(const std::string& label);
    void set_text(const std::string& text);
    std::string text() const;
    void set_placeholder(const std::string& text);
    void set_max_length(uint32_t max_length);
    void set_height(int32_t height);

    void set_focused(bool focused);
    bool focused() const { return focused_; }
    bool multi_line() const { return multi_line_; }

    void set_on_submit(SubmitCallback callback) { on_submit_ = std::move(callback); }
    void set_on_cancel(CancelCallback callback) { on_cancel_ = std::move(callback); }
    void set_on_change(SubmitCallback callback) { on_change_ = std::move(callback); }

    bool handle_key(uint32_t key);

private:
    void apply_theme();
    void notify_change();
    static void theme_cb(lv_observer_t* observer, lv_subject_t* subject);

    viewmodel::BaseViewModel& view_model_;
    app::AssetManager& assets_;
    bool multi_line_{false};
    bool focused_{false};
    lv_obj_t* label_{nullptr};
    lv_obj_t* textarea_{nullptr};
    SubmitCallback on_submit_;
    CancelCallback on_cancel_;
    SubmitCallback on_change_;
};

} // namespace view::widgets
