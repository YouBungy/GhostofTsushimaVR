#include "../mod/src/afwseed.h"
#include <cstdio>
using namespace afwref;
int main(){const int W=64,H=64;float k[88]{};for(int c=0;c<3;c++){float*p=k+20*c;p[3]=.1f;p[4]=p[9]=p[14]=1;p[16]=-1;p[17]=1;p[18]=1;p[19]=-1;}k[40]=.5f;for(int i=60;i<68;i++)k[i]=64;k[70]=1;
 std::vector<float> color(W*H*3,0);std::vector<u32> dep(W*H,asU(.1f/6)&~63u);
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){int i=y*W+x;bool foreground=y>=24&&y<40; color[3*i+(foreground?0:2)]=1;if(foreground)dep[i]=(asU(.1f/.3f)&~63u)|32u;}
 Src a{{W,H,color.data()},{W,H,dep.data()}},b=a;afwseed::SCfg cfg;cfg.grid=3;Out old,now;afwseed::SStats os,ns;cfg.safeFill=false;afwseed::warpS(k,a,b,true,true,cfg,old,os);cfg.safeFill=true;afwseed::warpS(k,a,b,true,true,cfg,now,ns);
 int oldGhost=0,newGhost=0,newBlack=0,newFill=0;for(int y=27;y<37;y++)for(int x=24;x<60;x++){int i=y*W+x;oldGhost+=old.c[3*i]>.5f;newGhost+=now.c[3*i]>.5f;newBlack+=now.c[3*i]+now.c[3*i+2]<.1f;newFill+=now.src[i]==5;}
 printf("horizontal occluder: foreground dragged into unseen world old=%d new=%d, black=%d, background fill=%d\n",oldGhost,newGhost,newBlack,newFill);
 return !(oldGhost>0 && newGhost<oldGhost && newBlack==0 && newFill>0);
}
