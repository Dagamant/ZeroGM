/*
 * SPDX-FileCopyrightText: 2026 M5Stack Technology CO LTD
 *
 * SPDX-License-Identifier: MIT
 */

#include "screen_manager.h"

#include "campaign_screen.h"
#include "dice_screen.h"
#include "gallery_screen.h"
#include "home_screen.h"
#include "dungeon_screen.h"
#include "npc_screen.h"
#include "settings_screen.h"
#include "tables_screen.h"
#include "timers_screen.h"

#include "logger.h"
#include "process_stats.h"

#include <chrono>

namespace app {
namespace {

void flush_requested_page_async(void* user_data) {
    auto* manager = static_cast<ScreenManager*>(user_data);
    if (manager) {
        manager->flush_requested_page();
    }
}

void current_page_observer(lv_observer_t* observer, lv_subject_t* subject) {
    auto* manager = static_cast<ScreenManager*>(lv_observer_get_target(observer));
    if (!manager) {
        return;
    }

    manager->request_page(static_cast<model::AppPage>(lv_subject_get_int(subject)));
}

} // namespace

ScreenManager::ScreenManager(viewmodel::BaseViewModel& view_model,
                             AssetManager& assets,
                             services::Services& services)
    : view_model_(view_model), assets_(assets), services_(services) {}

ScreenManager::~ScreenManager() {
    lv_async_call_cancel(flush_requested_page_async, this);

    if (page_observer_) {
        lv_observer_remove(page_observer_);
        page_observer_ = nullptr;
    }
}

void ScreenManager::start() {
    if (page_observer_) {
        return;
    }

    page_observer_ = lv_subject_add_observer_with_target(view_model_.current_page_subject(),
                                                         current_page_observer,
                                                         this,
                                                         nullptr);
}

void ScreenManager::request_page(model::AppPage page) {
    requested_page_ = page;

    if (page_switch_scheduled_) {
        return;
    }

    page_switch_scheduled_ = lv_async_call(flush_requested_page_async, this) == LV_RESULT_OK;
}

void ScreenManager::flush_requested_page() {
    page_switch_scheduled_ = false;

    if (has_loaded_page_ && requested_page_ == loaded_page_) {
        return;
    }

    const auto started = std::chrono::steady_clock::now();
    load_screen(create_screen(requested_page_));
    loaded_page_ = requested_page_;
    has_loaded_page_ = true;

    // One line per screen switch: build time and memory, to spot slow
    // screens and leaks when moving between tools on the device.
    const auto build_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                              std::chrono::steady_clock::now() - started)
                              .count();
    lv_mem_monitor_t mem{};
    lv_mem_monitor(&mem);
    LOG_INFO("screen {}: built in {} ms, lvgl heap {} KiB used (peak {} KiB), rss {} KiB",
             static_cast<int>(loaded_page_),
             build_ms,
             (mem.total_size - mem.free_size) / 1024,
             mem.max_used / 1024,
             platform::resident_memory_kib());
}

std::unique_ptr<screen::BaseScreen> ScreenManager::create_screen(model::AppPage page) {
    switch (page) {
        case model::AppPage::Home:
            return std::make_unique<screen::HomeScreen>(view_model_, assets_, services_);
        case model::AppPage::Gallery:
            return std::make_unique<screen::GalleryScreen>(view_model_, assets_, services_);
        case model::AppPage::Dice:
            return std::make_unique<screen::DiceScreen>(view_model_, assets_, services_);
        case model::AppPage::Timers:
            return std::make_unique<screen::TimersScreen>(view_model_, assets_, services_);
        case model::AppPage::Tables:
            return std::make_unique<screen::TablesScreen>(view_model_, assets_, services_);
        case model::AppPage::Campaign:
            return std::make_unique<screen::CampaignScreen>(view_model_, assets_, services_);
        case model::AppPage::Npcs:
            return std::make_unique<screen::NpcScreen>(view_model_, assets_, services_);
        case model::AppPage::Dungeons:
            return std::make_unique<screen::DungeonScreen>(view_model_, assets_, services_);
        case model::AppPage::Settings:
            return std::make_unique<screen::SettingsScreen>(view_model_, assets_, services_);
    }
    return std::make_unique<screen::HomeScreen>(view_model_, assets_, services_);
}

bool ScreenManager::handle_key(uint32_t key, bool long_pressed) {
    // Ignore keys while a page switch is pending so they do not land on the
    // screen that is about to be replaced.
    if (page_switch_scheduled_ || !current_screen_) {
        return false;
    }
    return current_screen_->handle_key(key, long_pressed);
}

lv_obj_t* ScreenManager::current_screen() const {
    return current_screen_ ? current_screen_->root() : nullptr;
}

void ScreenManager::load_screen(std::unique_ptr<screen::BaseScreen> next_screen) {
    if (!next_screen || !next_screen->root()) {
        return;
    }

    lv_screen_load(next_screen->root());
    current_screen_ = std::move(next_screen);
}

} // namespace app
