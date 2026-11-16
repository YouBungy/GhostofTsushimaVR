#include "../mod/src/world_ui_frame.h"
#include <cstdio>
#include <cstdlib>
#include <limits>
static void check(bool v,const char *s){if(!v){std::fprintf(stderr,"FAIL %s\n",s);std::exit(1);}}
static bool near(float a,float b){return std::fabs(a-b)<0.00005f;}
static afwm::Anc anchor(float x,float yaw,float scale=1){afwm::Anc a{};a.ok=true;a.o[0]=x;
 const float c=std::cos(yaw)*scale,s=std::sin(yaw)*scale;
 a.L[0]=c;a.L[2]=s;a.L[4]=scale;a.L[6]=-s;a.L[8]=c;return a;}
static void local(const afwm::Anc&a,const float w[3],float p[3]){float inv[9];check(afwm::inv3(a.L,inv),"fixture inverse");
 for(int i=0;i<3;i++){p[i]=0;for(int j=0;j<3;j++)p[i]+=inv[i*3+j]*(w[j]-a.o[j]);}}
int main(){afwm::Pose raw{},published{};raw.q[3]=published.q[3]=1;
 const float world[3]={2,1.5f,-4};float input[3],out[3],expected[3];float oldError=0;
 // One fixed world marker, varying UI lag and game translation/yaw/scale.
 for(int tick=0;tick<240;tick++){int lag=tick%4;
 auto ui=anchor((tick-lag)*.013f,(tick-lag)*.003f,1.5f);
 auto scene=anchor(tick*.013f,tick*.003f,1.5f);
 local(ui,world,input);local(scene,world,expected);
 check(world_ui_frame::point(input,ui,scene,raw,published,out),"valid mapping");
 for(int c=0;c<3;c++){check(near(out[c],expected[c]),"world point independent of UI age");oldError=fmaxf(oldError,fabsf(input[c]-expected[c]));}}
 check(oldError>.01f,"negative control reproduces visible unsynchronized movement");
 auto identity=anchor(0,0);published.p[0]=.7f;published.q[1]=std::sin(.3f);published.q[3]=std::cos(.3f);
 raw.p[0]=.2f;float point[3]={.5f,1,-2};
 check(world_ui_frame::point(point,identity,identity,raw,published,out),"published pose transform");
 check(near(out[0],.7f+cosf(.6f)*.3f+sinf(.6f)*-2),"published yaw/translation x");
 check(near(out[2],-sinf(.6f)*.3f+cosf(.6f)*-2),"published yaw/translation z");
 {// A hand-attached icon (bow ammo) while the character strafes 4 m/s: the hand keeps its room place.
  afwm::Pose r{},p{};r.q[3]=p.q[3]=1;float worst=0,viaWorld=0;const float hand[3]={-.2f,1.2f,-.4f};
  for(int tick=0;tick<240;tick++){int lag=tick%4;const float dt=1.f/72;
   auto ui=anchor((tick-lag)*4*dt,0),scene=anchor(tick*4*dt,0);float o[3],w[3];
   check(world_ui_frame::handPoint(hand,r,p,o),"hand point mapping");
   check(world_ui_frame::point(hand,ui,scene,r,p,w),"world mapping of the same point");
   for(int c=0;c<3;c++){worst=fmaxf(worst,fabsf(o[c]-hand[c]));viaWorld=fmaxf(viaWorld,fabsf(w[c]-hand[c]));}}
  check(worst<0.00005f,"hand-attached icon moved with the character's travel");
  check(viaWorld>.1f,"negative control: the world route should drag the icon by the strafe");
  float o[3];check(world_ui_frame::handPoint(point,raw,published,o)&&near(o[0],out[0])&&near(o[2],out[2]),"hand point still gets the scene's published transform");
  float bad3[3]={std::numeric_limits<float>::infinity(),0,0};o[0]=42;check(!world_ui_frame::handPoint(bad3,raw,published,o)&&o[0]==42,"invalid hand point rejected");}
 {const float a[3]={0,1,-2},eye0[3]={0,1.7f,0},offset[2]={.2f,.1f};float fixed[3];
  check(world_ui_frame::center(a,eye0,offset,fixed),"image-time center");
  float drift=0;afwm::Pose r{},p{};r.q[3]=p.q[3]=1;
  for(int i=0;i<90;i++){float eye[3]={.3f*std::sin(i*.1f),1.7f,0},late[3],mapped[3];
   check(world_ui_frame::center(a,eye,offset,late),"late center control");
   check(world_ui_frame::point(fixed,identity,identity,r,p,mapped),"fixed center mapping");
   for(int c=0;c<3;c++){check(near(mapped[c],fixed[c]),"world center unchanged while UI image held");drift=fmaxf(drift,fabsf(late[c]-fixed[c]));}}
  check(drift>.01f,"negative control: latest-pose offset moves the icon");}
 auto bad=identity;bad.ok=false;out[0]=42;
 check(!world_ui_frame::point(point,identity,bad,raw,published,out)&&out[0]==42,"invalid anchor leaves output intact");
 bad=identity;for(float &v:bad.L)v=0;
 check(!world_ui_frame::point(point,identity,bad,raw,published,out),"singular anchor rejected");
 point[0]=std::numeric_limits<float>::quiet_NaN();
 check(!world_ui_frame::point(point,identity,identity,raw,published,out),"invalid point rejected");
 std::printf("World UI frame tests PASS; old-path displacement %.4f m\n",oldError);
}
