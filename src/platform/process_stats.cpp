/*
 * SPDX-License-Identifier: MIT
 */

#include "process_stats.h"

#include <fstream>
#include <sstream>
#include <string>

namespace platform {

int64_t resident_memory_kib() {
    std::ifstream status("/proc/self/status");
    std::string line;
    while (std::getline(status, line)) {
        if (line.rfind("VmRSS:", 0) == 0) {
            std::istringstream fields(line.substr(6));
            int64_t kib = -1;
            fields >> kib;
            return kib;
        }
    }
    return -1;
}

} // namespace platform
