"""Exercise actual wrist HUD source and captured arm publication across origin changes."""
from pathlib import Path
import argparse,hashlib,json,subprocess
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--compiler',type=Path,required=True,help='clang++ executable or its bin directory')
p.add_argument('--root',type=Path,default=Path(__file__).resolve().parents[1])
p.add_argument('--source-root',type=Path,help='optional alternate mod/src directory for review')
p.add_argument('--out',type=Path)
a=p.parse_args();root=a.root.resolve();candidate=(a.source_root or root/'mod/src').resolve()
compiler=a.compiler/'clang++.exe' if a.compiler.is_dir() else a.compiler
w=a.out or root/'build/xr-local-origin-check';w.mkdir(parents=True,exist_ok=True)
game=(candidate/'gotvr.cpp').read_text();wrist=(candidate/'xrwrist.h').read_text()
start=game.index('if (pk.valid && pk.tracking.localOrigin==g_consumedLocalOrigin && got && act && (hd[0].poseValid & 1) && nd')
predicate=game[start+4:game.index(') { armPubMs = tnow;',start)]
start=game.index('gvWriteBegin(&S->armSeq); for (int c = 0; c < 3; c++)')
publish=game[start:game.index('gvWriteEnd(&S->armSeq);',start)+len('gvWriteEnd(&S->armSeq);')]
start=game.index('else if ((!pk.valid || pk.tracking.localOrigin!=g_consumedLocalOrigin')
clear=game[start+5:game.index('gvWriteEnd(&S->armSeq); }',start)+len('gvWriteEnd(&S->armSeq); }')]
# Retained button/gesture edge logic must not be reset by an origin change.
latched=lambda s:s[s.index('    static bool latched = false;'):s.index('    const bool look = glance.step')]
assert 'latched = false' not in wrist[wrist.index('    if(poseOrigin!=origin)'):wrist.index('    GvHand hd{}')]
cpp=r'''
#include <cwchar>
#include <cassert>
#include <cstring>
#include <cstdio>
#include <cmath>
#include <openxr/openxr.h>
#include "gotvr_shared.h"
using u32=uint32_t;using u64=uint64_t;
static GvShared storage{},*S=&storage;
struct Chain{};static void logf(const char*,...){}
#include "xrwrist.h"
namespace fp{static int nJ=3;}
static void armPublication(u32 captured,u32 consumed,bool valid=true){
    struct{bool valid;struct{u32 localOrigin;}tracking;}pk{valid,{captured}};
    u32 g_consumedLocalOrigin=consumed;
    bool got=true,act=true;GvHand hd[1]{};hd[0].poseValid=1;
    auto*nd=S;int el=0,wr=1;u64 tnow=10,armPubMs=0;float xe[3]={0,0,.3f},xw[3]{};
    if('''+predicate+r'''){
'''+publish+r'''
    }else '''+clear+r'''
}
int main(){
    wrist::on=true;wrist::lockTop=1;wrist::fromAim=2;wrist::glanceOn=false;
    XrPosef head{};head.orientation.w=1;head.position.y=1.7f;
    S->hostRecenterSeq=7;S->inActive=1;S->hand[0].poseValid=1;S->hand[0].grip.q[3]=1;
    S->hand[0].grip.p[0]=-.3f;S->hand[0].grip.p[1]=1.2f;S->hand[0].grip.p[2]=-.4f;
    wrist::armFilter[0]=99;wrist::poseOrigin=6;
    armPublication(6,7);assert(!S->armOk); // retained packet against newer reference must not be relabeled
    armPublication(7,7,false);assert(!S->armOk);
    armPublication(6,6);assert(S->armOk&&S->armLocalOrigin==6);
    auto bones=wrist::nBone;
    wrist::decide(head,true,1920,1080);
    assert(wrist::poseOrigin==7&&wrist::nBone==bones&&std::fabs(wrist::armFilter[0])<1); // old vectors refused, current head/controller fallback
    XrPosef afterReset=wrist::pose;float resetFilter[3];memcpy(resetFilter,wrist::armFilter,12);
    memset(wrist::armFilter,0,sizeof wrist::armFilter);wrist::decide(head,true,1920,1080);
    assert(!memcmp(resetFilter,wrist::armFilter,12));
    assert(std::fabs(afterReset.position.x-wrist::pose.position.x)<1e-6f&&std::fabs(afterReset.orientation.w-wrist::pose.orientation.w)<1e-6f);
    armPublication(7,7);wrist::decide(head,true,1920,1080);assert(wrist::nBone==bones+1&&S->armLocalOrigin==7);
    S->armSeq|=1;wrist::decide(head,true,1920,1080);assert(wrist::nBone==bones+1);++S->armSeq; // torn writer cannot admit a matching tag
    wrist::armFilter[0]=8;S->hostRecenterSeq=8;wrist::decide(head,false,1920,1080);
    assert(wrist::poseOrigin==7&&wrist::armFilter[0]==8); // invalid frame does not consume notification
    wrist::decide(head,true,1920,1080);assert(wrist::poseOrigin==8&&wrist::nBone==bones+1&&std::fabs(wrist::armFilter[0])<1);
    std::puts("wrist actual-header PASS: origin reset, native vectors matched/refused, current controller fallback, captured producer tag, invalid packet refusal; gesture edge source unchanged");
}
'''
path=w/'wrist-origin-test.cpp';path.write_text(cpp);exe=w/'wrist-origin-test.exe'
subprocess.run([str(compiler),'-std=c++17','-O2','-static','-I'+str(candidate),'-I'+str(root/'mod/src'),'-I'+str(root/'deps/openxr/include'),str(path),'-o',str(exe)],check=True)
r=subprocess.run([str(exe)],capture_output=True,text=True);(w/'wrist-test.log').write_text(r.stdout+r.stderr);print(r.stdout+r.stderr,end='');r.check_returncode()
