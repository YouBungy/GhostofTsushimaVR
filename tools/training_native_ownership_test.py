"""Exercise production child HitScope/native ownership, without starting the game."""
from pathlib import Path
import argparse,json,struct,subprocess
root=Path(__file__).resolve().parents[1]
ap=argparse.ArgumentParser(description=__doc__)
ap.add_argument('--compiler',type=Path,required=True)
ap.add_argument('--source',type=Path,default=root/'mod/src/gotvr.cpp')
ap.add_argument('--headers',type=Path,default=root/'mod/src',help='Optional older header directory for negative reproduction')
ap.add_argument('--capture',type=Path,help='Optional existing native-strike JSONL replay')
a=ap.parse_args()
s=a.source.read_text(encoding='utf-8')
canonical=(root/'mod/src/gotvr.cpp').read_text(encoding='utf-8')
def block(text,needle):
 start=text.index(needle);opening=text.index('{',start);depth=1;end=opening+1
 while depth:
  depth+=(text[end]=='{')-(text[end]=='}');end+=1
 if end<len(text) and text[end]==';':end+=1
 return text[start:end]
scope=block(s,'struct HitScope {')
helper=block(s if 'static bool nativeSwordRecord(' in s else canonical,'static bool nativeSwordRecord(')
cue_helper=block(s,'static void notePhysicalCue(') if 'static void notePhysicalCue(' in s else ''
move=block(canonical,'static u8 *movesetEntry(u8 *comp, u64 hash) {')
receipt=block(s,'struct RefusalReceipt {')
replay=[]
if a.capture:
 for line in a.capture.read_text(encoding='utf-8').splitlines():
  row=json.loads(line)
  if row.get('kind')!=3:continue
  raw=bytes.fromhex(row['record']);tags=[int(x,16) for x in row['tags']]
  assert row['actor_stable'] and row['binding_ok'] and row['messages']==1
  assert row['record_vtable_rva']==0x11f3b40 and row['object68_offset']==0x318 and row['object68_in_component']
  style=struct.unpack_from('<I',raw,0x30)[0];posture=struct.unpack_from('<f',raw,0xe8)[0]
  kind=0 if style==0x505f and posture==0 and len(tags)==5 else 1 if style==0x545f and posture==50 and len(tags)==6 else 2 if style==0x545f and posture==6.25 and len(tags)==7 else -1
  assert kind>=0
  replay.append((kind,struct.unpack_from('<Q',raw,0x80)[0],style,tags))
