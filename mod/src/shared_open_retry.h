#pragma once
#include <cstdint>

namespace shared_open_retry {
// Retry a temporarily unavailable publication without spinning in the XR loop.
// A different generation is eligible immediately; incompatible GPUs remain a
// separate, permanent rejection in the host.
struct State {
    int32_t generation=0;
    uint32_t attempts=0;
    uint64_t nextMs=0;
    bool ready(int32_t value,uint64_t now) const {
        return generation!=value || now>=nextMs;
    }
    uint32_t failed(int32_t value,uint64_t now) {
        if(generation!=value){generation=value;attempts=0;}
        const uint32_t shift=attempts<3?attempts:3;
        const uint32_t delay=125u<<shift;
        if(attempts<UINT32_MAX)++attempts;
        nextMs=now+delay;
        return delay;
    }
    void reset(){*this={};}
};
}
