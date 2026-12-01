/*
 * SPDX-License-Identifier: MIT
 *
 * Developer test bench for the shared widgets and services (listed when ZEROGM_DEV_TOOLS is on).
 * Option pickers fed by content files, inline and modal text entry, a seeded
 * dice roll, and persistence of the form to gallery.json.
 */

#pragma once

#include "base_screen.h"
#include "option_picker.h"
#include "text_input.h"
#include "text_prompt.h"

#include <memory>
#include <string>
#include <vector>

namespace screen {

class GalleryScreen : public BaseScreen {
public:
    GalleryScreen(viewmodel::BaseViewModel& view_model, app::AssetManager& assets, services::Services& services);

    bool handle_key(uint32_t key, bool long_pressed) override;
    bool text_entry_active() const override;
    view::KeyHints hints() const override;
    view::KeyHints help() const override;
    std::string help_badge() const override { return "GALLERY"; }

private:
    enum Row : std::size_t { Theme = 0, Difficulty, Name, Notes, Roll, Content, RowCount };

    struct ValueRow {
        lv_obj_t* obj{nullptr};
        lv_obj_t* label{nullptr};
        lv_obj_t* value{nullptr};
    };

    void build_content(lv_obj_t* content) override;
    ValueRow make_value_row(lv_obj_t* parent, const char* label);
    void set_focus(std::size_t row);
    void activate(std::size_t row);
    void apply_theme();
    void load_state();
    void save_state();
    void update_notes_preview();
    lv_obj_t* row_obj(std::size_t row) const;
    static void theme_cb(lv_observer_t* observer, lv_subject_t* subject);

    lv_obj_t* column_{nullptr};
    std::unique_ptr<view::widgets::OptionPicker> theme_;
    std::unique_ptr<view::widgets::OptionPicker> difficulty_;
    std::unique_ptr<view::widgets::TextInput> name_;
    ValueRow notes_row_;
    ValueRow roll_row_;
    ValueRow content_row_;
    std::unique_ptr<view::widgets::TextPrompt> prompt_;
    std::string notes_;
    std::size_t focus_{0};
};

} // namespace screen