code=r'''
#include "training_contact.h"
#include "training_lifecycle.h"
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cstdint>
#include <initializer_list>
using u8=unsigned char;using u32=uint32_t;using u64=uint64_t;
alignas(8) static u8 hero[0x500],slots[0x800],component[0x600],owner[0x400],ownerLink[0x40],moves[0x1c0],object[8],record[0x120],victim[8];
alignas(8) static u64 tags[7];
struct Region{u8 *p;size_t n;};
static Region regions[]={{hero,sizeof hero},{slots,sizeof slots},{component,sizeof component},{owner,sizeof owner},{ownerLink,sizeof ownerLink},{moves,sizeof moves},{object,sizeof object},{record,sizeof record},{victim,sizeof victim},{(u8*)tags,sizeof tags}};
static uintptr_t unreadableAt=0;static int nativeClass=24;
static bool readable(const void *p,size_t n){const auto x=(uintptr_t)p;if(unreadableAt&&x<=unreadableAt&&unreadableAt-x<n)return false;for(auto r:regions)if(x>=(uintptr_t)r.p&&x-(uintptr_t)r.p<=r.n&&n<=r.n-(x-(uintptr_t)r.p))return true;return false;}
static bool gv_safe_copy(void*d,const void*p,size_t n){if(!readable(p,n))return false;memcpy(d,p,n);return true;}
namespace fp{static int classId(u8*p){return p==component?nativeClass:p==hero?15:-1;}}
static u8*g_base=(u8*)0x100000000ull;
static u64 now=1266;static u64 GetTickCount64(){return now;}
static int lock=0;static void AcquireSRWLockExclusive(int*){if(lock)std::abort();lock=1;}static void ReleaseSRWLockExclusive(int*){if(!lock)std::abort();lock=0;}
namespace vrin{static std::atomic<u64>nForced{25};}
static training_thrust::Context ctx{(uintptr_t)hero,7,true},inputOwner=ctx;
static training_thrust::Context context(){return ctx;}
static training_contact::Gate contactGate;
static training_lifecycle::Trace lifecycle;
static u64 inputSerial=25,inputDeniedSerial=0;static int inputKind=0;
static bool nativeHit=false,ownsHit=false,acceptedHit=false,feedbackGiven=false,injecting=false;
static uintptr_t nativeTarget=0;
ACTUAL_RECEIPT
static RefusalReceipt refusalReceipt;
ACTUAL_MOVE
ACTUAL_HELPER
ACTUAL_SCOPE
ACTUAL_CUE
static void require(bool ok,const char*msg){if(!ok){std::fprintf(stderr,"FAIL %s\n",msg);std::exit(1);}}
static void put(u8*p,size_t off,uintptr_t value){memcpy(p+off,&value,8);}
static void nativeTags(u32 style,std::initializer_list<u64> recorded){
 require(recorded.size()<=7,"authored test tag length");memset(tags,0,sizeof tags);
 memcpy(tags,recorded.begin(),recorded.size()*sizeof tags[0]);put(record,0xf0,(uintptr_t)tags);
 const auto n=(u32)recorded.size();memcpy(record+0x30,&style,sizeof style);memcpy(record+0xf8,&n,sizeof n);
}
static void setup(u64 id,int kind=0){
 memset(record,0,sizeof record);memset(slots,0,sizeof slots);memset(component,0,sizeof component);memset(owner,0,sizeof owner);memset(moves,0,sizeof moves);
 unreadableAt=0;nativeClass=24;injecting=false;ctx={(uintptr_t)hero,7,true};inputOwner=ctx;inputSerial=25;vrin::nForced=25;inputKind=kind;inputDeniedSerial=0;now=1266;
 put(record,0,(uintptr_t)g_base+0x11f3b40);put(record,0x48,(uintptr_t)victim);put(record,0x58,(uintptr_t)hero);put(record,0x60,(uintptr_t)component);put(record,0x78,(uintptr_t)component);put(record,0x68,(uintptr_t)object);put(record,0x80,id);
 put(component,0,0x100001000ull);put(hero,0,0x100002000ull);put(component,0x5a8,(uintptr_t)ownerLink);put(ownerLink,0x28,(uintptr_t)hero);put(hero,0x408,(uintptr_t)slots);put(slots,0x10,(uintptr_t)component);put(component,0x318,(uintptr_t)object);put(component,0x28,(uintptr_t)owner);put(owner,0x350,(uintptr_t)moves);int count=2;memcpy(owner+0x358,&count,4);put(moves,0,id);
 contactGate={};require(contactGate.arm(ctx,1000,(uintptr_t)victim,900,25,kind),"fixture arm");
}
static bool attempt(){bool accepted;{HitScope scope(record);accepted=ownsHit&&acceptedHit;}require(!lock&&!ownsHit&&!acceptedHit&&!nativeHit,"scope state restored");return accepted;}
int main(){
 u32 proof=99;
 constexpr u64 variant1=0xb9ea921bfd74396dULL,variant2=0x598ba50b2450b1acULL;
 // A native attack callback belongs to this hero even when the actor's
 // incidental pointer cache no longer contains this weapon (owner proof7).
 setup(0x74bf02936aefda5eULL);put(slots,0x10,0);
 require(nativeSwordRecord(record,ctx,&proof)&&proof==0,"native owner chain survives absent cached hero slot");
 require(attempt(),"native owner chain admits the recorded proof7 contact");
 for(u64 id:{variant1,variant2}){
  setup(id);require(nativeSwordRecord(record,ctx,&proof)&&proof==0,"live sword provenance");require(attempt(),"native-selected X variant is admitted without a guessed ID whitelist");require(!attempt(),"one physical contact cannot deliver twice");
 }
 setup(variant1);inputKind=1;require(!attempt(),"wrong issued input kind refused");
 setup(variant1);inputSerial=26;require(!attempt(),"unowned issued serial refused");
 setup(variant1);inputOwner.epoch++;require(!attempt(),"old issued actor epoch refused");
 setup(variant1);ctx.epoch++;require(!attempt(),"old contact epoch refused");
 setup(variant1);vrin::nForced=26;require(!attempt(),"other forced input refused");
 setup(variant1);now=2201;require(!attempt(),"expired contact refused");
 setup(variant1);now=999;require(!attempt(),"clock reversal refused");
 setup(variant1);put(record,0x48,(uintptr_t)object);require(!attempt(),"different target refused");
 setup(variant1);put(record,0x58,(uintptr_t)object);require(!attempt(),"different attacker refused");
 setup(variant1);put(record,0,(uintptr_t)g_base+0x11f3b48);require(!nativeSwordRecord(record,ctx,&proof)&&proof==2,"record failure stage");require(!attempt(),"non-native-sword record refused");
 setup(variant1);put(record,0x78,(uintptr_t)object);require(!attempt(),"foreign callback owner refused");
 setup(variant1);put(ownerLink,0x28,(uintptr_t)victim);require(!nativeSwordRecord(record,ctx,&proof)&&proof==7,"foreign native owner stage");require(!attempt(),"foreign native weapon owner refused even with cached pointer");
 setup(variant1);put(component,0x5a8,0);require(!nativeSwordRecord(record,ctx,&proof)&&proof==6,"missing native owner link stage");require(!attempt(),"missing native owner link refused");
 setup(variant1);put(slots,0x10,0);put(slots,0x238,(uintptr_t)component);require(attempt(),"observed alternate component slot supported");
 setup(variant1);unreadableAt=(uintptr_t)component;require(!attempt(),"unreadable component vtable refused");
 setup(variant1);nativeClass=11;require(!attempt(),"wrong component class refused");
 setup(variant1);put(component,0x318,(uintptr_t)victim);require(!nativeSwordRecord(record,ctx,&proof)&&proof==4,"weapon-object failure stage");require(!attempt(),"foreign native weapon object refused");
 setup(variant1);put(moves,0,variant2);require(!nativeSwordRecord(record,ctx,&proof)&&proof==8,"moveset failure stage");require(!attempt(),"ID missing from live moveset refused");
 setup(variant1);unreadableAt=(uintptr_t)owner+0x350;require(!attempt(),"unreadable live moveset refused");
 setup(variant1);unreadableAt=(uintptr_t)slots+0x10;require(attempt(),"unrelated unreadable pointer cache is not an ownership requirement");
 setup(variant1);unreadableAt=(uintptr_t)ownerLink+0x28;require(!nativeSwordRecord(record,ctx,&proof)&&proof==7,"unreadable owner actor stage");require(!attempt(),"unreadable native owner actor refused");
 setup(variant1);ctx.training=false;require(!attempt()&&!contactGate.consumed,"adult never enters child ownership");
 setup(variant1);injecting=true;require(!attempt()&&!contactGate.consumed,"synthetic adult record never enters native ownership");
 for(int kind:{1,2}){setup(variant1,kind);require(attempt(),"native action variant follows its own issued heavy/thrust kind");}
 CAPTURE_REPLAY
 FEEDBACK_REPLAY
 std::puts("PASS production native training ownership: runtime-selected variants, issued-kind/serial/actor/target/lifetime, current sword component/moveset, duplicate and adult isolation");
}
'''
def set_tags(style,tags):
 return 'nativeTags(0x%x,{%s});'%(style,','.join('0x%xULL'%tag for tag in tags))
