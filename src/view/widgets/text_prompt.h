/*
 * SPDX-License-Identifier: MIT
 *
 * Modal text entry over the current screen: a title, a text input and a key
 * hint. While open, the owning screen sends every key here first.
 */

#pragma once

#include "base_widget.h"
#include "base_viewmodel.h"
#include "text_input.h"

#include <functional>
#include <memory>
#include <string>

namespace app {
class AssetManager;
}

namespace view::widgets {

struct TextPromptOptions {
    std::string title;
    std::string text;          // initial value
    std::string placeholder;
    bool multi_line{false};
    uint32_t max_length{0};    // 0 = no limit
};

class TextPrompt : public BaseWidgets {
public:
    using DoneCallback = std::function<void(const std::string& text)>;

    // parent should be the screen root so the prompt covers the whole screen.
    TextPrompt(lv_obj_t* parent, viewmodel::BaseViewModel& view_model, app::AssetManager& assets);

    void build() override;

    void open(const TextPromptOptions& options, DoneCallback on_done, std::function<void()> on_cancel = {});
    void close();
    bool is_open() const;

    // Sends a key to the prompt. Always returns true while open (modal).
    bool handle_key(uint32_t key);

private:
    void apply_theme();
    static void theme_cb(lv_observer_t* observer, lv_subject_t* subject);

    viewmodel::BaseViewModel& view_model_;
    app::AssetManager& assets_;
    lv_obj_t* panel_{nullptr};
    lv_obj_t* title_{nullptr};
    lv_obj_t* hint_{nullptr};
    std::unique_ptr<TextInput> input_;
    DoneCallback on_done_;
    std::function<void()> on_cancel_;
};

} // namespace view::widgets
