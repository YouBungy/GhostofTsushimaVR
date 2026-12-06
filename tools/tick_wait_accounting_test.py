"""Verify production LONG TICK attribution survives periodic counter collection."""
import argparse
from pathlib import Path
import subprocess

root = Path(__file__).resolve().parents[1]
ap = argparse.ArgumentParser(description=__doc__)
ap.add_argument('--compiler', type=Path, required=True)
ap.add_argument('--source', type=Path, default=root/'mod/src/gotvr.cpp')
args = ap.parse_args()
source = args.source.read_text()
begin = source.index('static void hGameTick() {')
end = source.index('// All rendering modes enter the same native tick.', begin)
production = source[begin:end]
note_begin = source.index('static void note(u64 ra, u64 us)')
note_end = source.index('static inline bool want()', note_begin)
note = source[note_begin:note_end]
prelude = r'''
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdarg>
#include <cstdlib>
#include <cstring>
#include <thread>
using u64=uint64_t;using u32=uint32_t;
static u64 now=100000000;
static u32 frame=1;static unsigned char *g_base=(unsigned char*)&frame;
static constexpr u64 RVA_FRAMECTR=0;static int g_pairPhase=0;
static u64 GetTickCount64(){return now/1000;}
static char report[2048];
static void logf(const char *format,...){va_list a;va_start(a,format);vsnprintf(report,sizeof report,format,a);va_end(a);}
namespace afwt {
static u64 outUs=0,outMax=0,nOut=0,tEntry=0,tGameEnd=0,hookUs=0,nHook=0,postUs=0;
static u64 us(){return now;}static void mx(u64 &a,u64 b){if(b>a)a=b;}
}
namespace twait {
static thread_local u64 tickUs=0,peakWaitUs=0,peakCaller=0;
static std::atomic<u64> lastSubmitted{21},lastObservedDone{20};
struct Slot {std::atomic<u64> ra{0},us{0},n{0};};static Slot slot[24];
static std::atomic<u64> totUs{0},totN{0},lostUs{0};
'''
prelude += note + r'''
}
namespace fgpace {
static std::atomic<u64> blUs{0},tkUs{0},cadenceUs{0};
static thread_local u64 blTickUs=0,tkTickUs=0;
}
// The real reporters independently exchange these totals. Calling them here
// reproduces the same interleaving while the production hGameTick is running.
static bool collect=false;
static void hGameTickBody(){
    twait::note(1,40000);fgpace::blUs+=18000;fgpace::blTickUs+=18000;
    fgpace::tkUs+=4000;fgpace::tkTickUs+=4000;fgpace::cadenceUs+=8000;
    if(collect){std::thread reporter([]{
        twait::totUs.exchange(0);fgpace::blUs.exchange(0);fgpace::tkUs.exchange(0);
        // A different thread must not contribute to this game's tick.
        twait::note(2,1000);
    });reporter.join();}
    now+=95000;afwt::tGameEnd=now;now+=5000;
}
'''
tests = r'''
static void check(bool ok,const char*why){if(!ok){std::fprintf(stderr,"FAIL %s\n%s\n",why,report);std::exit(1);}}
int main(){
    // Prior periodic totals are deliberately greater than this frame's totals:
    // subtracting after an exchange used to hide the waits completely.
    twait::totUs=900000;fgpace::blUs=900000;fgpace::tkUs=900000;
    hGameTick();
    check(std::strstr(report,"blocked in waits 70.0")!=nullptr,"normal attribution");
    check(std::strstr(report,"after it 5.0")!=nullptr,"native/post boundary");
    now+=11000000;collect=true;hGameTick();
    check(std::strstr(report,"blocked in waits 70.0")!=nullptr,"reporter reset cannot erase frame waits");
    check(std::strstr(report,"backlog 18.0, OFXR signal 4.0, inside the game's tick 40.0")!=nullptr,"individual waits survive collection and foreign thread");
    check(std::strstr(report,"OFXR cadence 8.0")!=nullptr,"cadence counted once");
    check(twait::tickUs==80000,"native wait accumulator records actual note calls only on this thread");
    check(std::strstr(report,"eye submits 21 to 21 last observed completed 20")!=nullptr,"last recorded submission without a new GPU query");
    std::puts("tick wait accounting: PASS (actual production tick/note; concurrent periodic reset)");
}
'''
out = root/'build/tick-wait-accounting-check'
out.mkdir(parents=True, exist_ok=True)
cpp, exe = out/'tick_wait_accounting.cpp', out/'tick_wait_accounting.exe'
cpp.write_text(prelude + production + tests)
subprocess.run([str(args.compiler/'clang++.exe'),'-std=c++17','-static','-O2',str(cpp),'-o',str(exe)],check=True)
subprocess.run([str(exe)],check=True)
