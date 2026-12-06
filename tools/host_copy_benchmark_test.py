"""Actual host copy commands must not profile ordinary gameplay or native FG."""
import argparse
from pathlib import Path
import subprocess

ROOT=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--compiler',type=Path,required=True)
p.add_argument('--source',type=Path,default=ROOT/'mod/src/host.cpp')
p.add_argument('--output',type=Path,default=ROOT/'build/host-copy-benchmark-check')
a=p.parse_args()
s=a.source.read_text()
start=s.index('                if (!warped) {',s.index('bool pairWarped = false'))
end=s.index('                if (!warped && afwA < 0 && fgPublish',start)
body=s[start:end]
cpp=r'''
#include <cstdio>
#include <cstdlib>
#include <vector>
#include <cstddef>
using SIZE_T=std::size_t;
enum {GV_SLOT_FLAT=1,GV_SLOT_THEATER=2,D3D12_RESOURCE_STATE_RENDER_TARGET=1,D3D12_RESOURCE_STATE_COPY_DEST=2,D3D12_TEXTURE_COPY_TYPE_SUBRESOURCE_INDEX=0};
struct D3D12_RESOURCE_BARRIER {int from,to;};
struct D3D12_TEXTURE_COPY_LOCATION {int tex,type;struct{}sub;};
static std::vector<int> events;
static D3D12_RESOURCE_BARRIER barrier(int,int from,int to){return {from,to};}
struct Commands {
 void ResourceBarrier(int,const D3D12_RESOURCE_BARRIER*b){events.push_back(b->from==1?1:3);}
 void CopyTextureRegion(const D3D12_TEXTURE_COPY_LOCATION*,int,int,int,const D3D12_TEXTURE_COPY_LOCATION*,void*){events.push_back(2);}
};
namespace afw {namespace cpyt {
 static int begins=0,ends=0;
 static void begin(Commands*,int,int){++begins;events.push_back(10);}
 static void end(Commands*,int,int){++ends;events.push_back(11);}
}}
struct Handle { SIZE_T ptr; };
struct Heap { Handle GetCPUDescriptorHandleForHeapStart(){return {20};} } heap;
struct Chain {int img[1]{8}; Heap* rtv=&heap; int step=1,w=4,h=4;};
static Chain eyeSc[2];
static bool g_pairLate=true,g_pairBench=false,g_eyeBlit=false;
static bool warpResourcesAvailable=true;
static int texGen=1;
namespace eyeblit {
 static void draw(Commands*,int*,int,int,Handle dst,int w,int h){
  if(dst.ptr!=20 || w!=4 || h!=4)std::abort();
  events.push_back(4);
 }
}
static void copy(bool warped,int afwA,bool fgContext,unsigned flags){
 Commands commands;Commands*c=&commands;int ring=1,e=0,idx[]={0},tex[]={7};
 Chain& h=eyeSc[e];struct{unsigned flags;int tex;}best{flags,0};
''' + body + r'''
}
static void check(bool ok,const char*text){if(!ok){std::fprintf(stderr,"FAIL: %s\n",text);std::exit(1);}}
static void run(bool benchmark,bool late,bool warped,int afw,bool fg,unsigned flags,bool expectQuery){
 g_pairBench=benchmark;g_pairLate=late;events.clear();afw::cpyt::begins=afw::cpyt::ends=0;
 copy(warped,afw,fg,flags);
 check(afw::cpyt::begins==int(expectQuery)&&afw::cpyt::ends==int(expectQuery),"ordinary/native-FG/flat copies must not execute benchmark GPU queries");
 const std::vector<int> expected=warped?std::vector<int>{}:g_eyeBlit?(expectQuery?std::vector<int>{10,4,11}:std::vector<int>{4}):expectQuery?std::vector<int>{10,1,2,11,3}:std::vector<int>{1,2,3};
 check(events==expected,"copy and resource-barrier order must remain intact");
}
int main(){
 warpResourcesAvailable=false;
 run(true,true,false,-1,false,0,false); // both native eyes still copy while pipeline creation is in progress
 warpResourcesAvailable=true;
 run(false,true,false,-1,true,0,false); // owner's fullFI + late-warp preference
 run(false,true,false,-1,false,0,false); // normal non-FG late warp
 run(true,true,false,-1,false,0,true); // explicitly requested baseline benchmark
 run(true,true,false,-1,true,0,false); // no baseline for a deliberately disabled warp
 run(true,true,false,-1,false,GV_SLOT_FLAT,false);
 run(true,true,false,-1,false,GV_SLOT_THEATER,false);
 run(true,false,false,-1,false,0,false);
 run(true,true,false,0,false,0,false); // AFW path keeps its own instrumentation
 run(true,true,true,-1,false,0,false); // successfully warped image never plain copied
 g_eyeBlit=true;
 run(false,true,false,-1,true,0,false);
 run(true,true,false,-1,false,0,true);
 std::puts("PASS actual host copy: no normal/FG/theatre GPU benchmark; explicit baseline works; copy/barriers unchanged");
}
'''
a.output.mkdir(parents=True,exist_ok=True)
src=a.output/'host_copy_benchmark.cpp';exe=a.output/'host_copy_benchmark.exe'
src.write_text(cpp)
compiler=a.compiler/'clang++.exe' if a.compiler.is_dir() else a.compiler
subprocess.run([str(compiler),'-std=c++17','-O2','-static',str(src),'-o',str(exe)],check=True)
r=subprocess.run([str(exe)],capture_output=True,text=True)
(a.output/'result.txt').write_text(r.stdout+r.stderr)
print(r.stdout+r.stderr,end='')
raise SystemExit(r.returncode)
