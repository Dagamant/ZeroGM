/*
 * SPDX-License-Identifier: MIT
 *
 * Shared folder through which ZeroGM tells the background alarm service
 * (zerogm-alarmd) about its timers. The service runs as an unprivileged
 * system user and cannot read users' home folders, so ZeroGM copies its
 * timers.json here, plus a pid file while it is open.
 *
 * Folder: $ZEROGM_ALARM_SPOOL, else /var/lib/zerogm/alarms (made by the
 * package's tmpfiles.d entry,
 * world-writable with the sticky bit, like /tmp). Each data folder
 * gets its own name, so several users or data folders do not clash:
 *   <stem>.json   copy of timers.json
 *   <stem>.pid    ZeroGM's pid while it runs
 */

#pragma once

#include <filesystem>
#include <string>
#include <vector>

namespace model::table {

constexpr const char* kAlarmSpoolDir = "/var/lib/zerogm/alarms";

std::filesystem::path alarm_spool_dir();

// Stable file stem for a data folder, e.g. "u1000-3f2a9c1b".
std::string alarm_spool_stem(const std::filesystem::path& data_dir);

// Copies the timers file into the spool (atomically). Returns false when the
// spool is missing or not writable; ZeroGM works on without it.
bool publish_timers(const std::filesystem::path& spool,
                    const std::string& stem,
                    const std::filesystem::path& timers_file);
bool publish_pid(const std::filesystem::path& spool, const std::string& stem, long pid);
void withdraw_pid(const std::filesystem::path& spool, const std::string& stem);

// Stems that have a timers copy in the spool, sorted.
std::vector<std::string> spool_stems(const std::filesystem::path& spool);

} // namespace model::table
