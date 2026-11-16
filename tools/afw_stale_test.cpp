#include "../mod/src/afwseed.h"
#include <cstdio>
using namespace afwref;
int main(){const int W=32;float k[88]{};for(int c=0;c<3;c++){float*p=k+20*c;p[3]=.1f;p[4]=p[9]=p[14]=1;p[16]=-1;p[17]=1;p[18]=1;p[19]=-1;}for(int i=60;i<68;i++)k[i]=W;
 std::vector<float> ca(W*W*3,0),cb(W*W*3,0);std::vector<u32> za(W*W,asU(.1f/6)&~63u),zb(W*W,asU(.1f/2)&~63u);
 for(int i=0;i<W*W;i++){ca[3*i+2]=1;cb[3*i]=1;}
 Src a{{W,W,ca.data()},{W,W,za.data()}},b{{W,W,cb.data()},{W,W,zb.data()}};afwseed::SCfg cfg;Out o;int errors=0,at=16*W+16;
 afwseed::PixelProbe probe{16,16,1,1};
 auto run=[&](){afwseed::SStats st;probe.samples.clear();afwseed::warpS(k,a,b,true,true,cfg,o,st,nullptr,0,nullptr,&probe);return o.c[3*at+2]>.9f;};
 auto test=[&](const char*n,bool ok){printf("%s: %s\n",n,ok?"PASS":"FAIL");errors+=!ok;};
 test("fresh image seeing past old surface rejects stale history",run());
 test("trace records the geometric stale reason",probe.samples.at(0).visibility.reasons == afwseed::StaleEvidence::Geometry);
 cfg.off=512;test("negative control displays vanished surface",!run());cfg.off=0;
 za[at+W+2]=asU(.1f/2)&~63u;
 test("5 by 3 minimum preserves silhouette beside projected point",!run());
 const auto visibility = probe.samples.at(0).visibility;
 test("trace distinguishes projected center from the depth that preserved the silhouette",
      visibility.projected && visibility.center > visibility.limit && visibility.nearest <= visibility.limit
      && visibility.minDx == 2 && visibility.minDy == 1);
 cfg.off=8192;test("row-only negative control erases same silhouette",run());
 return errors?1:0;
}
