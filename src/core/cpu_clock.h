// CPU clock policy: 80 MHz on quiet screens, 240 MHz for everything else.
// Kept hardware-free so we can unit test it on native; porkchop.cpp applies it.
#pragma once

#include <stdint.h>

#include "porkchop_mode.h"

namespace CpuClock {

static constexpr uint32_t kFullMhz = 240;
static constexpr uint32_t kIdleMhz = 80;     // WiFi and the 80 MHz APB clock need at least this
static constexpr uint32_t kQuietMs = 5000;   // stay at full clock this long after the last activity

struct Inputs {
    PorkchopMode mode;
    bool inputActive;    // a key or G0 is down
    bool freeRange;      // FREE RANGE switches modes by itself
    bool reconActive;    // NetworkRecon scanning, or paused while something else uses the radio
    bool c5Active;       // JanusHog UART link is up or searching
    bool wifiConnected;  // joined to an AP (uploads, file transfer)
};

// Screens that do no capture, upload or long SD work of their own.
// HASHES and TRACKS run TLS uploads, so they are left out. Unknown modes get full clock.
inline bool isQuietMode(PorkchopMode mode) {
    switch (mode) {
        case PorkchopMode::IDLE:
        case PorkchopMode::MENU:
        case PorkchopMode::SETTINGS:
        case PorkchopMode::BADGES:
        case PorkchopMode::ABOUT:
        case PorkchopMode::COREDUMP:
        case PorkchopMode::DIAGDATA:
        case PorkchopMode::FLEXES:
        case PorkchopMode::BOAR_BROS:
        case PorkchopMode::UNLOCKABLES:
        case PorkchopMode::BOUNTY:
        case PorkchopMode::CHARGING:
            return true;
        default:
            return false;
    }
}

inline bool needsFullClock(const Inputs& in) {
    return !isQuietMode(in.mode) || in.inputActive || in.freeRange ||
           in.reconActive || in.c5Active || in.wifiConnected;
}

// Goes up at once, comes down only after kQuietMs without a reason for full clock.
// Both calls return the clock to run at, in MHz.
class Governor {
public:
    uint32_t raise(uint32_t nowMs) {
        lastActiveMs = nowMs;
        started = true;
        return kFullMhz;
    }

    uint32_t update(const Inputs& in, uint32_t nowMs) {
        if (!started || needsFullClock(in)) return raise(nowMs);
        return (nowMs - lastActiveMs >= kQuietMs) ? kIdleMhz : kFullMhz;
    }

private:
    uint32_t lastActiveMs = 0;
    bool started = false;
};

} // namespace CpuClock
