"""Actual fog callback and turn-observation gates; native render/capture unchanged."""
from pathlib import Path
import argparse,subprocess
root=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__);p.add_argument('--compiler',type=Path,required=True);p.add_argument('--source',type=Path,default=root/'mod/src/gotvr.cpp');p.add_argument('--output',type=Path,default=root/'build/render-diagnostics-gate-check');a=p.parse_args();s=a.source.read_text()
def block(start):
 i=s.index('{',start);d=1;j=i+1
 while d:d+=(s[j]=='{')-(s[j]=='}');j+=1
 return i,j
def fn(needle):
 st=s.index(needle);return s[st:block(st)[1]]
probe=fn('static void noteFogInputs(');probe=probe[:probe.index('    const u8 *general=')]+'    ++probeReads;\n}'
marker=s.index('// 0.22.30 SNAPTRACE (diagnostic;');start=s.rfind('\n',0,marker)+1;opening,end=block(start)
# Only the diagnostic body is replaced. Its original outer production condition
# must skip all timer/matrix/snapshot/log work when not requested.
snap=s[start:opening]+'{ ++snapReads; }'
pose_work=s[s.rfind('static ',0,start):start]
tracked_contact='contacts::applyForView(nd,pose,cnt,poseEpoch,exitHave,reacting&&now>=travUntil.load(),false)'
assert tracked_contact in pose_work
assert pose_work.index(tracked_contact)<pose_work.index('defense_view::apply(')<pose_work.rindex('worldFromPose(')
assert 'worldFromPose(nd, pose, cnt' in s[start-1300:start]
cpp=r'''
#include <atomic>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include "game_layout.h"
using u8=unsigned char;using u32=uint32_t;using u64=uint64_t;
static struct{int xr=4,census=0;}g_cfg;static std::atomic<int>g_zPhase{0},g_afw{0},g_flatRender{0};
static unsigned probeReads=0,snapReads=0,readChecks=0,logs=0,calls=0,captures=0;
static u64 clockNow=1000;static u64 GetTickCount64(){return clockNow;}
alignas(16)static u8 base[32]{},camData[32]{},upload[0xcd0]{};static u8*g_base=base,*fake=nullptr;
static constexpr int RVA_CAMA=0,RVA_FRAMECTR=16,CAMSZ=32;
static bool readable(const void*,size_t){++readChecks;return true;}
static void logf(const char*,...){++logs;}
struct FogUploadSample{u8*block=nullptr;unsigned matches=0;};static thread_local FogUploadSample*tl_fogUploadSample=nullptr;
static bool capture=false;namespace haze{static bool begin(int){return capture;}static void fog(int,u8*,u8*,u8*b){if(b!=upload)abort();++captures;}}
static u8*expected[3]{};static int expectedFw=3,expectedFs=4;
static void oFog(u8*cam,u8*ctx,u8*actx,int fw,int fs){
 if(cam!=expected[0]||ctx!=expected[1]||actx!=expected[2]||fw!=expectedFw||fs!=expectedFs)abort();++calls;
 if(capture&&tl_fogUploadSample){tl_fogUploadSample->block=upload;++tl_fogUploadSample->matches;}
}
@PROBE@
@CALL@
static void pose(){@SNAP@}
static void check(bool b,const char*m){if(!b){fprintf(stderr,"FAIL %s\n",m);exit(1);}}
int main(){*reinterpret_cast<u8**>(base)=camData;expected[0]=camData;expected[1]=base;expected[2]=upload;
 FogUploadSample outer;tl_fogUploadSample=&outer;
 noteFogInputs(camData,camData);pose();callFogObserved(camData,base,upload,3,4);
 check(!probeReads&&!snapReads&&!readChecks&&!logs,"default probes do no native reads, snapshots, math or logging");
 check(calls==1&&!captures&&tl_fogUploadSample==&outer&&!outer.matches,"native fog once, same arguments, outer upload scope preserved");
 capture=true;callFogObserved(camData,base,upload,3,4);
 check(calls==2&&captures==1&&!logs&&tl_fogUploadSample==&outer&&!outer.matches,"explicit haze capture independent of census and nested scope preserved");
 capture=false;g_cfg.census=1;clockNow+=1000;noteFogInputs(camData,camData);pose();callFogObserved(camData,base,upload,3,4);
 check(probeReads==1&&snapReads==1&&readChecks==1&&logs==1&&calls==3,"explicit census restores evidence only");
 g_cfg.census=0;clockNow+=1000;noteFogInputs(camData,camData);pose();callFogObserved(camData,base,upload,3,4);
 check(probeReads==1&&snapReads==1&&readChecks==1&&logs==1&&calls==4,"turning diagnostics off stops work immediately; rendering continues");
 puts("PASS actual fog/pose diagnostic gates: dormant no reads/logs, native fog argument/order unchanged, explicit capture/census and nested upload ownership retained");
}
'''.replace('@PROBE@',probe).replace('@CALL@',fn('static void callFogObserved(')).replace('@SNAP@',snap)
a.output.mkdir(parents=True,exist_ok=True);src=a.output/'actual.cpp';exe=a.output/'actual.exe';src.write_text(cpp)
compiler=a.compiler/'clang++.exe' if a.compiler.is_dir() else a.compiler
subprocess.run([str(compiler),'-std=c++17','-O2','-static','-DGOTVR_ISOLATED_VR_TEST',
                '-I'+str(root/'mod/src'),str(src),'-o',str(exe)],check=True)
r=subprocess.run([str(exe)],capture_output=True,text=True);(a.output/'result.txt').write_text(r.stdout+r.stderr);print(r.stdout+r.stderr,end='');raise SystemExit(r.returncode)
