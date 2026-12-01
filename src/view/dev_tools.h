/*
 * SPDX-License-Identifier: MIT
 */

#pragma once

namespace view {

// Developer screens (the widget gallery) are listed when the build sets
// ZEROGM_DEV_TOOLS (CMake option, on by default until 1.0).
#if defined(ZEROGM_DEV_TOOLS) && ZEROGM_DEV_TOOLS
constexpr bool kDevTools = true;
#else
constexpr bool kDevTools = false;
#endif

} // namespace view
