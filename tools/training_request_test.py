"""Compile actual request() with controlled native outcomes; never launch the game."""
from pathlib import Path
import argparse, subprocess
root=Path(__file__).resolve().parents[1]
out=root/'build/training-request-check'
ap=argparse.ArgumentParser()
ap.add_argument('--source',type=Path,default=root/'mod/src/gotvr.cpp')
ap.add_argument('--compiler',type=Path,required=True)
args=ap.parse_args()
source=args.source.read_text()
start=source.index('static void request(int i, float mult, bool kill, int kind, const char *src, const float *ctc = nullptr')
end=source.index('static void assistTick()',start)
request=source[start:end]
strike_start=source.index('static bool strike(int i, float mult, bool kill, int kind, const char *src, const float *ctc = nullptr) {')
strike_end=source.index('    // The child route authorizes',strike_start)
strike_prefix=source[strike_start:strike_end]
if 'const auto trainingRoute=' in strike_prefix:
    classifier=strike_prefix[strike_prefix.index('    const auto trainingRoute='):]
else: # --source also reproduces the rejected classifier from an older checkout.
    classifier=strike_prefix[strike_prefix.index('    const bool trainingPhysical='):]
prelude=r'''
#include <atomic>
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include "combat_contact_identity.h"
#include "training_contact.h"
#include "blade_clash_policy.h"
#include "training_defense.h"
using u8=unsigned char;using u32=uint32_t;using u64=uint64_t;static constexpr int NR=1;
static u64 now=10000;static u64 GetTickCount64(){return now;}
static void logf(const char*,...){} static void refuse(const char*){}
static bool dyingGuardOpen(int){return false;}   // 23 Nov: the death-range rule reads the game's guard tag on a live enemy
static bool windupOpenFor(int,u64){return false;}   // 23 Nov: the wind-up's first two thirds needs a live defence stream (not part of this check; its rule is combat_policy::windupOpen, held by combat_policy_test)
static bool noDefDropFor(int){return false;}   // 22 Nov: the Khotun exemption from the after-defence rule (a full-health test on a game object; not part of this check)
static int refunds=0;static void unhitAskFor(int,u64=0){++refunds;}
static void deflectFeedback(u8*,const float*,u64){}   // 22 Nov: the swallowed touch's clang / rumble (game objects; not part of this check)
static combat_contact::StrokeReceipts settledBlade[NR];static u64 activeStroke=0;
struct BladeDelivery{u64 old;explicit BladeDelivery(u64 s):old(activeStroke){activeStroke=s;}~BladeDelivery(){activeStroke=old;}};
static u64 firstAttackQuery(u8*,u64,u64){return 0;}
static u8 storage[0x9000]{};static u8 *reg[1]={storage};static u32 regGen[1]={1};
static bool bladeClaimed(int i,u64 s){return i>=0 && i<NR && settledBlade[i].claimed(regGen[i],s);}
static void settleBlade(int i){settledBlade[i].settle(regGen[i],activeStroke);}
static bool targetAlive=true;static bool alive(u8 *enemy){return enemy && targetAlive;}static bool readable(const void*,size_t){return true;}
static float rdF(const void*){return 300;}static int clsOf(u8*){return 14;}
static bool willDie(int){return false;}
static bool child=false,trainingAvailable=true,cut=false,clash=false,combo=false,defended=false;
static bool adultDefenseBlocks(u8*,u64){return defended;}
struct CtRec;static int g_realBlowOnly=0,g_windupThird=1;static u64 recImpact(const CtRec*,u64){return 0;}static bool blowDueRec(const CtRec*,u8*,u64,u64* =nullptr,u32* =nullptr){return false;}   // 29 Nov: the drop line's wording only (the gate itself is the stub above)
namespace fp {struct Rig{int load() const{return child?634:655;}};static Rig rigKind;}
namespace trainingNative {struct Context{bool training;};static Context context(){return {child&&trainingAvailable};}
'''+source[source.index('static training_contact::Route contactRoute(bool kill,const char* source) {'):source.index('static u64 viewStroke(u8* hero) {')]+r'''
}
struct AttackProof{bool perfect=false;u64 impact=0;};static AttackProof attackProof(u8*,u64,u64,u64){return {};}
static int cbtMode=2;static bool forceMsg=false,g_playFlat=false;
namespace vrin {enum{XB_X=1,XB_Y=2};static void forcePress(int,u32){}static void pulseHeld(int,float,unsigned){}static void pulse(int,float,int){}}
static int nativeCalls=0,adultCalls=0,refusedCalls=0;static const char*lastSource=nullptr;
static bool strike(int,float,bool kill,int,const char*src,const float*){
    lastSource=src;
    if(clash||combo||defended){++refusedCalls;return false;}
'''+classifier+r'''
    if(trainingPhysical)++nativeCalls;else ++adultCalls;return true;
}
static bool assistOn=false;static int assistPressMs=90,assistDelayMs=100;
static u64 assistUntil=0,swingUntil=0;struct Pending{int i=-1;float mult=0;u8 kill=0,kind=0;u64 at=0,stroke=0;u32 generation=0;const char*src=nullptr;}pend;
static std::atomic<int>g_ghOn{0},g_mythNoHits{0},g_defKind{0};static std::atomic<u8*>g_ghComp{nullptr};
static void ghostKilled(u8*,int){}
static std::atomic<u8*>ppAtt{nullptr},g_defFirstAtt{nullptr},parriedAtt{nullptr};
static std::atomic<u64>ppAt{0},ppFirst{0},g_defFirst{0},g_defLast{0},parriedAt{0},g_parriedFirst{0},g_lastSwingAt{0},g_lastSwingBeganAt{0};static std::atomic<u64>g_lastSwingBeganTick{0};static int g_freshMs=1000;   // 27 Nov: named by the dropped touch's log line (the rule itself: adultDefenseBlocks, stubbed above; combat_policy_test / training_defense_clock_test)
static int ppInvulnMs=100,ppOpenMs=2000,pcPostDefMs=300,stumbleMs=1500,ppNewSwingMs=150,parryStrokeMs=700,pcMode=0;
static bool g_parryImpact=false;static u64 defAt=0,ctAt=0;static u8 *defAtt=nullptr;
static u64 nDeflectDrops=0,nStrokeDeflect=0,nCtDrops=0,nDefStrokeDrops=0,nPpCounters=0;
static u8 *ppCtrOn=nullptr;static u64 ppCtrAt=0;static float ppMult=2;
static bool ppCutOk(u8*){return cut;}
@DEFENSE_RECORDS@
static bool newSwingAfter(u64,u64,int){return true;}
static bool defStrokeDrop(u64,u64,u64,int,int){return false;}
struct Par{u8*en=nullptr;bool guardDue=false;};static Par par;static Par &parOf(u8*){return par;}
static int g_parOpenMs=4000,g_parOpenHits=2;
static std::atomic<u8*>fbEn{nullptr},fbInjEn{nullptr};static std::atomic<u64>fbUntil{0},fbInjAt{0},g_gameClangAt{0};
static u64 nFbPlanBlock=0,nFbPlanHit=0,nFbArm=0;static int g_stunBlock=0,g_guardReplay=0;
static bool egRecOn=true,egSend=false,egRecBlock=false;struct Record{bool ok=true;}recs[5];static void recLoad(int){}
namespace gdg {enum{M_GAME=2,V_HOLD=0,V_TODAY=1,V_BLOCK=2,V_HIT=3,V_MISS=4};static bool parOpen(Par&,u8*,u64,int,int){return false;}}
namespace gdw {
struct Cfg{int mode=2,windowMs=700,waitMs=80;}cfg;
static bool ready=true,t_resume=false;struct HeldBlow{int i=-1;u8*enemy=nullptr;u32 generation=0;float mult=0;bool kill=false;int kind=0;const char*src=nullptr;bool hasCtc=false;float ctc[6]{};u64 contactAt=0,stroke=0,feedbackAt=0;}held;
struct Tel{u64 at=0;int target=0;}tel;static std::atomic<u64>planAt{0};static std::atomic<int>planCode{0};
static u64 nHold=0,nNoPlan=0,nRewritten=0,nHeavyBreak=0,nBlock=0,nMiss=0,nHit=0,nToday=0;
static int verdict=gdg::V_BLOCK;
static int judge(int,int,u64,bool*){return verdict;}static bool attackingNow(u8*){return false;}static bool mayJudge(int,u64){return true;}
}
namespace eg {
static bool noGuardNow=false,noEmuNow=false,on=true,countOn=false,heavyBreaks=false,gameGuard=true;
static bool brokenFor(int,u64){return false;}
static void confirmedBreak(int,u8*,u64){}
static int cnt[1]{},need[1]{},gRun[1]{},gen[1]{},windowMs=2000,gameAnim=1;static float rumble=1;
static u64 last[1]{},guardUntil[1]{},evadeUntil[1]{},defSeen[1]{},openSince[1]{},brokenUntil[1]{};
static bool perfectOpen(u8*,u64){return false;}static int roll(){return 2;}static int verdict=4;static int judge(int,int,bool){return verdict;}
static void feedback(){}
}
namespace gtr {static std::atomic<u64>nGgUp{0},nGgDown{0},nGgUnk{0};static int enemyGuardNow(u8*){return 1;}static const char*guardTxt(int){return "up";}
namespace r6 {static int ghRd(u8*,int){return 0;}static bool clangNow(){return false;}struct Fx{u8*tpl=nullptr;};static Fx contactFx(u8*,const float*,u64,const char*,bool){return {};}static void rememberOutgoingFx(u8*,u64,u8*){}static int gameBlockFx(u8*,bool,const float*,u64){return 2;}}}
static blade_clash::GuardKey currentGuardKey(u8 *en,u64 at){return {en,1,activeStroke,at,1};}
static int guardCues;static bool engineAudio;static bool markNativeGuard=false;
static void guardImpact(u8*,u64,float,bool v,const float*,bool reserve=false){if(v)++guardCues;engineAudio=reserve;}
namespace gdw{static bool nativeGuardWillPlay(u8*){return markNativeGuard;}}
namespace gtr {namespace r6 {struct GuardEffectScope {explicit GuardEffectScope(const blade_clash::GuardKey&){} };}}
namespace ksnd {namespace gsnd {static bool play(const float*){return false;}}}
namespace hapx {enum{EBLOCK=1};static void play(int,float){}}
namespace sidestep {static bool judge(int){return false;}}
static bool guardAnimWanted(int gameAnim,int replay){return gameAnim!=0&&replay!=0;}
static bool guardApplies(const char*src,bool flat){return src&&(!strcmp(src,"katana")||(flat&&!strcmp(src,"hotkey")));}
'''
tests=r'''
static int errors=0;
static void check(bool value,const char*name){if(!value){++errors;std::printf("FAIL %s: native=%d adult=%d refused=%d source=%s\n",name,nativeCalls,adultCalls,refusedCalls,lastSource?lastSource:"none");}}
static void reset(){guardCues=0;engineAudio=false;markNativeGuard=false;eg::heavyBreaks=false;for(auto&r:ctTab)r={};refunds=0;nativeCalls=adultCalls=refusedCalls=0;lastSource=nullptr;child=true;trainingAvailable=true;cut=false;g_ghOn=0;clash=combo=defended=false;g_mythNoHits=0;gdw::ready=true;gdw::verdict=gdg::V_BLOCK;eg::verdict=4;}
int main(){
    reset();child=false;targetAlive=false;request(0,1,false,0,"katana");
    check(!adultCalls && !nativeCalls,"a queued contact whose victim died cannot start an attack");targetAlive=true;
    reset();request(0,1,false,0,"katana");check(nativeCalls==1&&adultCalls==0,"child physical light against native guarded target must reach native gate");
    check(refunds==0,"accepted native hit keeps its consumed contact pass");
    reset();ctNote(reg[0],now-20,7,9,1,true,now-20);
    request(0,1,false,0,"katana");check(nativeCalls==0&&refunds==1,"protected contact cannot land or consume the next eligible pass");
    request(0,1,false,0,"katana");check(nativeCalls==0&&refunds==2,"retry does not bypass defense");
    for(auto&r:ctTab)r={};g_lastSwingBeganAt=now-10;g_lastSwingAt=now-5;
    request(0,1,false,0,"katana");check(nativeCalls==1&&refunds==2,"later eligible stroke reaches native receiver route");
    g_lastSwingBeganAt=g_lastSwingAt=0;
    reset();clash=true;request(0,1,false,0,"katana");check(nativeCalls==0&&refunds==1,"delivery refusal returns an unused training contact pass");
    reset();gdw::ready=false;request(0,1,false,1,"katana");check(nativeCalls==1&&adultCalls==0,"child ordinary heavy must not use decorated adult block record");
    reset();cut=true;request(0,1,false,2,"katana");check(nativeCalls==1&&adultCalls==0,"child physical thrust counter must retain native tutorial path");
    reset();gdw::verdict=gdg::V_HOLD;request(0,1,false,0,"katana");check(nativeCalls==1,"child cannot wait on a telegraph whose own contact is not yet authorized");
    reset();g_ghOn=1;request(0,1,false,0,"katana");check(nativeCalls==1&&adultCalls==0,"stale adult Ghost Stance must not inject lethal adult record as child");
    reset();trainingAvailable=false;gdw::ready=false;eg::verdict=0;request(0,1,false,0,"katana");check(nativeCalls==0&&adultCalls==0,"child context loss must refuse instead of falling back to adult injection");
    reset();gdw::verdict=gdg::V_HIT;request(0,1,false,2,"katana");check(nativeCalls==1&&adultCalls==0,"child plain hit route");
    reset();g_mythNoHits=1;request(0,1,false,0,"katana");check(nativeCalls==0&&adultCalls==0,"native standoff still owns combat");
    reset();clash=true;request(0,1,false,0,"katana");check(nativeCalls==0&&adultCalls==0&&refusedCalls==1,"strike still checks scripted activity");
    reset();combo=true;request(0,1,false,0,"katana");check(nativeCalls==0&&adultCalls==0&&refusedCalls==1,"strike still checks target combo");
    reset();defended=true;request(0,1,false,0,"katana");check(nativeCalls==0&&adultCalls==0&&refusedCalls==1,"strike still checks final defended touch");
    reset();ppAtt=reg[0];ppFirst=now-10;request(0,1,false,0,"katana");check(nativeCalls==0&&adultCalls==0,"actual request perfect-parry invulnerability still applies");ppAtt=nullptr;ppFirst=0;
    reset();pcMode=1;g_defFirstAtt=reg[0];g_defFirst=now-20;g_defLast=now-20;ctNote(reg[0],now-20,7,9,1,true,now-20);request(0,1,false,0,"katana");check(nativeCalls==0&&adultCalls==0,"actual request recent defense still applies");pcMode=0;g_defFirstAtt=nullptr;
    reset();child=false;request(0,1,false,0,"katana");check(nativeCalls==0&&adultCalls==0&&guardCues==1&&engineAudio,"adult native block remains blocked; one visual receipt, native audio owns the contact");
    reset();child=false;gdw::verdict=gdg::V_MISS;request(0,1,false,0,"katana");check(!guardCues&&!adultCalls,"a native miss gets no guard effect");
    reset();child=false;eg::heavyBreaks=true;request(0,1,false,1,"katana");check(!guardCues&&adultCalls==1,"a heavy that breaks the guard does not produce a blocked blow");
    reset();child=false;gdw::ready=false;eg::verdict=3;request(0,1,false,0,"katana");check(!guardCues,"an evading opponent gets no guard effect");
    reset();child=false;gdw::ready=false;eg::verdict=4;request(0,1,false,0,"katana");check(guardCues==1&&!engineAudio,"an actual raised guard gets one eligible fallback");
    reset();child=false;gdw::ready=false;eg::verdict=4;markNativeGuard=true;request(0,1,false,0,"katana");check(guardCues==1&&engineAudio,"accepted native sound keeps ownership even when the visual sink was absent");
    reset();child=false;gdw::ready=false;request(0,1,false,1,"katana");check(nativeCalls==0&&adultCalls==1,"adult guarded record retained");
    reset();child=false;g_ghOn=1;request(0,1,false,0,"katana");check(nativeCalls==0&&adultCalls==1,"adult Ghost Stance retained");
    reset();child=false;cut=true;request(0,1,false,0,"katana");check(nativeCalls==0&&adultCalls==1,"adult perfect counter retained");
    reset();gdw::ready=false;request(0,1,false,0,"hotkey");check(nativeCalls==0&&adultCalls==1,"nonphysical source is not child contact");
    reset();gdw::ready=false;request(0,1,false,0,"katana (enemy guard)");check(nativeCalls==0&&adultCalls==0,"queued decorated child request cannot inject adult record");
    reset();request(0,1,true,0,"katana");check(nativeCalls==0&&adultCalls==0,"child forced kill cannot enter adult record path");
    // Direct queued delivery bypasses request(), so test strike's actual route
    // classifier independently rather than assuming the first gate suffices.
    reset();trainingAvailable=false;strike(0,1,false,0,"katana",nullptr);check(nativeCalls==0&&adultCalls==0,"direct child contact refuses context loss");
    reset();strike(0,1,false,0,"katana (perfect-parry counter)",nullptr);check(nativeCalls==0&&adultCalls==0,"direct decorated child callback refuses adult record");
    reset();strike(0,1,true,0,"katana",nullptr);check(nativeCalls==0&&adultCalls==0,"direct child forced kill refused");
    reset();child=false;strike(0,1,true,0,"katana (Ghost Stance: lethal, unblockable)",nullptr);check(nativeCalls==0&&adultCalls==1,"direct adult lethal path preserved");
    std::printf("request routing: %d failures\n",errors);return errors?1:0;
}
'''
records=source[source.index('struct CtRec {'):source.index('// a queued touch at its release:')]
prelude=prelude.replace('@DEFENSE_RECORDS@',records)
out.mkdir(parents=True,exist_ok=True)
name='request'
cpp=out/(name+'.cpp');exe=out/(name+'.exe');cpp.write_text(prelude+request+tests)
subprocess.run([str(args.compiler/'clang++.exe'),'-std=c++17','-O0','-static','-I'+str(root/'mod/src'),str(cpp),'-o',str(exe)],check=True)
subprocess.run([str(exe)],check=True)
