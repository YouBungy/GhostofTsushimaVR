#include "../mod/src/afwseed.h"
#include <cstdio>
#include <cstdlib>
using namespace afwseed;
static void check(bool ok,const char* name){if(!ok){std::fprintf(stderr,"FAIL %s\n",name);std::exit(1);}}
static bool same(f3 a,f3 b){return std::fabs(a.x-b.x)<1e-6f && std::fabs(a.y-b.y)<1e-6f && std::fabs(a.z-b.z)<1e-6f;}
int main(){
    float pixels[4*2*3];uint32_t masks[2*2]{};
    const f3 world{.2f,.3f,.1f},hand{.8f,.4f,.3f};
    for(int y=0;y<2;y++)for(int x=0;x<4;x++){
        f3 v=x<2?world:hand;int i=(y*4+x)*3;pixels[i]=v.x;pixels[i+1]=v.y;pixels[i+2]=v.z;
    }
    Src src;src.c={4,2,pixels};src.d={2,2,masks};
    SrcCam s{&src,0,2,2,.1f,true,.6f};f2 uv{.49f,.5f};
    check(same(worldColorFootprint(s,uv,false),src.c.sample(uv)),"uniform world must keep bilinear exactly");
    masks[1]=masks[3]=32;
    check(!same(src.c.sample(uv),world),"negative control must contain mixed hand color");
    check(same(worldColorFootprint(s,uv,false),world),"upscaled color footprint imported neighboring hand into world");
    check(same(worldColorFootprint(s,uv,true),src.c.sample(uv)),"foreground shading changed");
    s.hero=false;
    check(same(worldColorFootprint(s,uv,false),src.c.sample(uv)),"unknown mask treated nearby wall as hand");
    s.hero=true;
    for(f2 edge : {f2{0,0},f2{0,1},f2{.1f,.5f}})
        check(same(worldColorFootprint(s,edge,false),src.c.sample(edge)),"clamp or exact texel center changed");
    for(auto& m:masks)m=32;
    check(same(worldColorFootprint(s,uv,false),src.c.sample(uv)),"empty world footprint produced black/NaN");
    std::puts("PASS: world/hand color footprints, unequal resolutions, foreground, unknown mask, clamp and empty footprint");
}
