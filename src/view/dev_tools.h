/*
 * SPDX-License-Identifier: MIT
 */

#pragma once

namespace view {

// Developer-only screens (the widget gallery) are listed in debug builds.
#ifdef NDEBUG
constexpr bool kDevTools = false;
#else
constexpr bool kDevTools = true;
#endif

} // namespace view
