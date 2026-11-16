#include "../mod/src/afwseed.h"
#include <cstdio>
using namespace afwref;
int main(){const int W=96,H=96;float k[128]{};for(int c=0;c<3;c++){float*p=k+20*c;p[3]=.1f;p[4]=p[9]=p[14]=1;p[16]=-1;p[17]=1;p[18]=1;p[19]=-1;}for(int i=60;i<68;i++)k[i]=96;k[70]=1;
int failures=0;for(float move:{.1f,.2f,.3f,.5f,.8f})for(int radius:{8,16,24,32}){
 k[40]=move;k[41]=move;std::vector<float> col(W*H*3);std::vector<u32> dep(W*H);
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){int i=y*W+x;bool fg=abs(x-W/2)<radius||abs(y-H/2)<radius;col[3*i+(fg?0:2)]=1;dep[i]=(asU(.1f/(fg?.3f:6.f))&~63u)|(fg?32u:0u);}
 Src a{{W,H,col.data()},{W,H,dep.data()}},b=a;afwseed::SCfg cfg;cfg.grid=3;cfg.diagonalFill=false;Out before,after;afwseed::SStats st;afwseed::warpS(k,a,b,true,true,cfg,before,st);cfg.diagonalFill=true;afwseed::warpS(k,a,b,true,true,cfg,after,st);
 int oldBlack=0,newBlack=0,changed=0,red=0;for(int i=0;i<W*H;i++){oldBlack+=before.c[3*i]+before.c[3*i+2]<.1f;newBlack+=after.c[3*i]+after.c[3*i+2]<.1f;if(before.c[3*i]!=after.c[3*i]||before.c[3*i+2]!=after.c[3*i+2]){changed++;red+=after.c[3*i]>.1f;}}
 failures+=newBlack>oldBlack || changed!=oldBlack-newBlack || red!=0;
 printf("move%.1f radius%d black%d ->%d changed%d foreground%d\n",move,radius,oldBlack,newBlack,changed,red);
}
return failures?1:0;}
