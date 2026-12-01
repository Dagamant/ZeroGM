/*
 * SPDX-License-Identifier: MIT
 *
 * Shared services owned by the application and handed to every screen.
 */

#pragma once

#include "content.h"
#include "data_store.h"
#include "random.h"

namespace services {

struct Services {
    Random random;
    DataStore store;
    ContentLibrary content;
};

} // namespace services
