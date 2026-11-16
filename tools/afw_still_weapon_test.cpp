#include "../mod/src/afwseed.h"
#include <cstdio>
using namespace afwref;
int main(){const int W=32,H=32;float k[88]{};for(int c=0;c<3;c++){float*p=k+20*c;p[3]=.1f;p[4]=p[9]=p[14]=1;p[16]=-1;p[17]=1;p[18]=1;p[19]=-1;}for(int i=60;i<68;i++)k[i]=32;k[70]=1;
 std::vector<float> fresh(W*H*3,0),held(W*H*3,0);std::vector<u32> za(W*H,(asU(.1f/.3f)&~63u)|32u),zb=za;for(int i=0;i<W*H;i++){fresh[3*i]=1;held[3*i+1]=1;}
 Src a{{W,H,fresh.data()},{W,H,za.data()}},b{{W,H,held.data()},{W,H,zb.data()}};afwseed::SCfg cfg;Out o;afwseed::SStats st;int fail=0;
 auto test=[&](const char*n,bool expectHeld){afwseed::warpS(k,a,b,true,true,cfg,o,st);int at=3*(16*W+16);bool pass=o.c[at+(expectHeld?1:0)]>.9f;printf("%s: %s\n",n,pass?"PASS":"FAIL");fail+=!pass;};
 test("moving hands use fresh image",false);cfg.handsStill=true;test("still weapon preserves own-eye highlight without color agreement",true);
 std::fill(zb.begin(),zb.end(),(asU(.1f/.5f)&~63u)|32u);test("different-depth surface cannot preserve stale highlight",false);
 std::fill(zb.begin(),zb.end(),asU(.1f/.3f)&~63u);test("world behind weapon cannot count as held foreground",false);return fail?1:0;}
