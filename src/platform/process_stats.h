/*
 * SPDX-License-Identifier: MIT
 *
 * Memory use of this process, for the startup and screen-switch log lines.
 */

#pragma once

#include <cstdint>

namespace platform {

// Resident set size in KiB from /proc/self/status, or -1 when unknown.
int64_t resident_memory_kib();

} // namespace platform
