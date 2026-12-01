/*
 * SPDX-License-Identifier: MIT
 */

#include "timer_alerts.h"

#include "asset_manager.h"
#include "logger.h"

#include <fstream>
#include <system_error>
#include <unistd.h>

namespace app {
namespace {

// Tells the background alarm service that ZeroGM is open and will ring
// itself, so the service stays quiet.
constexpr const char* kPidFile = "zerogm.pid";
constexpr uint32_t kCheckMs = 250;
constexpr uint32_t kToastMs = 6000;

} // namespace

TimerAlerts::TimerAlerts(viewmodel::BaseViewModel& view_model, AssetManager& assets, services::Services& services)
    : view_model_(view_model), assets_(assets), services_(services) {
    std::string error;
    const auto state = services_.store.load(model::table::kStoreName, &error);
    if (!error.empty()) {
        LOG_WARN("timers: {}", error);
    }
    view_model_.table_tools() =
        state ? model::table::TableTools::from_json(*state) : model::table::TableTools::with_defaults();

    view::widgets::ToastConfig config;
    config.bottom_offset = 40;
    toast_ = std::make_unique<view::widgets::Toast>(lv_layer_top(), view_model_, assets_, config);
    toast_->build();
    timer_ = lv_timer_create(timer_cb, kCheckMs, this);

    pid_file_ = services_.store.root() / kPidFile;
    std::error_code ec;
    std::filesystem::create_directories(services_.store.root(), ec);
    std::ofstream(pid_file_) << ::getpid() << "\n";
}

TimerAlerts::~TimerAlerts() {
    std::error_code ec;
    std::filesystem::remove(pid_file_, ec);
    if (timer_) {
        lv_timer_delete(timer_);
        timer_ = nullptr;
    }
}

void TimerAlerts::check() {
    auto& tools = view_model_.table_tools();
    const auto finished = tools.collect_finished(model::table::wall_clock_now());
    if (finished.empty()) {
        return;
    }
    if (auto result = services_.store.save(model::table::kStoreName, tools.to_json()); !result) {
        LOG_WARN("timers: save failed: {}", result.error);
    }

    std::string names;
    for (std::size_t i = 0; i < finished.size(); ++i) {
        names += (i ? ", " : "") + finished[i].name;
    }
    LOG_INFO("timers: time's up: {}", names);
    toast_->show_highlighted("", names, ": time's up", view::widgets::ToastTone::Warning, kToastMs);
    if (!tools.muted) {
        if (const auto file = model::table::alarm_sound_file(finished.front().sound); !file.empty()) {
            services_.sound.play(assets_.resolve(file));
        }
    }
}

void TimerAlerts::timer_cb(lv_timer_t* timer) {
    auto* alerts = static_cast<TimerAlerts*>(lv_timer_get_user_data(timer));
    if (alerts) {
        alerts->check();
    }
}

} // namespace app
