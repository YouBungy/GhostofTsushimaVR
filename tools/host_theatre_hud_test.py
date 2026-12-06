"""Compile actual host theatre acquisition predicates against counting XR stubs."""
import argparse
from pathlib import Path
import re
import subprocess

p = argparse.ArgumentParser(description=__doc__)
p.add_argument('--compiler', type=Path, required=True)
p.add_argument('--out', type=Path)
a = p.parse_args()
root = Path(__file__).resolve().parents[1]
out = (a.out or root / 'build/host-theatre-hud-check').resolve()
out.mkdir(parents=True, exist_ok=True)
src = (root / 'mod/src/host.cpp').read_text()
helper = re.search(r'static bool theatreHudUnused\([^\n]+\) \{.*?\n\}', src, re.S).group()
ui = re.search(r'u32 uiIdx = 0; const bool uiAcq = [^;]+;', src).group()
ga = re.search(r'u32 gaIdx = 0; const bool gaAcq = [^;]+;', src).group()
gate = re.search(r'const bool skipTheatreHud = [^;]+;', src).group()
# The other two chains inherit uiAcq; final submitted layers exclude theatre.
assert 'const bool wrAcq = uiAcq &&' in src
assert 'if (uiAcq && S->wuiOn' in src
assert 'if (!theatre && (hudReleased || reuseHud) &&' in src
assert 'wuiSc.everReleased && !theatre && layerOk' in src
assert re.search(r'if \([^\n]*!theatre[^\n]*wr', src)
assert re.search(r'if \([^\n]*!theatre[^\n]*ga', src)
code = r'''
#include <cassert>
#include <cstdint>
#include <cstdio>
using u32=uint32_t;
constexpr u32 GV_SLOT_THEATER=2,GV_SLOT_FLAT=4;
struct Image{bool valid;u32 flags;};
int uiSc=1,calls=0;
bool acquire(int&,u32&){++calls;return true;}
namespace wrist{bool shownNow=true;int mode=2;struct{int low=0;}gcfg;}
namespace gauge{struct{bool broken=false;}sc;bool want(int,int){return true;}}
bool acquire(decltype(gauge::sc)&,u32&){++calls;return true;}
''' + helper + r'''
int main(){
 unsigned cases=0;
 for(unsigned bits=0;bits<4096;++bits){
  bool useGame=bits&1,gameFresh=bits&2,uiFresh=bits&64;
  const bool presentationHold=bits&512,hiddenAtlas=bits&1024,reuseHud=bits&2048;
  Image pick[2]={{bool(bits&4),bits&8?GV_SLOT_THEATER:0}},shown[2]={{bool(bits&16),bits&32?GV_SLOT_THEATER:0}};
  wrist::shownNow=bits&128;gauge::sc.broken=bits&256;int ovNow=0;calls=0;
''' + gate + '\n' + ui + '\n' + ga + r'''
  bool safe=useGame&&gameFresh&&pick[0].valid&&(pick[0].flags&GV_SLOT_THEATER)&&(!shown[0].valid||(shown[0].flags&GV_SLOT_THEATER));
  assert(skipTheatreHud==safe);
  assert(uiAcq==(!presentationHold&&!safe&&!hiddenAtlas&&!reuseHud&&uiFresh));
  assert(gaAcq==(!presentationHold&&!safe&&useGame&&wrist::shownNow&&!gauge::sc.broken));
  assert(calls==int(uiAcq)+int(gaAcq));
  // Failed incoming theatre copy must leave the previous stereo HUD available.
  if(shown[0].valid&&!(shown[0].flags&GV_SLOT_THEATER))assert(!skipTheatreHud);
  // Incoming stereo regains HUD before the copy commits.
  if(!(pick[0].flags&GV_SLOT_THEATER))assert(!skipTheatreHud);
  ++cases;
 }
 assert(theatreHudUnused(true,true,true,GV_SLOT_THEATER|GV_SLOT_FLAT,false,0));
 assert(theatreHudUnused(true,true,true,GV_SLOT_THEATER,true,GV_SLOT_THEATER));
 assert(!theatreHudUnused(true,true,true,GV_SLOT_FLAT,true,GV_SLOT_THEATER));
 printf("PASS: %u actual-source acquisition combinations; stereo retention, theatre entry/exit, held presentation, stale/invalid controls.\n",cases);
}
'''
fixture = out / 'host_theatre_hud_fixture.cpp'
fixture.write_text(code)
exe = out / 'host_theatre_hud_fixture.exe'
subprocess.run([str(a.compiler.resolve() / 'clang++.exe'), '-std=c++17', '-static', str(fixture), '-o', str(exe)], check=True)
subprocess.run([str(exe)], check=True)
