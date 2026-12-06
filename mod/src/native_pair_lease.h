#pragma once
#include "gotvr_shared.h"
// The split native render reserves BOTH destinations before copying its first
// eye. Independent round-robin allocation can evict opposite halves of different
// pending pairs while the host briefly inspects the slots. A lease protects GPU
// ownership; this reservation additionally protects pair identity.
struct GvNativePairWrite {
    GvShared *shared=nullptr;uint32_t generation=0,epoch=0,frame=0;
    int pending=-1;
    void cancel() {
        if(shared && pending>=0){GvLeaseAtomic a{&shared->imageLease[pending]};
            image_lease::release(a,generation,image_lease::Writer);}
        shared=nullptr;pending=-1;generation=epoch=frame=0;
    }
    void boundary(GvShared *s,bool enabled,int phase,uint32_t ep,uint32_t fr) {
        if(!enabled || phase==0 || s!=shared || !s || generation!=(uint32_t)s->texGen ||
           ep!=epoch || fr-frame!=1)cancel();
    }
    int first(GvWriteLease &write,int eye,uint32_t ep,uint32_t fr) {
        cancel();auto *s=write.shared;
        if(!s || eye<0 || eye>1 || !write.generation || write.index>=0)return -1;
        // Recycle oldest complete storage first. Slot numbers need not match the
        // display history when entering from the previous independent allocator.
        const uint64_t ack=s->nativeFgPace ? (uint64_t)InterlockedCompareExchange64(&s->nativeFgAccepted,0,0) : 0;
        const uint32_t previous=uint32_t(ack);
        const bool guided=previous && uint32_t(ack>>32)==ep && int32_t(fr-previous)>0;
        uint32_t age[3]{},nextFrame=0;int order[3]={0,1,2},nextSlot=-1;
        for(int b=0;b<3;b++){
            uint32_t native[2]{};
            for(int e=0;e<2;e++){
                auto &slot=s->slot[e][b];
                uint32_t f=0,epochRead=0,generationRead=0,flags=0;uint64_t fence=0;
                if(!gvRead(&slot.seq,[&]{f=slot.frame;epochRead=s->slotEpoch[e][b];
                    if(guided){generationRead=slot.gen;flags=slot.flags;fence=slot.fence;}}))continue;
                if(epochRead!=ep)continue;
                if(int32_t(f-age[b])>0)age[b]=f;
                if(guided && generationRead==write.generation && fence &&
                   (flags&GV_SLOT_NATIVE) && !(flags&(GV_SLOT_FLAT|GV_SLOT_THEATER)))native[e]=f;
            }
            if(native[0] && native[0]==native[1] && int32_t(native[0]-previous)>0 &&
               (nextSlot<0 || int32_t(native[0]-nextFrame)<0)){nextSlot=b;nextFrame=native[0];}
        }
        // The host is about to borrow its oldest complete guided continuation.
        // Prefer recycling stale or newer storage. If it is the only writable
        // pair, keep the normal nonblocking producer and its real gap/reset.
        for(int i=0;i<3;i++)for(int j=i+1;j<3;j++)
            if(order[i]==nextSlot || (order[j]!=nextSlot && int32_t(age[order[j]]-age[order[i]])<0)){
                const int tmp=order[i];order[i]=order[j];order[j]=tmp;
            }
        for(int b:order){
            GvLeaseAtomic a{&s->imageLease[eye*3+b]},other{&s->imageLease[(1-eye)*3+b]};
            if(!image_lease::claim(a,write.generation,image_lease::Writer))continue;
            if(!image_lease::claim(other,write.generation,image_lease::Writer)){
                image_lease::release(a,write.generation,image_lease::Writer);continue;
            }
            write.index=eye*3+b;shared=s;generation=write.generation;epoch=ep;frame=fr;
            pending=(1-eye)*3+b;return b;
        }
        return -1; // No waiting, no overwriting a host/GPU borrow.
    }
    int second(GvWriteLease &write,int eye,uint32_t ep,uint32_t fr) {
        if(pending<0 || shared!=write.shared || generation!=write.generation ||
           ep!=epoch || fr-frame!=1 || pending/3!=eye || write.index>=0){cancel();return -1;}
        GvLeaseAtomic a{&shared->imageLease[pending]};
        if(a.load()!=image_lease::token(generation,image_lease::Writer)){cancel();return -1;}
        write.index=pending;const int b=pending%3;
        // Ownership transferred to this copy's scoped lease, not released here.
        shared=nullptr;pending=-1;generation=epoch=frame=0;return b;
    }
};
