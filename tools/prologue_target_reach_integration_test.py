"""Execute production lesson eligibility, blade admission, parry/offense and speed boundaries.

Only native memory/API boundaries are simulated. Extracted vrBlade fragments are
unmodified; the real lesson adapter and melee core execute in the fixture.
This does not establish native hit delivery or headset acceptance.
"""
from pathlib import Path
import argparse
import ast
import subprocess

root = Path(__file__).resolve().parents[1]
p = argparse.ArgumentParser(description=__doc__)
p.add_argument('--compiler', type=Path, required=True)
p.add_argument('--source', type=Path, default=root/'mod/src/gotvr.cpp')
p.add_argument('--output', type=Path, default=root/'build/prologue-target-reach-integration-check')
a = p.parse_args()
source = a.source.read_text()
blade = source[source.index('static int vrBlade('):]
prefix = blade[:blade.index('    u8 *hero = fp::heroPtr(); float hp3[3];')]
prefix = prefix.replace('static int vrBlade(', 'static int admission(', 1)+'    return 1;\n}\n'
geometry = blade[blade.index('    melee::V3 tip = melee::v3(tipW[0]'):blade.index('    int res = core.tooSlow')]
cap = blade[blade.index('        float hv9 = -1.0f;'):blade.index('        /* 0.19.51 (owner, v60:')]
assert geometry.index('if (pcMode == 3)') < geometry.index('if (pcMode != 3)') < geometry.index('prologue_target_reach::extend(')
assert 'core.step(now, gd, contactTip,' in geometry
# Independent data may be shared with the eligibility fixture; do not execute its
# Python runner/import side effects. Its C++ harness precedes its own main.
tree = ast.parse((root/'tools/prologue_targeting_game_test.py').read_text())
assignment = next(n for n in tree.body if isinstance(n, ast.Assign) and any(isinstance(t, ast.Name) and t.id == 'cpp' for t in n.targets))
runtime = assignment.value.func.value.value.split('int main(){', 1)[0]
memory = (root/'tools/prologue_targeting_test.cpp').read_text().split('int main(){', 1)[0]
runtime = runtime.replace('@MEMORY@', memory)

