#include "../mod/src/afwseed.h"
#include <cstdio>
using namespace afwref;
int main(){
 const int W=128,H=128; float k[88]{};
 for(int c=0;c<3;c++){float*p=k+20*c;p[3]=.1f;p[4]=p[9]=p[14]=1;p[16]=-1;p[17]=1;p[18]=1;p[19]=-1;}
 for(int i=60;i<68;i++)k[i]=128;k[70]=1;
 std::vector<float> fresh(W*H*3),held(W*H*3);std::vector<u32> da(W*H),db(W*H);
 afwseed::GripT g;g.mask=1;g.reach=1.2f;g.q[0][3]=1;g.a[0][2]=g.b[0][2]=-.3f;g.b[0][0]=.0234375f; // five pixels of hand movement
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){
   int i=y*W+x;bool a=x>=45&&x<85&&y>=40&&y<88,b=x>=40&&x<80&&y>=40&&y<88;
   da[i]=(asU(.1f/(a?.3f:6.f))&~63u)|(a?32u:0u);db[i]=(asU(.1f/(b?.3f:6.f))&~63u)|(b?32u:0u);
   fresh[3*i+(a?0:2)]=1;held[3*i+(b?1:2)]=1;
 }
 Src a{{W,H,fresh.data()},{W,H,da.data()}},b{{W,H,held.data()},{W,H,db.data()}};
 afwseed::SCfg cfg;cfg.grid=3;Out out;afwseed::SStats stats;int failures=0;
 auto run=[&]{afwseed::warpS(k,a,b,true,true,cfg,out,stats,nullptr,0,&g);};
 auto check=[&](const char*name,bool yes){printf("%s: %s\n",name,yes?"PASS":"FAIL");failures+=!yes;};
 cfg.movingHandsOwn=false;run();check("negative control flashes other-eye shading",out.c[3*(64*W+65)]>.9f);
 cfg.movingHandsOwn=true;run();check("advected interior keeps own-eye highlight",out.c[3*(64*W+65)+1]>.9f);
 check("vacated strip does not retain old hand",out.c[3*(64*W+43)+1]<.1f);
 g.mask=0;run();check("no grip cannot preserve moving history",out.c[3*(64*W+65)]>.9f);
 g.mask=1;g.b[0][2]=-.32f;run();check("depth disagreement rejects held surface",out.c[3*(64*W+65)]>.9f);
 return failures?1:0;
}
