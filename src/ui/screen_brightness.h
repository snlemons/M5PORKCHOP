// Backlight levels (0-255) for the lit and dimmed screen.
// Kept hardware-free so we can unit test it on native; display.cpp applies it.
#pragma once

#include <stdint.h>

#include "../core/porkchop_mode.h"

namespace ScreenBrightness {

static constexpr uint8_t kChargingLevel = 10;  // charging mode ignores the BRIGHTNESS setting

inline uint8_t fromPercent(uint8_t percent) {
    return percent * 255 / 100;
}

inline uint8_t lit(PorkchopMode mode, uint8_t brightnessPercent) {
    return mode == PorkchopMode::CHARGING ? kChargingLevel : fromPercent(brightnessPercent);
}

// Dimming never makes the screen brighter than it already is.
inline uint8_t dimmed(uint8_t currentLevel, uint8_t dimPercent) {
    const uint8_t level = fromPercent(dimPercent);
    return level < currentLevel ? level : currentLevel;
}

} // namespace ScreenBrightness
