#include "../mod/src/body_render_trace.h"
#include <cstdio>
using namespace body_render_trace;
int main(){Trace t;int failed=0,samples=0;int64_t time=0;
 for(unsigned f=0;f<100;f++){
   time+=(f%2?11000000:22000000);Sample s;s.frame=f;s.epoch=1;s.time=time;s.mask=(1u<<Count)-1;
   for(int j=0;j<Count;j++)s.p[j][0]=float(double(time)*1e-9)*10;
   auto r=t.note(s);for(int j=0;j<Count;j++)if(r.mask&(1u<<j)){samples++;failed+=r.residual[j]>.0001f;}
   // An earlier intermediate camera value must not become the next sample.
   Sample early=s;early.p[0][0]+=5;t.note(early);t.note(s);
 }
 printf("variable cadence and repeated cameras: %d samples, %d failures\n",samples,failed);
 Trace jitter;int seen=0;
 for(unsigned f=0;f<10;f++){Sample s;s.frame=f;s.epoch=2;s.time=int64_t(f)*14000000;s.mask=(1u<<Count)-1;
  for(auto &p:s.p)p[0]=f%2?1.f:-1.f;auto r=jitter.note(s);for(int j=0;j<Count;j++)seen+=(r.mask&(1u<<j)) && r.residual[j]>3.9f;}
 printf("whole-body alternating offset detected: %d joint samples\n",seen);
 Sample reset;reset.frame=100;reset.epoch=3;reset.time=2000000000;reset.mask=127;
 auto r=jitter.note(reset);r=jitter.note(reset);failed+=r.mask!=0;
 const float matrix[16]={0,1,0,0,-1,0,0,0,0,0,1,0,10,20,30,1};
 const float local[3]={2,3,4}; float world[3]{};
 failed+=!pointToWorld(matrix,local,world) || world[0]!=7 || world[1]!=22 || world[2]!=34;
 failed+=!pointToCameraCm(matrix,100,world) || world[0]!=2 || world[1]!=3 || world[2]!=4;
 failed+=!pointToWorld(matrix,nullptr,world) || world[0]!=10 || world[1]!=20 || world[2]!=30;
 failed+=pointToCameraCm(matrix,0,world);
 return failed||seen==0?1:0;}
