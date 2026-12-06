"""Exercise the production scripted fade call with real scene/activity helpers."""
from pathlib import Path
import argparse
import re
import subprocess

root=Path(__file__).resolve().parents[1]
parser=argparse.ArgumentParser(description=__doc__)
parser.add_argument('--compiler',type=Path,required=True)
parser.add_argument('--source',type=Path,default=root/'mod/src/gotvr.cpp')
args=parser.parse_args()
source=args.source.read_text()
begin=source.index('static void activityTick() {')
end=source.index('static void uiDecide()',begin)
activity=source[begin:end]
match=re.search(r'(?:    static scripted_fade_target::State scriptedFadeTarget;\s*\n)?'
                r'(?:    const bool cutTarget=.*?;\s*\n)?'
                r'    const bool cut=transition\.step\([^\n]+\);',activity,re.S)
if not match:
    raise SystemExit('Production scripted fade target/call not found')
production=match.group()
publications=re.findall(r'publications\.observe\((?:transition\.request|mountReq|crawlReq),\w+,!manualPadView\);',activity)
if len(publications)!=3:
    raise SystemExit('Game-side fade publications missing')
join=re.search(r'if\((cut==[^\n]+)\)InterlockedExchange\(&S->sceneFadeApplied',activity)
if not join:
    raise SystemExit('Production shared fade application join not found')
member=''
declaration='static scripted_fade_target::State scriptedFadeTarget;'
if declaration in production:
    member='scripted_fade_target::State scriptedFadeTarget;'
    production=production.replace(declaration,'')

