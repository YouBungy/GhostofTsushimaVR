"""Exercise both retail duel getters and the VR pouch input/cancellation code offline."""
from pathlib import Path
import argparse
import subprocess
import tempfile

parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--compiler", type=Path, required=True)
args = parser.parse_args()
root = Path(__file__).resolve().parents[1]
src = root / "mod/src"
vr = (src / "vrinput.h").read_text(encoding="utf-8")


game = (src / "gotvr.cpp").read_text(encoding="utf-8")
consume = game.index("const u64 dq = vrin::thrDSeq.load();")
consume_tick = game[consume:game.index("int n = 0; u8 *def", consume)]
def between(start, stop):
    i = vr.index(start)
    return vr[i:vr.index(stop, i)]


driver = r"""
#include <atomic>
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#include <cassert>
#include <vector>
#include <algorithm>
#include "throw.h"
#include "movement_policy.h"
#include "duel_pouch.h"
using u64 = uint64_t;
using u32 = uint32_t;
static constexpr u32 XB_RB=512, XB_LEFT=4, OX_RT=1u<<17;
struct Fixture {LONG item=18;float clock[80]{};} image;
static LONG &selected=image.item;
constexpr unsigned RVA_CLOCK=4;
static auto *scales=image.clock+0x84/4;
static std::atomic<int> headYawOk{1},gameYawOk{1};
static std::atomic<float> headYawNow{0},gameYaw{0};
static float direction[3]={0,0,-1};
static int baseX=0,baseY=0;
static bool lookAtNow=false;
static struct{bool open=false;} wheel;
static short axis(float value){return short(std::clamp(value,-1.f,1.f)*32767);}

static unsigned char *g_base=reinterpret_cast<unsigned char*>(&image);
static u64 wall=10000;
static std::atomic<u64> frozenSceneAt{0}, thrDAt{}, thrDSeq{},nThrTakes{},nThrSelect{};
static std::atomic<int> thrDirectMode{1},thrDirectReady{1},thrDHand{-1};
static u64 gwQfRestoreAt=0;static int gwQfPrev=-1,gwQfMine=-1;
#undef GV_RVA
#define GV_RVA(rva) 0
#define GetTickCount64() wall
static void logf(const char*, ...) {}

static thr::Sys thrSys;
static std::atomic<int> thrHeld[2]{}, gwHeldKind{}, gwArcUp{}, gwFreezeView{}, thrAllowed{1}, bowHeld{};
static std::atomic<u64> nThrCancel{}, thrHudUntil{}, thrRbReq{}, thrKAt{}, thrKSeq{};
struct { volatile LONG seq; int n, snapped; } gwArc{};
static constexpr int GW_N=7;
static std::atomic<u64> gwAt{};
static u64 gwSelBusy, gwL2Until;
static int gwSelPend;
static bool gwThrowSel;
""" + between("struct GwRelease {", "static void rememberThrow(") + between(
    "struct ThrPress {", "\n"
) + "\n" + between("static void thrPress(", "\n") + "\n" + between(
    "static u32 thrMask(", "static int thrSelected()"
) + r"""
""" + between("static int thrSelected()", "\n") + "\n" + between(
    "static u64 lessonKunaiUntil=", "static float lastGameYaw"
) + r"""
namespace vrin {using ::thrDSeq;using ::kunaiClockStopped;}
static u64 dSeq0=0, launched=0;
static void directTick(){
    // This fixture only replaces the duel getter (its actual memory layouts
    // are exercised below) and the expensive game launch function.
    """ + consume_tick.replace("duel_pouch::active(g_base)","false") + r"""
    ++launched;
}
static void takeKunai(u64 now){
    struct {int took=thr::KUNAI;} to;
    """ + between("if (to.took == thr::KUNAI)", "if (to.cancelled)") + r"""
}
static void release(u64 now,bool pouchDuel=false,int stock=1){
    thr::Out to;to.hand=1;to.kind=thr::KUNAI;to.threw=true;
    std::memcpy(to.dir,direction,sizeof direction);
    thrSys.h[1].held=thr::NONE;
    const bool heldDuringLesson=trackLessonKunai(to);
    struct {bool allowed=true;int kunai;float headQ[4]={0,0,0,1};} ti;ti.kunai=stock;
    """ + between("const bool frozenThrow = frozenKunaiScene()", 'logf("THROW: kunai thrown at') + r"""
}
struct Pad {unsigned wButtons=0,bRightTrigger=0;int sThumbLX=baseX,sThumbLY=baseY;};
static Pad readPad(u64 now,bool pouchDuel=false,bool ctxFlat=false,bool stTutR2=false){
    bool thrOn=true,hv=true;Pad g;
    """ + between("if (lessonKunaiPress(now,", "if (challengePulse &&") + r"""
    return g;
}
static void restore(u64 now){
    { """ + between("if (gwQfRestoreAt && now >= gwQfRestoreAt)", "\n") + r"""
}
static void fallback(bool pouchDuel, u64 now) {
""" + between("{ const u64 rq = thrRbReq.exchange(0)", "const u32 tm = thrMask(now)") + r"""
}
static void check(duel_pouch::Binding b, const unsigned char (&bytes)[8]){
    std::vector<uint8_t> img(b.slot+8);
    std::memcpy(img.data()+b.getter,bytes,8);
    auto active=[&]{return duel_pouch::active(img.data(),b);};
    assert(!active());
    img[b.slot+5]=1;
    assert(active());
    for(unsigned i=0;i<8;i++){
        img[b.getter+i]^=1;
        assert(!active());
        img[b.getter+i]^=1;
    }
    for(int hd=0;hd<2;hd++)for(int back=0;back<2;back++){
        thr::Rig r;
        r.at(hd,back?r.pouch:r.hip);
        auto poll=[&](float grip) {
            const bool pouchDuel=active(), ctxFlat=false, hv=true;
            auto &ti=r.in;
            """ + between("ti.allowed = !pouchDuel", "ti.handFree[1]") + r"""
            ti.grip[hd]=grip;
            r.tick();
        };
        poll(0);poll(1);
        assert(!r.o.pulse[hd]&&!r.o.took&&!r.S.h[hd].held);
        img[b.slot+5]=0;poll(1);
        assert(!r.o.took&&!r.S.h[hd].held);
        poll(0);poll(1);
        assert(r.o.took==(back?thr::GADGET:thr::KUNAI));
        thrSys=r.S;thrHeld[hd]=r.S.h[hd].held;gwHeldKind=3;gwArcUp=1;gwArc.n=8;
        gwSelPend=2;gwSelBusy=gwL2Until=5000;gwThrowSel=true;
        gwAt=960;gwPending[0].at=940;gwPending[1].at=960;
        thrHudUntil=5600;gwFreezeView=1;
        thrRbReq=900;thrRbPendAt=850;thrRbPendUntil=1700;
        thrPress(1,950,200);thrPress(2,1600,200);
        img[b.slot+5]=1;
        cancelDuelThrows();fallback(active(),1000);
        assert(!thrHeld[hd]&&!thrSys.h[hd].held&&!gwHeldKind&&!gwArcUp&&!gwArc.n);
        assert(thrSys.h[hd].gripWas&&!gwThrowSel&&!gwSelPend&&!gwL2Until&&!gwSelBusy);
        assert(!thrHudUntil&&!gwFreezeView&&!thrRbReq&&!thrRbPendAt&&!thrRbPendUntil);
        assert(!gwAt&&!gwPending[0].at&&!gwPending[1].at);
        assert(!thrMask(1000)&&!thrMask(1650)&&!thrKSeq);
        fallback(false,1100);
        assert(!thrMask(1100)&&!thrKSeq);
    }
}
int main(){
    assert(!duel_pouch::active(nullptr));
    check(duel_pouch::june,{0x48,0x8b,0x05,0x79,0xb5,0xb3,0x02,0xc3});
    check(duel_pouch::november,{0x48,0x8b,0x05,0x09,0xfe,0xb4,0x02,0xc3});
    thrRbReq=1150;fallback(false,1200);
    assert(thrKSeq==1&&thrMask(1200)==XB_RB);
    // Dec 6: ready direct backend, one forced kunai, game slot not on 18.
    // Reproduce both routes and the case of a freeze after a normal pickup.
    scales[7]=scales[9]=1;scales[22]=0;
    for(int direct:{0,1})for(int original:{-1,0,18,19,20,21}){
        cancelDuelThrows();selected=original;thrDirectMode=direct;frozenSceneAt=wall;
        gwQfRestoreAt=0;lessonKunaiUntil=0;takeKunai(2000);
        assert(!thrMask(2000)&&!thrMask(2450)&&!nThrSelect);
        thrRbReq=1950;thrRbPendAt=1950;thrRbPendUntil=2950;
        release(2050);fallback(false,2050);
        assert(selected==18&&!thrDSeq&&!thrKAt&&thrKSeq==1&&!thrRbPendAt&&!thrRbReq);
        assert(readPad(2050).wButtons==XB_RB&&readPad(2169).wButtons==XB_RB);
        assert(!readPad(2050,false,false,true).bRightTrigger);
        assert(!readPad(2170).wButtons&&!thrMask(2170));
        restore(3550);assert(selected==(original>0?original:18));
        assert(readPad(3560,false,false,true).bRightTrigger==255);
    }
    selected=20;frozenSceneAt=0;scales[22]=1;thrDirectMode=0;takeKunai(4000);
    assert((thrMask(4450)&(OX_RT|XB_LEFT))==(OX_RT|XB_LEFT));
    thrPress(2,4010,600);frozenSceneAt=wall;scales[22]=0;release(4050);
    assert(thrMask(4450)==2&&readPad(4050).wButtons==XB_RB);
    selected=19;assert(!readPad(4080).wButtons);restore(5600);assert(selected==19);
    for(int which=0;which<4;++which){
        selected=19;lessonKunaiUntil=0;frozenSceneAt=wall;release(6000);
        if(which==0)scales[22]=1;if(which==1)scales[7]=0;
        assert(!readPad(6020,which==2,which==3).wButtons);
        frozenSceneAt=wall;scales[22]=0;scales[7]=1;assert(!readPad(6030).wButtons);
    }
    selected=19;release(7000,true);release(7000,false,0);assert(!readPad(7000).wButtons&&selected==19);
    // Aiming follows the player's release in room space, and turns into
    // the game camera frame. Physical stick input always wins.
    selected=18;headYawNow=90;release(7100);
    Pad aim=readPad(7100);assert(aim.sThumbLX<-32760&&std::abs(aim.sThumbLY)<2&&aim.wButtons==XB_RB);
    baseX=1000;baseY=-24000;aim=readPad(7110);assert(aim.sThumbLX==baseX&&aim.sThumbLY==baseY);
    baseX=baseY=0;headYawNow=0;frozenSceneAt=0;
    assert(!readPad(7120).sThumbLX&&!readPad(7120).sThumbLY);
    scales[22]=1;aim=readPad(7130);assert(!aim.wButtons&&!aim.sThumbLX&&!aim.sThumbLY);
    // 17:23:19: held during the lesson, menu cancels the freeze, release
    // before the script restarts. No direct spend, no buffered RB on resume.
    thrDirectMode=1;scales[22]=0;thrSys.h[1].held=thr::KUNAI;trackLessonKunai({});
    assert(lessonKunaiHands==2);scales[7]=0;scales[22]=1;trackLessonKunai({});
    scales[7]=1;release(7200);assert(!thrDSeq&&!readPad(7200).wButtons&&!lessonKunaiHands);
    scales[22]=0;frozenSceneAt=wall;assert(!readPad(7210).wButtons);
    direction[0]=1;direction[2]=0;release(7220);aim=readPad(7220);
    assert(!thrDSeq&&aim.wButtons==XB_RB&&aim.sThumbLX==32767&&aim.sThumbLY==0);
    scales[9]=0;aim=readPad(7240);assert(!aim.wButtons&&!aim.sThumbLX&&!aim.sThumbLY);
    scales[9]=1;scales[22]=1;selected=19;
    frozenSceneAt=wall-300;thrDirectMode=1;release(7500);assert(thrDSeq==1&&thrDHand==1&&selected==19);
    // A physical release happened before the freeze and its direct game
    // tick arrived after. Never spend the stock during or after the prompt.
    scales[22]=0;directTick();assert(dSeq0==1&&!launched);
    scales[22]=1;directTick();assert(!launched);
    frozenSceneAt=0;release(7600);directTick();directTick();assert(launched==1&&dSeq0==2);
    // A generic zero-delta frame must not cancel a normal pending fallback.
    selected=18;thrRbReq=7700;fallback(false,7710);assert(thrMask(7710)==XB_RB&&thrKSeq==2);
    // A delayed direct fallback and wheel retry both overlap a new prompt.
    scales[22]=0;thrRbReq=7850;thrRbPendAt=7840;thrRbPendUntil=8840;
    fallback(false,7870);assert(!thrRbPendAt&&!thrRbPendUntil&&!thrRbReq&&!thrMask(7870)&&thrKSeq==2);
    scales[22]=1;fallback(false,7900);assert(!thrMask(7900)&&thrKSeq==2);
    scales[22]=0;image.clock[2]=.012f;release(7920);directTick();assert(launched==2);
    image.clock[2]=0;scales[22]=1;
    frozenSceneAt=0;thrDirectMode=0;selected=18;release(8000);assert(thrKSeq==3&&thrMask(8000)==XB_RB);
}
"""
with tempfile.TemporaryDirectory(prefix="duel-pouch-") as tmp:
    cpp = Path(tmp) / "duel.cpp"
    exe = Path(tmp) / "duel.exe"
    cpp.write_text(driver, encoding="utf-8")
    subprocess.run([args.compiler, "-std=c++17", "-O2", "-static", "-I", src, cpp, "-o", exe], check=True)
    subprocess.run([exe], check=True)
print("PASS: June and November getters, both hands and pouches, hold across exit, queued release, forced kunai aim, pause/retry and normal quick-fire")
