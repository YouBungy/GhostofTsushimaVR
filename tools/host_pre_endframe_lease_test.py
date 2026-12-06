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
display_end=source.index("xrEndFrame_(sess,&fe)",end)
mirror_call=source.index("spectator_host::publish(",display_end)
assert start<end<display_end<mirror_call
# Return completed, unselected game buffers before the potentially blocking
# headset submission. The selected images stay owned until all GPU reads retire.
retire_end=re.search(r"^    borrowed_images::retire\(\);\s*\Z",source[start:end],re.M)
assert retire_end
before_retire=re.sub(r"//[^\n]*","",source[start:start+retire_end.start()]).rstrip()
assert not before_retire or before_retire[-1] in ";}", "retirement must not be conditional"
boundary=retire_end.group()
spectator=(ROOT/'mod/src/spectator_host.h').read_text()
assert 'borrowed_images::owns(s.tex)' in spectator
staging=spectator[spectator.index('static void captureEyes('):spectator.index('static bool readyExchange(')]
private_read=spectator[spectator.index('static EyeImage native('):spectator.index('static bool texture(')]
presentation=spectator[spectator.index('static void publish('):]
assert 'if(!acquired[e]' in staging and 'sourceEye(s)' in staging and 'dst.hmdFence=ownNext' in staging
assert '!copy.submitted' in private_read and 'done==UINT64_MAX' in private_read and 'copy.color.Get()' in private_read and 'native_candidate::same' in private_read
assert source.index('const bool headsetListQueued=submitCl();') < source.index('spectator_host::captureSubmitted(ownVal[ring],headsetListQueued);') < display_end
assert 'dst.submitted=false' in staging and 'dst.hmdFence>done' in staging and 'desk+1<nextFence' in staging
assert not any(token in presentation for token in ('borrowed_images::','sourceEye(','ownNext++','WaitForSingleObject','queue->Wait('))
assert source.index('spectator_host::captureEyes(')<source.index('submitCl();',source.index('spectator_host::captureEyes('))<display_end
match = re.search(r'const bool deferNativeBorrow=[^;]+;', source)
gate = match.group() if match else ''
assert source.index('submitCl();', source.index('static void frame()')) < start
assert source.index('const bool hudReleased=uiAcq && release(uiSc);', source.index('static void frame()')) < start
assert source.index('xrEndFrame_(sess,&fe)', start) > end
cpp = r'''
#include <cwchar>
#include "gotvr_shared.h"
#include "native_pair_lease.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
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
 for(bool frameGen:{false,true}) {
 setup(frameGen,4,false);fence.completed=10;
 check(writable()==2,"without the final poll, only unconsumed C can be overwritten");
 boundary();
 check(!owns(0)&&!owns(3),"completed unselected A must be released before xrEndFrame");
 check(owns(1)&&owns(4),"selected and unfinished B must remain leased");
 check(writable()==0,"producer now reuses consumed A, preserving pending C");
 fence.completed=11;boundary();check(owns(1)&&owns(4),"selected B remains protected even when GPU-complete");
 // Desktop output stays busy on its own private textures at fence 12.
 // The next headset frame may release its real sources at the existing fence 11.
 begin();boundary();check(!owns(1)&&!owns(4),"busy private mirror does not extend either headset borrow");
 setup(frameGen,4,false);fence.completed=9;boundary();
 check(owns(0)&&owns(3)&&owns(1)&&owns(4),"no unfinished read is released");
 check(writable()==2,"unfinished A stays unavailable");
 }
 for(int scenario=0;scenario<2;scenario++){
  setup(true,scenario==0?3:4,scenario==1);fence.completed=10;boundary();
  check(!owns(0)&&!owns(3),"AER/AFW must also release completed unselected source images before runtime wait");
  check(owns(1)&&owns(4),"AER/AFW selected and unfinished sources remain protected");
  setup(true,scenario==0?3:4,scenario==1);fence.completed=9;boundary();
  check(owns(0)&&owns(3)&&owns(1)&&owns(4),"AER/AFW unfinished reads are never released");
 }
 std::puts("PASS actual host pre-EndFrame boundary, normal/OFXR/AER/AFW: completed unselected release, pending images preserved, selected/unfinished retained");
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
