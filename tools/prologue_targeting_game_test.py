"""Exercise the actual exact-lesson runtime adapter without running the game."""
from pathlib import Path
import argparse
import subprocess

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--compiler', type=Path, required=True)
args = parser.parse_args()
production = (root / 'mod/src/gotvr.cpp').read_text(encoding='utf-8')
start = production.index('static bool handoffToTargeting()')
tick = production.index('static void tick(int state, int prevState, bool onHilt', start)
entry = production.index('const int jm = cbt::gtr::jinMode.load()', tick)
arm = production.index('if (soOn && soState == 0 && nativeEntry)', entry)
grab = production.index('const bool inTargeting=mth::handoffToTargeting()')
assert grab < production.index('if (resetReq.exchange(0))') and 'GetTickCount64(),inTargeting)' in production
cpp = r'''
@MEMORY@
#include <atomic>
#include <cstdarg>
using u8=unsigned char;using u32=uint32_t;using u64=uint64_t;
using SRWLOCK=int;static constexpr int SRWLOCK_INIT=0;
static void AcquireSRWLockExclusive(int*p){assert(!*p);++*p;}
static void ReleaseSRWLockExclusive(int*p){assert(*p==1);--*p;}
static void AcquireSRWLockShared(int*p){AcquireSRWLockExclusive(p);}
static void ReleaseSRWLockShared(int*p){ReleaseSRWLockExclusive(p);}
static u64 now=1000;static u64 GetTickCount64(){return now;}
static unsigned threadId=1;static unsigned GetCurrentThreadId(){return threadId;}
static std::atomic<unsigned>t_tick{1};static std::atomic<int>g_freezeNow{0},g_flatRender{0},g_gameCamView{0};
static bool g_playFlat=false;static u8*g_base=(u8*)base;static constexpr uintptr_t RVA_CLOCK=0x1489df0;
static float nativeDt=0;static bool clockReadable=true;
namespace fp {static u8*hero=(u8*)0x123400;static bool on=true;static std::atomic<u64>rigEpoch{8};static std::atomic<int>rigKind{655};static u8*heroPtr(){return hero;}}
namespace ui {static std::atomic<int>worldMode{2},pausedTick{0},loadingTick{0},camCut{0};}
namespace vrin {static bool cinematic=false;static bool trainingCinematic(){return cinematic;} static std::atomic<unsigned long long> frozenSceneAt{0};}
static bool activity=false,hostLive=true;static bool activityBody(){return activity;}static bool hostFresh(){return hostLive;}
struct Shared {int poseValid=1;};static Shared shared;static Shared*S=&shared;
static const float frozenValues[]={0,0,FLT_MAX,.25f};
static bool gv_safe_copy(void*d,const void*p,size_t n){
    if(p==g_base+RVA_CLOCK+8&&n==4){if(!clockReadable)return false;std::memcpy(d,&nativeDt,n);return true;}
    if(p==frozenValues&&n==sizeof frozenValues){std::memcpy(d,p,n);return true;}
    return ::read((uintptr_t)p,d,n);
}
static unsigned logs=0;static void logf(const char*,...){++logs;}
namespace tutorial_time_trace {static constexpr u32 ExpectedHooks=15;static u32 mask=15;static u32 hookMask(){return mask;}}
#include "prologue_targeting_game.h"
#include "prologue_targeting_game.inc"
namespace game=prologue_targeting_game;
namespace cbt::gtr{std::atomic<int> jinMode{1};std::atomic<u64> jinModeAt{0};}
namespace vrin{enum{XB_Y=0x8000};std::atomic<unsigned>forceMask{XB_Y},forceUntil{2000};}
static int soState=1,soSince=500,soHoldAt=980,soRelAt=1,moveUntil=0;
static bool soHolding=true,soSeen16=false,soReleased=false,soStruck=false,soLost=false;
static int resetReq=1,g_mythStandoff=1,g_mythHoldDraw=1,g_mythNoHits=1;
@HANDOFF@
static void nativeStart(bool targeting,bool hpOk,bool &armed){
    armed=false;
    @ENTRY@
    armed=nativeEntry;
}
static constexpr uintptr_t manager=base+timeManagerRva;
static void resetRuntime(){
    ::setup();game::watch={};game::serial=game::published=0;game::scriptContext=0;
    now=1000;threadId=1;g_freezeNow=0;g_flatRender=0;g_gameCamView=0;g_playFlat=false;
    nativeDt=0;clockReadable=true;fp::hero=(u8*)0x123400;fp::on=true;fp::rigEpoch=8;fp::rigKind=655;
    ui::worldMode=2;ui::pausedTick=ui::loadingTick=ui::camCut=0;vrin::cinematic=false;activity=false;hostLive=true;S=&shared;shared.poseValid=1;logs=0;tutorial_time_trace::mask=15;
}
static u64 createLesson(){
    auto prev=game::enterScript((uintptr_t)context,0x712080);auto before=game::beforeCreate(manager,frozenValues);assert(before.valid);
    head=(uintptr_t)&a;game::created(manager,before,1);game::leaveScript(prev);
    assert(game::watch.node==(uintptr_t)&a&&!game::generation());game::tick();assert(game::generation());return game::generation();
}
int main(){
    resetRuntime();
    // Dec 6 run. The previous mode 21 ended before the verified first lesson.
    assert(!handoffToTargeting()&&soState&&soHolding&&resetReq&&vrin::forceUntil==2000);
    createLesson();assert(handoffToTargeting()&&!soState&&!soHolding&&!resetReq&&vrin::forceUntil==now);
    assert(!g_mythStandoff&&!g_mythNoHits&&!g_mythHoldDraw&&!soSince);
    // A different input and a real mythic move retain ownership of their timers.
    soState=1;soHolding=true;vrin::forceMask=1;vrin::forceUntil=2400;
    moveUntil=1200;g_mythNoHits=g_mythHoldDraw=1;
    assert(handoffToTargeting()&&vrin::forceUntil==2400&&g_mythNoHits&&g_mythHoldDraw);
    // A mode 21 entry consumed by the lesson cannot arm on a brief thaw.
    cbt::gtr::jinMode=21;cbt::gtr::jinModeAt=999;bool armed=false;
    assert(handoffToTargeting());nativeStart(true,true,armed);assert(!armed);
    nativeDt=.016f;game::tick();assert(!handoffToTargeting());nativeStart(false,true,armed);assert(!armed);
    // Missing hero position must not replay the lesson entry after a thaw.
    nativeDt=0;game::tick();assert(handoffToTargeting());
    cbt::gtr::jinModeAt=++now;nativeStart(true,false,armed);assert(!armed);
    nativeDt=.016f;game::tick();assert(!handoffToTargeting());nativeStart(false,true,armed);assert(!armed);
    // Genuine challenge outside lesson waits for and then uses a valid position.
    cbt::gtr::jinModeAt=++now;nativeStart(false,false,armed);assert(!armed);
    nativeStart(false,true,armed);assert(armed);
    nativeStart(false,true,armed);assert(!armed);
    resetRuntime();assert(!game::beforeCreate(manager,frozenValues).valid);
    auto outer=game::enterScript((uintptr_t)context,0x712080);assert(!outer&&game::beforeCreate(manager,frozenValues).valid);
    auto nested=game::enterScript((uintptr_t)context,0x712081);assert(nested==(uintptr_t)context&&!game::beforeCreate(manager,frozenValues).valid);
    game::leaveScript(nested);assert(game::beforeCreate(manager,frozenValues).valid);
    nested=game::enterScript(0xdeadbeef,0x712080);assert(!game::beforeCreate(manager,frozenValues).valid);game::leaveScript(nested);
    assert(!game::beforeCreate(manager+8,frozenValues).valid);assert(!game::beforeCreate(manager,nullptr).valid);game::leaveScript(outer);
    auto gen=createLesson();const auto beforeNode=a;const float beforeDt=nativeDt;const auto beforeHero=fp::hero;
    now+=100;assert(game::generation()==gen);++now;assert(!game::generation());game::tick();assert(game::generation()==gen);
    now+=100000;game::tick();assert(game::generation()==gen); // fresh publication, no arbitrary lesson duration
    assert(!std::memcmp(&a,&beforeNode,sizeof a)&&nativeDt==beforeDt&&fp::hero==beforeHero); // no native node/clock/actor writes
    nativeDt=.016f;game::tick();assert(!game::generation()&&nativeDt==.016f);
    nativeDt=0;game::tick();assert(game::generation()==gen);clockReadable=false;game::tick();assert(!game::generation());clockReadable=true;
    nativeDt=std::numeric_limits<float>::quiet_NaN();game::tick();assert(!game::generation());nativeDt=0;
    void(*blockers[])()={[](){g_flatRender=1;},[](){ui::worldMode=0;},[](){ui::pausedTick=1;},[](){ui::loadingTick=1;},
        [](){ui::camCut=1;},[](){g_gameCamView=1;},[](){vrin::cinematic=true;},[](){activity=true;},[](){hostLive=false;},
        [](){S=nullptr;},[](){shared.poseValid=0;},[](){fp::on=false;},[](){g_playFlat=true;},[](){tutorial_time_trace::mask=7;}};
    for(auto block:blockers){resetRuntime();createLesson();block();assert(!game::generation());game::tick();assert(!game::generation());}
    resetRuntime();gen=createLesson();ui::pausedTick=1;game::tick();ui::pausedTick=0;game::tick();assert(game::generation()==gen);
    head=(uintptr_t)&b;game::tick();assert(!game::generation());head=(uintptr_t)&a;game::tick();assert(game::generation()==gen);
    game::unlink(manager+8,(uintptr_t)&a);assert(game::generation()==gen);game::unlink(manager,(uintptr_t)&b);assert(game::generation()==gen);
    game::unlink(manager,(uintptr_t)&a);assert(!game::generation());game::tick();assert(!game::generation());
    resetRuntime();gen=createLesson();game::reset(manager+8);assert(game::generation()==gen);game::reset(manager);assert(!game::generation());
    for(int change=0;change<4;++change){resetRuntime();createLesson();
        if(change==0)fp::hero=(u8*)0x123500;if(change==1)++fp::rigEpoch;if(change==2)fp::rigKind=634;if(change==3)fp::rigKind=1200;
        assert(!game::generation());game::tick();fp::hero=(u8*)0x123400;fp::rigEpoch=8;fp::rigKind=655;game::tick();assert(!game::generation());}
    resetRuntime();outer=game::enterScript((uintptr_t)context,0x712080);auto before=game::beforeCreate(manager,frozenValues);head=(uintptr_t)&a;
    game::created(manager,before,2);assert(!game::watch.node);game::created(manager+8,before,1);assert(!game::watch.node);
    game::created(manager,before,1);game::leaveScript(outer);threadId=2;game::tick();assert(!game::generation());threadId=1;
    g_freezeNow=1;game::tick();assert(!game::generation());g_freezeNow=0;game::tick();assert(game::generation());
    resetRuntime();createLesson();a.values[3]=.5f;game::tick();assert(!game::generation());
    resetRuntime();createLesson();put(rows,0x80,uint32_t(2));game::tick();assert(!game::generation());
    resetRuntime();g_playFlat=true;game::enterScript((uintptr_t)context,0x712080);assert(!game::scriptContext&&!game::beforeCreate(manager,frozenValues).valid);
    puts("PASS actual prologue runtime: exact/nested creator, native token, zero-dt publication, UI/host/actor/rig boundaries, freshness, unlink/reset, no native time/node writes");
}
'''.replace('@MEMORY@', (root / 'tools/prologue_targeting_test.cpp').read_text().split('int main(){', 1)[0])
cpp = cpp.replace('@HANDOFF@', production[start:tick]).replace('@ENTRY@', production[entry:arm])
out = root / 'build/prologue-targeting-game-check'
out.mkdir(parents=True, exist_ok=True)
src, exe = out / 'actual.cpp', out / 'actual.exe'
src.write_text(cpp)
compiler = args.compiler / 'clang++.exe' if args.compiler.is_dir() else args.compiler
subprocess.run([str(compiler), '-std=c++17', '-O2', '-static', '-I', str(root / 'mod/src'), str(src), '-o', str(exe)], check=True)
result = subprocess.run([str(exe)], capture_output=True, text=True)
(out / 'result.txt').write_text(result.stdout + result.stderr)
print(result.stdout + result.stderr, end='')
raise SystemExit(result.returncode)
