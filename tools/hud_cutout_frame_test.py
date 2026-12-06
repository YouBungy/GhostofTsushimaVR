"""Exercise the game and host's actual frame-local HUD predicates without OpenXR."""
from pathlib import Path
import argparse
import re
import subprocess

p = argparse.ArgumentParser(description=__doc__)
p.add_argument('--compiler', type=Path, required=True)
p.add_argument('--out', type=Path)
args = p.parse_args()
root = Path(__file__).resolve().parents[1]
src = root / 'mod/src'
out = args.out or root / 'build/hud-frame-check'
out.mkdir(exist_ok=True, parents=True)
game = (src / 'gotvr.cpp').read_text(encoding='utf-8')
host = (src / 'host.cpp').read_text(encoding='utf-8')
assert 'uf = gvUiPublishFlags(uf, intact);' in game
assert 'cutoutBlockFrame[f & 31] = intact ?' in game
assert 'uiFlags = sl.flags;' in host
assert 'mirrorUi.cutWrist=reuseHud ? hudStamp.cut : wrCut;' in host
assert 'if (!hideRoomPanel && !(uiFlags & GV_UI_NOPANEL))' in host
policy = host[host.index('    const bool subsUp ='):host.index('    { static bool was = false;', host.index('    const bool subsUp ='))]
wrist = re.search(r'u32 wrIdx = 0; const bool wrAcq = [^;]+;\s+const bool wrCut = [^;]+;', host).group()
world = re.search(r'if \((uiAcq && S->wuiOn .*?)\) \{ GvShared::WuiSet', host).group(1)
test = r'''
#include "gotvr_shared.h"
#include <cassert>
#include <cstdio>
using u32=uint32_t;
struct Chain{bool sc=true, broken=false;}wuiSc;
struct Shared{int wristHostOn=1,wuiOn=1;} sh,*S=&sh;
namespace wrist{bool shownNow,cutNow,panelAtHead,headNow=false,on=true;int mode=1;Chain sc;}
int calls=0;
bool acquire(Chain&,u32&){++calls;return true;}
int main(){
    static_assert(gvUiPublishFlags(0,true)==0);
    static_assert(gvUiPublishFlags(GV_UI_FULL,true)==GV_UI_FULL);
    int n=0;
    for(u32 f=0;f<128;f++){
        bool locked=f&1,sub=f&2,hidden=f&4,shown=f&8,atHeadOnly=f&16;
        u32 panel=(f&32)?GV_UI_WORLD:GV_UI_HEAD;
        u32 incoming=panel|(sub?GV_UI_SUBS:0u)|(hidden?GV_UI_NOPANEL:0u);
        const u32 uiFlags=gvUiPublishFlags(incoming,locked);
        assert((uiFlags&(GV_UI_HEAD|GV_UI_WORLD))==panel);
        assert(bool(uiFlags&GV_UI_SUBS)==sub);
        bool uiAcq=(f&64)!=0,headOk=true;
        wrist::shownNow=shown; wrist::cutNow=true; wrist::panelAtHead=atHeadOnly;calls=0;
''' + policy + wrist + r'''
        bool splitWorld=''' + world + r''';
        assert(wrAcq==(uiAcq&&shown&&!locked&&!sub));
        assert(calls==int(wrAcq));
        assert(wrCut==(uiAcq&&!locked&&!sub));
        assert(splitWorld==(uiAcq&&!locked));
        assert(hideRoomPanel==(atHeadOnly&&!sub&&!locked));
        if(locked)assert(!wrist::shownNow&&!S->wristHostOn&&!(uiFlags&GV_UI_NOPANEL));
        else assert(incoming==uiFlags);
        ++n;
    }
    std::printf("HUD frame extraction: %d cases passed including subtitle gaps, stale crops, world/head placement and resume\n",n);
}
'''
cpp=out / 'hud_frame_test.cpp'
cpp.write_text(test, encoding='utf-8')
exe=out / 'hud_frame_test.exe'
subprocess.run([args.compiler/'clang++.exe','-std=c++17','-static','-I',src,cpp,'-o',exe],check=True)
subprocess.run([exe],check=True)