cpp = runtime+r'''
#include "melee.h"
#include "prologue_target_reach.h"
#include <cstdlib>
static void check(bool ok,const char*why){if(!ok){std::printf("FAIL %s\n",why);std::exit(1);}}
static bool close(float a,float b){return std::abs(a-b)<.001f;}
struct {float unitsPerM=100;}g_cfg;
struct {int n=2,swings=1;u64 heavyUntil=0,swingBeganAt=0;}intent;
static std::atomic<u64>g_lastSwingAt{1000};
static bool hitOn=true,strikeOk=true;
static melee::Core core;static melee::Cfg mcfg;
static void shieldNote(int,int){}
static void reachNote(int,const float*,const float*,const melee::Target&,const melee::Target*){}   // 23 Nov: the telegraph's reach measure (onSwing; not part of this check)
static bool shieldCapsule(int,const float*,const melee::Target&,melee::Target&){return false;}   // 23 Nov: the guarding enemy's shield shape needs a live enemy skeleton
static bool dodgeTouchDrop(u8*,u64){return false;}   // 23 Nov: the dodged attacker's no-touch time is exercised by flank_rule_test
static bool dodgeFlankOpen(u8*,u64){return false;}   // 22 Nov: the dodge-then-flank rule is exercised by flank_rule_test
static void unhitTake(melee::Core&,u64){}   // 22 Nov: swallowed contacts given back to the blade test are exercised by melee_unhit_test
static void crawlFinisherStep(){}   // 22 Nov: the crawler finisher's hold is exercised by crawl_finisher_test
static float parryHiltCm=30,parryTipCm=12,bladeCutCm=72,hitTipExtCm=35,ppReachCm=30,secPeak=0;
static std::atomic<u8*>ppAtt{nullptr};static std::atomic<u64>ppAt{0};static int ppOpenMs=1500;
static u64 bladeHistAt=0;static u64 qpcMs(){return now;}
static bool rdF3(u8*,float*out){out[0]=out[1]=out[2]=0;return true;}
struct History {melee::V3 guard,tip;unsigned n=0;void push(melee::V3 g,melee::V3 t,u64,melee::V3){guard=g;tip=t;++n;}}bladeHist;
static float assistGuard[3],assistTip[3];static unsigned assistCalls=0;
static void assist(const float*g,const float*t){std::memcpy(assistGuard,g,12);std::memcpy(assistTip,t,12);++assistCalls;}
static void guardAssistStep(const float*g,const float*t){assist(g,t);}
static void parryAssistStep(const float*g,const float*t){assist(g,t);}
static void outcomeZoneStep(const float*g,const float*t){assist(g,t);}
static float g_bA[3],g_bB[3];static u64 g_bAt=0;
static int pcMode=3;static u8*reg[1]={(u8*)0xbeef};
static float physicalSpeed=5;static bool motionValid=true;
static bool xtMotion(u64,float,float&net,float&path,float&avg){net=path=1;avg=physicalSpeed;return motionValid;}
static int clsOf(u8*){return 14;}
static bool enemyBlade(u8*,melee::V3&a,melee::V3&b){a=melee::v3(-10,300,100);b=melee::v3(10,300,100);return true;}
static float clashCm=10,clashAng=0,clashSpd=0,clashParrySpd=3,pcEnhCrossDeg=20;
static u8*clashAtt=nullptr;static u64 clashAt=0,clashSwing=0;static unsigned nClashes=0;static int clashMs=700;
namespace vrin {static void pulse(int,float,int){}}
static float hitHandMin=1.2f;static unsigned nHandDrops=0;
''' + prefix + r'''
static melee::V3 offense(const float*guardW,const float*tipW,int strikeKind=0){
    const bool heavy=strikeKind!=0;const u64 targetingLesson=game::generation();
    melee::Target tg[1];tg[0].id=1;tg[0].a=melee::v3(0,300,25);tg[0].b=melee::v3(0,300,170);tg[0].r=26;
    int idx[1]={0},nt=1;melee::V3 sv;float hp3[3]{};
''' + geometry + r'''
    check(core.hn>0&&close(core.ht[core.hn-1].x,contactTip.x)&&close(core.ht[core.hn-1].y,contactTip.y),"actual core.step consumes offensive tip");
    return contactTip;
}
static bool contactSpeed(float candidate,float physical,float &result){
    const u64 targetingLesson=game::generation();physicalSpeed=physical;
    melee::Hit h[1];h[0].speed=candidate;float guardW[3]{};int j=0;
    for(int k=0;k<1;++k){
''' + cap + r'''
        result=h[k].speed;return true;
    }
    return false;
}
static float guard[3]={0,0,100},tip[3]={0,100,100};
static int admit(int kind=0){float pos[3],speed;return admission(guard,tip,false,kind,pos,&speed);}
static void freshStroke(){intent.n=2;intent.swings=1;g_lastSwingAt=now;}
int main(){
    resetRuntime();hitOn=strikeOk=true;intent.n=intent.swings=0;g_lastSwingAt=0;
    core.hn=7;check(admit()==1&&core.hn==7,"ordinary adult light retains existing admission");
    const unsigned assist0=assistCalls;
    auto ordinary=offense(guard,tip);check(close(ordinary.y,135),"ordinary adult tip keeps only existing extension");
    check(assistCalls==assist0,"offense never invokes physical assists again");
    check(close(bladeHist.guard.y,-30)&&close(bladeHist.tip.y,112),"physical parry history uses original whole sword");
    check(!std::memcmp(assistGuard,guard,12)&&!std::memcmp(assistTip,tip,12),"all parry assists receive original geometry");
    // Exact native creation and fresh frozen publication, not task presence alone.
    head=(uintptr_t)&a;game::tick();check(!game::generation(),"retrospective frozen node cannot arm extra reach");
    check(close(offense(guard,tip).y,135),"unowned frozen clock keeps ordinary reach");
    resetRuntime();const auto generation=createLesson();freshStroke();core.hn=7;
    check(admit()==1&&core.hn==0,"entry clears prior physical-length sweep history");
    core.hn=7;check(admit()==1&&core.hn==7,"same generation does not reset each frame");
    core.reset();auto extended=offense(guard,tip);
    check(close(extended.y,828)&&close(extended.x,0)&&close(extended.z,100),"800cm offensive segment along actual direction (22 Nov)");
    check(close(g_bA[1],28)&&close(g_bB[1],135),"hybrid parry cache remains normal-length");
    check(!clashAtt&&nClashes==0,"enhanced physical cannot clash with distant weapon via offensive reach");
    pcMode=0;now+=20;game::tick();freshStroke();check(admit()==1,"second recognized stroke accepted");
    offense(guard,tip);check(!clashAtt&&nClashes==0,"legacy weapon-contact sweep also keeps physical length");
    check(close(bladeHist.tip.y,112)&&!std::memcmp(assistTip,tip,12),"extra reach never enters parry history/assist geometry");
    // Geometry alone must never manufacture an attack from animation/IK motion.
    for(int missing=0;missing<5;++missing){freshStroke();
        if(missing==0)intent.n=1;if(missing==1)intent.swings=0;if(missing==2)g_lastSwingAt=0;
        if(missing==3)g_lastSwingAt=now+1;if(missing==4)g_lastSwingAt=now-401;
        // 22 Nov: in the lesson the blade's own path is kept for the stroke about to be recognised (one fresh sample here: the
        // stale history is dropped as a hitch); no target is looked at or remembered and offense is still refused.
        core.hn=7;core.nt=3;check(admit()==0&&core.hn==1&&core.nt==0,"missing/stale/future real stroke refuses offense and keeps only the blade's path");
    }
    freshStroke();float value=0;check(contactSpeed(30,5,value)&&close(value,5),"extended geometric speed capped to physical motion");
    check(contactSpeed(3,5,value)&&close(value,3),"cap never increases a slower real contact");
    check(!contactSpeed(30,-1,value),"unknown physical speed refuses lesson hit");
    check(!contactSpeed(30,std::numeric_limits<float>::quiet_NaN(),value),"nonfinite physical speed refuses lesson hit");
    check(!contactSpeed(30,.5f,value),"slow hand still fails original minimum");
    motionValid=false;check(!contactSpeed(30,5,value),"failed raw-motion read refuses lesson hit");motionValid=true;
    // Unlink and replaced generation invalidate old extended sweep samples.
    game::unlink(manager,(uintptr_t)&a);core.hn=7;
    check(admit()==1&&core.hn==0&&!game::generation(),"exit resets extended sweep history");
    check(close(offense(guard,tip).y,135),"exit immediately restores ordinary reach");
    check(contactSpeed(30,5,value)&&close(value,30),"ordinary adult speed policy is unchanged");
    resetRuntime();createLesson();freshStroke();admit();core.hn=7;
    ++game::serial;game::tick();check(game::generation()!=generation,"new published generation");
    check(admit()==1&&core.hn==0,"replacement generation clears history");
    // Lifetime/pose/scene/rig invalidity cannot preserve lesson reach.
    void(*deny[])()={[](){now+=101;},[](){fp::rigKind=634;},[](){++fp::rigEpoch;},[](){g_playFlat=true;},
        [](){ui::pausedTick=1;},[](){ui::loadingTick=1;},[](){vrin::cinematic=true;},[](){hostLive=false;},[](){shared.poseValid=0;}};
    for(auto block:deny){resetRuntime();createLesson();freshStroke();admit();block();
        check(!game::generation(),"exact ownership/freshness gate rejects context");
        core.reset();check(close(offense(guard,tip).y,135),"rejected context never extends geometry");
    }
    resetRuntime();intent.n=intent.swings=0;fp::rigKind=634;check(admit()==0,"child real-stroke gate retained");
    fp::rigKind=655;check(admit(2)==0,"adult thrust real-stroke gate retained");
    puts("PASS actual vrBlade integration: exact native lesson generation, physical parry geometry, real stroke admission, physical speed cap, entry/exit/replacement sweep reset; ordinary adult and child gates preserved");
}
'''
a.output.mkdir(parents=True, exist_ok=True)
src, exe = a.output/'actual.cpp', a.output/'actual.exe'
src.write_text(cpp)
compiler = a.compiler/'clang++.exe' if a.compiler.is_dir() else a.compiler
subprocess.run([str(compiler), '-std=c++17', '-O2', '-static', '-I', str(root/'mod/src'), str(src), '-o', str(exe)], check=True)
result = subprocess.run([str(exe)], capture_output=True, text=True)
(a.output/'result.txt').write_text(result.stdout+result.stderr)
print(result.stdout+result.stderr, end='')
raise SystemExit(result.returncode)
