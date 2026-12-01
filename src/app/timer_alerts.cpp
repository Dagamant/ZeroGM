/*
 * SPDX-License-Identifier: MIT
 */

#include "timer_alerts.h"

#include "asset_manager.h"
#include "logger.h"

namespace app {
namespace {

constexpr const char* kAlarmSound = "audio/alarm.wav";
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
}

TimerAlerts::~TimerAlerts() {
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
        names += (i ? ", " : "") + finished[i];
    }
    LOG_INFO("timers: time's up: {}", names);
    toast_->show_highlighted("", names, ": time's up", view::widgets::ToastTone::Warning, kToastMs);
    if (!tools.muted) {
        services_.sound.play(assets_.resolve(kAlarmSound));
    }
}

void TimerAlerts::timer_cb(lv_timer_t* timer) {
    auto* alerts = static_cast<TimerAlerts*>(lv_timer_get_user_data(timer));
    if (alerts) {
        alerts->check();
    }
}

} // namespace app
