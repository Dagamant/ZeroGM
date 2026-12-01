/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#pragma once

#include "subjects.h"
#include "base_model.h"
#include "table_tools.h"

#include "lvgl.h"

namespace viewmodel {

class BaseViewModel {
public:
    BaseViewModel();
    ~BaseViewModel();

    BaseViewModel(const BaseViewModel&) = delete;
    BaseViewModel& operator=(const BaseViewModel&) = delete;

    // Title bar text for the current page.
    lv_subject_t* title_subject();
    lv_subject_t* dark_mode_subject();
    lv_subject_t* current_page_subject();
    lv_subject_t* quit_requested_subject();

    bool is_dark_mode() const;
    void set_dark_mode(bool enabled);
    void toggle_dark_mode();

    model::AppPage current_page() const;
    bool is_home() const;
    void open_page(model::AppPage page);
    void go_home();
    void request_quit();

    // Timers, counters and the round tracker. Shared by the timers screen
    // and the alert watcher, so timers keep running on every screen.
    model::table::TableTools& table_tools() { return table_tools_; }

private:
    void publish_all();

    model::BaseModel model_;
    model::table::TableTools table_tools_;
    reactive::StringSubject<48> title_subject_;
    reactive::BoolSubject dark_mode_subject_;
    reactive::IntSubject current_page_subject_;
    reactive::BoolSubject quit_requested_subject_;
};

} // namespace viewmodel
