/*
 * SPDX-License-Identifier: MIT
 *
 * zerogm-alarmd: rings ZeroGM countdowns when ZeroGM itself is not open.
 *
 * Installed as a systemd service by the .deb. Every half second it checks
 * the timers.json of each ZeroGM data folder it knows. When a running
 * countdown has reached zero and ZeroGM is not open for that folder, it plays
 * the timer's alarm sound. It never writes the file: ZeroGM shows the
 * "time's up" message the next time it opens.
 *
 * Data folders, first match wins:
 *   --data-dir DIR (repeatable), else $ZEROGM_DATA_DIR,
 *   else every /root/.local/share/zerogm and /home/<user>/.local/share/zerogm
 *   (rescanned every minute, so new users are picked up).
 * Sounds: --assets DIR, else the installed assets, else the source tree.
 */

#include "data_store.h"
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

// True when the pid file names a live ZeroGM process.
bool zerogm_open(const fs::path& dir) {
    std::ifstream pid_file(dir / "zerogm.pid");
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

std::vector<fs::path> scan_data_dirs() {
    std::vector<fs::path> dirs;
    std::error_code ec;
    auto add = [&dirs](const fs::path& dir) {
        std::error_code e;
        if (fs::is_directory(dir, e)) {
            dirs.push_back(dir);
        }
    };
    add("/root/.local/share/zerogm");
    for (const auto& entry : fs::directory_iterator("/home", ec)) {
        add(entry.path() / ".local/share/zerogm");
    }
    return dirs;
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

    std::vector<fs::path> dirs = fixed_dirs.empty() ? scan_data_dirs() : fixed_dirs;
    log("watching " + std::to_string(dirs.size()) + " data folder(s), sounds in " + assets.string());

    std::map<fs::path, Folder> folders;
    std::set<std::string> handled;  // alarms already rung or left to ZeroGM
    Player player;
    auto last_scan = std::chrono::steady_clock::now();

    while (g_running) {
        if (fixed_dirs.empty() && std::chrono::steady_clock::now() - last_scan > std::chrono::minutes(1)) {
            dirs = scan_data_dirs();
            last_scan = std::chrono::steady_clock::now();
        }
        const Millis now = model::table::wall_clock_now();
        for (const auto& dir : dirs) {
            auto& folder = folders[dir];
            const fs::path file = dir / (std::string(model::table::kStoreName) + ".json");
            std::error_code ec;
            const auto mtime = fs::last_write_time(file, ec);
            if (ec) {
                continue;
            }
            if (!folder.loaded || mtime != folder.mtime) {
                services::DataStore store(dir);
                std::string error;
                if (const auto json = store.load(model::table::kStoreName, &error)) {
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
            const bool app_open = zerogm_open(dir);
            for (const auto& alarm : due) {
                const std::string key = dir.string() + "|" + alarm.key;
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
