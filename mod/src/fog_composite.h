#pragma once
#include <cmath>

namespace fog_composite {
// Native 7E96B0 supplies CS175's UV-to-ray coefficients. Its horizontal
// coefficient is inverseVP.row0, while UV spans [0,1] and clip X spans [-1,1].
// Validate the complete native tuple before correcting only that coefficient.
// Already-corrected or unfamiliar layouts are left alone.
inline bool repair(float *rays, const float *inverse) {
    if (!rays || !inverse) return false;
    float expected[9];
    for (int c=0;c<3;++c) {
        expected[c]=inverse[c];
        expected[3+c]=-2.0f*inverse[4+c];
        expected[6+c]=-inverse[c]+inverse[4+c]+inverse[12+c];
    }
    float norm=0;
    for (int i=0;i<9;++i) {
        if (!std::isfinite(expected[i]) || !std::isfinite(rays[i]) ||
            std::fabs(expected[i]-rays[i])>2e-5f*(1.0f+std::fabs(expected[i]))) return false;
        if(i<3) norm+=expected[i]*expected[i];
    }
    if (!(norm>1e-8f && norm<1e4f)) return false;
    for (int c=0;c<3;++c) rays[c]=2.0f*expected[c];
    return true;
}
}
