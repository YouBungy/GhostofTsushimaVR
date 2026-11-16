#include "../mod/src/afwseed.h"
#include <cstdio>
using namespace afwref;
int main() {
 const int W=64,H=32; float k[88]{};
 for(int c=0;c<3;c++){float* p=k+20*c;p[3]=.1f;p[4]=p[9]=p[14]=1;p[16]=-1;p[17]=1;p[18]=1;p[19]=-1;}
 for(int i=60;i<68;i++)k[i]=(i%2)?H:W;
 for(int shift : {0,2})for(int phase=0;phase<4;phase++) {
  k[0]=k[20]=shift*.0625f;
  std::vector<u32> depth(W*H,asU(.01f));
  std::vector<float> colour(W*H*3,.1f);
  for(int y=0;y<H;y++)depth[y*W+16+phase]=asU(.05f);
  for(int y=0;y<H;y++)colour[(y*W+16+phase)*3]=1;
  Src source{};source.d={W,H,depth.data()};afwseed::SrcCam cam{&source,0,W,H,.1f,false,.6f};
  source.c={W,H,colour.data()};
  afwseed::SCfg cfg;cfg.grid=3;std::vector<afwseed::Seed> seeds;afwseed::SStats st;
  afwseed::seedMap(K{k},cam,W/2,H/2,cfg,seeds,st,0);
  int near=0;for(const auto& s:seeds)near+=s.ok && s.z<9;
  Out output;afwseed::SStats resolved;afwseed::warpS(k,source,source,false,false,cfg,output,resolved);
  int recovered=0,falseNear=0;for(int y=2;y<H-2;y++)for(int x=2;x<W-2;x++) {
   bool expected=x==16+phase+shift,actual=output.c[(y*W+x)*3]>.55f;
   recovered+=expected && actual;falseNear+=!expected && actual;
  }
  printf("shift %d phase %d: fine cells %llu, near seeds %d, final strip %d/%d, false strip %d\n",shift,phase,(unsigned long long)st.cells2,near,recovered,H-4,falseNear);
  if(shift) { printf(" row:");for(int x=12;x<26;x++)if(output.c[((H/2)*W+x)*3]>.2f)printf(" x%d=%.2f(depth %.3f,class %u)",x,output.c[((H/2)*W+x)*3],output.d[(H/2)*W+x],output.src[(H/2)*W+x]);printf("\n"); }
 }
}
