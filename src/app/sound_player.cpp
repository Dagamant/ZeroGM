/*
 * SPDX-License-Identifier: MIT
 */

#include "sound_player.h"

#include "logger.h"

#include <memory>

#define MINIAUDIO_IMPLEMENTATION
#define MA_NO_ENCODING
#define MA_NO_GENERATION
#define MA_NO_FLAC
#define MA_NO_MP3
#if defined(__GNUC__)
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wall"
#pragma GCC diagnostic ignored "-Wextra"
#endif
#include "miniaudio.h"
#if defined(__GNUC__)
#pragma GCC diagnostic pop
#endif

namespace app {
namespace {

class Engine {
public:
    Engine() = default;
    ~Engine() {
        if (ready_) {
            ma_engine_uninit(&engine_);
        }
    }

    Engine(const Engine&) = delete;
    Engine& operator=(const Engine&) = delete;

    bool init() {
        const ma_result result = ma_engine_init(nullptr, &engine_);
        if (result != MA_SUCCESS) {
            LOG_WARN("sound: no audio output ({}), sound effects are off", ma_result_description(result));
            return false;
        }
        ready_ = true;
        LOG_INFO("sound: audio output ready");
        return true;
    }

    void play(const std::filesystem::path& path) {
        // Fire and forget: miniaudio mixes on its own thread and caches the
        // decoded file after the first play.
        const ma_result result = ma_engine_play_sound(&engine_, path.string().c_str(), nullptr);
        if (result != MA_SUCCESS && !warned_) {
            warned_ = true;
            LOG_WARN("sound: cannot play {}: {}", path.string(), ma_result_description(result));
        }
    }

private:
    ma_engine engine_{};
    bool ready_{false};
    bool warned_{false};
};

} // namespace

services::Sound::Player make_sound_player() {
    auto engine = std::make_shared<Engine>();
    if (!engine->init()) {
        return {};
    }
    return [engine](const std::filesystem::path& path) { engine->play(path); };
}

} // namespace app
