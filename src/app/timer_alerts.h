/*
 * SPDX-License-Identifier: MIT
 *
 * Watches the countdown timers from every screen. When one reaches zero it
 * shows a toast and plays the alarm, even if the timers screen is closed.
 * Also loads the saved timers when the app starts, so a countdown that ran
 * out while ZeroGM was off is announced on the next start.
 */

#pragma once

#include "base_viewmodel.h"
#include "services.h"
#include "toast.h"
#include "lvgl.h"

#include <filesystem>
#include <memory>

namespace app {

class AssetManager;

class TimerAlerts {
public:
    TimerAlerts(viewmodel::BaseViewModel& view_model, AssetManager& assets, services::Services& services);
    ~TimerAlerts();

    TimerAlerts(const TimerAlerts&) = delete;
    TimerAlerts& operator=(const TimerAlerts&) = delete;

    void check();

private:
    static void timer_cb(lv_timer_t* timer);

    viewmodel::BaseViewModel& view_model_;
    AssetManager& assets_;
    services::Services& services_;
    std::unique_ptr<view::widgets::Toast> toast_;
    lv_timer_t* timer_{nullptr};
    std::filesystem::path pid_file_;
};

} // namespace app