replay_lines=[]
if replay:
 heavy=next(row for row in replay if row[0]==1)
 light=next(row for row in replay if row[0]==0)
 replay_lines.append(f'setup(0x{heavy[1]:x}ULL,1);now=91754546;vrin::nForced=inputSerial=5;'
  'contactGate={};require(contactGate.arm(ctx,now,(uintptr_t)victim,91754383,5,1),"serial 5 armed");'
  'now=91754765;vrin::nForced=inputSerial=6;inputKind=0;'
  'require(contactGate.arm(ctx,now,(uintptr_t)victim,91754646,6,0),"serial 6 light supersedes undelivered heavy");'
  'now=91755000;'+set_tags(heavy[2],heavy[3])+
  'require(!attempt()&&!contactGate.consumed&&!inputDeniedSerial,"serial 5 heavy cannot consume serial 6 light");'
  'now=91755015;'+f'put(record,0x80,0x{light[1]:x}ULL);put(moves,0,0x{light[1]:x}ULL);'+set_tags(light[2],light[3])+
  'require(attempt()&&!attempt(),"serial 6 keeps its own light and can be delivered only once");')
 replay_lines.append(f'setup(0x{light[1]:x}ULL,0);now=91815875;vrin::nForced=inputSerial=20;'
  'contactGate={};require(contactGate.arm(ctx,now,(uintptr_t)victim,91815657,20,0),"serial 20 owns prior light");'
  'now=91816296;vrin::nForced=inputSerial=21;require(contactGate.arm(ctx,now,(uintptr_t)victim,91816268,21,0),"new physical light 21");'
  'now=91816406;'+set_tags(light[2],light[3])+
  'require(attempt()&&!attempt(),"native light may arrive before its launch observer; a missing observation cannot veto a matching real packet");')
