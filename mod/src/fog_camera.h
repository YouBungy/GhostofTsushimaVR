#pragma once
#include <cmath>
#include <cstring>

namespace fog_camera {
// The scene VP intentionally uses the left eye as its relative origin. Native
// fog constructs rays by normalizing inverse-VP points without subtracting that
// relative eye offset. Rebase only the fog camera to the actual eye: absolute
// world->clip and clip->world remain identical, while those points become rays.
inline bool rebase(float *vp, float *inv, float *origin, float maxOffset) {
    if (!std::isfinite(maxOffset) || maxOffset <= 0) return false;
    for (int i=0;i<16;++i)
        if (!std::isfinite(vp[i]) || !std::isfinite(inv[i])) return false;
    for (int i=0;i<3;++i) if (!std::isfinite(origin[i])) return false;
    const float w=inv[11];
    if (std::fabs(w)<1e-9f || std::fabs(inv[3])>std::fabs(w)*1e-5f ||
        std::fabs(inv[7])>std::fabs(w)*1e-5f) return false;
    float delta[3]; double length2=0;
    for (int i=0;i<3;++i) { delta[i]=inv[8+i]/w; length2+=double(delta[i])*delta[i]; }
    if (!std::isfinite(length2) || length2<1e-8 || length2>double(maxOffset)*maxOffset) return false;
    float p[16], q[16], o[3]; std::memcpy(p,vp,sizeof p); std::memcpy(q,inv,sizeof q);
    for (int j=0;j<4;++j)
        p[12+j]+=delta[0]*vp[j]+delta[1]*vp[4+j]+delta[2]*vp[8+j];
    for (int i=0;i<4;++i) for (int j=0;j<3;++j) q[4*i+j]-=inv[4*i+3]*delta[j];
    for (int i=0;i<3;++i) o[i]=origin[i]+delta[i];
    for (int i=0;i<16;++i) if (!std::isfinite(p[i]) || !std::isfinite(q[i])) return false;
    for (float v:o) if (!std::isfinite(v)) return false;
    std::memcpy(vp,p,sizeof p); std::memcpy(inv,q,sizeof q); std::memcpy(origin,o,sizeof o);
    return true;
}
}
