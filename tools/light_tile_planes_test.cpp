#include "../mod/src/light_tile_planes.h"
#include <cassert>
#include <cstdio>
#include <limits>
#include <algorithm>
int main() {
    float vp[16]={1,0,0,0, 0,1,0,0, .2f,-.1f,-1e-6f,1, -6.4f,0,10,0};
    const float rect[4]={-1,-.75f,.875f,1};
    float x[24],y[24],beforeX[24],beforeY[24];
    std::fill_n(x,24,1234.f);std::fill_n(y,24,5678.f);
    assert(light_tile_planes::grid(vp,rect,4,3,6,x,6,y));
    for(int i=20;i<24;++i)assert(x[i]==1234.f);
    for(int i=16;i<24;++i)assert(y[i]==5678.f);
    for(int i=0;i<=4;++i)assert(std::fabs(x[i*4]*6.4f-x[i*4+3])<1e-6);
    for(int i=0;i<=3;++i)assert(std::fabs(y[i*4]*6.4f-y[i*4+3])<1e-6);
    std::memcpy(beforeX,x,sizeof x);std::memcpy(beforeY,y,sizeof y);
    auto unchanged=[&]{assert(!std::memcmp(x,beforeX,sizeof x)&&!std::memcmp(y,beforeY,sizeof y));};
    assert(!light_tile_planes::grid(vp,rect,4,3,4,x,6,y));unchanged();
    assert(!light_tile_planes::grid(vp,rect,0,3,6,x,6,y));unchanged();
    assert(!light_tile_planes::grid(vp,rect,513,3,514,x,6,y));unchanged();
    assert(!light_tile_planes::grid(vp,rect,4,3,6,x,6,x));unchanged();
    float bad[16];std::memcpy(bad,vp,sizeof bad);bad[5]=std::numeric_limits<float>::quiet_NaN();
    assert(!light_tile_planes::grid(bad,rect,4,3,6,x,6,y));unchanged();
    // X completes but Y degenerates at its first boundary: neither commits.
    std::memcpy(bad,vp,sizeof bad);bad[5]=0;bad[9]=1;
    assert(!light_tile_planes::grid(bad,rect,4,3,6,x,6,y));unchanged();
    const float inverted[4]={1,-1,-1,1};
    assert(!light_tile_planes::grid(vp,inverted,4,3,6,x,6,y));unchanged();
    puts("light tile planes: translated apex, padding, capacity, alias and transactional guards PASS");
}
