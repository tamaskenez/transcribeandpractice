#pragma once

#include "swift_interop.h"

#include <cstdint>
#include <string>

enum APP_OPTIONS_ENUM ChangeTargetBitset : uint32_t {
    // The audio wave itself changed, the UI needs to query it and redraw, even when the view range didn't change.
    change_target_nav_wave APP_SWIFT_NAME(navWave) = 1u << 0,
    // The audio wave didn't change, just the view range. If the data the UI already has covers it, it doesn't need to
    // query it again.
    change_target_nav_view_range APP_SWIFT_NAME(navViewRange) = 1u << 1,
};

// Without this, `a | b` is an int, which doesn't convert back to ChangeTargetBitset.
constexpr ChangeTargetBitset operator|(ChangeTargetBitset a, ChangeTargetBitset b)
{
    return ChangeTargetBitset(uint32_t(a) | uint32_t(b));
}

std::string to_string(ChangeTargetBitset x);
