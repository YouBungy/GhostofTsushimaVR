"""Exercise the actual native queue/ticket wait functions with a deterministic clock.

No game, OpenXR session, INI or GPU resources are opened. The scheduler controls
host acknowledgments, pose publication and loss of the host/flat transition.
"""
import argparse
from pathlib import Path
import subprocess

root = Path(__file__).resolve().parents[1]
ap = argparse.ArgumentParser(description=__doc__)
ap.add_argument('--compiler', type=Path, required=True)
ap.add_argument('--policy', type=Path, help='Optional older render_policy.h for negative reproduction')
ap.add_argument('--output', type=Path, help='Override build-only test output directory')
args = ap.parse_args()
source = (root / 'mod/src/gotvr.cpp').read_text()
queue = source[source.index('namespace nativeFgQueue {'):source.index('#ifdef GOTVR_ISOLATED_VR_TEST', source.index('namespace nativeFgQueue {'))]
pace = source[source.index('static render_policy::NativePairClock g_nativePairClock;'):source.index('static void hGameTick() {')]
step = source[source.index('static int afwPaceStep('):source.index('// 0.22.58 (review 2.2:')]
prelude = r'''
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include "render_policy.h"
using u64=uint64_t; using u32=uint32_t; using LONG=int32_t;
struct LARGE_INTEGER { int64_t QuadPart; };
static u64 now=0, start=0, ackAt=~u64(0), poseAt=~u64(0), lostAt=~u64(0), flatAt=~u64(0);
static unsigned sleeps=0;
struct Shared { LONG nativeFgPace=1, poseSeq=2; u32 poseValid=1; int64_t nativeFgAccepted=(int64_t(1)<<32)|100; u32 displayRefreshMilliHz=72000; } shared;
static Shared *S=&shared;
static LONG g_nativeFgTicket=2; static bool g_nativeFgStalled=false;
static std::atomic<bool> g_flatRender{false};
static bool hostFresh(){ return now<lostAt; }
static void QueryPerformanceCounter(LARGE_INTEGER *p){p->QuadPart=now;}
static void QueryPerformanceFrequency(LARGE_INTEGER *p){p->QuadPart=1000000;}
static int64_t InterlockedCompareExchange64(int64_t *p,int64_t,int64_t){return *p;}
static void logf(const char*,...){}
static int nativeFgWaitMs(){return 20;}
namespace afwt { static u64 us(){return now;} }
namespace fgpace { static std::atomic<u64> blWaits{0},blUs{0},blTimeouts{0},tkWaits{0},tkUs{0},tkTimeouts{0},tkFree{0},ticks{0},bothWaited{0}; static bool blThisTick=false; }
namespace fgpace { static thread_local u64 blTickUs=0,tkTickUs=0; }
static bool afwTicketReady(LONG t,LONG last){return !(t&1) && t!=last;}
static void Sleep(unsigned ms){
    ++sleeps; now+=1000*ms;
    if(now>=ackAt)S->nativeFgAccepted=(int64_t(1)<<32)|104;
    if(now>=poseAt)S->poseSeq=4;
    if(now>=flatAt)g_flatRender=true;
}
'''
tests = r'''
static void check(bool ok,const char*why){if(!ok){std::fprintf(stderr,"FAIL %s: elapsed=%llu sleeps=%u\n",why,(unsigned long long)(now-start),sleeps);std::exit(1);}}
static void reset(u64 epoch){
    now=start=epoch;sleeps=0;ackAt=poseAt=lostAt=flatAt=~u64(0);
    shared={};shared.nativeFgPace=1;shared.poseSeq=2;shared.poseValid=1;
    shared.nativeFgAccepted=(int64_t(1)<<32)|100;
    g_nativeFgTicket=2;g_nativeFgStalled=false;g_flatRender=false;
    g_nativePairClock.reset();shared.displayRefreshMilliHz=72000;
    nativeFgQueue::produced=(u64(1)<<32)|104;
}
static void pair(){const render_policy::NativeWaitBudget b(afwt::us(),nativeFgWaitMs());nativeFgCadence(b);nativeFgQueue::waitBacklog(b);nativeFgPace(b);g_nativePairClock.started(afwt::us());}
int main(){
    reset(123);ackAt=start+15000;poseAt=start+45000;pair();
    check(now-start==20000,"queue consumes 15ms, ticket gets only remaining 5ms");
    check(fgpace::blTickUs==15000 && fgpace::tkTickUs==5000,"production waits record per-tick time");
    fgpace::blUs.exchange(0);fgpace::tkUs.exchange(0);
    check(fgpace::blTickUs==15000 && fgpace::tkTickUs==5000,"periodic reporting cannot consume tick accounting");
    check(g_nativeFgStalled,"timeout retains stall bypass");
    auto before=now;nativeFgPace(render_policy::NativeWaitBudget(now,20));check(now==before,"unchanged stalled ticket does not wait again");
    S->poseSeq=4;nativeFgPace(render_policy::NativeWaitBudget(now,20));check(g_nativeFgTicket==4&&!g_nativeFgStalled,"new pose resumes pacing");
    reset(100123);poseAt=start+7000;ackAt=start+12000;pair();
    check(now-start==12000&&g_nativeFgTicket==4,"pose published while queue waits is consumed without another sleep");
    reset(200123);ackAt=start+5000;poseAt=start+19000;pair();check(now-start==19000,"both ready within one allowance");
    reset(300123);shared.nativeFgAccepted=(int64_t(1)<<32)|104;pair();check(now-start==20000,"empty queue retains full ticket allowance");
    reset(400123);shared.nativeFgAccepted=(int64_t(1)<<32)|104;shared.poseValid=0;pair();check(sleeps==0,"tracking loss cannot wait for a ticket");
    reset(500123);lostAt=start+6000;pair();check(now-start==6000,"host loss releases both waits");
    reset(600123);pair();check(now-start==20000,"fully stalled queue cannot start a second timeout");
    // A timeout must not authorize an unlimited burst into the same full queue.
    // The rejected owner run repeatedly overwrote unconsumed pairs after this bypass.
    for(int i=0;i<4;i++){
        const auto before=now;pair();
        check(now-before==20000,"still-full live queue retains bounded backpressure after a timeout");
    }
    ackAt=now+5000;poseAt=now+5000;const auto beforeRecovery=now;pair();
    check(now-beforeRecovery==5000,"acknowledgment recovers immediately without a second wait");
    reset(700123);flatAt=start+6000;pair();
    check(now-start==6000,"menu transition abandons native pacing immediately");
    // A priming/fallback request arrives after one panel period, but native 2x
    // frames still need two periods. Exercise the production wait, not a mock.
    for(unsigned hz : {72000u,90000u,120000u}) {
        reset(800123);shared.nativeFgPace=2;shared.displayRefreshMilliHz=hz;
        shared.nativeFgAccepted=(int64_t(1)<<32)|104;shared.poseSeq=4;pair();
        const u64 first=now, period=(2000000000ull+hz-1)/hz;
        now+=period/2;shared.poseSeq=6;const auto entry=now;pair();
        check(now-first>=period && now-first<period+1000,"fallback ticket cannot double native 2x cadence");
        check(now-entry<=20000,"cadence shares existing bounded budget");
        // Slow native work never creates a catch-up burst or another wait.
        now+=100000;shared.poseSeq=8;const auto slow=now;pair();check(now==slow,"late frame starts immediately");
        now+=period/2;shared.poseSeq=10;pair();check(now-slow>=period,"clock rebases after late frame");
    }
    reset(900123);shared.nativeFgPace=2;g_nativePairClock.early(now,2,72000);g_nativePairClock.started(now);
    pair();check(now-start==20000,"cadence and stalled backlog/ticket still share ONE 20ms budget");
    reset(1000123);shared.nativeFgPace=2;g_nativePairClock.early(now,2,72000);g_nativePairClock.started(now);
    flatAt=now+5000;pair();check(now-start==5000,"menu can interrupt cadence wait");
    // Exercise the actual cadence loop over 600 pairs. Millisecond timer wake
    // rounding may delay an individual start, but must not accumulate into a
    // lower long-term production rate. Native work remains below the period;
    // the queue is free and a fresh pose is available for every pair.
    bool cadenceHealthy=true;
    for(unsigned hz : {72000u,90000u,120000u}) {
        reset(2000123);shared.nativeFgPace=2;shared.displayRefreshMilliHz=hz;
        shared.nativeFgAccepted=(int64_t(1)<<32)|104;shared.poseSeq=4;pair();
        const u64 first=now, period=(2000000000ull+hz-1)/hz;
        u64 previous=now,minInterval=~u64(0),maxInterval=0;
        for(unsigned i=0;i<600;++i){
            now+=period/2+(i%5)*137;shared.poseSeq+=2;pair();
            const u64 interval=now-previous;previous=now;
            if(interval<minInterval)minInterval=interval;
            if(interval>maxInterval)maxInterval=interval;
            check(interval>=period-1000,"rounding carry cannot create a catch-up burst");
        }
        const u64 drift=now-first-600*period;
        std::printf("cadence %u mHz: 600 pairs, drift %llu us, interval %llu..%llu us\n",hz,
            (unsigned long long)drift,(unsigned long long)minInterval,(unsigned long long)maxInterval);
        cadenceHealthy=cadenceHealthy && drift<=1000;
        // Meaningful overrun is not scheduler rounding: start a new cadence.
        for(u64 delay : {period+1001,3*period,100000ull}) {
            now+=delay;shared.poseSeq+=2;const u64 late=now;pair();
            check(now==late,"meaningfully late work starts without another wait");
            now+=period/2;shared.poseSeq+=2;pair();
            check(now-late>=period,"meaningful stalls cannot earn catch-up credit");
        }
    }
    check(cadenceHealthy,"timer rounding cannot accumulate pair starvation");
    for(unsigned hz : {72000u,90000u,120000u}) {
        const u64 period=(2000000000ull+hz-1)/hz;
        render_policy::NativePairClock boundary;
        const u64 anchor=now;
        boundary.early(anchor,2,hz);boundary.started(anchor);
        boundary.started(anchor+period+1000);
        check(boundary.lastStartUs==anchor+period,"at most 1ms rounding may preserve phase");
        boundary.started(anchor+2*period+1001);
        check(boundary.lastStartUs==anchor+2*period+1001,"over 1ms lateness restarts phase");
        boundary.started(anchor+2*period+2000);
        check(boundary.lastStartUs==anchor+2*period+2000,"early bounded release never retains a future deadline");
    }
    std::puts("native wait scheduler: PASS (actual game waits; shared deadline, repeated stalls, recovery, menu)");
}
'''
out = args.output or root / 'build/native-wait-check'
out.mkdir(parents=True, exist_ok=True)
# Always refresh the copied header, including after a negative reproduction in
# the same directory; quoted includes must never pick a stale earlier policy.
(out / 'render_policy.h').write_text((args.policy or root/'mod/src/render_policy.h').read_text())
cpp = out / 'native_wait_test.cpp'
cpp.write_text(prelude + step + queue + pace + tests)
exe = out / 'native_wait_test.exe'
subprocess.run([str(args.compiler / 'clang++.exe'), '-std=c++17', '-static', '-O2', '-I'+str(out), str(cpp), '-o', str(exe)], check=True)
subprocess.run([str(exe)], check=True)
