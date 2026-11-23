#pragma once
#include "gotvr_shared.h"
namespace native_candidate {
struct Snapshot {
    uint32_t eye=0,buffer=0,seq=0,gen=0,epoch=0,frame=0,tex=0;
    uint64_t fence=0;
    uint32_t localOrigin=0;
};
inline bool read(GvShared *s,uint32_t eye,uint32_t buffer,Snapshot &o) {
    if(!s || eye>1 || buffer>2)return false;
    auto &slot=s->slot[eye][buffer];
    return gvRead(&slot.seq,[&]{o={eye,buffer,uint32_t(slot.seq),slot.gen,
        s->slotEpoch[eye][buffer],slot.frame,slot.tex,slot.fence,s->slotLocalOrigin[eye][buffer]};});
}
inline bool same(const Snapshot &a,const Snapshot &b) {
    return a.eye==b.eye && a.buffer==b.buffer && a.seq==b.seq && a.gen==b.gen &&
        a.epoch==b.epoch && a.frame==b.frame && a.tex==b.tex && a.fence==b.fence && a.localOrigin==b.localOrigin;
}
// Metadata discovery does not borrow every image. Only the selected pair is
// claimed, then BOTH snapshots are revalidated under their seqlocks/leases.
// A racing writer causes bounded refusal; no stale pixels are ever consumed.
template<class Take,class Owns,class DropUnread>
bool borrowPair(GvShared *s,uint32_t generation,const Snapshot (&p)[2],
                Take take,Owns owns,DropUnread dropUnread) {
    if(!s || !generation || p[0].gen!=generation || p[1].gen!=generation ||
       p[0].frame!=p[1].frame || p[0].epoch!=p[1].epoch || p[0].localOrigin!=p[1].localOrigin ||
       p[0].tex>=GV_TEXCOUNT || p[1].tex>=GV_TEXCOUNT)return false;
    const bool had[2]={owns(p[0].tex),owns(p[1].tex)};
    bool ok=take(p[0].tex) && take(p[1].tex);
    for(int e=0;e<2 && ok;++e){Snapshot now;
        ok=read(s,p[e].eye,p[e].buffer,now) && same(p[e],now) && owns(p[e].tex);
    }
    // A scene/recenter boundary may advance the global epoch before any slot
    // is republished. Matching old slot epochs alone cannot admit that pair.
    ok=ok && uint32_t(s->texGen)==generation && uint32_t(s->renderEpoch)==p[0].epoch;
    if(!ok)for(int e=0;e<2;++e)if(!had[e])dropUnread(p[e].tex);
    return ok;
}
}