prelude=r'''
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include "scripted_activity.h"
#include "scene_transition.h"
#include "scripted_fade_target.h"
using u32=uint32_t;using u64=uint64_t;
static std::atomic<u32> g_renderEpoch{1};
static std::atomic<u32> g_mountReleased{0},g_crawlReleased{0};
static bool g_playFlat=false;
static int shared=0;static int *S=&shared;
static bool hostFresh(){return true;}
namespace ui {
static std::atomic<int> worldMode{2};
static bool isFlat=false;
static bool flat(){return isFlat;}
}
static void check(bool pass,const char *why){
 if(!pass){std::fprintf(stderr,"FAIL %s\n",why);std::exit(1);}
}
struct Pipeline {
 scripted_activity::State state;
 scripted_activity::Observation o;
 scene_transition::Game transition;
 scene_transition::Host host;
 scene_transition::Requests publications;
 const u32& pubReq=publications.active;
 u32 cutSeen=0,mountSeen=0,crawlSeen=0,hostBlack=0;
 bool manualPadView=false;
 u32 mountReq=0,crawlReq=0,appliedReq=0;
 bool cineCur=false,cineT=false;
 bool current=false;scripted_activity::Kind kind=scripted_activity::None;
 Pipeline(){o.valid=o.alive=true;o.hero=1;o.scene=0x2930;o.count=1;o.members[0]={17,0x2000};}
'''
tick=r'''
 void tick(u64 now){
  uintptr_t hero=o.hero;
  kind=state.observe(o);
'''
post=r'''
  current=cut;
  PRODUCTION_PUBLICATIONS
  appliedReq=PRODUCTION_JOIN?pubReq:0;
  host.step(pubReq,appliedReq,now);
 }
};
static void context(){g_renderEpoch=1;g_mountReleased=g_crawlReleased=0;ui::worldMode=2;ui::isFlat=false;}
static void unchangedBoundary(unsigned which){
 context();Pipeline p;p.tick(1000);p.o.valid=false;
 switch(which){
 case 0:p.o.hero=3;break;
 case 1:p.o.scene++;break;
 case 2:p.o.scene=0;break;
 case 3:p.o.alive=false;break;
 case 4:ui::worldMode=1;break;
 case 5:g_renderEpoch=2;break;
 }
 p.tick(1010);
 check(!p.transition.wanted&&p.transition.request==1,"identity/context loss exits immediately");
}
int main(){
 context();Pipeline p;p.tick(1000);
 check(p.current&&p.pubReq==0,"initial valid scene establishes camera without fade");
 p.o.valid=false;p.tick(1100);
 check(p.kind==scripted_activity::None,"invalid observation still releases activity classification");
 check(p.current&&p.pubReq==0&&p.host.alpha==0,"torn same-scene snapshot does not request a false exit fade");
 p.o.valid=true;p.tick(1116);
 check(p.current&&p.pubReq==0&&p.host.alpha==0,"recovered same scene does not request a false entry fade");
 p.o.scene=0;p.tick(1120);
 check(!p.transition.wanted&&p.pubReq==1,"valid true exit wins immediately");

 context();Pipeline empty;empty.o.valid=false;empty.tick(1000);
 check(!empty.current&&empty.pubReq==0,"initial invalid observation cannot invent a cinematic owner");

 context();Pipeline prolonged;prolonged.tick(1000);prolonged.o.valid=false;
 prolonged.tick(1149);check(prolonged.transition.wanted&&prolonged.pubReq==0,"149ms bound retains same live scene");
 prolonged.tick(1150);check(!prolonged.transition.wanted&&prolonged.pubReq==1,"150ms bound requests a real fallback exit");
 prolonged.tick(1160);check(!prolonged.transition.wanted&&prolonged.pubReq==1,"expired invalid reads cannot restart the grace");

 for(unsigned i=0;i<6;++i)unchangedBoundary(i);
 context();Pipeline paused;paused.tick(1000);ui::isFlat=true;paused.tick(1010);
 check(paused.current&&paused.pubReq==0,"presentation-only pause cannot invalidate a valid native scene");
 paused.o.valid=false;paused.tick(1020);
 check(paused.current&&paused.pubReq==0,"same live scene retains bounded membership grace during pause");
 context();Pipeline joined;joined.tick(1000);
 joined.mountReq=1;g_mountReleased=1;
 joined.o.valid=false;joined.tick(1010);
 check(joined.transition.request==0&&joined.appliedReq==1,"torn classification cannot retain a released mount fade");
 joined.crawlReq=1;g_crawlReleased=1;joined.tick(1020);
 check(joined.appliedReq==2,"torn classification cannot retain a released crawl fade");
 joined.cineT=true;joined.tick(1030);
 check(joined.appliedReq==0,"pending native cinematic ownership still blocks shared application");
 joined.cineCur=true;joined.tick(1040);
 check(joined.appliedReq==2,"native cinematic completion releases the shared request");

 context();Pipeline orbit;orbit.tick(1000);orbit.o.scene=0;orbit.tick(1010);
 const u32 obsolete=orbit.pubReq;check(obsolete!=0,"first-person fade started");
 orbit.manualPadView=true;orbit.tick(1020);check(!orbit.current&&!orbit.pubReq&&!orbit.host.alpha,"manual camera releases active fade");
 orbit.o.scene=0x2930;orbit.mountReq++;orbit.crawlReq++;orbit.tick(1040);
 check(orbit.current&&!orbit.pubReq,"native cut and both traversal events stay visible");
 orbit.o.scene=0;orbit.tick(1060);orbit.manualPadView=false;orbit.tick(1080);
 check(!orbit.current&&!orbit.pubReq,"return to first person keeps old requests retired");
 orbit.o.scene=0x2930;orbit.hostBlack=obsolete;orbit.tick(1100);
 check(!orbit.current&&orbit.pubReq!=obsolete&&orbit.pubReq,"next first-person cut starts a fresh fade");
 orbit.hostBlack=orbit.pubReq;orbit.tick(1120);check(orbit.current,"new first-person receipt accepted");

 context();Pipeline rollback;rollback.tick(1000);rollback.o.valid=false;rollback.tick(999);
 check(!rollback.transition.wanted&&rollback.pubReq==1,"clock rollback invalidates retained cinematic target");

 context();Pipeline entry;entry.o.scene=0;entry.tick(1000);entry.o.scene=0x2930;entry.tick(1010);
 check(entry.transition.wanted&&entry.pubReq==1,"valid scene entry remains immediate");
 entry.hostBlack=entry.pubReq;entry.tick(1020);
 check(entry.current&&entry.pubReq==1,"matching black receipt still applies native camera entry");
 context();Pipeline shot;shot.tick(1000);shot.o.scene=0x3930;shot.o.members[0].actor=0x3000;shot.tick(1010);
 check(shot.current&&shot.pubReq==0,"valid scene-to-scene shot data wins without inventing a fade");
 puts("scripted fade target: actual activityTick call, torn-read refusal, bounded recovery and ownership boundaries PASS");
}
'''
out=root/'build/scripted-fade-target-check'
out.mkdir(parents=True,exist_ok=True)
cpp=out/'scripted_fade_target.cpp'
cpp.write_text(prelude+member+tick+production+post.replace('PRODUCTION_JOIN',join.group(1)).replace('PRODUCTION_PUBLICATIONS','\n'.join(publications)))
exe=out/'scripted_fade_target_test.exe'
compiler=args.compiler/'clang++.exe' if args.compiler.is_dir() else args.compiler
subprocess.run([str(compiler),'-std=c++17','-O2','-static','-I',str(root/'mod/src'),str(cpp),'-o',str(exe)],check=True)
subprocess.run([str(exe)],check=True)
