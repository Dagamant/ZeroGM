/*
 * SPDX-License-Identifier: MIT
 *
 * Full-screen note editor for the small keyboard. Covers the whole display
 * (title and key bars too) so as many lines as possible fit.
 *
 * Keys:
 *   printable        type at the cursor
 *   ENTER            new line
 *   BKSP / Fn+BKSP   delete before / after the cursor
 *   Fn+F/X/Z/C       up / down / left / right
 *   Fn+K / Fn+N      start / end of the line; press again for the whole note
 *   Fn+L             page up (Fn+M is the same key as TAB, so it saves)
 *   TAB              save and close
 *   ESC              close; with changes, ESC twice discards them
 *   [[               asks the owner for an entry to link (link callback)
 *
 * The owning screen sends every key here while it is open.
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

class NoteEditor : public BaseWidgets {
public:
    using SaveCallback = std::function<void(const std::string& text)>;
    using Callback = std::function<void()>;

    // parent should be the screen root.
    NoteEditor(lv_obj_t* parent, viewmodel::BaseViewModel& view_model, app::AssetManager& assets);

    void build() override;

    void open(const std::string& title, const std::string& text, SaveCallback on_save, Callback on_close = {});
    void close();
    bool is_open() const;

    // Hide while another view is shown on top (e.g. the link picker), keeping the text.
    void suspend();
    void resume();
    bool suspended() const { return suspended_; }

    // Called when "[[" is typed. Insert the chosen name with insert_text().
    void set_on_link(Callback callback) { on_link_ = std::move(callback); }
    void insert_text(const std::string& text);

    bool changed() const;
    std::string text() const;

    // Always true while open.
    bool handle_key(uint32_t key);

private:
    void update_status();
    void move_home();
    void move_end();
    void page_up();
    void apply_theme();
    static void theme_cb(lv_observer_t* observer, lv_subject_t* subject);

    viewmodel::BaseViewModel& view_model_;
    app::AssetManager& assets_;
    lv_obj_t* title_{nullptr};
    lv_obj_t* status_{nullptr};
    lv_obj_t* textarea_{nullptr};
    lv_obj_t* hint_{nullptr};
    std::string original_;
    SaveCallback on_save_;
    Callback on_close_;
    Callback on_link_;
    bool suspended_{false};
    bool discard_armed_{false};
    uint32_t discard_armed_at_{0};
};

} // namespace view::widgets
