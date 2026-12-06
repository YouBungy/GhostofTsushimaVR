"""Drive the real assassination offer reader and the game's X/Y pad output at the recorded times."""
import argparse
import subprocess
from pathlib import Path

root = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument("--compiler", type=Path, required=True)
parser.add_argument("--output", type=Path, required=True)
args = parser.parse_args()
args.output.mkdir(parents=True, exist_ok=True)
header = (root / "mod/src/vrinput.h").read_text()


def section(start, stop):
    first = header.index(start)
    return header[first:header.index(stop, first)]


cpp = r'''
#include <windows.h>
#include <atomic>
#include <cassert>
#include <cstdio>
using u64=unsigned long long;using u32=unsigned;
static u64 clockNow=1;
#define GetTickCount64() clockNow
static void logf(const char*,...){}
'''
cpp += section("static std::atomic<u64> lSecAt", "// 0.22.120 an input")
cpp += r'''
enum {GV_BTN_PRIMARY=1,GV_BTN_SECONDARY=2,XB_X=0x4000,XB_Y=0x8000,C_LPRIMARY=0,C_LSECONDARY=1,
      OX_WHEEL=1,OX_HUD=2,OX_RECENTER=4,OX_ANIM=8,OX_ANIMS=16};
struct Pad{unsigned wButtons=0;};struct Map{unsigned m;};
static struct{Map out[2]{{0},{XB_X}},menuLSecondary{XB_Y};}cfg;
static void apply(unsigned mask,Pad&g){g.wButtons|=mask;}
static bool stanceY(){return false;} static bool stSwHeld=false,promptXHeld=false,promptYHeld=false,mode7=false;
static std::atomic<int> bowHeld{};static std::atomic<u64> nPromptXY{},nYQuiet{};
static unsigned buttons=0;static bool btn(int,unsigned bit){return (buttons&bit)!=0;}
static bool useAnimNow(bool flat){return mode7 && !flat;}
static int animations=0;static void animHold(int){++animations;}
static unsigned build(bool ctxFlat=false,bool quietLeftSecondary=true) {
    bool lsecAssn=false,consumedAssnY=false;Pad g;
    {
'''
cpp += section("        const bool xNow = btn(0, GV_BTN_PRIMARY); static bool xW",
               " if (btn(0, GV_BTN_MENU)) apply(cfg.out[C_LMENU].m, g);")
cpp += r'''
    return g.wButtons;
}
int main(){
    constexpr u64 victim=0x1000,second=0x2000,third=0x3000;
    clockNow=80962812;publishAssnOffers(victim,0,0,clockNow+300,0);
    buttons=GV_BTN_PRIMARY;assert(build()==XB_X && assnPressTarget==victim && animations==1);
    buttons=0;++clockNow;assert(build()==0);
    clockNow=80963578;chainUntil=chainAfterKill(clockNow,lSecAt,3500);assert(chainUntil>clockNow);
    clockNow=80966343;publishAssnOffers(0,0,0,0,0);buttons=GV_BTN_SECONDARY;
    assert(build(false,false)==0 && animations==1 && !assnChainPressAt.load());
    clockNow+=1500;assert(build(false,false)==0 && animations==1); // cannot leak a held Y after the timer expires
    buttons=0;build();
    clockNow+=5000;buttons=GV_BTN_SECONDARY;mode7=true;assert(build()==XB_Y);
    buttons=0;build();mode7=false;buttons=GV_BTN_SECONDARY;assert(build(true)==XB_Y);buttons=0;build();
    clockNow+=20;beginAssn(victim,clockNow,false);const u64 first=clockNow;
    ++clockNow;publishAssnOffers(victim,victim,first,clockNow+500,clockNow+500);
    buttons=GV_BTN_SECONDARY;assert(build(false,false)==0);buttons=0;build();
    publishAssnOffers(second,second,first-1,clockNow+500,clockNow+500);
    buttons=GV_BTN_SECONDARY;assert(build()==0);buttons=0;build();
    ++clockNow;publishAssnOffers(second,second,first,clockNow+500,clockNow+500);
    buttons=GV_BTN_SECONDARY;assert(build()==XB_Y && assnChosenTarget==second && animations==2);
    ++clockNow;assert(build()==XB_Y);publishAssnOffers(0,0,0,0,0);assert(build(false,false)==0);
    buttons=0;build();++clockNow;buttons=GV_BTN_SECONDARY;assert(build()==0);
    buttons=0;build();publishAssnOffers(third,third,assnPressAt,clockNow,clockNow);
    buttons=GV_BTN_SECONDARY;assert(build()==0);buttons=0;build();
    publishAssnOffers(third,third,assnPressAt,clockNow+500,clockNow+500);
    ++clockNow;buttons=GV_BTN_SECONDARY;assert(build()==XB_Y && assnChosenTarget==third);
    buttons=0;build();
    // Alternate binding: hold Square only while that target is still visible. A double tap may wait for a real second target.
    assnX=0;clockNow+=6000;publishAssnOffers(victim,0,0,clockNow+300,0);
    buttons=GV_BTN_SECONDARY;assert(build()==XB_X);++clockNow;assert(build()==XB_X);
    buttons=0;build();clockNow+=130;publishAssnOffers(0,0,0,0,0);
    buttons=GV_BTN_SECONDARY;assert(build(false,false)==0);
    buttons=0;++clockNow;assert(build()==0);
    clockNow+=60;publishAssnOffers(second,second,assnPressAt,clockNow+300,clockNow+300);
    assert(build()==XB_Y && assnChosenTarget==second);++clockNow;assert(build()==XB_Y);
    publishAssnOffers(0,0,0,0,0);++clockNow;assert(build()==0);
    puts("PASS actual X/Y output, timer-only Y at recorded kill+2765ms, held releases, wrong/expired targets, second/third victim, alternate double tap, world use and menu");
}
'''
test = args.output / "assassination-offer.cpp"
exe = args.output / "assassination-offer.exe"
test.write_text(cpp)
subprocess.run([str(args.compiler / "clang++.exe"), "-std=c++17", "-O2", "-static", str(test), "-o", str(exe)], check=True)
subprocess.run([str(exe)], check=True)
