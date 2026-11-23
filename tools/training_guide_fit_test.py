"""Replay actual child Guide publication across native/VR ownership transitions."""
import argparse
from pathlib import Path
import subprocess

root=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--compiler',type=Path,required=True)
p.add_argument('--source',type=Path,default=root/'mod/src/gotvr.cpp')
a=p.parse_args();s=a.source.read_text()
start=s.index('    if (cnt==634) {',s.index('// No engine frame read for adult/unknown rigs'))
end=s.index('        if(spk>=0 && sp.owner.matches',start)
actual=s[start:end]+'\n    }\n'
pre=r'''
#include <cstdio>
#include "training_sword.h"
#include <atomic>
#include <cassert>
#include <cstdio>
#include <cstdlib>
using u8=unsigned char;using u64=uint64_t;
static int lock=0;
static void AcquireSRWLockShared(int*p){assert(!*p);*p=1;}static void ReleaseSRWLockShared(int*p){assert(*p);*p=0;}
static void AcquireSRWLockExclusive(int*p){AcquireSRWLockShared(p);}static void ReleaseSRWLockExclusive(int*p){ReleaseSRWLockShared(p);}
static auto &trainingGuideLock=lock;
static native_hand_item::Sample youngHeldItem;
static training_sword::GripFit trainingFit;
static training_sword::Guide trainingGuide;
static fing::Hand fingD[2];static fbik::Arm armsD[2];
static avatar_rig::Owner owner{0x10000,4,634};
static unsigned tick=10;static u64 now=1000;
static avatar_rig::Owner rigOwner(u8*,int cnt){auto o=owner;o.joints=cnt;return o;}
static unsigned frameCtr(){return tick;}static u64 GetTickCount64(){return now;}
static void check(bool b,const char*s){if(!b){fprintf(stderr,"FAIL %s\n",s);std::exit(1);}}
static void publish(int cnt,float*pose,bool nativeTraining){
 u8*nd=nullptr;
 @PUBLISH@
}
static void handShape(native_hand_item::Sample::HandShape &shape,fing::Hand &hand){
 shape={};hand={};hand.nf=2;shape.count=6;
 for(int f=0;f<2;++f){auto&chain=hand.f[f];chain.n=3;chain.first=0;chain.thumb=false;
  for(int k=0;k<3;++k){int i=f*3+k;chain.j[k]=560+i;shape.joint[i]=chain.j[k];shape.parent[i]=k?i:0;
   shape.relative[i].t[0]=k==0?1.f:k==2?-1.f:0.f;shape.relative[i].t[1]=k==1?1.f:0.f;shape.relative[i].t[2]=float(f);}
 }
}
'''
tests=r'''
int main(){
 float pose[634*16]{};
 youngHeldItem.valid=true;youngHeldItem.supportPoseValid=true;
 youngHeldItem.owner=owner;youngHeldItem.frame=tick;youngHeldItem.buffer=pose;
 trainingFit.owner=owner;trainingFit.rightReady=trainingFit.leftReady=true;
 for(int k=0;k<3;++k)trainingFit.right.R[k*4]=trainingFit.left.R[k*4]=1;
 handShape(trainingFit.shape[0],fingD[0]);handShape(trainingFit.shape[1],fingD[1]);
 for(int h=0;h<2;++h){armsD[h].hand=h?559:523;armsD[h].frame=true;armsD[h].fl[0]=1;armsD[h].tl[1]=1;}
 trainingFit.left.t[2]=-15;
 const auto cached=trainingFit;const float z[3]={0,0,1};
 for(bool held:{true,false,true,false,true})for(float angle:{-.9f,0.f,.7f,1.5f}){
  const auto rotation=fbik::axisAngle(z,angle);memcpy(youngHeldItem.local.R,rotation.m,sizeof rotation.m);
  youngHeldItem.local.t[0]=7;youngHeldItem.handShape[1]={};
  if(held)check(trainingFit.apply(youngHeldItem,fingD,100),"production held solve uses cached fit first");
  publish(634,pose,held);
  check(trainingGuide.valid,"same owner fitted guide remains available");
  check(!memcmp(trainingGuide.local.R,trainingFit.right.R,sizeof trainingFit.right.R),"published grip must match cached solver grip across native ownership");
  check(!memcmp(trainingGuide.local.t,trainingFit.right.t,sizeof trainingFit.right.t),"published grip position matches cached solver");
  check(trainingGuide.palmValid[1],"cached palm anchor preserved outside the VR-owned job");
  check(trainingGuide.supportValid&&trainingGuide.palmValid[0],"current valid left may reuse cached support during native gestures");
  // Controller correction and the actual owning-hand item application cancel
  // the same grip: native animation changes cannot rotate the displayed blade.
  fing::Aff controller{},hand;float saved[9]={1,0,0,0,1,0,0,0,1};memcpy(controller.R,saved,sizeof saved);
  check(training_sword::acceptedRotation(controller,saved,saved,trainingGuide.local,hand),"accepted adult rotation usable");
  const auto displayed=fing::mul(hand,trainingFit.right);
  for(int k=0;k<9;++k)check(fabsf(displayed.R[k]-controller.R[k])<.00001f,"one coherent guide/solver item rotation");
 }
 youngHeldItem.supportPoseValid=false;youngHeldItem.supportValid=false;youngHeldItem.handShape[0]={};
 publish(634,pose,false);
 check(trainingGuide.valid&&!trainingGuide.supportValid&&!trainingGuide.palmValid[0],"missing current left must not revive cached support/fingers");
 youngHeldItem.supportPoseValid=true;publish(634,pose,false);
 check(trainingGuide.supportValid&&trainingGuide.palmValid[0],"returning valid left can reuse same fit");
 check(!memcmp(&cached,&trainingFit,sizeof cached),"guide publication never relearns or mutates fit");
 auto valid=youngHeldItem;youngHeldItem.owner.epoch++;publish(634,pose,false);check(!trainingGuide.valid,"different rig epoch cannot reuse fit");
 youngHeldItem=valid;youngHeldItem.frame++;publish(634,pose,false);check(!trainingGuide.valid,"stale pose frame refuses guide");
 youngHeldItem=valid;youngHeldItem.buffer=nullptr;publish(634,pose,false);check(!trainingGuide.valid,"wrong pose buffer refuses guide");
 youngHeldItem=valid;youngHeldItem.valid=false;publish(634,pose,false);check(!trainingGuide.valid,"invalid source refuses guide");
 youngHeldItem=valid;trainingFit={};publish(634,pose,false);check(!trainingGuide.valid,"unlearned fit cannot publish animation grip as calibration");
 trainingGuide.valid=true;trainingGuide.at=777;publish(655,pose,true);check(trainingGuide.at==777,"adult publication path untouched");
 puts("PASS actual child guide publication: coherent cached grip/palm across native/VR transitions, owner/frame/buffer/invalid/unlearned controls; adult untouched");
}
'''
out=root/'build/tests/training-guide-fit';out.mkdir(parents=True,exist_ok=True)
cpp=out/'test.cpp';exe=out/'test.exe';cpp.write_text(pre.replace('@PUBLISH@',actual)+tests)
compiler=a.compiler/'clang++.exe' if a.compiler.is_dir() else a.compiler
subprocess.run([str(compiler),'-std=c++17','-O2','-static','-I',str(root/'mod/src'),str(cpp),'-o',str(exe)],check=True)
subprocess.run([str(exe)],check=True)
