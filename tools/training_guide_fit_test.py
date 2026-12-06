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
blend_start=s.find('        if(exitHave && cnt==634 && trainingItemPlaced)')
blend='' if blend_start<0 else s[blend_start:s.index('        if(exitHave && tweenCarry)',blend_start)]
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
 const auto swordOwner=rigOwner(nd,cnt);const auto swordFrame=frameCtr();
 @PUBLISH@
}
static bool finishBlend(int cnt,float *pose,bool exitHave,bool trainingItemPlaced){
 u8 *nd=nullptr;const auto poseFrame=frameCtr();bool moved=false;
 @BLEND@
 return moved;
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
 auto valid=youngHeldItem;const auto calibration=trainingGuide;now+=1500;
 auto missed=[&](){
  publish(634,pose,false);
  check(trainingGuide.fitted && trainingGuide.at==calibration.at && !trainingGuide.supportValid,"miss retains only the established right-hand fit, without refreshing its time");
  check(trainingGuide.available(owner,now)&&!trainingGuide.available({owner.model,owner.epoch+1,634},now),"only the equipped rig can use this hand-local calibration");
  float p[3]={17,32,8},f[3]={1,0,0},t[3]={0,1,0};fing::Aff a,b;
  check(trainingGuide.world(owner,now,p,f,t,a),"use the current tracked controller after a gap");
  p[0]+=31;check(trainingGuide.world(owner,now+2500,p,f,t,b)&&fabsf(b.t[0]-a.t[0]-31)<.0001f,"no frozen world-space blade across a long native animation");
 };
 youngHeldItem.owner.epoch++;missed();
 youngHeldItem=valid;youngHeldItem.frame++;missed();
 youngHeldItem=valid;youngHeldItem.buffer=nullptr;missed();
 youngHeldItem=valid;youngHeldItem.valid=false;missed();
 // The native helper and item may both disappear in an attack. Exercise
 // render attachment from the CURRENT solved wrist using the measured fit.
 int16_t par[634]{};par[0]=-1;par[9]=8;par[15]=14;par[78]=15;par[582]=4;par[583]=582;par[633]=632;par[559]=553;
 for(int j:{559,523})for(int k=0;k<4;++k)pose[j*16+k*5]=1;
 native_hand_item::Sample rebound;
 for(int frame=0;frame<8;++frame){
  auto wrist=fing::fromPose(pose+559*16);const auto turn=fbik::axisAngle(z,.28f*frame);
  memcpy(wrist.R,turn.m,sizeof wrist.R);wrist.t[0]=7*frame;
  fing::toPose(wrist,pose+559*16);
  check(trainingFit.bindCurrent(rebound,owner,frame,par,pose),"bind proven fit to each new wrist");
  check(!rebound.apply(owner,frame+1,pose,true)&&!rebound.apply(owner,frame,pose,false),"reject foreign frame and unsolved hand");
  check(rebound.apply(owner,frame,pose,true),"reattach missing weapon to solved hand");
  const auto displayed=fing::fromPose(pose+616*16),expected=fing::mul(wrist,trainingFit.right);
  for(int k=0;k<9;++k)check(fabsf(displayed.R[k]-expected.R[k])<.00001f,"continuous rotation during missing helper");
  for(int k=0;k<3;++k)check(fabsf(displayed.t[k]-expected.t[k])<.00001f,"current-frame location during missing helper");
 }
 check(!trainingFit.bindCurrent(rebound,{owner.model,owner.epoch+1,634},tick,par,pose),"different actor cannot inherit cached fit");
 check(!trainingFit.bindCurrent(rebound,{owner.model,owner.epoch,655},tick,par,pose),"adult cannot inherit child fit");
 check(trainingFit.bindCurrent(youngHeldItem,owner,tick,par,pose),"current pose for scene exit");
 pose[559*16+12]+=8;pose[616*16+12]-=47;
 check(!finishBlend(655,pose,true,true)&&!finishBlend(634,pose,false,true)&&!finishBlend(634,pose,true,false),"only an owned child blade follows the scene blend");
 check(finishBlend(634,pose,true,true),"scene interpolation reattaches the owned sword before physics");
 const auto finalItem=fing::mul(fing::fromPose(pose+559*16),trainingFit.right);
 check(fabsf(pose[616*16+12]-finalItem.t[0])<.0001f,"blended rigid item follows the actual drawn wrist");
 for(int k=0;k<12;++k)pose[559*16+k]=0;
 check(!trainingFit.bindCurrent(rebound,owner,tick,par,pose),"missing right wrist does not resurrect a world pose");
 owner.epoch++;publish(634,pose,false);check(!trainingGuide.valid,"changing active rig invalidates the former fit");owner.epoch--;
 youngHeldItem=valid;trainingFit={};publish(634,pose,false);check(!trainingGuide.valid,"unlearned fit cannot publish animation grip as calibration");
 trainingGuide.valid=true;trainingGuide.at=777;publish(655,pose,true);check(trainingGuide.at==777,"adult publication path untouched");
 puts("PASS fitted child grip across native animation gaps, current wrist motion, isolated rig/pose and adult controls");
}
'''
out=root/'build/tests/training-guide-fit';out.mkdir(parents=True,exist_ok=True)
cpp=out/'test.cpp';exe=out/'test.exe';cpp.write_text(pre.replace('@PUBLISH@',actual).replace('@BLEND@',blend)+tests)
compiler=a.compiler/'clang++.exe' if a.compiler.is_dir() else a.compiler
subprocess.run([str(compiler),'-std=c++17','-O2','-static','-I',str(root/'mod/src'),str(cpp),'-o',str(exe)],check=True)
subprocess.run([str(exe)],check=True)
