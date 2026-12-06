"""Exercise the production Streamline hooks and shared per-eye history admission."""
from pathlib import Path
import argparse, subprocess

repo=Path(__file__).resolve().parents[1]
ap=argparse.ArgumentParser(description=__doc__)
ap.add_argument('--compiler',type=Path,required=True)
ap.add_argument('--source',type=Path,default=repo/'mod/src/gotvr.cpp')
args=ap.parse_args();source=args.source.read_text()
out=repo/'build/streamline-history-check';out.mkdir(parents=True,exist_ok=True)
start=source.index('namespace dlss {\nstruct VP')
core=source[start+len('namespace dlss {\n'):source.index('// 0.19.50',start)]
hooks=source[source.index('typedef int (*FnEval)'):source.index('typedef int (*FnGetFn)')]
jit_start=source.index('namespace jit {',start)
jitter=source[jit_start:source.index('// 0.22.77 (docs/AFW_REVIEW',jit_start)]+'\n}\n'
cpp=r'''
#include <atomic>
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <cmath>
#include "game_layout.h"
#include "aer_jitter.h"
using u8=uint8_t;using u32=uint32_t;using u64=uint64_t;
struct {int xr=4;} g_cfg;
std::atomic<int> g_camEye{0},g_afw{0},g_zPhase{0};
static u64 now=10000;
static u64 GetTickCount64(){return now;}
static bool readable(const void *p,size_t){return p!=nullptr;}
static void logf(const char*,...){}
namespace sl_fovea { struct Evaluation { Evaluation(int,u32,const void *,void *,const void **,u32){} }; }
static u8 *g_base=nullptr;static int g_dlssJitPairs=1,g_dlssJitPhases=0,g_aerTold=1;
static std::atomic<unsigned>g_renderEpoch{1};static struct {bool imagesOk=true,gameRefuse=false;}shared,*S=&shared;
static bool hostFresh(){return true;}
''' +core+jitter+hooks+r'''
static void check(bool ok,const char *why){if(!ok){std::printf("FAIL: %s\n",why);std::exit(1);}}
static int optionLeft=0,optionRight=0,evalResult=0,evalCalls=0;
static u32 expectedBase=0,seenViewport=~0u,seenFeature=~0u;
static std::function<void()> duringEval;
static int setOptions(const void *v,const void*){
    const auto id=((const VP*)v)->value;
    check(id==expectedBase||id==expectedBase+OFF,"options preserve viewport identity");
    return id==expectedBase?optionLeft:optionRight;
}
static int evaluate(u32 feature,const void*,const void **in,u32 n,void*){
    ++evalCalls;seenFeature=feature;seenViewport=~0u;
    for(u32 i=0;i<n;++i)if(in[i]&&!memcmp((const u8*)in[i]+8,kVpGuid,16)){
        seenViewport=((const VP*)in[i])->value;break;
    }
    if(duringEval){auto f=duringEval;duringEval={};f();}
    return evalResult;
}
static VP vp(u32 id){VP v{};v.ver=1;v.value=id;memcpy(v.type,kVpGuid,16);return v;}
static void options(u32 id=0){expectedBase=id;VP v=vp(id);hSetOpt(&v,nullptr);check(v.value==id,"game options viewport untouched");}
static void run(int eye,u32 feature=0,u32 id=0){
    g_camEye=eye;VP v=vp(id);const void *a[]={&v};
    const int before=evalCalls;const int ret=hEval(feature,nullptr,a,1,nullptr);
    check(ret==evalResult && evalCalls==before+1,"native evaluate called exactly once with original result");
    check(a[0]==&v&&v.value==id,"caller input and viewport untouched");
}
int main(){
    oSetOpt=setOptions;oEval=evaluate;gameUpMethod=1;
    // These are native renderer hooks. Host FG/reconstruction cannot gate them.
    const char *names[]={"normal stereo","OFXR guided","OFXR optical","AER","AFW"};
    for(int modeIndex=0;modeIndex<5;++modeIndex){
        g_zPhase=modeIndex<3?0:-1;g_afw=modeIndex==4;
        optionRight=-1;options();optionRight=0;options();
        check(!hist1(),"options without actual DLSS evaluations are not a history");
        run(0,1000);run(1,1000);
        check(!hist1(),"stock frame generation does not establish DLSS history");
        run(0);check(!hist1(),"left-only evaluation is insufficient");
        run(1);check(seenViewport==OFF,"right DLSS evaluates its own viewport");
        check(hist1()&&ownMotion()&&perEye(),"successful stereo evaluations enable common history/motion safeguards");
        options();check(hist1(),"repeated unchanged options retain working history");
        mode=2;check(hist1()&&!ownMotion(),"history-only setting does not enable private motion");mode=1;
        evalResult=9;run(1);check(!hist1(),"failed right evaluate immediately revokes readiness");evalResult=0;
        run(1);check(hist1(),"successful recovery restores readiness");
        now+=2000;check(!hist1(),"unused route expires");run(0);run(1);
        check(hist1(),"fresh pair after expiry");
        std::printf("%s: PASS\n",names[modeIndex]);
    }
    optionRight=-1;options();check(!hist1(),"failed right options revoke old success");
    optionRight=0;options();run(0);run(1);
    optionLeft=-1;options();check(!hist1(),"failed native options also revoke readiness");optionLeft=0;
    options(7);run(0,0,0);run(1,0,0);check(!hist1(),"unrelated viewport cannot certify current history");
    run(0,0,7);run(1,0,7);check(hist1()&&seenViewport==71,"nonzero viewport supported");
    duringEval=[] {optionRight=-1;options(7);optionRight=0;options(7);};
    run(1,0,7);check(!hist1(),"late old-generation success cannot resurrect failed options");
    run(0,0,7);run(1,0,7);check(hist1(),"new generation requires both successful eyes");
    now=(u64(1)<<32)-100;run(0,0,7);run(1,0,7);now+=150;
    check(hist1(),"32-bit clock wrap preserves fresh stamps");now+=2000;check(!hist1(),"wrapped stale stamps expire");
    ngxH1=(void*)1;check(hist1()&&ownMotion(),"existing direct NGX path unchanged");ngxH1=nullptr;
    fsrH1=(void*)2;check(hist1()&&ownMotion(),"existing FSR path unchanged");fsrH1=nullptr;
    struct Options {void *next=nullptr;u8 type[16]={0xe4,0x26,0xc8,0x6a,0x61,0x4c,0x01,0x41,0xa9,0x2d,0x63,0x8d,0x42,0x10,0x57,0xb8};size_t version=1;u32 mode=3,w=3840,h=3840;} opts;
    static_assert(offsetof(Options,mode)==32,"SL stable prefix");
    const auto set=[&]{VP v=vp(7);expectedBase=7;hSetOpt(&v,&opts);};
    const auto fresh=[&]{run(0,0,7);run(1,0,7);check(hist1(),"configured fresh DLSS pair");};
    set();fresh();set();check(hist1(),"identical mode/size does not reset history every frame");
    opts.mode=1;set();check(!hist1(),"changed quality must receive fresh successful eye evaluations");fresh();
    float table[32]{};int counter=20,size[2]={1920,1920};jit::tabOv=table;jit::cntOv=&counter;jit::rsOv=size;
    jit::reset();jit::autoPhases=0;
    float x=0,y=0;jit::project(0,0,0,x,y);
    check(jit::phases()==32,"Streamline Performance uses 32 phases from actual render/output sizes");
    size[0]=size[1]=2560;jit::project(0,0,0,x,y);check(jit::phases()==18,"Streamline Quality follows the actual render width");
    size[0]=size[1]=3840;jit::project(0,0,0,x,y);check(jit::phases()==8,"Streamline DLAA uses 8 phases");
    g_dlssJitPhases=27;jit::project(0,0,0,x,y);check(jit::phases()==27,"explicit user phase count wins");g_dlssJitPhases=0;
    opts.w=4096;set();check(!hist1(),"output-size change revokes previous evaluation stamps");fresh();
    opts.mode=0;set();check(!hist1()&&!optsSecond,"DLSS Off immediately revokes Streamline readiness");
    g_cfg.xr=0;check(!perEye(),"flat mode never enables per-eye constants");
    std::puts("Production Streamline hooks/history admission: PASS");
}
'''
src=out/'test.cpp';exe=out/'test.exe';src.write_text(cpp)
compiler=args.compiler/'clang++.exe' if args.compiler.is_dir() else args.compiler
subprocess.run([str(compiler),'-std=c++17','-O2','-static','-I'+str(repo/'mod/src'),str(src),'-o',str(exe)],check=True)
subprocess.run([str(exe)],check=True)
