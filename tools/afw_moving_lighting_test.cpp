#include "../mod/src/afwseed.h"
#include <cstdio>
using namespace afwref;
struct Image{std::vector<float> c;std::vector<u32>d;};
static Image render(int W,float eye,float xcenter,float angle){Image o;o.c.resize(W*W*3);o.d.resize(W*W);float cs=cosf(angle),sn=sinf(angle);
 for(int y=0;y<W;y++)for(int x=0;x<W;x++){int i=y*W+x;float rx=2*(x+.5f)/W-1,ry=1-2*(y+.5f)/W;float t=(sn*(xcenter-eye)-cs*.45f)/(sn*rx-cs);float wx=eye+rx*t,wy=ry*t,wz=-t;
 bool hit=t>0&&fabsf(cs*(wx-xcenter)-sn*(wz+.45f))<.12f&&fabsf(wy)<.12f;
 float z=hit?t:6.f;o.d[i]=(asU(.1f/z)&~63u)|(hit?32u:0u);
 if(hit){float vx=eye-wx,vy=-wy,vz=-wz,vl=sqrtf(vx*vx+vy*vy+vz*vz);vx/=vl;vy/=vl;vz/=vl;
 float lx=.15f,lz=sqrtf(1-lx*lx);float hx=vx+lx,hy=vy,hz=vz+lz,hl=sqrtf(hx*hx+hy*hy+hz*hz);float spec=powf(fmaxf(0,(sn*hx+cs*hz)/hl),96.f);float diffuse=.15f+.04f*sinf((cs*(wx-xcenter)-sn*(wz+.45f))*50);
 for(int c=0;c<3;c++)o.c[3*i+c]=diffuse+.65f*spec;
 }else{o.c[3*i]=.05f;o.c[3*i+1]=.1f;o.c[3*i+2]=.3f;}}
 return o;}
int main(){int W=192;float k[88]{};for(int c=0;c<3;c++){float*p=k+20*c;p[3]=.1f;p[4]=p[9]=p[14]=1;p[16]=-1;p[17]=1;p[18]=1;p[19]=-1;}k[0]=-.032f;k[20]=k[40]=.032f;for(int i=60;i<68;i++)k[i]=W;
 int failures=0;for(float da:{-.025f,-.01f,0.f,.01f,.025f,.10f}){auto F=render(W,-.032f,.01f,.12f+da),H=render(W,.032f,0,.12f),T=render(W,.032f,.01f,.12f+da);
 Src a{{W,W,F.c.data()},{W,W,F.d.data()}},b{{W,W,H.c.data()},{W,W,H.d.data()}};afwseed::GripT g;g.mask=1;g.reach=1.2f;g.a[0][2]=g.b[0][2]=-.45f;g.b[0][0]=.01f;g.q[0][1]=sinf(da/2);g.q[0][3]=cosf(da/2);
 double errors[2]{};int samples=0,own=0;for(int on=0;on<2;on++){afwseed::SCfg cfg;cfg.grid=3;cfg.early=.5f;cfg.movingHandsOwn=on;Out out;afwseed::SStats stats;afwseed::warpS(k,a,b,true,true,cfg,out,stats,nullptr,0,&g);
  for(int i=0;i<W*W;i++)if(T.d[i]&32u){errors[on]+=fabsf(out.c[3*i]-T.c[3*i]);if(on){samples++;own+=out.src[i]==4;}}
 }if(fabsf(da)<=.0251f){failures+=errors[1]>=errors[0]*.75||own==0;}else{failures+=fabs(errors[1]-errors[0])>1e-6;}printf("rotation %.3f rad target pixels%d own%d mean lighting error fresh %.6f own %.6f\n",da,samples,own,errors[0]/samples,errors[1]/samples);}
return failures?1:0;
}
