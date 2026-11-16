#pragma once
#include <cmath>
#include <cstring>

namespace celestial_projection {
// The native angular query projects a unit directional quad as positions.
// A camera-relative VP containing the stereo origin offset is valid for world
// geometry, but not for this quad at infinity. Retain the eye's projection,
// rotation and jitter; remove only the origin translation from its last row.
inline bool angular(float *out, const float *relativeVP, const float *projection) {
    for (int i=0;i<16;++i)
        if (!std::isfinite(relativeVP[i]) || !std::isfinite(projection[i])) return false;
    std::memcpy(out,relativeVP,16*sizeof(float));
    std::memcpy(out+12,projection+12,4*sizeof(float));
    return true;
}
}
