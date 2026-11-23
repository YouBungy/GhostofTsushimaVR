"""Check actual native tick wait scope, nested calls, and all rendering branches."""
import argparse
from pathlib import Path
import subprocess
root=Path(__file__).resolve().parents[1]
ap=argparse.ArgumentParser(description=__doc__)
ap.add_argument('--compiler',type=Path,required=True)
args=ap.parse_args()
s=(root/'mod/src/gotvr.cpp').read_text()
a=s.index('static void runNativeGameTick() {')
b=s.index('static void hGameTickBody() {',a)
wrapper=s[a:b]
end=s.index('\n}',b)+2
body=s[b:end]
# Verify that native stereo/menu/flat cannot bypass the measured wrapper again.
assert 'oGameTick();' not in body
assert body.count('runNativeGameTick();')==4
pre=r'''
#include <cassert>
#include <cstdint>
#include <cstdio>
namespace twait {static bool inTick=false;}
namespace afwt {static uint64_t clock=100,tGameEnd=0;static uint64_t us(){return clock;}}
// Lesson ownership is exercised by prologue_targeting_game_test; it does not
// own native simulation or the wait-accounting scope checked here.
namespace prologue_targeting_game {static void tick(){}}
// The frozen lesson's tick-start step (body, katana) is exercised by tutorial_frozen_pose_test.
namespace fp {namespace frozen_render_pose {static void tickStart(){}}}
static void (*oGameTick)();
'''
tests=r'''
static void native(){assert(twait::inTick);afwt::clock+=17;}
int main(){
    oGameTick=native;runNativeGameTick();
    assert(!twait::inTick && afwt::tGameEnd==117);
    afwt::clock+=9;assert(afwt::tGameEnd==117); // post-tick work excluded
    twait::inTick=true;runNativeGameTick();
    assert(twait::inTick && afwt::tGameEnd==143); // nested caller ownership preserved
    twait::inTick=false;
    oGameTick=[](){assert(twait::inTick);oGameTick=native;runNativeGameTick();assert(twait::inTick);afwt::clock+=3;};
    runNativeGameTick();assert(!twait::inTick && afwt::tGameEnd==163);
    puts("PASS: actual native tick scope, every mode, nesting, completion timestamp");
}
'''
out=root/'build/native-tick-scope';out.mkdir(parents=True,exist_ok=True)
cpp=out/'test.cpp';cpp.write_text(pre+wrapper+tests)
exe=out/'test.exe'
subprocess.run([str(args.compiler/'clang++.exe'),'-std=c++17','-static',str(cpp),'-o',str(exe)],check=True)
subprocess.run([str(exe)],check=True)
