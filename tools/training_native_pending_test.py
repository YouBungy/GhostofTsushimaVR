"""Exercise actual training contact/state adapters without running game combat."""
from pathlib import Path
import argparse, ast, re, subprocess
root=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--compiler',type=Path,required=True)
p.add_argument('--source',type=Path,default=root/'mod/src/gotvr.cpp')
p.add_argument('--game-exe',type=Path,help='Optional read-only native signature check')
a=p.parse_args();s=a.source.read_text(encoding='utf-8')
inc=(root/'mod/src/training_native_pending_game.inc').read_text(encoding='utf-8')
signature=bytes(int(x.strip(),0) for x in re.search(r'static const u8 sig\[\]=\{([^}]+)',inc)[1].split(','))
if a.game_exe:
 import sys
 from retail_game_profile import RetailGameProfile
 sys.path.insert(0,str(root/'tools/re'))
 from pe import PE
 profile=RetailGameProfile(a.game_exe)
 pe=PE(a.game_exe);o=pe.off(profile.rva(0x87c000))
 assert o is not None,'Activation function is outside the retail image'
 assert pe.d[o:o+len(signature)]==signature,'Native activation signature mismatch'
 print(f'PASS {profile.version} native activation signature at RVA {profile.rva(0x87c000):#x}')
