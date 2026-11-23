#pragma once
#include <cstdint>
#include <cstring>
#include <cmath>
#include "avatar_rig.h"

// A frozen native actor does not generate a new animation pose. Keep its last
// authored pose separate from the render pose so controller updates never feed
// their own corrected matrices back into the next solve.
namespace tutorial_frozen_pose {
template<unsigned Capacity> struct Cache {
    struct Entry {
        const float *buffer=nullptr;
        unsigned count=0;
        uint64_t producer=0,sequence=0;
        bool modifiedKnown=false;
        float native[Capacity*16]{};
        float modified[Capacity*16]{};
    } entries[2];
    avatar_rig::Owner owner{};
    uint32_t renderEpoch=0;
    uint64_t sequence=0,appliedProducer=0;
    bool applied=false;

    void reset(){
        owner={};renderEpoch=0;sequence=0;appliedProducer=0;applied=false;
        for(auto &e:entries){e.buffer=nullptr;e.count=0;e.producer=e.sequence=0;e.modifiedKnown=false;}
    }
    bool same(const avatar_rig::Owner &o,uint32_t epoch)const{
        return owner.matches(o)&&renderEpoch==epoch;
    }
    bool capture(const avatar_rig::Owner &o,uint32_t epoch,uint64_t producer,
                 const float *pose,unsigned count,unsigned head){
        if(!o.valid()||o.joints!=int(count)||!epoch||!producer||!pose||
           !count||count>Capacity||head>=count)return false;
        if(!same(o,epoch)){reset();owner=o;renderEpoch=epoch;}
        // The mod collapses the head basis; a copied, already edited pose is
        // not a new native sample, even if the native job was invoked again.
        const float *h=pose+head*16;
        const float length=h[0]*h[0]+h[1]*h[1]+h[2]*h[2];
        if(!std::isfinite(length)||length<.0001f)return false;
        for(unsigned i=0;i<count*16;++i)if(!std::isfinite(pose[i]))return false;
        Entry *e=nullptr;
        for(auto &p:entries){
            if(p.modifiedKnown&&p.count==count&&
               !std::memcmp(p.modified,pose,count*64))return false;
            if(p.buffer==pose)e=&p;
        }
        if(!e){e=entries[0].sequence<=entries[1].sequence?&entries[0]:&entries[1];e->modifiedKnown=false;}
        e->buffer=pose;e->count=count;e->producer=producer;e->sequence=++sequence;
        std::memcpy(e->native,pose,count*64);return true;
    }
    void written(const avatar_rig::Owner &o,uint32_t epoch,const float *pose,unsigned count){
        if(!same(o,epoch)||!pose)return;
        for(auto &e:entries)if(e.buffer==pose&&e.count==count){
            std::memcpy(e.modified,pose,count*64);e.modifiedKnown=true;break;
        }
    }
    bool restore(const avatar_rig::Owner &o,uint32_t epoch,uint64_t producer,
                 uint64_t generation,float *pose,unsigned count){
        if(!generation||!producer||!same(o,epoch)||!pose||count!=unsigned(o.joints)||
           (applied&&producer<=appliedProducer))return false;
        const Entry *e=nullptr;
        for(const auto &p:entries){
            if(p.sequence&&p.producer>=producer)return false;
            if(p.buffer==pose&&p.count==count)e=&p;
        }
        // Fresh native animation already owns this producer. Never solve it a
        // second time, and never borrow another CPU slot's native history.
        if(!e||!e->sequence)return false;
        std::memcpy(pose,e->native,count*64);
        applied=true;appliedProducer=producer;return true;
    }
};
}
