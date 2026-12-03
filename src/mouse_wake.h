#pragma once
#include <cstdint>
#include "devices.h"

inline bool KnownWakeReceiver(unsigned short vid, unsigned short pid) {
    return vid == 0x373B && (pid == 0x11D9 || pid == 0x11CF);
}

// Physical input proves activity, not a fresh battery percentage.
struct MouseWakeState {
    std::uint64_t lastInput = 0, lastRequest = 0;
    bool hasInput = false, hasRequest = false;
    bool Recent(std::uint64_t now) const {
        return hasInput && now >= lastInput && now - lastInput < 3000;
    }
    bool Input(std::uint64_t now, bool stale) {
        lastInput = now;
        hasInput = true;
        if (!stale || (hasRequest && now >= lastRequest && now - lastRequest < 2000)) return false;
        lastRequest = now;
        hasRequest = true;
        return true;
    }
    void Apply(DeviceStatus& status, std::uint64_t now) const {
        if (Recent(now)) status.asleep = false;
    }
};
