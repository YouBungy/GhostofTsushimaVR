#pragma once
#include <cstdint>
// GoTVR companion extension, not an export in unmodified upstream Cheeky.
// Begin/End bracket exactly one synchronous NGX evaluation on the same thread.
// No GPU resource ownership transfers; pointers only identify the live call.
// flags (companion v0.6.3-gotvr-afw2; "reserved", must-be-zero, in afw1 - an afw1 runtime refuses a non-zero value and the evaluation runs as before):
//   CHEEKY_HOST_AFW_NATIVE_STEREO - the host renders both eyes itself; the eye and its projection only place the fovea on that eye's forward axis.
constexpr uint32_t CHEEKY_HOST_AFW_NATIVE_STEREO=1u;
// afw3 accepts bit 2 only alongside a native-eye context. Same v1 ABI.
constexpr uint32_t CHEEKY_HOST_AFW_PACK_CENTER_MOTION=2u;
struct CheekyHostAfwV1 {
    uint32_t size=sizeof(CheekyHostAfwV1), version=1;
    uint32_t eye=~0u, width=0, height=0, flags=0;
    uint64_t frame=0, epoch=0;
    const void *command=nullptr, *handle=nullptr, *parameters=nullptr;
    float projection[2][16]{};
};
using CheekyBeginHostAfwV1=uint64_t (*)(const CheekyHostAfwV1*);
using CheekyEndHostAfwV1=void (*)(uint64_t);

namespace cheeky_motion {
inline bool eligible(bool enabled, bool automatic, int preset, int major) {
    return enabled && automatic && preset==11 && major>=310;
}
// An afw2 companion rejects unknown flags before it opens any scope. Retry
// metadata only. The actual DLSS evaluation must always run exactly once.
inline uint64_t begin(CheekyBeginHostAfwV1 fn, CheekyHostAfwV1& view, bool requested, bool& packed) {
    packed=false;
    if(requested && view.flags==CHEEKY_HOST_AFW_NATIVE_STEREO) {
        view.flags|=CHEEKY_HOST_AFW_PACK_CENTER_MOTION;
        const auto token=fn(&view);
        view.flags=CHEEKY_HOST_AFW_NATIVE_STEREO;
        if(token){packed=true;return token;}
    }
    return fn(&view);
}
}
