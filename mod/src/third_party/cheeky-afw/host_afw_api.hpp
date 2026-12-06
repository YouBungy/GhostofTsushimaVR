#pragma once
#include <cstdint>
// GoTVR companion extension, not an export in unmodified upstream Cheeky.
// Begin/End bracket exactly one synchronous NGX evaluation on the same thread.
// No GPU resource ownership transfers; pointers only identify the live call.
// flags (v0.6.3-gotvr-afw2; the field was "reserved", must-be-zero, in afw1):
//   CHEEKY_HOST_AFW_NATIVE_STEREO - the host renders BOTH eyes itself (no warp). The eye and its
//   projection are used to place the fovea on that eye's forward axis; AFW coverage stays off.
// An afw1 runtime rejects a non-zero value (Begin returns 0): the evaluation runs as before.
constexpr uint32_t CHEEKY_HOST_AFW_NATIVE_STEREO=1u;
// Extension 3 permits a session-local motion copy only for a bracketed native
// view. This does not change the exported ABI or the user's saved settings.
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
