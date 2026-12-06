"""Exercise production's native-Present and display-pump routing without starting the game."""
import argparse
from pathlib import Path
import subprocess
import tempfile
import zipfile


def body(source, marker):
    start = source.index(marker)
    begin = source.index("{", start)
    depth = 1
    for end in range(begin + 1, len(source)):
        depth += (source[end] == "{") - (source[end] == "}")
        if not depth:
            return source[begin + 1:end]
    raise ValueError(marker)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--compiler", required=True, type=Path)
    parser.add_argument("--report", type=Path)
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[1]
    code = (root / "mod/src/gotvr.cpp").read_text(encoding="utf-8")
    early = body(body(code, "static u64 hPresent(void *self, void *desc) {"),
                 "if(gpu_fault::native_boot::bypass.load(")
    pump = body(body(code, "static char hPump(u8 *w, float dt) {"), "if(ownershipPumpOnly.load(")
    flat = body(code, "if(flatBoot){")
    assert flat.index("loadorder::ready") < flat.index("while(!gpu_fault::native_boot::presented())") < flat.index("render_addons::start")
    assert not any(op in flat for op in ("enableQueueRecovery", "swapchain_queue::", "rsz::", "host::", "CreateFence"))
    assert "if((earlyPresent&&h.rva==RVA_PRESENT)" in code
    src = r'''
#include <atomic>
#include <cassert>
#include <cstdint>
#include <fstream>
#include <iterator>
#include <string>
#include "render_size_startup.h"
using UINT=unsigned;using u8=unsigned char;using u64=uint64_t;using UINT64=u64;
#define SUCCEEDED(x) ((x)>=0)
bool entered=false, valid=true, displayed=true, queues=false, announced=false, known=false, budget=true;
int queries=0,setup=0,signals=0,applies=0,attempts=0,checked=0;
struct IDXGISwapChain {UINT count=0;int refs=1;
 int GetLastPresentCount(UINT* out){assert(entered);++queries;*out=count;return valid?0:-1;}
 void AddRef(){++refs;}void Release(){--refs;}
};
struct Game{u8 prefix[0x30];IDXGISwapChain* chain;};
template<class T> T rd(u8* x){return *reinterpret_cast<T*>(x);}
u64 oPresent(void* ptr,void*){entered=true;auto* g=static_cast<Game*>(ptr);if(g->chain&&displayed)++g->chain->count;return 94;}
namespace swapchain_queue{void* native(void* x){assert(entered);return x;}}
namespace gpu_fault::native_boot{
std::atomic<bool> closed{false};bool queuesEnabled(){return queues;}
void afterPresent(IDXGISwapChain* chain,bool advanced){if(chain&&advanced)announced=true;}
UINT64 prepare(IDXGISwapChain*,bool* missing){assert(announced&&queues);++checked;*missing=!known;return known?61:0;}
void submitted(UINT64 token,bool shown){if(token&&shown){assert(known&&token==61);++signals;}}
}
namespace pub{bool queueResize(IDXGISwapChain*,bool recovering){assert(announced&&recovering);++attempts;return false;}}
void MH_ApplyQueued(){++setup;}
namespace rsz{enum class OwnershipApply{Idle,Requested,Applying,Done};std::atomic<OwnershipApply> ownershipApply{OwnershipApply::Idle};}
int wrap(void* self,void* desc){EARLY}
void logf(const char*,...){}
namespace rsz{
u8 st[0x148]{};bool readable(u8*,int){return true;}void*getApp(){return st;}
u8*settingsOf(void*){return st;}bool liveLeft(){return budget;}
void applyNow(){assert(ownershipApply.load()==OwnershipApply::Applying);++applies;known=true;}
int pump(){const int r=18;PUMP}
}
int main(int argc,char**argv){
 using namespace gpu_fault::native_boot;IDXGISwapChain a,b;Game g{{},&a};
 assert(wrap(&g,nullptr)==94&&queries==1&&!announced&&!checked&&!signals);
 displayed=false;assert(wrap(&g,nullptr)==94&&!announced&&!checked);
 g.chain=&b;displayed=true;wrap(&g,nullptr);assert(!announced);
 valid=false;wrap(&g,nullptr);valid=true;wrap(&g,nullptr);assert(!announced);
 wrap(&g,nullptr);assert(announced&&!checked&&!signals);
 queues=true;wrap(&g,nullptr);wrap(&g,nullptr);assert(attempts==1&&applies==0&&!signals&&b.refs==1);
 assert(rsz::pump()==18&&applies==1);rsz::pump();assert(applies==1);
 displayed=false;wrap(&g,nullptr);assert(!signals);
 displayed=true;wrap(&g,nullptr);assert(signals==1&&b.refs==1);
 known=false;budget=false;rsz::ownershipApply=rsz::OwnershipApply::Requested;rsz::pump();
 assert(!known&&applies==1);wrap(&g,nullptr);assert(signals==1);
 const char* good="[4] GPU BOOT: native presentation and GPU fence confirmed (8250 ms); enabling VR\n";
 using namespace render_size_startup;assert(inspectDlssBoot(good,false).nativeBootPassed);
 const auto flat=inspectDlssBoot("[6] GPU BOOT: flat native presentation confirmed; enabling flat controls",true);
 const auto vr=inspectDlssBoot(good,true);
 auto cleared=[](){return false;};auto unexpected=[](){assert(false);return true;};
 assert(needsNativeFirst(flat,true,unexpected)&&!needsNativeFirst(flat,false,unexpected));
 assert(needsNativeFirst(vr,false,unexpected)&&!needsNativeFirst(vr,true,unexpected));
 assert(!needsNativeFirst({},true,cleared)&&needsNativeFirst({},true,[](){return true;}));
 assert(!inspectDlssBoot("GPU BOOT: prior startup device loss; entering",true).nativeBootPassed);
 const std::string native="[SwapChain] Successfully created.\n[Render] Pipeline cache default.pso read succesfully\n";
 const std::string crash="CreateCommandAllocator(ToD3D12\n[D3D] ERROR! Device removed detected (0x887A0001: DXGI_ERROR_INVALID_CALL)\n";
 assert(nativePipelineLoss((native+crash).c_str()));
 assert(!nativePipelineLoss((native+"[Render] Working set: 52 fps\n"+crash).c_str()));
 assert(!nativePipelineLoss((native+"[SwapChain] Destroyed.\n"+crash).c_str()));
 if(argc==5){
   auto file=[](const char*p){std::ifstream f(p,std::ios::binary);return std::string(std::istreambuf_iterator<char>(f),{});};
   const auto first=inspectDlssBoot(file(argv[1]).c_str(),true);
   assert(first.nativeBootPassed&&first.gamePresented&&!first.nativeStartupLoss);
   for(int i=2;i<4;++i){const auto lost=inspectDlssBoot(file(argv[i]).c_str(),true);assert(lost.nativeStartupLoss&&!lost.nativeBootPassed&&!lost.gamePresented);
     assert(needsNativeFirst(lost,true,unexpected)&&needsNativeFirst(lost,false,unexpected));}
   assert(nativePipelineLoss(file(argv[4]).c_str()));
 }
}'''.replace("EARLY", early).replace("PUMP", pump)
    with tempfile.TemporaryDirectory(ignore_cleanup_errors=True) as td:
        td = Path(td)
        cc = td / "nativeboot.cpp"
        exe = td / "nativeboot.exe"
        cc.write_text(src, encoding="utf-8")
        subprocess.run([args.compiler, "-std=c++17", "-static", "-I", root / "mod/src",
                        cc, "-o", exe], check=True)
        reports = []
        if args.report:
            with zipfile.ZipFile(args.report) as case:
                entries = ["history/gotvr-20261205-235041.log", "gotvr.prev.log", "gotvr.log",
                           "native/Ghost of Tsushima DIRECTOR'S CUT.log"]
                for i, entry in enumerate(entries):
                    path = td / str(i)
                    path.write_bytes(case.read(entry))
                    reports.append(path)
        subprocess.run([exe, *reports], check=True)
    print("PASS: unmodified first Present, real count advance, swapped chains, foreign queue, "
          "one display application, withheld writes, later confirmed queue and recovery history")


if __name__ == "__main__":
    main()
