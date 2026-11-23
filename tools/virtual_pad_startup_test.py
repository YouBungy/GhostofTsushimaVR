"""Actual XInput proxy/merge/capabilities and production menu startup-path fixture."""
import argparse
from pathlib import Path
import re
import subprocess

root=Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--compiler',type=Path,required=True)
p.add_argument('--source',type=Path,default=root/'mod/src/gotvr.cpp')
p.add_argument('--input-source',type=Path,default=root/'mod/src/vrinput.h')
a=p.parse_args();s=a.source.read_text();v=a.input_source.read_text()
def function(t,needle):
    b=t.index(needle);i=t.index('{',b);depth=1;j=i+1
    while depth:
        depth+=(t[j]=='{')-(t[j]=='}');j+=1
    return t[b:j]
presence=function(v,'static bool padPresent(') if 'static bool padPresent(' in v else 'static bool padPresent(){return everActive;}'
prefix_start=v.index('    static menu_gesture::Cinematic cinematicMenu;',v.index('static bool build(')) if 'static menu_gesture::Cinematic cinematicMenu;' in v else v.index('    memset(&g, 0, sizeof g); nPolls++;',v.index('static bool build('))
prefix=v[prefix_start:v.index('    if (!ctxFlat) for(int h=0;h<2;++h) relativeHand')]
fresh=v[v.index('    static LONG64 lastSmp = -1;'):v.index('    const bool childCinematic=')]
stale=function(v,'if (!live) {')
activation=re.search(r'everActive = true; nActive\+\+;',v).group()
btn=next(line for line in v.splitlines() if 'auto btn = ' in line)
buttons=next(line for line in v.splitlines() if line.strip().startswith('if (btn(1, GV_BTN_PRIMARY)) apply'))
axes=next(line for line in v.splitlines() if line.strip().startswith('g.sThumbLX = axis(ls[0]);'))
constants=v[v.index('enum : u32 {'):v.index('struct Out {')]
merge=function(s,'static bool padImpl(')
caps=function(s,'static bool capsImpl(')
proxy='\n'.join(function(s,n) for n in ['static u64 padGet(', 'extern "C" u64 WINAPI XInputGetState(', 'extern "C" u64 WINAPI Ord100(', 'extern "C" u64 WINAPI XInputGetCapabilities('])
pre=r'''
#include <atomic>

// Dormant observer dependency; the tutorial fixture tests its real implementation.
namespace tutorial_trace {
struct RawInput {bool valid=false,live=false;unsigned active=0,buttons[2]{};unsigned long long samples=0,age=0,readAt=0;float axes[4]{};};
static thread_local RawInput raw;static std::atomic<unsigned>serial{0};static bool active(){return false;}
}
template<class...T>static void tutorialTracePad(T&&...){}

#include <cassert>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include "input_context.h"
#include "menu_gesture.h"
#include "ladder_policy.h"
#include "scripted_activity.h"
using u8=uint8_t;using u32=uint32_t;using u64=uint64_t;using WORD=uint16_t;using SHORT=int16_t;using BYTE=uint8_t;using DWORD=uint32_t;using LONG64=int64_t;
#define WINAPI
struct XINPUT_GAMEPAD{WORD wButtons;BYTE bLeftTrigger,bRightTrigger;SHORT sThumbLX,sThumbLY,sThumbRX,sThumbRY;};
static_assert(sizeof(XINPUT_GAMEPAD)==12);
struct GvHand{u32 buttons=0;float stick[2]{};};struct GvPose{};
constexpr u32 GV_BTN_PRIMARY=1,GV_BTN_SECONDARY=2,GV_BTN_MENU=4,GV_BTN_STICK=8;
struct Shared{int inSeq=0,ovSeq=0;u32 inActive=0;GvHand hand[2];LONG64 inSamples=0;int ovActivity=0;} shared,*S=nullptr;
static bool readOk=true;
template<class F>bool gvRead(int*,F f){if(!readOk)return false;f();return true;}
static void gvWriteBegin(int*){}static void gvWriteEnd(int*){}
static u64 clockNow=1000;static u64 GetTickCount64(){return clockNow;}
static bool g_playFlat=false;static struct{int xr=4;}g_cfg;
static std::atomic<int> g_flatRender{1},g_activityMode{scripted_activity::None};
namespace ui{static int fpBlockReason(){return 1;}}
static bool activityBody(){return false;}static bool ladderBody(){return false;}
// Startup stays flat; native child-heavy acknowledgement has its own full-pad fixture.
namespace cbt{namespace trainingNative{static u32 filterTap(u32 force,u64){return force;}}}
namespace vrin{
@CONSTANTS@
enum{C_RPRIMARY,C_RSECONDARY,C_RMENU};
struct Out{u32 m;};
static struct{bool enabled=true;float dead=.2f;Out out[3]={{XB_A},{XB_B},{XB_START}};}cfg;
static bool everActive=false,headingReset=false,atHeadWas=false,trigWas[2]{},wasFlat=false;
static constexpr bool menuReleaseEnabled=true;
static u32 packet=1;static XINPUT_GAMEPAD last{};static u64 nPolls=0,nActive=0,nStale=0;
static std::atomic<u64> nForced{0},forceFrom{0},forceUntil{0};static std::atomic<u32> forceMask{0};
static struct{bool on=false;}snap;
static u64 nowMs(){return clockNow;}
static void cancelContextActions(){}static void ovPublish(bool,bool){}
static bool trainingCinematic(){return false;}
static bool cinematicInput(){return false;}
@PRESENCE@
@RADIAL@
@AXIS@
@APPLY@
// Exact production connection, sample freshness and menu-button path. Gameplay
// gesture/combat code is outside this fixture's always-flat startup path.
static bool build(XINPUT_GAMEPAD&g,bool ctxFlat){
 assert(ctxFlat);
@PREFIX@
@FRESH@
@STALE@
@ACTIVATION@
@BTN@
@BUTTONS@
 float ls[2];radial(hd[0].stick,cfg.dead,ls);
@AXES@
 return true;
}
struct XS{DWORD packet;XINPUT_GAMEPAD g;};
@FLAT@
@MERGE@
@CAPS@
}
using FG=u64(*)(u64,u64,u64,u64);using FARPROC=FG;
static bool realConnected=false;static vrin::XS realState{};static unsigned realCalls=0;
static u64 realGet(u64,u64 b,u64,u64){++realCalls;if(!realConnected)return 1167;memcpy((void*)b,&realState,sizeof realState);return 0;}
static u64 realCaps(u64,u64,u64 c,u64){if(!realConnected)return 1167;if(c)memset((void*)c,0xCC,20);return 0;}
static FARPROC xreal(const char*n){return (uintptr_t)n==100||!strcmp(n,"XInputGetState")?realGet:realCaps;}
static bool(*g_padHook)(DWORD,u8*,bool)=vrin::padImpl;
static bool(*g_capsHook)(DWORD,u8*)=vrin::capsImpl;
static bool(*g_padScript)(u8*)=nullptr;
static std::atomic<bool>g_freezeNow{false};static bool g_padHave[2][4]{};
static u8 g_padLast[2][4][16]{};static std::atomic<u64>g_heavyBtnAt{0};
@PROXY@
'''
tests=r'''
static void check(bool b,const char*s){if(!b){fprintf(stderr,"FAIL %s\n",s);std::exit(1);}}
static void neutral(const vrin::XS&s){XINPUT_GAMEPAD zero{};check(!memcmp(&s.g,&zero,sizeof zero),"neutral startup/focus state");}
int main(){
 u8 caps[20];vrin::XS state{};
 // GetCapabilities before any state query or host publication must enumerate.
 check(XInputGetCapabilities(0,0,(u64)caps,0)==0,"configured startup caps before first sample");
 check(caps[0]==1&&caps[1]==1,"gamepad capabilities");
 check(XInputGetState(0,(u64)&state,0,0)==0,"startup state connected before S");neutral(state);u32 initial=state.packet;
 for(int i=0;i<5;++i){check(Ord100(0,(u64)&state,0,0)==0,"ordinal100 startup state");neutral(state);check(state.packet==initial,"neutral packet stable");}
 // State-before-caps ordering is equally connected.
 vrin::everActive=false;check(XInputGetState(0,(u64)&state,0,0)==0,"state before caps");check(XInputGetCapabilities(0,0,(u64)caps,0)==0,"caps after state");
 S=&shared;shared.inSamples=1;check(XInputGetState(0,(u64)&state,0,0)==0,"host published but not focused");neutral(state);
 readOk=false;check(XInputGetState(0,(u64)&state,0,0)==0,"concurrent shared publication neutral");neutral(state);readOk=true;
 shared.inActive=1;++shared.inSamples;shared.hand[1].buttons=GV_BTN_PRIMARY;shared.hand[0].stick[1]=1;
 check(XInputGetState(0,(u64)&state,0,0)==0&&state.g.wButtons==vrin::XB_A&&state.g.sThumbLY==32767,"first focused menu press and stick reach actual proxy");
 check(vrin::everActive,"first live sample acknowledged");
 shared.inActive=0;check(XInputGetState(0,(u64)&state,0,0)==0,"focus loss remains connected");neutral(state);
 shared.inActive=1;++shared.inSamples;clockNow+=10;XInputGetState(0,(u64)&state,0,0);
 clockNow+=250;check(XInputGetState(0,(u64)&state,0,0)==0,"stale host connected");neutral(state);
 ++shared.inSamples;shared.hand[1].buttons=GV_BTN_SECONDARY;
 check(XInputGetState(0,(u64)&state,0,0)==0&&state.g.wButtons==vrin::XB_B,"new live menu state resumes");
 check(XInputGetState(1,(u64)&state,0,0)==1167&&XInputGetCapabilities(1,0,(u64)caps,0)==1167,"virtual device user0 only");
 realConnected=true;realState.packet=8;realState.g.wButtons=vrin::XB_X;realState.g.sThumbLX=-32768;realState.g.sThumbLY=-32768;
 check(XInputGetState(0,(u64)&state,0,0)==0&&state.g.wButtons==(vrin::XB_X|vrin::XB_B)&&state.g.sThumbLX==-32768,"real controller merged unchanged");
 check(XInputGetCapabilities(0,0,(u64)caps,0)==0&&caps[0]==0xCC,"native capabilities preserved");
 check(XInputGetState(1,(u64)&state,0,0)==0&&state.g.wButtons==vrin::XB_X,"other real user passes through");
 realConnected=false;vrin::everActive=false;S=nullptr;vrin::cfg.enabled=false;
 check(XInputGetState(0,(u64)&state,0,0)==1167&&XInputGetCapabilities(0,0,(u64)caps,0)==1167,"disabled controls disconnected");
 vrin::cfg.enabled=true;g_playFlat=true;g_cfg.xr=0;
 check(XInputGetState(0,(u64)&state,0,0)==1167&&XInputGetCapabilities(0,0,(u64)caps,0)==1167,"flat-only observer not a VR device");
 vrin::nForced=1;check(XInputGetCapabilities(0,0,(u64)caps,0)==0,"forced flat capabilities unchanged");
 std::puts("PASS actual proxy/caps/merge + startup menu path: late host, stable neutral packets, focus/stale/reactivation, A/B/stick, user0/ordinal100, disabled/flat/native merge");
}
'''
parts={'CONSTANTS':constants,'PRESENCE':presence,'RADIAL':function(v,'static void radial('),'AXIS':function(v,'static SHORT axis('),
       'APPLY':function(v,'static void apply(u32 m, XINPUT_GAMEPAD &g, float analog ='),'PREFIX':prefix,'FRESH':fresh,'STALE':stale,'ACTIVATION':activation,
       'BTN':btn,'BUTTONS':buttons,'AXES':axes,'FLAT':function(s,'static bool padFlatCtx('),'MERGE':merge,'CAPS':caps,'PROXY':proxy}
for k,val in parts.items():pre=pre.replace('@'+k+'@',val)
out=root/'build/tests/virtual-pad-startup';out.mkdir(parents=True,exist_ok=True)
cpp=out/'test.cpp';exe=out/'test.exe';cpp.write_text(pre+tests)
compiler=a.compiler/'clang++.exe' if a.compiler.is_dir() else a.compiler
subprocess.run([str(compiler),'-std=c++17','-O2','-static','-I',str(root/'mod/src'),str(cpp),'-o',str(exe)],check=True)
subprocess.run([str(exe)],check=True)
