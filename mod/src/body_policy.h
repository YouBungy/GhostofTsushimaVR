#pragma once
#include <cmath>
#include <cstdint>
namespace body_policy {
// Per-consumer monotonic elapsed time, independent of the coarse OS tick clock.
struct DeltaClock {
    int64_t previous=0;
    bool initialized=false;
    float step(int64_t now, int64_t frequency, float limit=.1f) {
        if(frequency<=0 || now<0)return 0;
        if(!initialized) { previous=now; initialized=true; return 0; }
        if(now<=previous)return 0;
        const double seconds=double(now-previous)/double(frequency);
        previous=now;
        return float(seconds>limit?limit:seconds);
    }
};
inline float blend(float dt, float tau) {
    return dt > 0 && std::isfinite(dt) ? (tau > 0 ? 1.0f - std::exp(-dt / tau) : 1.0f) : 0.0f;
}
// Position history belongs to world axes. The character's model axes can turn
// when walking backwards or sideways, even without any headset/stick turn.
struct UnderFollow {
    float held[2]{}, filtered[2]{};
    void step(float x, float y, bool hold, bool fresh, float dt, float tau) {
        if (!std::isfinite(x) || !std::isfinite(y)) return;
        if (!hold) { held[0] = x; held[1] = y; }
        if (fresh) {
            const float k = tau <= 0 ? 1.0f : blend(dt, tau);
            for (int i = 0; i < 2; ++i) filtered[i] += (held[i] - filtered[i]) * k;
        }
    }
    void model(const float *n, float limit, float *out) const {
        out[0] = out[1] = 0;
        for (int i = 0; i < 2; ++i) {
            const float *v = n + 4*i;
            const float norm = v[0]*v[0]+v[1]*v[1]+v[2]*v[2];
            if (std::isfinite(norm) && norm > 1e-6f)
                out[i] = (filtered[0]*v[0]+filtered[1]*v[1])/norm;
        }
        const float length = std::hypot(out[0],out[1]);
        if (length > limit && length > 0) { out[0] *= limit/length; out[1] *= limit/length; }
    }
};
}
