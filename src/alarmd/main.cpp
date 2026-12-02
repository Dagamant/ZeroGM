/*
 * SPDX-License-Identifier: MIT
 *
 * zerogm-alarmd: rings ZeroGM countdowns when ZeroGM itself is not open.
 *
 * Installed as a systemd service by the .deb, running as an unprivileged
 * system user. Every half second it checks the timers of each ZeroGM data
 * folder it knows. When a running countdown has reached zero and ZeroGM is
 * not open for that folder, it plays the timer's alarm sound. It never
 * writes the timers: ZeroGM shows the "time's up" message the next time it
 * opens.
 *
 * Where the timers come from, first match wins:
 *   --data-dir DIR (repeatable): DIR/timers.json and DIR/zerogm.pid,
 *   else $ZEROGM_DATA_DIR the same way,
 *   else the alarm spool (see model/alarm_spool.h): ZeroGM copies its
 *   timers there, so the service never needs to read home folders.
 * Sounds: --assets DIR, else the installed assets, else the source tree.
 */

#include "alarm_spool.h"
#include "json.h"
#include "table_tools.h"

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

#include <atomic>
#include <chrono>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <map>
#include <optional>
#include <set>
#include <string>
#include <thread>
#include <vector>

#ifndef ALARMD_INSTALLED_ASSETS
#define ALARMD_INSTALLED_ASSETS "/usr/share/zerogm"
#endif
#ifndef ALARMD_SOURCE_ASSETS
#define ALARMD_SOURCE_ASSETS ""
#endif

namespace fs = std::filesystem;
using model::table::Millis;

namespace {

std::atomic<bool> g_running{true};

void on_signal(int) {
    g_running = false;
}

void log(const std::string& text) {
    std::fprintf(stderr, "zerogm-alarmd: %s\n", text.c_str());
    std::fflush(stderr);
}

// One set of timers to watch.
struct Source {
    fs::path timers;  // timers.json or its copy in the spool
    fs::path pid;     // ZeroGM's pid file while it is open
};

// True when the pid file names a live ZeroGM process.
bool zerogm_open(const fs::path& pid_path) {
    std::ifstream pid_file(pid_path);
    long pid = 0;
    if (!(pid_file >> pid) || pid <= 0) {
        return false;
    }
    std::ifstream comm("/proc/" + std::to_string(pid) + "/comm");
    std::string name;
    if (!(comm >> name)) {
        return false;
    }
    return name.rfind("zerogm", 0) == 0 && name != "zerogm-alarmd";
}

std::vector<Source> spool_sources(const fs::path& spool) {
    std::vector<Source> sources;
    for (const auto& stem : model::table::spool_stems(spool)) {
        sources.push_back({spool / (stem + ".json"), spool / (stem + ".pid")});
    }
    return sources;
}

std::optional<services::Json> read_json(const fs::path& file) {
    std::ifstream in(file, std::ios::binary);
    if (!in) {
        return std::nullopt;
    }
    auto json = services::Json::parse(in, nullptr, false);
    if (json.is_discarded()) {
        return std::nullopt;
    }
    return json;
}

class Player {
public:
    // Opens the audio device only while a sound plays, so other apps keep it
    // the rest of the time.
    void play(const fs::path& file, int times) {
        ma_engine engine;
        if (ma_engine_init(nullptr, &engine) != MA_SUCCESS) {
            log("no audio output");
            return;
        }
        for (int i = 0; i < times && g_running; ++i) {
            ma_sound sound;
            if (ma_sound_init_from_file(&engine, file.string().c_str(), 0, nullptr, nullptr, &sound) != MA_SUCCESS) {
                log("cannot play " + file.string());
                break;
            }
            ma_sound_start(&sound);
            while (g_running && !ma_sound_at_end(&sound)) {
                std::this_thread::sleep_for(std::chrono::milliseconds(50));
            }
            ma_sound_uninit(&sound);
            std::this_thread::sleep_for(std::chrono::milliseconds(400));
        }
        ma_engine_uninit(&engine);
    }
};

struct Folder {
    fs::file_time_type mtime{};
    model::table::TableTools tools;
    bool loaded{false};
};

} // namespace

int main(int argc, char** argv) {
    std::vector<fs::path> fixed_dirs;
    fs::path assets;
    int repeats = 2;
    bool once = false;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--data-dir" && i + 1 < argc) {
            fixed_dirs.emplace_back(argv[++i]);
        } else if (arg == "--assets" && i + 1 < argc) {
            assets = argv[++i];
        } else if (arg == "--repeat" && i + 1 < argc) {
            repeats = std::max(1, std::atoi(argv[++i]));
        } else if (arg == "--once") {
            once = true;  // check one time and exit (tests)
        } else {
            std::fprintf(stderr, "usage: zerogm-alarmd [--data-dir DIR]... [--assets DIR] [--repeat N] [--once]\n");
            return 2;
        }
    }
    if (fixed_dirs.empty()) {
        if (const char* env = std::getenv("ZEROGM_DATA_DIR"); env && *env) {
            fixed_dirs.emplace_back(env);
        }
    }
    if (assets.empty()) {
        std::error_code ec;
        assets = fs::is_directory(ALARMD_INSTALLED_ASSETS "/audio", ec) ? fs::path(ALARMD_INSTALLED_ASSETS)
                                                                        : fs::path(ALARMD_SOURCE_ASSETS);
    }

    std::signal(SIGTERM, on_signal);
    std::signal(SIGINT, on_signal);

    const fs::path spool = model::table::alarm_spool_dir();
    std::vector<Source> fixed;
    for (const auto& dir : fixed_dirs) {
        fixed.push_back({dir / (std::string(model::table::kStoreName) + ".json"), dir / "zerogm.pid"});
    }
    if (fixed.empty()) {
        log("watching " + spool.string() + ", sounds in " + assets.string());
    } else {
        log("watching " + std::to_string(fixed.size()) + " data folder(s), sounds in " + assets.string());
    }

    std::map<fs::path, Folder> folders;
    std::set<std::string> handled;  // alarms already rung or left to ZeroGM
    Player player;

    while (g_running) {
        const auto sources = fixed.empty() ? spool_sources(spool) : fixed;
        const Millis now = model::table::wall_clock_now();
        for (const auto& source : sources) {
            auto& folder = folders[source.timers];
            const fs::path& file = source.timers;
            std::error_code ec;
            const auto mtime = fs::last_write_time(file, ec);
            if (ec) {
                continue;
            }
            if (!folder.loaded || mtime != folder.mtime) {
                if (const auto json = read_json(file)) {
                    folder.tools = model::table::TableTools::from_json(*json);
                    folder.loaded = true;
                    folder.mtime = mtime;
                }
            }
            if (!folder.loaded) {
                continue;
            }
            const auto due = folder.tools.due_alarms(now);
            if (due.empty()) {
                continue;
            }
            const bool app_open = zerogm_open(source.pid);
            for (const auto& alarm : due) {
                const std::string key = source.timers.string() + "|" + alarm.key;
                if (!handled.insert(key).second) {
                    continue;
                }
                if (app_open) {
                    continue;  // ZeroGM rings it itself
                }
                log("time's up: " + alarm.name);
                const auto sound = model::table::alarm_sound_file(alarm.sound);
                if (!folder.tools.muted && !sound.empty()) {
                    player.play(assets / sound, repeats);
                }
            }
        }
        if (once) {
            break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(500));
    }
    log("stopped");
    return 0;
}
