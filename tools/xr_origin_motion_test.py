"""Exercise actual raw sword-motion code across LOCAL coordinate changes."""
from pathlib import Path
import argparse, subprocess

p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--compiler',type=Path,required=True)
p.add_argument('--root',type=Path)
p.add_argument('--source-root',type=Path)
p.add_argument('--source',type=Path)
a=p.parse_args()
root=a.root or next(q for q in Path(__file__).resolve().parents if (q/'mod/src/gotvr.cpp').exists())
source=a.source or (a.source_root or root)/'mod/src/gotvr.cpp'
out=root/'build/xr-origin-motion-check';out.mkdir(parents=True,exist_ok=True)
s=source.read_text(encoding='utf-8')
beg=s.index('struct XTip {');end=s.index('// 0.22.145 parry_contact_mode',beg)
block=s[beg:end]
beg=s.index('static bool stHandSpd()');end=s.index('static bool stRecHeavy()',beg)
builtin=s[beg:end]
pre=r'''
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
using u32=uint32_t;using u64=uint64_t;
namespace fp {static std::atomic<int> rigKind{655};static std::atomic<u64> rigEpoch{7};}
struct GvPose {float p[3]{},q[4]{0,0,0,1};};
struct GvHand {GvPose grip{};u32 poseValid=21;};
struct Shared {u32 poseSeq=0,inSeq=0,inActive=1,poseValid=1;int32_t hostRecenterSeq=1;GvHand hand[2];}shared,*S=&shared;
using GvShared=Shared;
static void logf(const char *,...){}
static u64 clockNow=1000;
static u32 *failedRead=nullptr;
template<class F>bool gvRead(u32 *seq,F f){f();return seq!=failedRead;}
static u64 qpcMs(){return clockNow;}
'''
tests=r'''
static void check(bool b,const char *s){if(!b){std::fprintf(stderr,"FAIL %s\n",s);std::exit(1);}}
static void reset(){shared={};S=&shared;failedRead=nullptr;clockNow+=1000;xtW=xtN=0;xtAt=0;xtPush();}
static void push(u64 delta=10){clockNow+=delta;xtPush();}
static bool motion(float *speed=nullptr){float n=0,p=0,v=0;bool ok=xtMotion(clockNow,80,n,p,v);if(speed)*speed=v;return ok;}
static void still(){reset();push();push();float v=1;check(motion(&v)&&v==0&&xtHandSpeed(clockNow,80)==0,"ordinary stationary samples");}
int main(){
 check(stHandSpd(),"existing actual hand-speed self-test retains its expected ordinary trajectory");
 still();shared.hostRecenterSeq++;shared.hand[1].grip.p[0]=1;push(2);
 check(!motion()&&xtHandSpeed(clockNow,80)<0,"coordinate jump inside 8ms throttle cannot create a swing/parry");
 push();float speed=1;check(motion(&speed)&&speed==0,"new-origin stationary pair primes without old history");
 still();shared.hostRecenterSeq++;shared.hand[1].grip.q[1]=std::sqrt(.5f);shared.hand[1].grip.q[3]=std::sqrt(.5f);push();
 check(!motion(),"coordinate rotation cannot create tip travel");push();check(motion(&speed)&&speed==0,"rotation primes current coordinate samples");
 still();shared.hostRecenterSeq++;check(!motion()&&xtHandSpeed(clockNow,80)<0,"consumer refuses old origin before next producer sample");
 still();failedRead=&shared.poseSeq;push();failedRead=nullptr;check(!motion(),"torn outer publication discards motion");
 push();check(!motion(),"first coherent sample after torn read only primes");push();check(motion(),"two coherent samples restore motion");
 still();failedRead=&shared.inSeq;push();failedRead=nullptr;check(!motion(),"torn input publication discards motion");
 still();failedRead=&shared.poseSeq;check(!motion()&&xtHandSpeed(clockNow,80)<0,"consumer refuses torn pose publication");failedRead=nullptr;
 for(int mode=0;mode<4;mode++){
  still();if(mode==0)shared.poseValid=0;else if(mode==1)shared.inActive=0;else if(mode==2)shared.hand[1].poseValid=0;else S=nullptr;
  push();S=&shared;shared.poseValid=1;shared.inActive=1;shared.hand[1].poseValid=21;
  check(!motion(),"missing tracking/shared input cannot bridge history");push();check(!motion(),"recovered input primes once");
 }
 reset();shared.hostRecenterSeq=0;xtPush();push();check(motion(),"initial origin zero is valid");
 reset();for(int i=0;i<10;i++){shared.hand[1].grip.p[0]+=.04f;push();}
 check(motion(&speed)&&std::fabs(speed-4)<.01f&&std::fabs(xtHandSpeed(clockNow,80)-4)<.01f,"ordinary same-origin 4m/s movement unchanged");
 const int before=xtN;push(2);check(xtN==before,"ordinary 8ms throttle unchanged");
 fp::rigKind=634;trainingAxisEpoch=0;reset();push();
 check(xtN==0&&!motion(),"child samples wait for a fitted sword on the current rig");
 trainingAxisEpoch=fp::rigEpoch.load();trainingAxisXR[0]=1;trainingAxisXR[1]=trainingAxisXR[2]=0;
 push();push();auto sample=xt[(xtW+63)%64];
 check(std::fabs(sample.p[0]-.85f)<.00001f&&std::fabs(sample.p[2])<.00001f,
       "child speed tip follows the calibrated socket axis");
 shared.hand[1].grip.q[0]=std::sqrt(.5f);shared.hand[1].grip.q[3]=std::sqrt(.5f);push();
 check(motion(&speed)&&speed<.0001f,"rolling about the fitted wooden blade cannot manufacture tip speed");
 shared.hand[1].grip.p[1]=.08f;push();
 check(motion(&speed)&&speed>1&&xtHandSpeed(clockNow,80)>1,"a child wrist translation still moves the blade");
 fp::rigEpoch=8;push();check(xtN==0&&!motion(),"a new child's rig epoch cannot consume the old fitted axis");
 fp::rigKind=655;reset();push();sample=xt[(xtW+63)%64];
 check(std::fabs(sample.p[2]+.85f)<.00001f&&std::fabs(sample.p[0])<.00001f,
       "returning adult uses the established controller-forward tip");
 std::puts("PASS actual XTip source: origin translation/rotation, pre-throttle reset, stale/torn readers, invalid recovery and unchanged motion");
}
'''
cpp=out/'xr-origin-motion.cpp';exe=out/'xr-origin-motion.exe'
cpp.write_text(pre+'namespace cbt {\n'+block+'}\n'+builtin+'using namespace cbt;\n'+tests,encoding='utf-8')
compiler=a.compiler/'clang++.exe' if a.compiler.is_dir() else a.compiler
subprocess.run([str(compiler),'-std=c++17','-O2','-static',str(cpp),'-o',str(exe)],check=True)
subprocess.run([str(exe)],check=True)
