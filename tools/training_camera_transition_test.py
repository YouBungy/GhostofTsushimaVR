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
code=r'''
#include <atomic>
#include <cstdio>
#include <cstdint>
using u8=unsigned char;using u64=uint64_t;
static bool g_playFlat=false,rawScene=false,activity=false;
static int g_cineJin=1;
static std::atomic<int>g_flatRender{0},g_cineCur{0},g_gameCamView{0};
static u64 g_base=0,RVA_HERO=0;
static bool readable(u64,unsigned){return false;}
static bool cineJinNow(){return rawScene;}
static bool activityBody(){return activity;}
namespace fp {static bool activeNow=true;static u8*heroNow(){return nullptr;}
static u8*fakeHero(){return (u8*)16;}static auto heroPtr=fakeHero;}
namespace cbt {struct Health{bool ok;float hp;};static Health health{true,100};
static Health readHealth(u8*){return health;}}
namespace vrin{static std::atomic<bool>sceneFacingPending{false};bool gameplayFacingReady();}
@READY@
static void commit(bool cineCur){@COMMIT@}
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
 printf("Training camera handoff: %u failure(s)\n",failures);return failures?1:0;
}
'''.replace('@READY@',ready).replace('@COMMIT@',commit)
out=root/'build/training-camera-handoff-check';out.mkdir(exist_ok=True)
cpp=out/'test.cpp';cpp.write_text(code);exe=out/'test.exe'
subprocess.run([str(a.compiler/'clang++.exe'),'-std=c++17','-static',str(cpp),'-o',str(exe)],check=True)
raise SystemExit(subprocess.run([str(exe)]).returncode)
