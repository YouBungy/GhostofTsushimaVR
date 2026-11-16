#include "../mod/src/roll_body.h"
#include "../mod/src/locomotion_action.h"
#include "../mod/src/pose_blend.h"
#include <cstdio>
#include <cstdlib>
static void check(bool ok,const char*m){if(!ok){fprintf(stderr,"FAIL %s\n",m);exit(1);}}
int main(){
 using namespace roll_body;State s;
 check(s.step(1,1,1,3,.01f,Motion::Recovery,true,true).weight==0,"recovery alone cannot hold body");
 check(s.step(1,1,2,3,.01f,Motion::Normal,true,true).capture,"capture native normal pose");
 check(s.step(1,1,2,3,.01f,Motion::Dodge,true,true).weight==0,"ordinary dodge remains native and preserves pre-roll pose");
 check(s.step(1,1,3,3,.01f,Motion::Roll,true,true).weight==1,"roll uses normal body immediately");
 check(s.step(1,1,4,3,.01f,Motion::Recovery,true,true).weight==1,"no second drop in roll recovery");
 float w=s.step(1,1,5,3,.02f,Motion::Normal,true,true).weight;
 check(w>0 && w<1,"blend out into locomotion");
 check(s.step(1,1,5,3,.02f,Motion::Normal,true,true).weight==w,"multiple jobs do not speed release");
 check(s.step(1,2,6,3,.01f,Motion::Roll,true,true).weight==0,"epoch invalidates previous body");
 s.step(1,2,7,3,.01f,Motion::Normal,true,true);s.step(1,2,8,3,.01f,Motion::Roll,true,true);
 check(s.step(1,2,9,3,.01f,Motion::Roll,false,true).weight==0,"disable releases immediately");
 check(s.step(1,2,10,3,.01f,Motion::Roll,true,true).weight==0,"disabled pose not reused");
 // Native recovery Stop may leave the last-launched hash unchanged for many ticks.
 // Previously this kept a normal pose frozen forever while the root travelled.
 s={};s.step(1,1,1,3,.01f,Motion::Normal,true,true);
 s.step(1,1,2,3,.01f,Motion::Roll,true,true);
 for(int tick=3;tick<40;tick++) {
   const bool active=locomotion_action::rollRecoveryActive(0xA1D13458236F7621ull,tick<6?0:1000);
   s.step(1,1,tick,3,.01f,active?Motion::Recovery:Motion::Normal,true,true);
 }
 check(s.weight==0,"stopped recovery releases held body even when launch hash persists");
 float a[48]{},b[48]{};for(int j=0;j<3;j++){a[j*16]=a[j*16+5]=a[j*16+10]=a[j*16+15]=1;b[j*16]=b[j*16+5]=b[j*16+10]=b[j*16+15]=1;a[j*16+12]=j*30.f;b[j*16+13]=j*30.f;}
 for(int j=0;j<3;j++){b[j*16]=0;b[j*16+1]=1;b[j*16+4]=-1;b[j*16+5]=0;}
 const int16_t parent[3]={-1,0,1};pose_blend::Scratch<3> scratch;
 pose_blend::mixPose(a,b,.5f,parent,3,nullptr,scratch);
 for(int j=1;j<3;j++){float d=0;for(int k=0;k<3;k++){float x=a[j*16+12+k]-a[(j-1)*16+12+k];d+=x*x;}check(fabsf(sqrtf(d)-30)<.001f,"transition retains bone length");}
 puts("PASS roll render pose: capture, confirmed roll/recovery, disable, epoch, repeated jobs, parent-relative lengths");
}
