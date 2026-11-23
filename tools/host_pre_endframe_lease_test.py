"""Exercise actual pre-EndFrame retirement, reader leases and pair allocation.

No OpenXR runtime, GPU, game or live settings are needed. The completion fence
advances between queued copy retirement and layer construction's final boundary.
"""
import argparse
from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parents[1]
parser = argparse.ArgumentParser(description=__doc__)
parser.add_argument('--compiler', type=Path, required=True)
parser.add_argument('--source', type=Path, default=ROOT/'mod/src/host.cpp')
parser.add_argument('--output', type=Path, default=ROOT/'build/host-pre-endframe-lease-check')
args = parser.parse_args()
source = args.source.read_text()
marker = 'noteLayerOrder(layers,nLayers,theatre,uiFlags);'
start = source.index(marker,source.index('static void frame()')) + len(marker)
end = source.index('const u64 frameBeforeEndTick = GetTickCount64();', start)
boundary = source[start:end]
gate = re.search(r'const bool deferNativeBorrow=[^;]+;', source).group()
assert source.index('submitCl();', source.index('static void frame()')) < start
assert source.index('if (uiAcq) release(uiSc);', source.index('static void frame()')) < start
assert source.index('xrEndFrame_(sess,&fe)', start) > end
cpp = r'''
#include <cwchar>
#include "gotvr_shared.h"
#include "native_pair_lease.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
static GvShared storage{};static GvShared *S=&storage;static int texGen=1;
namespace render_bridge {static bool active=true;}
struct Fence {uint64_t completed=0;uint64_t GetCompletedValue(){return completed;}} fence;
static Fence *ownFence=&fence;
#include "host_image_leases.inc"
static void boundary(){
''' + gate + boundary + r'''
}
static void check(bool ok,const char* text){if(!ok){std::fprintf(stderr,"FAIL: %s\n",text);std::exit(1);}}
static void setup(bool active,int mode,bool afw){
 using namespace borrowed_images;
 std::memset(S,0,sizeof(*S));for(auto &e:entries)e={};fence.completed=0;
 S->texGen=1;S->mode=mode;S->afwOn=afw;render_bridge::active=active;
 for(int e=0;e<2;e++)for(int b=0;b<3;b++){
  S->slot[e][b].frame=100+2*b;S->slotEpoch[e][b]=7;
 }
 // Previously submitted A is still unfinished when the host selects B.
 begin();check(take(0)&&take(3),"borrow A");use(0,true);use(3,true);submitted(10);
 begin();check(take(1)&&take(4),"borrow B");use(1,true);use(4,true);submitted(11);
 check(owns(0)&&owns(3)&&owns(1)&&owns(4),"both source pairs remain GPU protected at submission");
}
static int writable(){GvNativePairWrite pair;int slot;
 {GvWriteLease w(S);slot=pair.first(w,0,7,106);}pair.cancel();return slot;
}
int main(){using namespace borrowed_images;
 setup(true,4,false);fence.completed=10;
 check(writable()==2,"without the final poll, only unconsumed C can be overwritten");
 boundary();
 check(!owns(0)&&!owns(3),"completed unselected A must be released before xrEndFrame");
 check(owns(1)&&owns(4),"selected and unfinished B must remain leased");
 check(writable()==0,"producer now reuses consumed A, preserving pending C");
 fence.completed=11;boundary();check(owns(1)&&owns(4),"selected B remains protected even when GPU-complete");
 setup(true,4,false);fence.completed=9;boundary();
 check(owns(0)&&owns(3)&&owns(1)&&owns(4),"no unfinished read is released");
 check(writable()==2,"unfinished A stays unavailable");
 for(int scenario=0;scenario<3;scenario++){
  setup(scenario!=0,scenario==1?3:4,scenario==2);fence.completed=10;boundary();
  check(owns(0)&&owns(3)&&owns(1)&&owns(4),"disabled FG, alternate eye and AFW retain prior boundary behavior");
 }
 std::puts("PASS actual host pre-EndFrame boundary: completed unselected release, pending pair preserved, selected/unfinished retained; disabled/AER/AFW unchanged");
}
'''
args.output.mkdir(parents=True, exist_ok=True)
src, exe = args.output/'host_pre_endframe_lease.cpp', args.output/'host_pre_endframe_lease.exe'
src.write_text(cpp)
compiler = args.compiler/'clang++.exe' if args.compiler.is_dir() else args.compiler
subprocess.run([str(compiler), '-std=c++17', '-O2', '-static', '-I'+str(ROOT/'mod/src'), str(src), '-o', str(exe)], check=True)
result = subprocess.run([str(exe)], capture_output=True, text=True)
(args.output/'result.txt').write_text(result.stdout+result.stderr)
print(result.stdout+result.stderr, end='')
raise SystemExit(result.returncode)
