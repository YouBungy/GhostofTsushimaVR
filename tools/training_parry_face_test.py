"""Check actual parry turn policy against the child lesson's premature timeout."""
from pathlib import Path
import argparse
import subprocess

root=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--compiler',type=Path,required=True)
p.add_argument('--source',type=Path,default=root/'mod/src/gotvr.cpp')
a=p.parse_args()
s=a.source.read_text(encoding='utf-8')
start=s.index('struct FaceTurn {')
depth=0
for end in range(s.index('{',start),len(s)):
    depth+=(s[end]=='{')-(s[end]=='}')
    if depth==0:
        end=s.index(';',end)+1
        break
face=s[start:end]
start=s.index('if (cbt::g_parryImpact && ft.turning && ftBegan &&')
end=s.index(' { static int ns',start)
condition=s[start:end]
source=r'''
#include <cstdint>
#include <cmath>
#include <cstdio>
#include <cassert>
using u8=unsigned char;using u32=uint32_t;using u64=uint64_t;
namespace cbt {
static int parFaceMinMs=1000,parFaceWinMs=1500,parFaceFollowMs=900;
static float parFaceDegS=140,parFacePastDeg=4;
static bool g_parryImpact=true;
namespace trainingNative {
struct Context {bool training=false;};static bool child=true;
static Context context(){return {child};}
}
ACTUAL_FACE
}
static bool stop(cbt::FaceTurn &ft,u64 tf,u64 ftBegan,float a){
 ACTUAL_CONDITION return true;
 return false;
}
int main(){
 // Reported unfinished child turns: 15/17/6/12 degrees remain at 703/719ms.
 for(float angle:{15.f,17.f,6.f,12.f}){
  cbt::FaceTurn ft;ft.start(1000);ft.turning=true;ft.dir=1;
  cbt::trainingNative::child=true;
  assert(!stop(ft,1703,1000,angle)&&"child turn expired before facing the parried opponent");
  cbt::trainingNative::child=false;assert(stop(ft,1703,1000,angle));
 }
 cbt::trainingNative::child=true;
 cbt::FaceTurn ft;ft.start(1000);ft.turning=true;ft.dir=1;
 assert(stop(ft,1200,1000,2));assert(stop(ft,1200,1000,-4));
 cbt::g_parryImpact=false;assert(!stop(ft,1703,1000,17));cbt::g_parryImpact=true;
 // Use the actual turn step for both directions: an opponent moving away can
 // remain outside tolerance at 700ms, then settle. It must finish smoothly and
 // remain bounded even if no headset feedback arrives at all.
 for(float sign:{-1.f,1.f}){
  cbt::FaceTurn turn;turn.start(1000);u64 began=0,finished=0;float yaw=0;
  for(u64 t=1000;t<4500;t+=16){
   const float a=(t<1720?sign*40:sign*70-yaw);
   if(stop(turn,t,began,a)){turn.cancel();finished=t;break;}
   const bool was=turn.turning;int done=0;
   const float step=turn.step(t,.016f,a,150,&done);
   if(!was&&turn.turning)began=t;
   assert(std::isfinite(step)&&fabsf(step)<=2.241f);yaw+=step;
   if(!turn.live(t)){finished=t;break;}
  }
  assert(finished>1700&&finished<4500);
  assert(turn.ended||!turn.live(finished));
  cbt::FaceTurn noFeedback;noFeedback.start(1000);u64 expired=0;
  for(u64 t=1000;t<4500;t+=16){noFeedback.step(t,.016f,sign*80,150,nullptr);if(!noFeedback.live(t)){expired=t;break;}}
  assert(expired&&expired<=4216); // 3s from t0, plus bounded200ms final step window
 }
 puts("PASS actual child parry completion: unfinished700ms, face/reached exits, bounded no-feedback and unchanged adult timeout");
}
'''.replace('ACTUAL_FACE',face).replace('ACTUAL_CONDITION',condition)
# initializer_list is needed by the explicit test trajectories, not production.
source='#include <initializer_list>\n'+source
out=root/'build/training-parry-face-check';out.mkdir(parents=True,exist_ok=True)
cpp=out/'actual.cpp';cpp.write_text(source,encoding='utf-8');exe=out/'actual.exe'
compiler=a.compiler/'clang++.exe' if a.compiler.is_dir() else a.compiler
subprocess.run([str(compiler),'-std=c++17','-O2','-static',str(cpp),'-o',str(exe)],check=True)
subprocess.run([str(exe)],check=True)