for i,(kind,ident,style,values) in enumerate(replay,1):
 calibrated=set_tags(style,values)
 replay_lines.append(f'setup(0x{ident:x}ULL,{kind});{calibrated}require(attempt()&&!attempt(),"native row {i} delivered exactly once");')
 for other in range(3):
  if other==kind: continue
  # The physical contact and input serial already belong to the next strike.
  # The engine then delivers the previous strike before its new animation.
  _,_,next_style,next_values=next(row for row in replay if row[0]==other)
  replay_lines.append(f'setup(0x{ident:x}ULL,{other});{calibrated}'
                      f'require(!attempt()&&!contactGate.consumed&&!inputDeniedSerial,"older kind {kind} must preserve pending {other}");'
                      +set_tags(next_style,next_values)
                      +f'require(attempt()&&!attempt(),"correct {other} on the same serial after stale {kind}");')
if replay:
 _,ident,style,values=replay[0]
 replay_lines.append(f'setup(0x{ident:x}ULL,0);'+set_tags(style,values)+
                     'tags[1]^=1;require(attempt(),"unknown authored variant retains the native ownership contract");')
replay_code='\n'.join(replay_lines)
feedback_cases=''
if cue_helper and replay:
 feedback_cases=r'''
 for(int test=0;test<12;++test){
  const int kind=0;
  const u64 ident=test==8?0x522baf4ff6ced206ULL:0x74bf02936aeeeb49ULL;
  setup(ident,kind);HitScope::physicalCues={};const u64 contactAt=1000;
  now=contactAt+235;
  if(test!=9){ORIGINAL_LIGHT_TAGS}
  if(test==5)ctx.epoch++;
  if(test==6)ctx.training=false;
  if(test!=1)notePhysicalCue(test==2?object:victim,test==3?901:900,test==4?1:kind,test==7?now+1:contactAt);
  if(test==5)ctx.epoch--;
  if(test==6)ctx.training=true;
  if(test==10){now=contactAt+1201;contactGate.at=now;}
  const bool defended=test==11;
  {HitScope hit(record);
   require(acceptedHit&&HitScope::current==&hit&&hit.receivedSerial==25,"original training receiver retains its own serial");
   require(hit.needsReceiverPulse(defended)==(test!=0),"235ms delayed generic pulse suppressed only for the actual felt touch");
   if(test==0){
    HitScope nested(nullptr);require(HitScope::current==&nested&&!acceptedHit,"nested foreign callback cannot inherit the completed strike");
   }
  }
  require(!HitScope::current&&!attempt(),"nested callback restores ownership and the hit never delivers twice");
 }
 '''.replace('ORIGINAL_LIGHT_TAGS',set_tags(light[2],light[3]))
for token,value in [('ACTUAL_RECEIPT',receipt),('ACTUAL_MOVE',move),('ACTUAL_HELPER',helper),('ACTUAL_SCOPE',scope),('ACTUAL_CUE',cue_helper),('CAPTURE_REPLAY',replay_code),('FEEDBACK_REPLAY',feedback_cases)]:code=code.replace(token,value)
out=root/'build/training-native-ownership-check';out.mkdir(parents=True,exist_ok=True)
cpp=out/'actual.cpp';cpp.write_text(code,encoding='utf-8');exe=out/'actual.exe'
compiler=a.compiler/'clang++.exe' if a.compiler.is_dir() else a.compiler
subprocess.run([str(compiler),'-std=c++17','-O2','-static','-I',str(a.headers),'-I',str(root/'mod/src'),str(cpp),'-o',str(exe)],check=True)
subprocess.run([str(exe)],check=True)
if replay:print('Existing native capture:',len(replay),'contacts replayed once each,',2*len(replay),
                'crossed action/serial deliveries refused while preserving the next hit')
if feedback_cases:print('Physical-to-native pulse at +235ms: 12 production receiver routes passed, including native defense and missing/expired/other contact')
