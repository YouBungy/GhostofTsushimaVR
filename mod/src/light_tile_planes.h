#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>

namespace light_tile_planes {
// Row-vector, camera-relative VP. Native light culling uses n.position - d,
// X planes increasing left-to-right and Y planes decreasing top-to-bottom.
// Extract directly, avoiding far-point cross products through the wrong origin.
inline bool plane(const float *vp, int axis, double ndc, float *out) {
    if (!vp || !out || axis<0 || axis>1 || !std::isfinite(ndc)) return false;
    double q[4], length=0;
    for (int r=0;r<4;++r) {
        q[r]=(axis ? -1.:1.)*(double(vp[r*4+axis])-ndc*vp[r*4+3]);
        if (!std::isfinite(q[r])) return false;
        if(r<3) length+=q[r]*q[r];
    }
    if (!(length>1e-16 && length<1e16)) return false;
    length=std::sqrt(length);
    float result[4];
    for(int r=0;r<4;++r) {
        result[r]=float((r==3 ? -q[r]:q[r])/length);
        if(!std::isfinite(result[r])) return false;
    }
    std::memcpy(out,result,sizeof result);
    return true;
}
// Do not touch either native array unless BOTH complete replacements validate.
// Counts are native tile counts, capacities include the extra boundary plane.
// Padding beyond count+1 stays owned by the original builder.
inline bool grid(const float *vp,const float *rect,int nx,int ny,
                 int xCapacity,float *x,int yCapacity,float *y) {
    constexpr int maxTiles=512;
    if(!vp||!rect||!x||!y||nx<1||ny<1||nx>maxTiles||ny>maxTiles||
       xCapacity<=nx||yCapacity<=ny) return false;
    const auto xp=reinterpret_cast<std::uintptr_t>(x),yp=reinterpret_cast<std::uintptr_t>(y);
    const auto xb=std::uintptr_t(nx+1)*16,yb=std::uintptr_t(ny+1)*16;
    if(xp+xb<xp||yp+yb<yp||!(xp+xb<=yp||yp+yb<=xp)) return false;
    for(int i=0;i<16;++i) if(!std::isfinite(vp[i])) return false;
    for(int i=0;i<4;++i) if(!std::isfinite(rect[i])||std::fabs(rect[i])>1.01f) return false;
    if(!(rect[0]<rect[2]&&rect[1]<rect[3])) return false;
    float xs[maxTiles+1][4],ys[maxTiles+1][4];
    for(int i=0;i<=nx;++i)
        if(!plane(vp,0,double(rect[0])+(double(rect[2])-rect[0])*i/nx,xs[i])) return false;
    for(int i=0;i<=ny;++i)
        if(!plane(vp,1,double(rect[3])+(double(rect[1])-rect[3])*i/ny,ys[i])) return false;
    std::memcpy(x,xs,xb);std::memcpy(y,ys,yb);
    return true;
}
}
