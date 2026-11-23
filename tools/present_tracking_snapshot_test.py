"""Exercise the real game-thread -> Present -> slot -> host origin transport."""
from pathlib import Path
import argparse,hashlib,json,subprocess
p=argparse.ArgumentParser(description=__doc__)
p.add_argument('--compiler',type=Path,required=True)
p.add_argument('--source',type=Path,help='optional gotvr.cpp before/after source')
p.add_argument('--out',type=Path)
a=p.parse_args();root=Path(__file__).resolve().parents[1]
source=a.source or root/'mod/src/gotvr.cpp';game=source.read_text();host=(root/'mod/src/host.cpp').read_text()
out=a.out or root/'build/present-tracking-snapshot-check';out.mkdir(parents=True,exist_ok=True)
def through(text,start,end):
    begin=text.index(start);return text[begin:text.index(end,begin)+len(end)]
packet=next(x for x in game.splitlines() if x.startswith('struct FramePkt {'))
writer=through(game,'    FramePkt &r = g_ring[f & 31];','gvWriteEnd(&r.seq);')
reader=through(game,'    FramePkt pk{}; FramePkt &rr = g_ring[frame & 31];','    const bool packetMatches = got && pk.frame == frame;')
right=through(game,'GvSlot &sl = S->slot[1][b];','gvWriteEnd(&sl.seq);')
left=through(game,'GvSlot &sl = S->slot[0][c.b];','gvWriteEnd(&sl.seq);')
other=next(x for x in game.splitlines() if 'gvWriteBegin(&sl.seq); S->slotEpoch[s2][b]' in x)
admission=next(x for x in host.splitlines() if 'o.valid=xr_local_origin::image' in x)
cpp=r'''
#include <cwchar>
#include <cstdio>
#include <cstring>
#include "gotvr_shared.h"
#include "render_tracking.h"
#include "xr_local_origin.h"
using u32=uint32_t;using u64=uint64_t;
namespace vrin{struct BowUi{};struct GwArc{};}
'''+packet+r'''
static FramePkt g_ring[32]{},g_cur{};static GvShared shared{},*S=&shared;
static unsigned failures=0;
static void check(bool ok,const char*what){if(!ok){++failures;printf("FAIL: %s\n",what);}}
static void publishCaptured(u32 f){
'''+writer+r'''
}
static bool presentRead(u32 frame,FramePkt &output){
'''+reader+r'''
    output=pk;return packetMatches;
}
static void slotDepTo(GvSlot&,u32){}
namespace wmap{static void publishNativeAnchor(GvSlotX&,u32,bool){}}
static void publishRight(FramePkt pk){u32 b=0,ti=3,frame=pk.frame;u64 v=10;
'''+right+r'''
}
static void publishLeft(FramePkt pk){struct{u32 b=0,ti=0;}c;u32 frame=pk.frame;u64 v=10;
'''+left+r'''
}
static void publishOther(FramePkt pk,u32 fl,int s2){u32 b=1,ti=s2*3+1,tag=pk.frame;u64 v=11;auto &sl=S->slot[s2][b];
'''+other+r'''
    gvWriteEnd(&sl.seq);
}
static bool accepted(int eye,int buffer,u32 displayOrigin){
    struct{bool valid;u32 flags,localOrigin;}o{true,S->slot[eye][buffer].flags,S->slotLocalOrigin[eye][buffer]};
    bool originTimeValid=true;
'''+admission+r'''
    return o.valid;
}
int main(){
    S->texGen=1;S->hostRecenterSeq=27; // newest shared pose is deliberately not this captured frame
    for(u32 origin:{0u,1u,9u}){
        g_cur={};g_cur.frame=100+origin;g_cur.valid=true;g_cur.epoch=7;g_cur.nativePair=true;
        g_cur.pose.p[0]=10;g_cur.pose2.p[0]=20;g_cur.fov[0]=-.7f;g_cur.fov2[0]=-.8f;g_cur.ticket=42;
        g_cur.tracking.localOrigin=origin;g_cur.tracking.valid=1;g_cur.tracking.head.p[0]=2.5f;
        g_cur.tracking.hand[1].poseValid=21;g_cur.tracking.hand[1].grip.p[1]=1.2f;
        publishCaptured(g_cur.frame);FramePkt pk{};check(presentRead(g_cur.frame,pk),"matching captured packet read");
        check(pk.tracking.localOrigin==origin,"Present retains captured origin instead of zero/current shared origin");
        check(pk.tracking.valid==1 && pk.tracking.head.p[0]==2.5f && pk.tracking.hand[1].grip.p[1]==1.2f,"Present retains complete captured tracking sample");
        check(pk.pose.p[0]==10 && pk.pose2.p[0]==20 && pk.fov[0]==-.7f && pk.fov2[0]==-.8f && pk.ticket==42,"existing render eye poses/frusta/ticket unchanged by tracking copy");
        publishRight(pk);publishLeft(pk);
        check(S->slot[0][0].pose.p[0]==10 && S->slot[1][0].pose.p[0]==20,"published eye poses remain captured eye poses, not tracking head");
        for(int eye=0;eye<2;++eye){check(accepted(eye,0,origin),"native spatial image admitted at its captured origin");check(!accepted(eye,0,origin+1),"native stale origin still refused");}
        for(int route=0;route<4;++route){pk.afwRender=route==3;pk.nativePair=route<2; // native non-r2, AER, AFW share this publisher
            for(int eye=0;eye<2;++eye){publishOther(pk,0,eye);check(accepted(eye,1,origin),"other producer spatial image admitted at captured origin");check(!accepted(eye,1,origin+1),"other producer stale origin refused");}}
    }
    g_cur.valid=false;g_cur.flat=true;publishCaptured(g_cur.frame);FramePkt pk{};check(presentRead(g_cur.frame,pk),"flat packet read");
    publishOther(pk,GV_SLOT_FLAT|GV_SLOT_THEATER,0);
    check(S->slotLocalOrigin[0][1]==UINT32_MAX && accepted(0,1,99),"flat theatre retains nonspatial origin exemption");
    check(!presentRead(g_cur.frame+32,pk),"overwritten/mismatched ring frame refused");
    auto &r=g_ring[g_cur.frame&31];gvWriteBegin(&r.seq);check(!presentRead(g_cur.frame,pk),"in-progress packet publication refused");gvWriteEnd(&r.seq);
    printf("Present tracking transport: %u failure(s)\n",failures);return failures?1:0;
}
'''
src=out/'present_tracking.cpp';src.write_text(cpp);exe=out/'present_tracking.exe'
compiler=a.compiler/'clang++.exe' if a.compiler.is_dir() else a.compiler
subprocess.run([str(compiler),'-std=c++17','-O2','-static','-I'+str(root/'mod/src'),'-I'+str(root/'deps/openxr/include'),str(src),'-o',str(exe)],check=True)
r=subprocess.run([str(exe)],capture_output=True,text=True);(out/'result.txt').write_text(r.stdout+r.stderr)
(out/'source-hashes.json').write_text(json.dumps({name:hashlib.sha256(value.encode()).hexdigest() for name,value in {'FramePkt':packet,'writer':writer,'reader':reader,'native-right':right,'native-left':left,'other-publisher':other,'host-admission':admission}.items()},indent=2))
print(r.stdout+r.stderr,end='');raise SystemExit(r.returncode)
