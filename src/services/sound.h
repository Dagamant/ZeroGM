/*
 * SPDX-License-Identifier: MIT
 *
 * Fire-and-forget sound effects. The app plugs in a player for the platform
 * (SDL audio in the simulator, aplay on the device); without one, play() does
 * nothing, so tests and headless runs stay silent.
 */

#pragma once

#include <filesystem>
#include <functional>
#include <utility>

namespace services {

class Sound {
public:
    using Player = std::function<void(const std::filesystem::path& wav_file)>;

    void set_player(Player player) { player_ = std::move(player); }
    bool available() const { return static_cast<bool>(player_); }

    // Always plays: timer alarms have their own on / off switch.
    void play(const std::filesystem::path& wav_file) const {
        if (player_ && !wav_file.empty()) {
            player_(wav_file);
        }
    }

    // Roll sounds and other effects: only when effects are on (Settings).
    void play_effect(const std::filesystem::path& wav_file) const {
        if (effects_enabled_) {
            play(wav_file);
        }
    }
    bool effects_enabled() const { return effects_enabled_; }
    void set_effects_enabled(bool enabled) { effects_enabled_ = enabled; }

private:
    Player player_;
    bool effects_enabled_{true};
};

} // namespace services