tree=ast.parse((root/'tools/training_contact_input_test.py').read_text(encoding='utf-8'))
pre=next(ast.literal_eval(n.value) for n in tree.body if isinstance(n,ast.Assign) and any(isinstance(t,ast.Name) and t.id=='pre' for t in n.targets))
pre=pre.replace('static void releasePending(){} // native deferred-delivery boundary has its own production fixture','')
pre=pre.replace('static training_thrust::Context context(){return owner;}','static bool forbidContext=false;static training_thrust::Context context(){if(forbidContext){std::fprintf(stderr,"FAIL worker callback entered game context/health read\\n");std::exit(3);}return owner;}')
pre=pre.replace('static void AcquireSRWLockShared(int*){}static void ReleaseSRWLockShared(int*){}\nstatic void AcquireSRWLockExclusive(int*){}static void ReleaseSRWLockExclusive(int*){}',r'''
static void AcquireSRWLockShared(int*){if(lock++)std::abort();}
static void ReleaseSRWLockShared(int*){if(lock!=1)std::abort();--lock;}
static void AcquireSRWLockExclusive(int*){if(lock++)std::abort();}
static void ReleaseSRWLockExclusive(int*){if(lock!=1)std::abort();--lock;}
''')
pre+=r'''
#include "training_native_pending.h"
#include "game_layout.h"
#include <cstring>
using LONG=long;
static bool loseMaskRace=false;static void(*onMaskFailure)()=nullptr;
static LONG InterlockedCompareExchange(volatile LONG*p,LONG value,LONG expected){
 if(loseMaskRace){loseMaskRace=false;*p|=4;auto f=onMaskFailure;onMaskFailure=nullptr;if(f)f();return *p;}
 LONG old=*p;if(old==expected)*p=value;return old;}
namespace fp {static std::atomic<int>rigKind{634};static std::atomic<u64>rigEpoch{17};static int weaponClass=24;static int classId(u8*){return weaponClass;}}
static std::atomic<unsigned> t_tick{1};static unsigned threadId=1;
static unsigned GetCurrentThreadId(){return threadId;}
static u8 *g_base=(u8*)0x10000000;
static constexpr uintptr_t RVA_HERO=0x1234;static uintptr_t publishedHero=0;
alignas(8) static u8 heroBytes[0xa00],combatBytes[0x2000],weaponBytes[0x800],tokenBytes[0x40];
static uintptr_t weaponList[2];
struct Region{void*p;size_t n;};static Region regions[]={{heroBytes,sizeof heroBytes},{combatBytes,sizeof combatBytes},{weaponBytes,sizeof weaponBytes},{tokenBytes,sizeof tokenBytes},{weaponList,sizeof weaponList}};
static bool wrongSignature=false;static uintptr_t bad=0;static unsigned opened=0,records=0,closed=0;static bool permission=true,closeDuringOpen=false,replaceDuringState=false;
template<class T>static void put(void*p,size_t off,T v){memcpy((u8*)p+off,&v,sizeof v);}
template<class T>static T get(void*p,size_t off){T v;memcpy(&v,(u8*)p+off,sizeof v);return v;}
static bool gv_safe_copy(void*d,const void*src,size_t n){
 auto p=(uintptr_t)src;
 if(p==(uintptr_t)g_base+RVA_HERO&&n==sizeof publishedHero){memcpy(d,&publishedHero,n);return true;}
 if(p==(uintptr_t)g_base+GV_RVA(0x87c000)){static const u8 nativeSig[]={SIGNATURE};if(n!=sizeof nativeSig)return false;memcpy(d,nativeSig,n);if(wrongSignature)((u8*)d)[0]^=1;return true;}
 if(bad&&p<=bad&&bad-p<n)return false;
 for(auto&r:regions){auto b=(uintptr_t)r.p;if(p>=b&&p-b<=r.n&&n<=r.n-(p-b)){memcpy(d,src,n);return true;}}
 // The production mask write uses the same fault-contained copy boundary.
 auto dst=(uintptr_t)d;
 for(auto&r:regions){auto b=(uintptr_t)r.p;if(dst>=b&&dst-b<=r.n&&n<=r.n-(dst-b)){memcpy(d,src,n);return true;}}
 return false;
}
static void check(bool b,const char*s){if(!b){std::fprintf(stderr,"FAIL %s\n",s);std::exit(1);}}
static void nativeOpen(uintptr_t weapon){
 check(!lock,"no training lock across native reentrancy");check(weapon==(uintptr_t)weaponBytes,"exact owned weapon receiver");
 ++opened;put(weaponBytes,0x778,uint8_t(1));
 if(closeDuringOpen){put(weaponBytes,0x778,uint8_t(0));put(combatBytes,0x1f38,get<uint32_t>(combatBytes,0x1f38)&~uint32_t(2));}
 auto target=get<uintptr_t>(weaponBytes,0x780);put(weaponBytes,0x780,uintptr_t(0));
 if(target&&get<uint8_t>(weaponBytes,0x778)){check(contactGate.takeNative(owner,clockNow,owner.hero,target,vrin::nForced.load(),inputKind,true),"native receiver still requires live physical Gate");++records;}
 else if(target)put(weaponBytes,0x780,target); // native producer defers again after a reentrant native close
}
'''.replace('SIGNATURE',','.join(hex(x) for x in signature))
# Only native activation itself is replaced. The exact production ownership,
# snapshot, serial, reentrancy and mask-publishing implementation compiles here.
native_call='((void(*)(u8*,bool))(g_base+GV_RVA(0x87c000)))((u8*)weapon,true);'
assert native_call in inc
inc=inc.replace(native_call,'nativeOpen(weapon);')
code=pre+inc
start=s.index('static void noteInput(int kind,u64 now){');end=s.index('static bool nativeSwordRecord(',start)
code+=s[start:end]
code+=r'''
static void oIState(u8*,int st,u8*){put(combatBytes,0x500,st);put(combatBytes,0x504,uint32_t(100));if(permission)put(weaponBytes,0x780,uintptr_t(200));if(replaceDuringState){++vrin::nForced;noteInput(0,clockNow);lifecycle.launch(owner,clockNow,vrin::nForced.load(),0x123456);}}
static void routedState(u8 *o,int st,u8 *params){
'''
# Copy the actual hook's boundary calls in their production order. Old source
# lacks those calls and fails the native-deferral-before-contact regression.
hb=s.index('static void hIState(u8 *o, int st, u8 *params) {')
h=s[hb:s.index('// 0.19.5 DRAW EVENTS',hb)]
if 'const auto trainingPending=trainingNative::beforeNativeState(o,st);' in h:
 code+='const auto trainingPending=beforeNativeState(o,st);\n'
code+='oIState(o,st,params);\n'
if 'trainingNative::afterNativeState(trainingPending,o,st);' in h:
 assert h.index('oIState(o, st, params);')<h.index('trainingNative::afterNativeState(')
 code+='afterNativeState(trainingPending,o,st);\n'
code+='}\n'
code+='static void routedTick(){\n'
if '    trainingNative::releasePending();' in s:
 assert s.count('    trainingNative::releasePending();')==1
 assert s.index('    trainingNative::releasePending();')>s.index('    qn = 0; loudRefuse = false;')
 code+='releasePending();\n'
