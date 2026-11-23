"""Exercise actual child contact/action bookkeeping and bounded lifecycle drain."""
from pathlib import Path
import argparse, ast, subprocess

root=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--compiler',type=Path,required=True)
p.add_argument('--source',type=Path,default=root/'mod/src/gotvr.cpp')
p.add_argument('--headers',type=Path,default=root/'mod/src')
a=p.parse_args();s=a.source.read_text(encoding='utf-8')
def block(key):
 start=s.index(key);i=s.index('{',start)+1;depth=1
 while depth:
  depth+=(s[i]=='{')-(s[i]=='}');i+=1
 return s[start:i]
tree=ast.parse((root/'tools/training_contact_input_test.py').read_text(encoding='utf-8'))
pre=next(ast.literal_eval(n.value) for n in tree.body if isinstance(n,ast.Assign) and any(isinstance(t,ast.Name) and t.id=='pre' for t in n.targets))
pre=pre.replace('static training_lifecycle::Trace lifecycle;\nstatic training_lifecycle::Plan lifecyclePlan(training_thrust::Context){return {};}','')
pre=pre.replace('static void logf(const char*,...){}','static unsigned lines=0;static bool hook=false;static void logf(const char*,...){if(hook||lock)std::abort();++lines;}')
pre=pre.replace('static void AcquireSRWLockShared(int*){}static void ReleaseSRWLockShared(int*){}\nstatic void AcquireSRWLockExclusive(int*){}static void ReleaseSRWLockExclusive(int*){}',r'''
static bool busy=false;
static void AcquireSRWLockShared(int*){if(lock++)std::abort();}
static void ReleaseSRWLockShared(int*){if(lock!=1)std::abort();--lock;}
static void AcquireSRWLockExclusive(int*){if(lock++)std::abort();}
static void ReleaseSRWLockExclusive(int*){if(lock!=1)std::abort();--lock;}
static bool TryAcquireSRWLockExclusive(int*){if(busy)return false;AcquireSRWLockExclusive(&lock);return true;}
''')
pre+=r'''
static training_thrust::Tap heavyTap;
alignas(8) static u8 heroBytes[0xa00]{},combatBytes[0x580]{},interactionBytes[0x680]{},tokenBytes[0x40]{},resultBytes[0x30]{},nextResultBytes[0x30]{};
struct Region{u8*p;size_t n;};static Region regions[]={{heroBytes,sizeof heroBytes},{combatBytes,sizeof combatBytes},{interactionBytes,sizeof interactionBytes},{tokenBytes,sizeof tokenBytes},{resultBytes,sizeof resultBytes},{nextResultBytes,sizeof nextResultBytes}};
static uintptr_t bad=0;
static bool gv_safe_copy(void*d,const void*p,size_t n){auto v=(uintptr_t)p;if(bad&&v<=bad&&bad-v<n)return false;for(auto&r:regions)if(v>=(uintptr_t)r.p&&v-(uintptr_t)r.p<=r.n&&n<=r.n-(v-(uintptr_t)r.p)){memcpy(d,p,n);return true;}return false;}
#include "training_lifecycle.inc"
'''
contact=s[s.index('static void noteInput(int kind,u64 now){'):s.index('static bool nativeSwordRecord(')]
code=pre+contact+block('static void launched(u64 id) {')+block('static void cancel() {')
# Compile the actual receiver bookkeeping, not a separate model of its call.
b=s.index('        AcquireSRWLockExclusive(&trainingNative::lock);',s.index('static u64 hHandleHit'))
e=s.index('        ReleaseSRWLockExclusive(&trainingNative::lock);',b)+len('        ReleaseSRWLockExclusive(&trainingNative::lock);')
code+='\nstatic void receive(u8*ch){'+s[b:e].replace('trainingNative::','')+'}\n'
code+=r'''
static void check(bool b,const char*s){if(!b){std::fprintf(stderr,"FAIL %s\n",s);std::exit(1);}}
static void ptr(u8*p,size_t off,uintptr_t v){memcpy(p+off,&v,sizeof v);}
static void num(u8*p,size_t off,int v){memcpy(p+off,&v,sizeof v);}
static void reset(){
 lifecycle={};contactGate={};inputOwner={};request={};heavyTap={};inputAt=inputSerial=inputDeniedSerial=0;inputKind=-1;
 owner={(uintptr_t)heroBytes,7,true};clockNow=1000;bad=0;busy=hook=false;vrin::nForced=vrin::forceUntil=vrin::forceFrom=0;vrin::presses=0;
 ptr(heroBytes,0x9c8,(uintptr_t)combatBytes);ptr(combatBytes,0x28,owner.hero);ptr(combatBytes,0x570,(uintptr_t)interactionBytes);
 ptr(interactionBytes,0x28,0xfeed0000);ptr(interactionBytes,0x5a8,(uintptr_t)combatBytes);ptr(combatBytes,0x510,(uintptr_t)tokenBytes);ptr(interactionBytes,0x678,(uintptr_t)resultBytes);
 num(tokenBytes,0x30,1);ptr(tokenBytes,0x38,20);num(resultBytes,0x28,0);num(nextResultBytes,0x28,9);
}
int main(){
 reset();lifecycle.input(owner,1000,99,0,{});lifecycle.observeDelivery(owner,99,4,16,39,199,1);
 const auto observed=lifecycle.delivery;auto foreign=owner;foreign.epoch++;
 lifecycle.observeDelivery(foreign,99,255,255,0,0,2);lifecycle.observeDelivery(owner,100,255,255,0,0,2);
 check(!memcmp(&observed,&lifecycle.delivery,sizeof observed),"foreign actor epoch/serial cannot contaminate delivery receipt");
 training_contact::Gate dg;dg.arm(owner,1050,20,900,99,0);lifecycle.arm(dg,1050);
 check(lifecycle.pending.delivery.calls==1&&lifecycle.pending.delivery.before==39&&lifecycle.pending.delivery.after==199,"native witness observed before contact copied to same-input terminal");
 lifecycle.observeDelivery(owner,99,128,0,UINT32_MAX,UINT32_MAX,2);
 training_lifecycle::Record diagnostic;lifecycle.receiver(1100,99,20);
 check(lifecycle.pop(diagnostic)&&diagnostic.delivery.calls==0x10001&&diagnostic.delivery.flow==132&&diagnostic.delivery.failures==16,"single terminal row retains thread counts and pre-receiver activation call");
 lifecycle.input(owner,1200,100,0,{});check(!lifecycle.delivery.calls&&!lifecycle.delivery.flow&&!lifecycle.delivery.failures,"new input resets diagnostic ownership");
 reset();check(lifecyclePlan(owner).valid,"native plan owner and token chain readable");
 bad=(uintptr_t)tokenBytes+0x38;check(!lifecyclePlan(owner).valid,"unreadable target stays unknown");bad=0;
 ptr(interactionBytes,0x5a8,77);check(!lifecyclePlan(owner).valid,"foreign native weapon owner stays unknown");ptr(interactionBytes,0x5a8,(uintptr_t)combatBytes);
 ptr(combatBytes,0x28,77);check(!lifecyclePlan(owner).valid,"foreign combat owner stays unknown");ptr(combatBytes,0x28,owner.hero);
 bad=(uintptr_t)interactionBytes+0x5a8;check(!lifecyclePlan(owner).valid,"unreadable native weapon owner refused");bad=0;
 num(tokenBytes,0x30,2);check(!lifecyclePlan(owner).valid,"unknown token type refused");num(tokenBytes,0x30,1);
 check(contact((u8*)20,0,900),"actual physical authorization");const auto serial=vrin::nForced.load();
 const auto gameplay=contactGate;const auto presses=vrin::presses;
 clockNow=1100;launched(0x1234);sampleLifecycle(clockNow);
 check(lifecycle.pending.launches==1&&lifecycle.pending.plan==-1,"unchanged prior plan never assigned to new native action");
 ptr(interactionBytes,0x678,(uintptr_t)nextResultBytes);ptr(tokenBytes,0x38,30);clockNow=1200;sampleLifecycle(clockNow);
 check(lifecycle.pending.plan==-1,"fresh result for another target stays unknown");
 ptr(tokenBytes,0x38,20);clockNow=1300;sampleLifecycle(clockNow);check(lifecycle.pending.plan==9,"fresh matching-target native blocked plan observed");
 check(contactGate.at==gameplay.at&&contactGate.serial==gameplay.serial&&!contactGate.consumed&&vrin::presses==presses,"observation cannot grant hit or change input");
 lifecycle.refusal(serial,32,7);clockNow=2201;sampleLifecycle(clockNow);check(!lifecycle.pending.at,"expiry is finite");
 training_lifecycle::Record r;check(lifecycle.pop(r)&&r.end==training_lifecycle::Expired&&r.plan==9&&r.refusals==1&&r.proof==7,"one terminal receipt combines plan and real rejection");
 reset();check(contact((u8*)20,0,901),"next actual contact");clockNow=1100;receive((u8*)30);check(lifecycle.pending.at,"other receiver cannot finish contact");receive((u8*)20);
 check(lifecycle.pop(r)&&r.end==training_lifecycle::Receiver,"actual receiver boundary completes matching contact");
 reset();check(contact((u8*)20,0,902),"scene contact");clockNow=1100;hook=true;cancel();hook=false;check(!lock&&lifecycle.pop(r)&&r.end==training_lifecycle::Scene,"actual scene cancellation terminal without hook I/O");
 reset();check(contact((u8*)20,0,903),"actor contact");owner.epoch=8;clockNow=1200;sampleLifecycle(clockNow);check(lifecycle.pop(r)&&r.end==training_lifecycle::ContextLost,"actor epoch change terminal");
 reset();check(contact((u8*)20,0,904),"serial contact");++vrin::nForced;clockNow=1300;sampleLifecycle(clockNow);check(lifecycle.pop(r)&&r.end==training_lifecycle::InputChanged,"different input reported without changing game gate");
 reset();check(contact((u8*)20,0,905),"replacement contact");clockNow=1500;check(contact((u8*)20,0,906),"fresh physical stroke still supported");check(lifecycle.pop(r)&&r.end==training_lifecycle::Replaced,"replaced authorization is not silently lost");
 reset();owner.training=false;check(!contact((u8*)20,0,907)&&!lifecycle.pending.at&&!vrin::presses,"adult/ineligible source unchanged");
 reset();for(unsigned i=0;i<20;++i){lifecycle.input(owner,1000+i,50+i,0,{});training_contact::Gate g;g.arm(owner,1000+i,20,900+i,50+i,0);lifecycle.arm(g,1000+i);lifecycle.cancel(1100+i);}
 check(lifecycle.write-lifecycle.read==16&&lifecycle.dropped==4,"bounded producer queue counts overflow");
 const auto before=lines;busy=true;drainLifecycle(2000);check(lines==before,"worker never waits for hook lock");busy=false;drainLifecycle(2000);check(lines==before+4&&!lock,"bounded worker batch logs outside lock");
 check(!lifecycle.pending.at,"drain cannot rearm gameplay");
 puts("PASS actual training lifecycle: authorized stroke/action/target plan, stale/foreign/unknown refusal, receiver/expiry/replacement/scene/epoch, bounded worker-only output, gameplay unchanged");
}
'''
out=root/'build/training-lifecycle-check';out.mkdir(parents=True,exist_ok=True)
cpp=out/'actual.cpp';cpp.write_text(code,encoding='utf-8');exe=out/'actual.exe'
compiler=a.compiler/'clang++.exe' if a.compiler.is_dir() else a.compiler
subprocess.run([str(compiler),'-std=c++17','-O2','-static','-I',str(a.headers),'-I',str(root/'mod/src'),str(cpp),'-o',str(exe)],check=True)
subprocess.run([str(exe)],check=True)
