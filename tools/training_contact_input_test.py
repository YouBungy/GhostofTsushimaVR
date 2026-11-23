"""Compile production child contact/input routing against isolated native boundaries."""
from pathlib import Path
import argparse
import subprocess

root=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--compiler',type=Path,required=True)
p.add_argument('--source',type=Path,default=root/'mod/src/gotvr.cpp')
p.add_argument('--headers',type=Path,default=root/'mod/src')
p.add_argument('--output',type=Path,default=root/'build/training-contact-input-check')
a=p.parse_args()
s=a.source.read_text()
begin=s.index('static void noteInput(int kind,u64 now){')
end=s.index('static bool nativeSwordRecord(',begin) if 'static bool nativeSwordRecord(' in s[begin:] else s.index('struct HitScope {',begin)
production=s[begin:end]
pre=r'''
#include "training_contact.h"
#include "training_lifecycle.h"
#include <atomic>
#include <cstdio>
#include <cstdlib>
using u8=unsigned char;using u64=uint64_t;using u32=uint32_t;
static u64 clockNow=1000;
static u64 GetTickCount64(){return clockNow;}
static int lock=0;
static void AcquireSRWLockShared(int*){}static void ReleaseSRWLockShared(int*){}
static void AcquireSRWLockExclusive(int*){}static void ReleaseSRWLockExclusive(int*){}
static void logf(const char*,...){}
namespace vrin {
constexpr u32 XB_X=0x4000,XB_Y=0x8000,XB_LB=0x100;
static std::atomic<u64> nForced{0},forceUntil{0},forceFrom{0};
static std::atomic<u32> forceMask{0};
static int presses=0;
static unsigned forcePressFresh(u32 mask,u32 duration,u32 gap){
 const bool held=forceUntil.load()>clockNow;
 forceFrom=clockNow+(held?gap:0);forceUntil=forceFrom+duration;
 forceMask=mask;++nForced;++presses;return held?gap:0;
}
}
static training_thrust::Context owner{10,7,true};
static training_thrust::Context context(){return owner;}
static training_thrust::Context inputOwner{};
static training_thrust::Request request;
static training_contact::Gate contactGate;
static training_lifecycle::Trace lifecycle;
static training_lifecycle::Plan lifecyclePlan(training_thrust::Context){return {};}
static u64 inputAt=0,inputSerial=0,inputDeniedSerial=0;static int inputKind=-1;
// Only external input/native scheduling is stubbed. The production contact and
// noteInput functions below retain their actual lock/read/reuse/retirement path.
static bool start(u64 now){
 if(vrin::forceUntil.load()>now&&vrin::forceMask.load()!=vrin::XB_Y)return false;
 if(!request.begin(context(),now))return false;
 vrin::forcePressFresh(vrin::XB_Y,training_thrust::holdMs,40);
 request.inputAt=vrin::forceFrom;request.inputSerial=vrin::nForced;
 return true;
}
static bool startHeavy(u64 now,u32 ms){
 if(!context().training||request.holding(context(),now)||
    (vrin::forceUntil.load()>now&&vrin::forceMask.load()!=vrin::XB_Y))return false;
 vrin::forcePressFresh(vrin::XB_Y,ms,40);return true;
}
'''
tests=r'''
static void check(bool ok,const char *why){if(!ok){std::fprintf(stderr,"FAIL %s\n",why);std::exit(1);}}
static void reset(){
 owner={10,7,true};inputOwner={};request={};contactGate={};
 inputAt=inputSerial=inputDeniedSerial=0;inputKind=-1;clockNow=1000;
 vrin::nForced=vrin::forceUntil=vrin::forceFrom=0;vrin::forceMask=0;vrin::presses=0;
}
static u8 *target=(u8*)20;
static u64 idOf(int kind){return kind==2?training_thrust::piercingHit:kind?0x522baba1b8c7943cULL:0x74bf02936aeeeb48ULL;}
static void delivered(int kind){
 clockNow=kind==2?1450:1100;
 if(kind==2)check(request.launch(owner,clockNow,training_thrust::piercingAction),"native thrust action launched");
 check(contactGate.take(owner,clockNow,owner.hero,20,vrin::nForced,idOf(kind)),"native hit consumes first contact authorization");
}
int main(){
 // Owner run: an authorized native swing missed, then a different physical
 // contact 578ms later reused its spent-down-edge because no hit consumed it.
 // A fresh stroke needs fresh input even when the prior native hit never came.
 for(int kind=0;kind<2;++kind){
  reset();check(contact(target,kind,1000),"first physical stroke");
  clockNow=1578;
  check(contact(target,kind,1562),"new physical stroke after native miss");
  check(vrin::presses==2&&contactGate.serial==2&&contactGate.stroke==1562,
        "unconsumed old stroke cannot lend its expired press to the next stroke");
  check(!contactGate.take(owner,1600,owner.hero,20,1,idOf(kind)),"old input cannot deliver the new stroke");
  check(contactGate.take(owner,1700,owner.hero,20,2,idOf(kind)),"fresh input owns new stroke");
 }
 // A distinct contact while the charged thrust is preparing must neither
 // extend its hold nor steal the first stroke's authorization. The pending
 // native action remains authoritative until completion/rejection/expiry.
 reset();check(contact(target,2,1000),"first pending thrust");clockNow=1100;
 const u64 thrustUntil=vrin::forceUntil;
 check(!contact(target,2,1100)&&vrin::presses==1&&vrin::forceUntil==thrustUntil,
       "new thrust cannot extend unfinished preparation");
 check(contactGate.stroke==1000&&contactGate.serial==1,"pending thrust retains original stroke");
 check(request.launch(owner,1450,training_thrust::piercingAction),"native thrust launch");clockNow=1578;
 check(!contact(target,2,1562)&&vrin::presses==1&&contactGate.stroke==1000,
       "launched but uncompleted thrust cannot be silently reassigned to a different stroke");
 inputDeniedSerial=1;
 check(contact(target,2,1562)&&vrin::presses==2&&contactGate.serial==2,
       "proven rejected thrust can request fresh input for the new stroke");
 for(int kind=0;kind<3;++kind){
  reset();check(contact(target,kind,1000),"first contact requests native input");
  check(vrin::presses==1,"one initial native press");delivered(kind);
  clockNow+=20;check(!contact(target,kind,1000),"same completed stroke cannot start another input");
  check(vrin::presses==1,"same-stroke refusal has no input side effect");
  clockNow+=100;const u64 second=clockNow;
  check(contact(target,kind,second),"new physical stroke starts after delivered contact");
  check(vrin::presses==2&&inputSerial==2,"delivered input cannot authorize another physical stroke");
  check(contactGate.serial==2&&!contactGate.consumed,"second contact owns fresh native serial");
  check(!contactGate.take(owner,clockNow+20,owner.hero,20,1,idOf(kind)),"mismatched supplied input serial cannot consume the new stroke");
  check(contactGate.take(owner,clockNow+100,owner.hero,20,2,idOf(kind)),"matching new native serial consumes once");
 }
 // A valid pre-contact telegraph is not duplicated. This is the common path;
 // the fallback above matters when guard/cooldown rules decline that telegraph.
 for(int kind=0;kind<3;++kind){
  reset();if(kind==2)check(start(clockNow),"precontact thrust");
  else if(kind==1)check(startHeavy(clockNow,90),"precontact heavy");
  else vrin::forcePressFresh(vrin::XB_X,90,40);
  noteInput(kind,clockNow);clockNow=1050;
  check(contact(target,kind,1000)&&vrin::presses==1,"fresh pre-contact noteInput does not double press");
  check(contact(target,kind,1000)&&vrin::presses==1,"pending same stroke remains idempotent");
 }
 // Native rejection can require a fresh input for a still-unconsumed contact.
 // The production contact() re-presses correctly; its Gate must not keep the
 // old serial while reporting that the new request was armed successfully.
 for(int kind=0;kind<3;++kind){
  reset();check(contact(target,kind,1000),"initial pending physical contact");
  if(kind==2)check(request.launch(owner,1450,training_thrust::piercingAction),"rejected thrust came from its launched native action");
  inputDeniedSerial=1;clockNow=kind==2?1500:1120;
  check(contact(target,kind,1000),"same unconsumed stroke can retry denied native input");
  check(vrin::presses==2&&contactGate.serial==2,"retry must own the actual newly sent input");
  check(!contactGate.take(owner,clockNow+10,owner.hero,20,1,idOf(kind)),"old denied input remains refused");
  check(contactGate.take(owner,clockNow+100,owner.hero,20,2,idOf(kind)),"new native record accepted once");
  clockNow+=200;inputDeniedSerial=2;
  check(!contact(target,kind,1000)&&vrin::presses==2,"consumed stroke never replenishes despite another denied input");
 }
 reset();check(contact(target,0,1000),"first light");delivered(0);
 clockNow=1200;vrin::forcePressFresh(vrin::XB_X,90,40);noteInput(0,clockNow);
 clockNow=1250;check(contact(target,0,1200)&&vrin::presses==2,"fresh second telegraph wins over older consumed gate");
 reset();check(contact(target,2,1000),"pending thrust");clockNow=1100;
 check(!request.retireDelivered(owner,clockNow,1,true),"unlaunched preparation cannot be retired as delivered");
 check(!request.retireDelivered(owner,clockNow,1,false),"no completion cannot retire preparation");
 check(!contact(target,1,1100)&&vrin::presses==1,"a new heavy cannot shorten held thrust preparation");
 delivered(2);clockNow=1500;
 check(!request.retireDelivered(owner,clockNow,99,true),"wrong serial cannot retire completed thrust");
 auto adult=owner;adult.training=false;
 check(!request.retireDelivered(adult,clockNow,1,true),"adult cannot retire child request");
 auto changed=owner;++changed.epoch;
 check(!request.retireDelivered(changed,clockNow,1,true),"new rig epoch cannot retire old request");
 for(int kind=0;kind<3;++kind){
  reset();vrin::forcePressFresh(vrin::XB_LB,300,40);clockNow=1010;
  check(!contact(target,kind,1010)&&vrin::presses==1,"new attack cannot replace held defensive input");
  reset();owner.training=false;check(!contact(target,kind,1000)&&vrin::presses==0,"adult contact remains outside native child path");
 }
 puts("training contact input: actual production path, spent serial, fresh telegraph, completed thrust and defense/context boundaries PASS");
}
'''
out=a.output;out.mkdir(parents=True,exist_ok=True)
cpp=out/'training_contact_input.cpp';cpp.write_text(pre+production+tests)
exe=out/'training_contact_input_test.exe'
compiler=a.compiler/'clang++.exe' if a.compiler.is_dir() else a.compiler
subprocess.run([str(compiler),'-std=c++17','-O2','-static','-I',str(a.headers),'-I',str(root/'mod/src'),str(cpp),'-o',str(exe)],check=True)
subprocess.run([str(exe)],check=True)
