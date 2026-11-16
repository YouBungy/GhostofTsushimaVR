#include "../mod/src/afwseed.h"
#include <cstdio>
using namespace afwref;
int main(){
 const int W=64,H=32;int failures=0,controls=0,cases=0;
 for(int axis:{0,1})for(int shift:{-2,0,2})for(int phase=0;phase<4;phase++){
  float k[88]{};for(int c=0;c<3;c++){float* p=k+20*c;p[3]=.1f;p[4]=p[9]=p[14]=1;p[16]=-1;p[17]=1;p[18]=1;p[19]=-1;}
  for(int i=60;i<68;i++)k[i]=(i%2)?H:W;
  k[axis]=k[20+axis]=shift*(axis?-4.0f/H:4.0f/W);
  std::vector<u32> depth(W*H,asU(.01f));std::vector<float> color(W*H*3,.1f);
  for(int y=0;y<H;y++)for(int x=0;x<W;x++)if((axis?y:x)==16+phase){depth[y*W+x]=asU(.05f);color[(y*W+x)*3]=1;}
  Src src{};src.d={W,H,depth.data()};src.c={W,H,color.data()};
  for(bool repair:{false,true}){
   afwseed::SCfg cfg;cfg.grid=3;cfg.worldEdges=repair;Out out;afwseed::SStats stats;afwseed::warpS(k,src,src,false,false,cfg,out,stats);
   int missing=0,ghost=0;for(int y=2;y<H-2;y++)for(int x=2;x<W-2;x++){
    bool expected=(axis?y:x)==16+phase+shift,actual=out.c[(y*W+x)*3]>.55f;
    missing+=expected&&!actual;ghost+=!expected&&actual;
   }
   if(repair){++cases;if(missing||ghost){++failures;printf("FAIL axis%d shift%d phase%d missing%d ghost%d\n",axis,shift,phase,missing,ghost);}}
   else controls+=missing||ghost;
  }
 }
 printf("Thin world final pixels: %d cases, %d failures, %d negative controls expose defect\n",cases,failures,controls);
 return failures||!controls?1:0;
}
