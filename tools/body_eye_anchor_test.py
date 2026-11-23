"""Replay moving/stopping/standoff poses through the production placement block.

--source accepts the pre-repair gotvr.cpp as a negative control. No game launch.
"""
from pathlib import Path
import argparse, subprocess

root=Path(__file__).resolve().parents[1]
ap=argparse.ArgumentParser()
ap.add_argument('--compiler',type=Path,required=True)
ap.add_argument('--source',type=Path,default=root/'mod/src/gotvr.cpp')
args=ap.parse_args()
src=args.source.read_text()

def function(name):
    start=src.index('static bool '+name+'(')
    brace=src.index('{',start); level=1; end=brace+1
    while level:
        level+=(src[end]=='{')-(src[end]=='}');end+=1
    return src[start:end]

start=src.index('        if (!copied) { static body_policy::DeltaClock torsoClock;')
end=src.index('        if (!copied && g_ctOn) {',start)
block=src[start:end]
prelude=r'''
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdint>
#include "body_eye_anchor.h"
using u64=uint64_t;
struct Fp {int shouldersUnderEyes=1;float eyeFwdCm=3,lean=1;};static Fp g_fp;
struct Cfg {float unitsPerM=100;};static Cfg g_cfg;
static u64 now=10000;static u64 GetTickCount64(){return now;}
static void logf(const char*,...){}
namespace body_policy{struct DeltaClock{};static float blend(float dt,float tau){return 1-std::exp(-dt/tau);}}
static float poseDelta(body_policy::DeltaClock&){return 1.f/90;}
namespace avatar_rig{struct Owner{int id=0;bool matches(Owner o)const{return id==o.id;}};}
static avatar_rig::Owner rigOwner(void*,int cnt){return {cnt};}
namespace vrin{static std::atomic<int> bowHeld{0};static std::atomic<float> stickMag{0};static std::atomic<u64>stickAt{0};static u64 nowMs(){return now;}}
struct Arm{int sh;};static Arm armsD[2]={{0},{1}};
static std::atomic<int> armsReady{1},rigKind{655},ridingNow{0},g_jinMode{1},gameDrawn{1};
static std::atomic<float>gateW{0},speedMs{0},eyeLatUnits{-6},hzOut[2];
static std::atomic<u64>g_mythAnimUntil{0};
static float torsoRef[2]{},torsoWT=0;static int torsoRefN=0;static bool torsoEnabled=true;
static std::atomic<float>torsoW{0},torsoRefCm[2],torsoFwdCm{0},torsoLeftCm{0},soShiftCm{0},soEyeOffCm{0};
static std::atomic<u64>nTorso{0},nTorsoClamped{0},nSoCenter{0},nLatCenter{0},nShoulderFwd{0};
static body_eye_anchor::Reference bodyEyeReference;
static bool torsoUnderEnabled(){return torsoEnabled;}
static bool headRigidEnabled(){return true;}
static bool soWide(){return g_jinMode==21;}
'''
functions=function('torsoStep')+'\n'+function('soCenterStep')
if 'static bool bodyCenterStep(' in src: functions+='\n'+function('bodyCenterStep')
main=r'''
static int failures=0;
static void check(bool b,const char* why){if(!b){if(failures<12)std::printf("FAIL %s\n",why);++failures;}}
int main(){
  float h[3]={8,3,170},l[3]={2,18,145},r[3]={2,-18,145};
  check(bodyEyeReference.measure(h,l,r,1),"valid bind reference");
  check(std::fabs(bodyEyeReference.behind-6)<.001f,"neutral anatomical depth");
  float bad[3]={NAN,3,170};check(!bodyEyeReference.measure(bad,l,r,1),"bad bind rejected");
  bodyEyeReference.measure(h,l,r,1);
  for(int scenario=0;scenario<4;scenario++) {
    const float yaw=scenario*.7f;const float c=cosf(yaw),sn=sinf(yaw);
    for(int frame=0;frame<360;frame++) {
      now+=11;g_jinMode=scenario==3?21:1;
      speedMs=frame<90?2.f:frame<180?.2f:0.f;
      vrin::stickMag=frame<180?.5f:0.f;vrin::stickAt=now;
      // At the stop animation settles, then idle hold captures a different
      // pose a second later. The eye/shoulder relation must not jump with it.
      const float sway=frame<180?5*std::sin(frame*.17f):frame<270?3.f:-7.f;
      const float fwd=frame<180?-25.f:frame<270?-18.f:-4.f;
      const float side=scenario==3?23.f:12.f;
      const float head[3]={12,4,170},shift[2]={c*12-sn*4-12,sn*12+c*4-4};
      hzOut[0]=12;hzOut[1]=4;
      float p[3*16]{};
      for(int j=0;j<3;j++){
        p[j*16]=p[j*16+5]=p[j*16+10]=p[j*16+15]=1;
        const float x=fwd,y=side+sway+(j==0?18:j==1?-18:0);
        p[j*16+12]=c*x-sn*y;p[j*16+13]=sn*x+c*y;
        p[j*16+14]=j<2?145.f+std::sin(frame*.1f):90.f;
      }
      float original[48];memcpy(original,p,sizeof p);
      place(p,3,head,shift,yaw,yaw+.58f);
      // Independently derive the camera from its rigid-head offset + trims.
      const float eye[2]={c*(12+3)-sn*(4-6),sn*(12+3)+c*(4-6)};
      const float dx=.5f*(p[12]+p[28])-eye[0],dy=.5f*(p[13]+p[29])-eye[1];
      check(std::fabs(-sn*dx+c*dy)<.002f,"shoulders centered sideways during movement/stop/standoff");
      check(std::fabs(c*dx+sn*dy+9)<.002f,"fixed anatomical fore/aft offset across idle capture");
      for(int j=0;j<3;j++) {
        for(int k=0;k<12;k++)check(p[j*16+k]==original[j*16+k],"joint rotation/scale unchanged");
        check(p[j*16+14]==original[j*16+14],"vertical gait/crouch unchanged");
        check(std::fabs((p[j*16+12]-p[12])-(original[j*16+12]-original[12]))<.002f,"bone lengths unchanged");
      }
    }
  }
'''
if 'static bool bodyCenterStep(' in src:
    main+=r'''
  float p[48]{};p[13]=18;p[29]=-18;float before[48];memcpy(before,p,sizeof p);float eye[3]={10,0,170};
  rigKind=634;check(!bodyCenterStep(p,3,eye,0,true),"young Jin unchanged");rigKind=655;
  check(!bodyCenterStep(p,3,eye,0,false),"native animation ownership unchanged");
  vrin::bowHeld=1;check(!bodyCenterStep(p,3,eye,0,true),"bow behavior unchanged");vrin::bowHeld=0;
  g_fp.shouldersUnderEyes=0;check(!bodyCenterStep(p,3,eye,0,true),"existing opt out honored");
  check(!memcmp(p,before,sizeof p),"excluded owners untouched");
  check(body_eye_anchor::standoff(true,false,21),"story-started standoff recognized without trigger");
  check(!body_eye_anchor::standoff(false,true,21),"standoff setting honored");
'''
main+='std::printf("body placement: %d failure(s)\\n",failures);return failures?1:0;}\n'
out=root/'build/gpt-repair-20261123/body-check';out.mkdir(parents=True,exist_ok=True)
cpp=out/'check.cpp';exe=out/'check.exe'
cpp.write_text(prelude+functions+'\nstatic void place(float*pose,int cnt,const float H0[3],const float sh[2],float bY,float a){\nconst bool copied=false;const float s=1;void*nd=nullptr;bool underMoved=false;\n'+block+'}\n'+main)
subprocess.run([str(args.compiler/'clang++.exe'),'-std=c++17','-O2','-static','-I'+str(root/'mod/src'),str(cpp),'-o',str(exe)],check=True)
subprocess.run([str(exe)],check=True)
