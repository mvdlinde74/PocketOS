#pragma once

#include "pocketos/gui.h"
#include "pocketos/display_profile.h"
#if defined(POCKET_OS_FREESTANDING)
#include "pocketos/freestanding_runtime.h"
#else
#include <math.h>
#include <stdio.h>
#include <string.h>
#endif

namespace pocketos_app {
inline constexpr PocketOSThemeColor BG0 = PocketOSThemeColor::Background;
inline constexpr PocketOSThemeColor BG1 = PocketOSThemeColor::Surface;
inline constexpr PocketOSThemeColor STD0 = PocketOSThemeColor::TextMuted;
inline constexpr PocketOSThemeColor STD1 = PocketOSThemeColor::Text;
inline constexpr PocketOSThemeColor ACC0 = PocketOSThemeColor::Accent;
inline constexpr PocketOSThemeColor ACC1 = PocketOSThemeColor::AccentBright;

inline float clamp_unit(float value) {
    return fmaxf(0.0f, fminf(1.0f, value));
}
} // namespace pocketos_app
