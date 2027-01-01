// Porkchop core state machine
#pragma once

#include <Arduino.h>
#include <functional>
#include <vector>

#include "porkchop_mode.h"

// Events for async callbacks
enum class PorkchopEvent : uint8_t {
    NONE = 0,
    MODE_CHANGE,
    ML_RESULT,
    GPS_FIX,
    GPS_LOST,
    HANDSHAKE_CAPTURED,
    NETWORK_FOUND,
    DEAUTH_SENT,
    ROGUE_AP_DETECTED,
    OTA_AVAILABLE,
    LOW_BATTERY
};

// Event callback type
using EventCallback = std::function<void(PorkchopEvent, void*)>;

class Porkchop {
public:
    Porkchop();
    
    void init();
    void update();
    
    // Mode control
    void setMode(PorkchopMode mode);
    PorkchopMode getMode() const { return currentMode; }
    
    // Event system
    void postEvent(PorkchopEvent event, void* data = nullptr);
    void registerCallback(PorkchopEvent event, EventCallback callback);
    
    // Stats
    uint32_t getUptime() const;
    uint16_t getHandshakeCount() const;  // Gets from OinkMode
    uint16_t getNetworkCount() const;     // Gets from OinkMode
    uint16_t getDeauthCount() const;      // Gets from OinkMode
    
private:
    PorkchopMode currentMode;
    PorkchopMode previousMode;
    
    uint32_t startTime;
    uint16_t handshakeCount;
    uint16_t networkCount;
    uint16_t deauthCount;

    // Boot mode auto-entry
    bool bootModePending = false;
    PorkchopMode bootModeTarget = PorkchopMode::IDLE;
    uint32_t bootModeStartMs = 0;
    bool bootModeFreeRange = false;  // boot into FREE RANGE supervisor

    // FREE RANGE: auto-switch WARHOG (moving) <-> DO NO HAM (still/no fix),
    // by GPS net displacement from an anchor point (see porkchop.cpp)
    bool freeRangeActive = false;
    uint32_t frLastCheck = 0;
    uint32_t frNoFixSince = 0;
    uint32_t frFixSettleUntil = 0;   // ignore position until this time after a (re)acquire
    bool     frHadFix = false;       // fix present last poll (detects re-acquisition)
    uint32_t frMovingSince = 0;      // DNH: how long we've been beyond FR_DEPART_M from the anchor
    uint32_t frStillSince = 0;       // WARHOG: how long we've stayed within FR_PROGRESS_M of the anchor
    bool     frAnchorValid = false;  // anchor lat/lon are set
    double   frAnchorLat = 0;        // reference point: park spot (DNH) / last progress point (WARHOG)
    double   frAnchorLon = 0;
    void enableFreeRange();
    void updateFreeRange();
    
    // Event queue with max capacity to prevent memory exhaustion
    static constexpr size_t MAX_EVENT_QUEUE_SIZE = 32;  // Prevent runaway allocations
    struct EventItem {
        PorkchopEvent event;
        void* data;
    };
    std::vector<EventItem> eventQueue;
    std::vector<std::pair<PorkchopEvent, EventCallback>> callbacks;
    
    void processEvents();
    void handleInput();
    void updateMode();
};
