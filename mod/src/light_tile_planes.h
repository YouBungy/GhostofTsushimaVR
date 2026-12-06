#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>

namespace light_tile_planes {
// The same-frame renderer marks its active phase explicitly. AER and AFW use
// the current main-camera eye set by its native temporal update.
inline bool sourceView(int xr, bool flat, bool mainCamera, int sameFramePhase, int cameraEye) {
    const int eye = sameFramePhase < 0 ? cameraEye : sameFramePhase;
    return xr == 4 && !flat && mainCamera && (eye == 0 || eye == 1);
}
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
inline bool grid(const float *vp,const int *viewport,const int *pixels,int nx,int ny,
                 int xCapacity,float *x,int yCapacity,float *y) {
    constexpr int maxTiles=512;
    constexpr int tile=16;
    if(!vp||!viewport||!pixels||!x||!y||nx<1||ny<1||nx>maxTiles||ny>maxTiles||
       xCapacity<=nx||yCapacity<=ny) return false;
    const auto xp=reinterpret_cast<std::uintptr_t>(x),yp=reinterpret_cast<std::uintptr_t>(y);
    const auto xb=std::uintptr_t(nx+1)*16,yb=std::uintptr_t(ny+1)*16;
    if(xp+xb<xp||yp+yb<yp||!(xp+xb<=yp||yp+yb<=xp)) return false;
    for(int i=0;i<16;++i) if(!std::isfinite(vp[i])) return false;
    const std::int64_t viewportWidth=std::int64_t(viewport[2])-viewport[0];
    const std::int64_t viewportHeight=std::int64_t(viewport[3])-viewport[1];
    const std::int64_t width=std::int64_t(pixels[2])-pixels[0],height=std::int64_t(pixels[3])-pixels[1];
    if(viewportWidth<=0||viewportHeight<=0||width<=0||height<=0||
       pixels[0]<viewport[0]||pixels[1]<viewport[1]||pixels[2]>viewport[2]||pixels[3]>viewport[3]||
       (width+tile-1)/tile!=nx||(height+tile-1)/tile!=ny) return false;
    const std::int64_t left=std::int64_t(pixels[0])-viewport[0],top=std::int64_t(pixels[1])-viewport[1];
    // The native lighting shader reads pixel 16*group + lane and planes
    // [group,group+1]. Only the last workgroup can be narrower than 16.
    float xs[maxTiles+1][4],ys[maxTiles+1][4];
    for(int i=0;i<=nx;++i)
        if(!plane(vp,0,2.0*(left+(i==nx?width:i*tile))/viewportWidth-1.0,xs[i])) return false;
    for(int i=0;i<=ny;++i)
        if(!plane(vp,1,1.0-2.0*(top+(i==ny?height:i*tile))/viewportHeight,ys[i])) return false;
    std::memcpy(x,xs,xb);std::memcpy(y,ys,yb);
    return true;
}
}
