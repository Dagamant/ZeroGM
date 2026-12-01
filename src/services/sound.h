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

    void play(const std::filesystem::path& wav_file) const {
        if (player_ && !wav_file.empty()) {
            player_(wav_file);
        }
    }

private:
    Player player_;
};

} // namespace services
