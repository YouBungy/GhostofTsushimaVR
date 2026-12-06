#pragma once
#include <cstdint>

namespace scabbard_pickup {
// Two presses while the same left grip owns the sheath. A trigger already held
// at pickup, after tracking loss, or across a scene change is not a press.
struct DoubleTap {
    static constexpr std::uint64_t windowMs = 350;
    bool ready = false, wasDown = true, pending = false;
    std::uint64_t first = 0;
    bool step(bool eligible, bool down, std::uint64_t now) {
        if (!eligible) {
            *this = {};
            return false;
        }
        if (pending && (now < first || now - first > windowMs)) pending = false;
        const bool press = ready && down && !wasDown;
        wasDown = down;
        if (!down) ready = true;
        if (!press) return false;
        if (pending) {
            pending = false;
            return true;
        }
        first = now;
        pending = true;
        return false;
    }
};
}
