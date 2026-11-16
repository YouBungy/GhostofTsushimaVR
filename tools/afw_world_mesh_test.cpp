#include "../mod/src/afwseed.h"
#include <cstdio>
using namespace afwref;
int main(){
 const int W=64,H=32;float k[88]{};
 for(int c=0;c<3;c++){float* p=k+20*c;p[3]=.1f;p[4]=p[9]=p[14]=1;p[16]=-1;p[17]=1;p[18]=1;p[19]=-1;}
 for(int i=60;i<68;i++)k[i]=(i%2)?H:W;
 std::vector<u32> depth(W*H,asU(.01f));Src source{};source.d={W,H,depth.data()};
 afwseed::SrcCam cam{&source,0,W,H,.1f,false,.6f}; afwseed::SCfg cfg;cfg.grid=3;
 int errors=0;auto test=[&](const char* n,bool p){printf("%s: %s\n",n,p?"PASS":"FAIL");errors+=!p;};
 auto draw=[&](bool edges,afwseed::SStats& st){cfg.worldEdges=edges;std::vector<afwseed::Seed> m;afwseed::seedMap(K{k},cam,W/2,H/2,cfg,m,st,0);return m;};
 afwseed::SStats flat;draw(true,flat);test("flat world retains coarse mesh",flat.cells2==0 && flat.cells4>0);
 // Thin world strip falls between grid-4 vertices; grid-2 has its depth.
 for(int y=0;y<H;y++)depth[y*W+18]=asU(.05f);
 afwseed::SStats old,now;auto before=draw(false,old);auto after=draw(true,now);
 test("negative control misses world-only detail",old.cells2==0);
 test("world silhouette activates fine mesh",now.cells2>0 && now.cells4>0);
 int nearOld=0,nearNew=0;for(auto s:before)nearOld+=s.ok && s.z<9;for(auto s:after)nearNew+=s.ok && s.z<9;
 test("fine mesh recovers thin world seeds",nearNew>nearOld);
 std::fill(depth.begin(),depth.end(),0u);for(int y=0;y<H;y++)depth[y*W+18]=asU(.002f);
 afwseed::SStats sky;draw(true,sky);test("distant branch against sky gets fine mesh",sky.cells2>0);
 std::fill(depth.begin(),depth.end(),0u);afwseed::SStats clear;draw(true,clear);test("empty sky stays coarse",clear.cells2==0);
 return errors?1:0;
}
