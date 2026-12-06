#pragma once
#include <algorithm>

// A theatre frame is a single source image. The compositor can repeat it while
// the movie decoder, game, and headset each run on different clocks.
namespace theatre_pacing {
struct State {
    int pressureSeconds = 0;
    int recoverySeconds = 0;
};

inline int update(State& state, int current, int maximum, double hostFps,
                  double displayHz, double workMs, bool fullTheatreSample) {
    if (!fullTheatreSample || maximum <= 0 || displayHz < 1) {
        state = {};
        return maximum;
    }
    current = std::clamp(current, std::min(20, maximum), maximum);
    const bool spareTime = workMs > 0.0 && workMs < 700.0 / current;
    const bool displayHealthy = hostFps >= displayHz - 3;
    const bool producerLimited = spareTime &&
        (hostFps >= current + 3 || (current <= 20 && hostFps >= current - 1));
    if (displayHealthy || producerLimited) {
        state.pressureSeconds = 0;
        if (++state.recoverySeconds >= 2) {
            state.recoverySeconds = 0;
            int raise=std::max(2,maximum/12);
            // When the compositor already sustains its refresh rate and the
            // flat producer can afford that full budget, a slow ramp makes an
            // otherwise healthy 90 Hz screen repeat a 20-30 Hz menu.
            if(displayHealthy&&workMs>0.0&&workMs<700.0/maximum)
                raise=std::max(raise,std::min(maximum/4,(maximum-current)/2));
            return std::min(maximum,current+raise);
        }
    } else if (hostFps < current - 4) {
        state.recoverySeconds = 0;
        if (++state.pressureSeconds >= 2) {
            state.pressureSeconds = 0;
            const int minimum = std::min(20, maximum);
            // Protect a genuinely backlogged compositor. Limit each reduction
            // and allow room for it to show new source images during recovery.
            return std::clamp(std::max((current * 2) / 3, int(hostFps + 2)),
                              minimum, current);
        }
    } else {
        state = {};
    }
    return current;
}
}
