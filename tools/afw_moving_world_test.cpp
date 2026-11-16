#include "../mod/src/afwseed.h"
#include <cstdio>
#include <cstring>
using namespace afwref;
int main() {
    constexpr int W=32,H=32; float k[88]{};
    for(int c=0;c<3;c++){float* p=k+20*c;p[3]=.1f;p[4]=p[9]=p[14]=1;p[16]=-1;p[17]=1;p[18]=1;p[19]=-1;}
    for(int i=60;i<68;i++)k[i]=32;k[70]=1;
    std::vector<float> fresh(W*H*3,0),held(W*H*3,0);
    for(int i=0;i<W*H;i++){fresh[i*3]=1;held[i*3+1]=1;}
    float depth=.02f;u32 z;memcpy(&z,&depth,4);z &= ~48u;
    std::vector<u32> dz(W*H,z),hz(W*H,z|16u);
    Src a{{W,H,fresh.data()},{W,H,dz.data()}},b{{W,H,held.data()},{W,H,hz.data()}};
    afwseed::SCfg cfg;Out out;afwseed::SStats st;int fail=0;
    auto run=[&](const char* name,bool mask,bool hero,bool expectFresh){cfg.heldMoveBit=mask;
        afwseed::warpS(k,a,b,hero,hero,cfg,out,st);
        auto i=3*(16*W+16);bool pass=expectFresh?out.c[i]>.9f:out.c[i+1]>.9f;
        printf("%s: %s\n",name,pass?"PASS":"FAIL");fail+=!pass;};
    run("negative control: unmarked history keeps old animation",false,false,false);
    run("moving world uses valid fresh image",true,false,true);
    std::fill(hz.begin(),hz.end(),z);run("static world preserves own-eye shading",true,false,false);
    std::fill(hz.begin(),hz.end(),z|16u);run("unknown mask is not interpreted",false,false,false);
    // Held foreground must not be mistaken for independently animated world.
    std::fill(hz.begin(),hz.end(),z|16u|32u);
    cfg.heldMoveBit=false;afwseed::warpS(k,a,b,true,true,cfg,out,st);auto baseline=out.c;
    cfg.heldMoveBit=true;afwseed::warpS(k,a,b,true,true,cfg,out,st);
    bool same=baseline==out.c;printf("held foreground retains existing ladder: %s\n",same?"PASS":"FAIL");fail+=!same;
    return fail?1:0;
}
