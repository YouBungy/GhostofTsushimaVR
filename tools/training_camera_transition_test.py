"""Production camera readiness and native-scene exit: no game launch."""
from pathlib import Path
import argparse, subprocess
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--compiler',type=Path,required=True)
p.add_argument('--source',type=Path)
a=p.parse_args();root=Path(__file__).resolve().parents[1]
src=(a.source or root/'mod/src/gotvr.cpp').read_text()
def function(needle):
    b=src.index(needle);i=src.index('{',b)+1;depth=1
    while depth:
        depth+=(src[i]=='{')-(src[i]=='}');i+=1
    return src[b:i]
ready=function('bool vrin::gameplayFacingReady()')
commit=function('if(cineCur!=(g_cineCur.load()!=0))')
bars_start=src.index('            static bool lbWas=false;')
bars_end=src.index('        const bool suppress = policy.suppressCutouts',bars_start)
code=r'''
#include <atomic>
#include <cstdio>
#include <cstdint>
#include "scene_transition.h"
using u8=unsigned char;using u64=uint64_t;
static bool g_playFlat=false,rawScene=false,activity=false;
static int g_cineJin=1;
static std::atomic<int>g_flatRender{0},g_cineCur{0},g_gameCamView{0};
static std::atomic<int>g_jinMode{1},g_mythStandoff{0};
static int g_sceneFaceLb=1;static float g_sceneFaceLbDeg=25;
static void logf(const char*,...){}
static u64 g_base=0,RVA_HERO=0;
static bool readable(u64,unsigned){return false;}
static bool cineJinNow(){return rawScene;}
static bool activityBody(){return activity;}
namespace fp {static bool activeNow=true;static u8*heroNow(){return nullptr;}
static std::atomic<int>rigKind{634};static std::atomic<u64>rigEpoch{42},nodeYawAt{0};
static std::atomic<float>nodeYawDeg{90};static scene_transition::TrainingLetterboxFacing trainingLetterboxFacing;
static u8*fakeHero(){return (u8*)16;}static auto heroPtr=fakeHero;}
namespace cbt {struct Health{bool ok;float hp;};static Health health{true,100};
static Health readHealth(u8*){return health;}}
namespace vrin{static std::atomic<bool>sceneFacingPending{false},gameYawOk{true},headYawOk{true};
static std::atomic<float>gameYaw{90},headYawNow{0};static float wrap180(float yaw){return std::remainder(yaw,360.f);}
bool gameplayFacingReady();}
@READY@
static void commit(bool cineCur){@COMMIT@}
static void shot(u64 nowMs,bool bars=true){
 bool rectLb=bars,ev=bars,fl=false;fp::nodeYawAt=nowMs;
@BARS@
int main(){
 unsigned failures=0;auto check=[&](bool ok,const char*what){if(!ok){++failures;printf("FAIL %s\n",what);}};
 check(vrin::gameplayFacingReady(),"living first-person gameplay ready");
 // Latest log: a previously pending load alignment fired 78 ms AFTER mode-6
 // scene entry, before the black-frame handoff. Do not consume it there.
 vrin::sceneFacingPending=true;rawScene=true;
 check(!vrin::gameplayFacingReady(),"no gameplay recenter during raw scene entry");
 commit(true);rawScene=false;
 check(!vrin::gameplayFacingReady(),"retain refusal until owned scene exit commits");
 vrin::sceneFacingPending=false;commit(false);
 check(vrin::sceneFacingPending,"native scene exit queues fresh facing");
 g_gameCamView=1;check(!vrin::gameplayFacingReady(),"native shot still owns view");g_gameCamView=0;
 g_flatRender=1;check(!vrin::gameplayFacingReady(),"loading or menu defers alignment");g_flatRender=0;
 fp::activeNow=false;check(!vrin::gameplayFacingReady(),"wait for first-person body");fp::activeNow=true;
 activity=true;check(!vrin::gameplayFacingReady(),"activity retains its own turn");activity=false;
 check(vrin::gameplayFacingReady(),"exit now ready");
 vrin::sceneFacingPending=false;commit(false);
 check(!vrin::sceneFacingPending,"same exit never queues repeatedly");
 commit(true);check(!vrin::sceneFacingPending,"entry does not queue gameplay facing");
 g_playFlat=true;commit(false);check(!vrin::sceneFacingPending,"flat observer unchanged");g_playFlat=false;
 cbt::health={true,0};check(!vrin::gameplayFacingReady(),"dead hero refuses alignment");
 cbt::health={false,100};check(!vrin::gameplayFacingReady(),"invalid health refuses alignment");
 auto take=[](){float delta=0;return fp::trainingLetterboxFacing.take(42,1,0,90,25,delta)&&std::fabs(delta-90.f)<.01f;};
 cbt::health={true,100};fp::activeNow=false;shot(1000);fp::activeNow=true;shot(1060);shot(1080);shot(1240);
 check(take(),"bars precede the restored first-person pose");shot(1350);check(!take(),"unchanged shot never turns twice");shot(1450,false);
 cbt::health={false,100};shot(2100);shot(2120);shot(2300);check(!take(),"wait for valid living actor");
 cbt::health={true,100};shot(2350);check(take(),"settled shot survives a briefly unreadable actor");shot(2500,false);
 g_cineCur=1;fp::activeNow=false;shot(3100);g_cineCur=0;fp::activeNow=true;shot(3160);shot(3180);shot(3350);
 check(!take(),"existing cinematic bars do not arm a gameplay turn");shot(3500,false);
 fp::rigKind=713;vrin::sceneFacingPending=false;shot(4100);shot(4120);shot(4300);
 check(vrin::sceneFacingPending&&!take(),"adult first-person letterbox still uses its established route");
 printf("Training camera handoff: %u failure(s)\n",failures);return failures?1:0;
}
'''.replace('@READY@',ready).replace('@COMMIT@',commit).replace('@BARS@',src[bars_start:bars_end])
out=root/'build/training-camera-handoff-check';out.mkdir(exist_ok=True)
cpp=out/'test.cpp';cpp.write_text(code);exe=out/'test.exe'
subprocess.run([str(a.compiler/'clang++.exe'),'-std=c++17','-static','-I'+str(root/'mod/src'),str(cpp),'-o',str(exe)],check=True)
raise SystemExit(subprocess.run([str(exe)]).returncode)
