"""Run the actual unlock researcher and startup option against a fake actor.

The implicit play default must do no research work, including in the isolated
VR profile; an explicit debug_unlock_watch request must retain its behavior.
No game, runtime, live settings, or GPU resources are used.
"""
import argparse
from pathlib import Path
import re
import subprocess

ROOT = Path(__file__).resolve().parents[1]
ap = argparse.ArgumentParser(description=__doc__)
ap.add_argument('--compiler', type=Path, required=True)
ap.add_argument('--source', type=Path, default=ROOT/'mod/src/gotvr.cpp')
ap.add_argument('--output', type=Path, default=ROOT/'build/unlock-watch-gate-check')
args = ap.parse_args()
source = args.source.read_text()
default = re.search(r'#ifdef GOTVR_ISOLATED_VR_TEST\s+static int g_unlockWatch.*?#endif|static int g_unlockWatch\s*=\s*\d+\s*;', source, re.S)
assert default, 'unlock watch default declaration missing'
start = source.index('namespace uw {')
watch = source[start:source.index('} // namespace uw', start)+len('} // namespace uw')]
option = re.search(r'g_unlockWatch = fl\(L"debug_unlock_watch"[^;]+;', source)
assert option, 'explicit option reader missing'
assert 'dsc::tick(); uw::tick();' in source, 'actual game-thread call site changed; review fixture'
prelude = r'''
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <algorithm>
using u8=uint8_t;using u32=uint32_t;using u64=uint64_t;
static u64 now=10000;static unsigned probes=0,copies=0,allocations=0,logs=0;
static u8 hero[0x8000],child[0x1000];static u8 *g_base=nullptr;
static int g_jinMode=1;
struct Mode {int load() const{return g_jinMode;}};
#define g_jinMode Mode{}
namespace fp {static u8 *heroPtr(){return hero;}}
static u64 GetTickCount64(){return now;}
static bool readable(const void*p,size_t n){++probes;const uintptr_t a=(uintptr_t)p;
 return (a>=(uintptr_t)hero&&a+n<=(uintptr_t)hero+sizeof hero)||
        (a>=(uintptr_t)child&&a+n<=(uintptr_t)child+sizeof child);}
static bool cpyMem(void*d,const void*s,size_t n){++copies;if(!readable(s,n))return false;std::memcpy(d,s,n);return true;}
enum{MEM_COMMIT=1,MEM_RESERVE=2,PAGE_READWRITE=4};
static void*VirtualAlloc(void*,size_t n,unsigned,unsigned){++allocations;return std::calloc(1,n);}
static void logf(const char*,...){++logs;}
static int requested=-1;
static float fl(const wchar_t*,float fallback,float,float){return requested<0?fallback:float(requested);}
static void check(bool pass,const char *why){if(!pass){std::fprintf(stderr,"FAIL %s probes=%u copies=%u allocations=%u logs=%u\n",why,probes,copies,allocations,logs);std::exit(1);}}
'''
tests = r'''
int main(){
 readOption();
 // This is the actual function called from cbt::tick during ordinary play.
 uw::tick();now+=2001;uw::tick();
 check(g_unlockWatch==0,"absent option cannot implicitly enable a broad scan");
 check(!probes&&!copies&&!allocations&&!logs&&!uw::nPasses,"normal play does no unlock research");
 requested=1;readOption();
 check(g_unlockWatch==1,"explicit request is preserved");
 uw::tick();
 check(copies>0&&allocations==2&&uw::nPasses==1,"explicit research still captures the actor");
 check(uw::heroS==hero,"research tracks the actual supplied actor");
 const unsigned p=probes,c=copies,a=allocations,l=logs;
 requested=0;readOption();now+=2001;uw::tick();
 check(probes==p&&copies==c&&allocations==a&&logs==l,"explicit off does not keep scanning");
 std::puts("unlock watch: PASS (implicit off; zero actor probes/copies/allocations/logs; explicit on/off preserved)");
}
'''
args.output.mkdir(parents=True, exist_ok=True)
cpp = args.output/'unlock_watch_gate_test.cpp'
cpp.write_text(prelude+'\n'+default.group()+'\n'+watch+'\nstatic void readOption(){'+option.group()+'}\n'+tests)
compiler = args.compiler/'clang++.exe' if args.compiler.is_dir() else args.compiler
for profile,defines in [('isolated',['-DGOTVR_ISOLATED_VR_TEST']),('release',[]),('observer',['-DGOTVR_SCRIPTED_OBSERVER'])]:
    exe=args.output/f'unlock_watch_gate_{profile}.exe'
    subprocess.run([str(compiler),'-std=c++17','-static','-O2',*defines,str(cpp),'-o',str(exe)],check=True)
    subprocess.run([str(exe)],check=True)
