#include "../mod/src/afwseed.h"
#include <cstdio>
#include <vector>
using namespace afwref;
int main() {
    constexpr int W=64,H=48;
    float k[128]{};
    for(int i=0;i<3;i++){float *c=k+20*i;c[3]=.1f;c[4]=c[9]=c[14]=1;c[16]=-1;c[17]=1;c[18]=1;c[19]=-1;}
    for(int i=60;i<68;i++)k[i]=i%2?H:W;
    k[75]=1;k[83]=2;k[84]=.35f;
    int failures=0;
    for(bool sky:{false,true}) {
        std::vector<u32> da(W*H,(asU(sky?0.f:.1f/8.f)&~63u)),db=da;
        std::vector<float> ca(W*H*3,.2f),cb=ca;
        for(int y=16;y<32;y++)for(int x=0;x<W;x++){
            int i=y*W+x;
            if(x>=30 && x<34){da[i]|=15u;ca[3*i]=.1f;ca[3*i+1]=.9f;ca[3*i+2]=1;}
            if(x>=22 && x<26){db[i]|=15u;cb[3*i]=.1f;cb[3*i+1]=.9f;cb[3*i+2]=1;}
        }
        Src a{},b{};a.d={W,H,da.data()};b.d={W,H,db.data()};a.c={W,H,ca.data()};b.c={W,H,cb.data()};
        afwseed::SCfg cfg;cfg.grid=3;
        int errors[2]{};
        for(int enabled=0;enabled<2;enabled++){
            g_trComp=enabled;Out o;afwseed::SStats stats;afwseed::warpS(k,a,b,true,true,cfg,o,stats);
            for(int y=18;y<30;y++)for(int x=20;x<36;x++){
                int i=y*W+x;errors[enabled]+=std::fabs(o.c[3*i+2]-ca[3*i+2])>.01f;
            }
        }
        printf("%s moving transparent: old wrong %d, corrected %d\n",sky?"sky":"opaque background",errors[0],errors[1]);
        failures+=errors[0]==0 || errors[1]!=0;
        // No coverage: keep the eye's own view-dependent world color.
        for(auto &d:da)d&=~15u;for(auto &d:db)d&=~15u;
        Out plain;afwseed::SStats stats;afwseed::warpS(k,a,b,true,true,cfg,plain,stats);
        const int old=24+24*W;
        failures+=fabsf(plain.c[3*old+2]-1.f)>.01f;
        // Low confidence coverage must not silently bypass the configured gate.
        da[old]|=1u;db[old]|=1u;
        Out weak;afwseed::warpS(k,a,b,true,true,cfg,weak,stats);
        failures+=fabsf(weak.c[3*old+2]-1.f)>.01f;
    }
    // Transparency cannot override foreground geometry or draw through a wall.
    for(int mode=0;mode<3;mode++) {
        std::vector<u32> da(W*H,(asU(.1f/(mode==0?.4f:8.f))&~63u)|15u);
        std::vector<u32> db(W*H,(asU(.1f/(mode==1?2.f:mode==2?.4f:8.f))&~63u)|15u);
        std::vector<float> ca(W*H*3,.2f),cb(W*H*3,.8f);
        Src a{},b{};a.d={W,H,da.data()};b.d={W,H,db.data()};a.c={W,H,ca.data()};b.c={W,H,cb.data()};
        afwseed::SCfg cfg;cfg.grid=3;Out off,on;afwseed::SStats stats;
        g_trComp=0;afwseed::warpS(k,a,b,true,true,cfg,off,stats);
        g_trComp=1;afwseed::warpS(k,a,b,true,true,cfg,on,stats);
        int changed=0;for(size_t i=0;i<off.c.size();i++)changed+=fabsf(off.c[i]-on.c[i])>1e-6f;
        printf("occlusion mode %d: changed channels %d\n",mode,changed);failures+=changed!=0;
    }
    g_trComp=1;
    printf("transparency ownership: %d failures\n",failures);return failures?1:0;
}
