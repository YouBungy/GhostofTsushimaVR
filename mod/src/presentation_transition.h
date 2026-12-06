#pragma once
#include <cstdint>
#include <limits>
namespace presentation_transition {
enum Phase : uint32_t { none=0, worldGap=1, nativeReturn=2 };
// Presentation-only permission. This does not make old pixels current for any
// render, motion, depth, cut-history or producer-queue admission decision.
struct Record {
    uint32_t phase=none, serial=0, fromEpoch=0, epoch=0, gen=0, origin=0;
    uint64_t startedMs=0, deadlineMs=0;
};
inline uint64_t budgetMs(uint32_t milliHz) {
    // Gap alignment, the cut's deliberately discarded warm-up pair, a fresh
    // pair, then the consumer's opportunity to observe its completed copy.
    // Producer completion and host observation are independent boundaries;
    // counting only the first three expired during an ordinary cut warm-up.
    // Fixed at original entry, never renewed; 50..160ms for50..160Hz at2x.
    return milliHz>=50000 && milliHz<=160000 ? (8000000ull+milliHz-1)/milliHz : 0;
}
struct Producer {
    Record value{};
    uint32_t serial=0, armedEpoch=0, armedGen=0, armedOrigin=0;
    uintptr_t armedHero=0;
    bool armed=false, armedCinematic=false;
    void clear() { value={};armed=false;armedCinematic=false; }
    void observe(bool enabled,int world,bool blocked,bool cinematic,uintptr_t hero,
                 bool nativePacket,uint32_t packetEpoch,uint32_t gen,uint32_t origin,
                 uint32_t currentEpoch,uint32_t milliHz,uint64_t now) {
        if(!enabled || blocked || !hero || (world!=0 && world!=2)) { clear();return; }
        if(value.phase && (now<value.startedMs || now>=value.deadlineMs ||
            gen!=value.gen || origin!=value.origin || hero!=armedHero)) clear();
        if(world==2) {
            if(value.phase) {
                // On a camera cut the actor can leave mode 6 one tick before
                // the new shot is published. Keep the outgoing shot's bounded
                // display permission. A fresh pair, load or recenter still wins.
                if(!cinematic && !armedCinematic) clear();
                else value.phase=nativeReturn;
            }
            if(nativePacket && packetEpoch==currentEpoch && gen) {
                if(!value.phase)armedCinematic=cinematic;
                armed=true;armedHero=hero;armedEpoch=packetEpoch;armedGen=gen;armedOrigin=origin;
            }
        } else if(!value.phase && armed) {
            const uint64_t budget=budgetMs(milliHz);
            if(hero!=armedHero || gen!=armedGen || origin!=armedOrigin ||
               currentEpoch!=armedEpoch || !budget || now>std::numeric_limits<uint64_t>::max()-budget) {
                clear();return;
            }
            if(++serial==0)++serial;
            value={worldGap,serial,armedEpoch,currentEpoch,gen,origin,now,now+budget};
        }
        if(value.phase)value.epoch=currentEpoch;
    }
    void packet(uint32_t epoch) { if(value.phase)value.epoch=epoch; }
};
template<class Image> inline bool nativePair(const Image (&p)[2],uint32_t nativeFlag,uint32_t flatFlags) {
    return p[0].valid && p[1].valid && p[0].frame==p[1].frame && p[0].epoch==p[1].epoch &&
        (p[0].flags&nativeFlag) && (p[1].flags&nativeFlag) && !((p[0].flags|p[1].flags)&flatFlags);
}
template<class Image,class Owns>
inline bool hold(const Record &r,bool coherent,bool enabled,uint64_t now,uint32_t epoch,
                 uint32_t gen,uint32_t origin,bool originValid,bool leftReleased,bool rightReleased,
                 const Image (&shown)[2],const Image (&pick)[2],Owns owns,
                 uint32_t nativeFlag,uint32_t flatFlags) {
    if(!coherent || !enabled || (r.phase!=worldGap && r.phase!=nativeReturn) || !r.serial ||
       !r.startedMs || now<r.startedMs || now>=r.deadlineMs || r.deadlineMs-r.startedMs>160 ||
       r.epoch!=epoch || r.gen!=gen || !originValid || r.origin!=origin ||
       !leftReleased || !rightReleased || !nativePair(shown,nativeFlag,flatFlags))return false;
    // A fresh complete pair always wins, including the first pair of the shot.
    if(nativePair(pick,nativeFlag,flatFlags) && pick[0].epoch==epoch &&
       (pick[0].epoch!=shown[0].epoch || pick[0].fence!=shown[0].fence || pick[1].fence!=shown[1].fence))return false;
    for(int e=0;e<2;++e)if(shown[e].epoch!=r.fromEpoch || shown[e].source.gen!=gen ||
        shown[e].localOrigin!=origin || !shown[e].fence || !shown[e].presentationRectValid || !owns(shown[e].tex))return false;
    // Do not turn an ordinary same-epoch native repeat into a transition.
    return epoch!=r.fromEpoch || ((pick[0].flags|pick[1].flags)&flatFlags)!=0;
}
struct Host {
    bool held=false;
    template<class Image,class Owns>
    bool select(const Record &r,bool coherent,bool enabled,uint64_t now,uint32_t epoch,
                uint32_t gen,uint32_t origin,bool originValid,bool leftReleased,bool rightReleased,
                const Image (&shown)[2],Image (&pick)[2],Owns owns,
                uint32_t nativeFlag,uint32_t flatFlags) {
        const bool keep=hold(r,coherent,enabled,now,epoch,gen,origin,originValid,
            leftReleased,rightReleased,shown,pick,owns,nativeFlag,flatFlags);
        if(keep){pick[0]=shown[0];pick[1]=shown[1];}
        else if((held || (!coherent && enabled)) && nativePair(pick,nativeFlag,flatFlags) && pick[0].epoch!=epoch &&
            pick[0].fence==shown[0].fence && pick[1].fence==shown[1].fence &&
            pick[0].tex==shown[0].tex && pick[1].tex==shown[1].tex) {
            // Expiry/cancellation is not permission to recapture the old epoch
            // as a fresh image. A pending real flat or native image wins above;
            // otherwise use the normal blank fallback until one arrives.
            pick[0].valid=pick[1].valid=false;
        }
        held=keep;return keep;
    }
};
}
