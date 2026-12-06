#pragma once
#include <cstdint>

namespace pad_recovery {
enum class Event { none, connected, rescan };

// The game can drop user 0 after an early disconnected probe. Only ask it to
// rescan while OpenXR is actually delivering focused samples. One probe in
// response to a rescan is not a recovered polling loop.
struct Watch {
    uint64_t lastSample = 0, lastUpdate = 0, missingSince = 0, stableSince = 0;
    unsigned attempts = 0;
    bool connected = false;

    Event step(uint64_t now, bool focused, uint64_t sample, uint64_t poll, bool hasWindow) {
        if (!focused) { *this = {}; return Event::none; }
        if (sample != lastSample) { lastSample = sample; lastUpdate = now; }
        if (!lastUpdate || now - lastUpdate >= 250) {
            missingSince = stableSince = 0;
            return Event::none;
        }
        if (poll && poll <= now && now - poll < 250) {
            if (!stableSince) stableSince = now;
            if (now - stableSince >= 400) {
                attempts = 0;
                missingSince = 0;
                if (!connected) { connected = true; return Event::connected; }
            }
            return Event::none;
        }
        stableSince = 0;
        if (!missingSince) missingSince = now;
        if (!hasWindow || attempts >= 2 || now - missingSince < (attempts ? 3000u : 1000u))
            return Event::none;
        connected = false;
        missingSince = now;
        ++attempts;
        return Event::rescan;
    }
};
}