code+='}\n'
code+=r'''
static void reset(){
 memset(heroBytes,0,sizeof heroBytes);memset(combatBytes,0,sizeof combatBytes);memset(weaponBytes,0,sizeof weaponBytes);memset(tokenBytes,0,sizeof tokenBytes);
 owner={(uintptr_t)heroBytes,17,true};pendingWitness={};contactGate={};lifecycle={};request={};inputOwner={};inputSerial=inputAt=inputDeniedSerial=0;inputKind=-1;
 clockNow=1000;threadId=1;fp::rigKind=634;fp::rigEpoch=owner.epoch;publishedHero=owner.hero;forbidContext=false;fp::weaponClass=24;bad=0;opened=records=closed=0;permission=true;closeDuringOpen=replaceDuringState=false;loseMaskRace=false;onMaskFailure=nullptr;vrin::nForced=7;vrin::forceUntil=vrin::forceFrom=0;
 put(weaponBytes,0,uintptr_t(0x11f6c90));
 put(heroBytes,0x9c8,(uintptr_t)combatBytes);put(combatBytes,0x28,owner.hero);put(combatBytes,0x570,(uintptr_t)weaponBytes);put(weaponBytes,0x5a8,(uintptr_t)combatBytes);
 put(combatBytes,0x500,2);put(combatBytes,0x504,uint32_t(90));put(combatBytes,0x580,uintptr_t(80));put(combatBytes,0x578,uintptr_t(88));
 put(combatBytes,0x510,(uintptr_t)tokenBytes);put(tokenBytes,0x30,1);put(tokenBytes,0x38,uintptr_t(200));
 weaponList[0]=99;weaponList[1]=(uintptr_t)weaponBytes;put(combatBytes,0x40,(uintptr_t)weaponList);put(combatBytes,0x48,2);put(combatBytes,0x1f38,uint32_t(1));
 noteInput(0,clockNow);clockNow=1020;lifecycle.launch(owner,clockNow,7,0x123456);
}
static void nativeNext(uint32_t desired){const auto cached=get<uint32_t>(combatBytes,0x1f38);if((cached^desired)&2){if(!(desired&2)){++closed;put(weaponBytes,0x778,uint8_t(0));}}put(combatBytes,0x1f38,desired);}
static void physicalFirst(){check(contact((u8*)200,0,900),"actual physical contact authorizes");routedTick();}
int main(int argc,char**){
 reset();wrongSignature=argc>1;
 // Native animation permission precedes tracked contact: actual contact()
 // must consume the witnessed native request, not issue a second X attack.
 clockNow=1050;routedState(combatBytes,4,nullptr);check(!opened,"no physical contact means no native activation");
 check(lifecycle.delivery.calls==1&&(lifecycle.delivery.before&2)&&(lifecycle.delivery.after&64)&&(lifecycle.delivery.flow&training_native_pending::WitnessAccepted),"actual native callback records valid fresh witness before physical contact");
 clockNow=1100;physicalFirst();
 if(wrongSignature){check(!opened&&!records&&(lifecycle.pending.delivery.failures&training_native_pending::Signature),"unknown executable never called, exact diagnostic signature refusal");puts("PASS unknown native signature refuses");return 0;}
 check(opened==1&&records==1&&contactGate.consumed,"actual hIState witness and contact boundary release native hit");
 check((lifecycle.pending.delivery.flow&0xfc)==0xfc,"release readiness/claim/mask/native activation observed without changing one native hit");
 check(get<uint32_t>(combatBytes,0x1f38)==3,"unrelated mask bit survives");nativeNext(1);check(closed==1&&!get<uint8_t>(weaponBytes,0x778),"native next pass closes the introduced activation");
 releasePending();check(opened==1,"repeated release cannot produce duplicate hit");
 reset();clockNow=1050;routedState(combatBytes,4,nullptr);loseMaskRace=true;physicalFirst();
 check(!opened&&!records&&!pendingWitness.used&&!contactGate.consumed,"failed publication preserves unchanged witnessed contact for later retry");
 check(get<uint32_t>(combatBytes,0x1f38)==5&&(lifecycle.pending.delivery.failures&training_native_pending::Mask)&&!(lifecycle.pending.delivery.flow&training_native_pending::ActivationCalled),"failed CAS preserves native bits and never calls activation");
 ++clockNow;routedTick();check(opened==1&&records==1&&get<uint32_t>(combatBytes,0x1f38)==7,"next tick retries exact native contact with fresh mask");
 nativeNext(5);routedTick();check(closed==1&&opened==1,"retried activation still closes normally and cannot duplicate");
 void(*changes[])()={[](){++vrin::nForced;},[](){lifecycle.launch(owner,clockNow,7,0x123456);},
     [](){++owner.epoch;},[](){put(weaponBytes,0x780,uintptr_t(201));},[](){put(weaponBytes,0x780,uintptr_t(0));},
     [](){put(combatBytes,0x504,uint32_t(101));},[](){contactGate.consumed=true;},[](){contactGate.target=201;},
     [](){clockNow+=1201;},[](){++pendingWitness.at;},[](){inputDeniedSerial=7;},[](){inputOwner={};contactGate={};}};
 for(auto change:changes){reset();clockNow=1050;routedState(combatBytes,4,nullptr);loseMaskRace=true;onMaskFailure=change;physicalFirst();
     check(!opened&&!records&&pendingWitness.used,"failed publication never revives changed/cancelled input action target epoch or witness");
     routedTick();check(!opened&&!records,"changed ownership cannot retry on the next tick");}
 // These paths ran in the owner's 72Hz session. The approved pending object
 // is created by the typed native strike; the only next launch is its mixer.
 for(int kind=0;kind<3;++kind)for(int change=0;change<9;++change){
     reset();inputKind=kind;lifecycle.kind=kind;typedSerial=7;
     const u64 typed=kind==2?training_thrust::piercingAction:
                       kind==1?0x9600081c23bec5caULL:0x9600081c3d3b541cULL;
     const u64 mixer=0x0b7cc655658e2e2eULL;
     lifecycle.launch(owner,clockNow,7,typed);
     clockNow=1040;routedState(combatBytes,4,nullptr);
     check(pendingWitness.serial==7,"genuine native pending contact prior to mixer");
     if(change==1)lifecycle.launch(owner,clockNow,7,typed);
     if(change==2)lifecycle.launch(owner,clockNow,7,0xdead);
     if(change==3)typedSerial=6;
     if(change==4){++inputSerial;++vrin::nForced;}
     if(change==5)put(combatBytes,0x504,uint32_t(101));
     if(change==6)put(weaponBytes,0x780,uintptr_t(201));
     if(change==7)fp::rigKind=655;
     lifecycle.launch(owner,clockNow,7,mixer);
     if(change==8)lifecycle.launch(owner,clockNow,7,mixer);
     clockNow=1050;
     check(contactGate.arm(owner,clockNow,200,900,7,kind),"live physical touch on observed target");
     routedTick();routedTick();
     check(opened==(change?0u:1u)&&records==opened,
           "one recognized continuation delivers on this touch; second action/changed game contact/actor stays native");
 }
 reset();physicalFirst();clockNow=1050;routedState(combatBytes,4,nullptr);check(!opened,"reentrant native state callback cannot activate inside native mask traversal");routedTick();check(opened==1&&records==1,"physical contact before native permission also releases exactly once");
 reset();permission=false;physicalFirst();clockNow=1050;routedState(combatBytes,4,nullptr);routedTick();check(!opened&&!records,"declined native event never forced");
 check((lifecycle.pending.delivery.after&32)&&(lifecycle.pending.delivery.failures&training_native_pending::WitnessDeclined)&&!(lifecycle.pending.delivery.flow&training_native_pending::ActivationCalled),"declined native permission reports empty pending target, never native call");
 reset();put(weaponBytes,0x780,uintptr_t(200));permission=false;physicalFirst();clockNow=1050;routedState(combatBytes,4,nullptr);routedTick();check(!opened,"stale pending same target cannot bypass declined event");
 reset();clockNow=1050;routedState(combatBytes,4,nullptr);++vrin::nForced;physicalFirst();check(!opened,"new input cannot borrow earlier native permission");
 reset();physicalFirst();replaceDuringState=true;clockNow=1050;routedState(combatBytes,4,nullptr);check(!lifecycle.delivery.calls&&!lifecycle.delivery.before&&!lifecycle.delivery.after&&!lifecycle.delivery.flow&&!opened,"old callback completion cannot label replacement input");
 reset();clockNow=1050;routedState(combatBytes,4,nullptr);put(combatBytes,0x504,uint32_t(101));physicalFirst();check(!opened,"native attack lifetime change refused");
 check(lifecycle.pending.delivery.failures&training_native_pending::Stamp,"exact native stamp readiness failure observed");
 reset();clockNow=1050;routedState(combatBytes,4,nullptr);put(combatBytes,0x580,uintptr_t(100));physicalFirst();check(!opened,"different native attack definition refused");
 reset();clockNow=1050;routedState(combatBytes,4,nullptr);lifecycle.launch(owner,clockNow,7,0x123456);physicalFirst();check(!opened,"new instance of same native action ID cannot reuse witness");
 reset();clockNow=1050;routedState(combatBytes,4,nullptr);put(weaponBytes,0x780,uintptr_t(201));physicalFirst();check(!opened,"replaced native target refused");
 reset();clockNow=1050;routedState(combatBytes,4,nullptr);put(weaponBytes,0x780,uintptr_t(0));physicalFirst();check(!opened,"native cancellation refused");
 reset();clockNow=1050;routedState(combatBytes,4,nullptr);owner.epoch++;physicalFirst();check(!opened,"scene/actor epoch refusal");
 reset();threadId=2;physicalFirst();clockNow=1050;forbidContext=true;routedState(combatBytes,4,nullptr);routedTick();check(!opened,"off-game-thread native activation refused without context/health read");
 check(lifecycle.pending.delivery.calls==0x10000&&(lifecycle.pending.delivery.failures&training_native_pending::OffThread)&&!lifecycle.pending.delivery.before&&!lifecycle.pending.delivery.after,"off-thread owned state4 counted without taking native snapshots or changing refusal");
 const auto workerCalls=lifecycle.pending.delivery.calls;publishedHero++;routedState(combatBytes,4,nullptr);publishedHero=owner.hero;fp::rigEpoch++;routedState(combatBytes,4,nullptr);fp::rigEpoch=owner.epoch;
 beforeNativeState((u8*)(UINTPTR_MAX-8),4);beforeNativeState(nullptr,4);check(lifecycle.pending.delivery.calls==workerCalls,"off-thread foreign current hero/epoch and overflowing/null combat pointers never attributed");forbidContext=false;
 reset();clockNow=1050;routedState(combatBytes,4,nullptr);fp::weaponClass=11;physicalFirst();check(!opened,"non-melee native component never activated");
 reset();clockNow=1050;routedState(combatBytes,4,nullptr);closeDuringOpen=true;physicalFirst();check(opened==1&&!records&&!contactGate.consumed&&!get<uint8_t>(weaponBytes,0x778)&&get<uint32_t>(combatBytes,0x1f38)==1,"native reentrant close remains authoritative with coherent mask");routedTick();check(opened==1,"reentrant native refusal is not retried forcibly");
 reset();owner.training=false;physicalFirst();
 puts("unreachable");
}
'''
# Adult negative controls must not assert that an ineligible contact armed.
code=code.replace('reset();owner.training=false;physicalFirst();\n puts("unreachable");',r'''
 reset();owner.training=false;check(!contact((u8*)200,0,900),"adult contact rejected by child route");routedState(combatBytes,4,nullptr);routedTick();check(!opened,"adult native path unchanged");
 puts("PASS actual training native-state/contact integration: approved deferral, input/action/target/epoch, native mask close, no locks across engine, no forced script or duplicate hit");
''')
out=root/'build/training-native-pending-check';out.mkdir(parents=True,exist_ok=True)
cpp=out/'actual.cpp';cpp.write_text(code,encoding='utf-8');exe=out/'actual.exe'
compiler=a.compiler/'clang++.exe' if a.compiler.is_dir() else a.compiler
subprocess.run([str(compiler),'-std=c++17','-O2','-static','-I',str(root/'mod/src'),str(cpp),'-o',str(exe)],check=True)
subprocess.run([str(exe)],check=True)
subprocess.run([str(exe),'bad-signature'],check=True)
