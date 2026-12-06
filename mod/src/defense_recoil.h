#pragma once
#include "avatar_rig.h"
#include "contact_geometry.h"
#include "tsushimavr_recoil.h"
#include "third_party/cyberpunk-vr/visual_contact.h"
#include <array>
#include <atomic>
#include <mutex>

// One deterministic copy of each reference spring response, sampled by impact age.
namespace defense_recoil {
using namespace contact_constraints;
inline constexpr uint64_t lifetimeMs=520;
inline constexpr float maxTurn=.13962634f; // eight degrees, including simultaneous blows
inline float strength(int outcome){
    switch(outcome){case 9:return .104719755f;case 10:return .06981317f;case 11:return .02908882f;default:return 0;}
}
inline unsigned profileFor(int outcome,bool twoHands){
    return static_cast<unsigned>(outcome-9)*2u+static_cast<unsigned>(twoHands);
}
struct SpringProfiles {
    std::array<std::array<float,lifetimeMs>,6> turn{};
    SpringProfiles(){
        const float blade[3]={0,0,1},incoming[3]={1,0,0};
        for(int outcome=9;outcome<=11;++outcome){
            for(bool twoHands:{false,true}){
                tsushimavr_recoil::Recoil spring;
                const float amplitude=strength(outcome)*(twoHands?tsushimavr_recoil::kBothHands:1.f);
                spring.Push(blade,incoming,amplitude);
                auto &samples=turn[profileFor(outcome,twoHands)];
                for(size_t age=1;age<samples.size();++age){
                    float result[3]{};
                    spring.Update(tsushimavr_recoil::kStep,result);
                    samples[age]=result[1];
                }
            }
        }
    }
};
struct TrackedBlade {
    avatar_rig::Owner owner{};uint64_t at=0;V guard{},tip{},face{};
    bool current(avatar_rig::Owner rig,uint64_t now)const{
        return owner.matches(rig)&&at&&now>=at&&now-at<=150&&finite(guard)&&finite(tip)&&length(sub(tip,guard))>.001f;
    }
    bool deflection(V incoming,V &out)const{
        V way,move;
        if(!contact_geometry::normal(sub(tip,guard),way)||!contact_geometry::normal(incoming,move))return false;
        if(length(contact_geometry::cross(way,move))>.05f){out=move;return true;}
        // An axial incoming blow has no inferred left/right side. Use the
        // measured flat of the actual held sword for the confirmed guard.
        return contact_geometry::normal(sub(face,mul(way,dot(face,way))),out);
    }
};
// Reuse successful game weapon-pose reads. Sampling never looks up an enemy
// or requests a skeleton just to produce a visual accent.
class EnemyMotion {
    struct Pair {uintptr_t actor=0;uint64_t epoch=0,oldAt=0,at=0;V oldA{},oldB{},a{},b{};};
    std::array<Pair,16> pairs{};
    std::mutex guard;
public:
    void observe(uintptr_t actor,uint64_t epoch,uint64_t at,V a,V b){
        if(!actor||!epoch||!at||!finite(a)||!finite(b))return;
        std::unique_lock<std::mutex> lock(guard,std::try_to_lock);if(!lock.owns_lock())return;
        Pair *slot=&pairs[0];
        for(auto &p:pairs){
            if(p.actor==actor&&p.epoch==epoch){slot=&p;break;}
            if(p.at<slot->at)slot=&p;
        }
        if(slot->actor!=actor||slot->epoch!=epoch)*slot={actor,epoch};
        if(at<=slot->at||at-slot->at<4)return;
        slot->oldAt=slot->at;slot->oldA=slot->a;slot->oldB=slot->b;
        slot->at=at;slot->a=a;slot->b=b;
    }
    bool direction(uintptr_t actor,uint64_t epoch,uint64_t now,V nearPoint,float units,V &out){
        if(!finite(nearPoint)||!std::isfinite(units)||units<=0)return false;
        std::unique_lock<std::mutex> lock(guard,std::try_to_lock);if(!lock.owns_lock())return false;
        for(const auto &p:pairs)if(p.actor==actor&&p.epoch==epoch&&p.oldAt&&now>=p.at&&
                now-p.at<=80&&p.at-p.oldAt<=100){
            const V axis=sub(p.b,p.a);const float size=dot(axis,axis);
            if(size<.0001f)return false;
            const float along=std::clamp(dot(sub(nearPoint,p.a),axis)/size,0.f,1.f);
            const V motion=add(mul(sub(p.a,p.oldA),1-along),mul(sub(p.b,p.oldB),along));
            const float speed=length(motion)*1000.f/(units*float(p.at-p.oldAt));
            return speed>=.25f&&speed<=25.f&&contact_geometry::normal(motion,out);
        }
        return false;
    }
};
// Native reaction callbacks can arrive before the next valid right-hand pose,
// or after the defense-query logger has moved to another enemy.
class Confirmations {
public:
    struct Blow {
        uintptr_t actor=0,component=0;uint64_t epoch=0,first=0,at=0;
        uint32_t instance=0;int outcome=0;bool pending=false;
    };
private:
    std::array<Blow,16> rows{};
    size_t next=0;
    std::atomic<bool> waiting{false};
    std::atomic<uint64_t> latestImpact{0};
    std::mutex guard;
public:
    void record(uintptr_t actor,uintptr_t component,uint32_t instance,uint64_t epoch,
                uint64_t first,uint64_t at,int outcome){
        if(!actor||!epoch||!at||!strength(outcome))return;
        std::lock_guard<std::mutex> lock(guard);
        for(auto &r:rows){
            if(r.actor!=actor||r.epoch!=epoch||at<r.at)continue;
            const bool sameQuery=first&&r.first&&first==r.first;
            const bool sameNative=component&&component==r.component&&instance==r.instance&&
                                  (!first||!r.first)&&at-r.at<=175;
            const bool sameCallback=!component&&!r.component&&(!first||!r.first)&&at-r.at<=20;
            if(at!=r.at&&!sameQuery&&!sameNative&&!sameCallback)continue;
            if(!r.first)r.first=first;
            if(r.pending)r.outcome=std::max(r.outcome,outcome);
            return;
        }
        rows[next++%rows.size()]={actor,component,epoch,first,at,instance,outcome,true};
        if(at>latestImpact.load(std::memory_order_relaxed))latestImpact.store(at,std::memory_order_release);
        waiting.store(true,std::memory_order_release);
    }
    bool recentImpact(uint64_t epoch,uint64_t now,uint64_t maxAge){
        const auto latest=latestImpact.load(std::memory_order_acquire);
        if(!latest || (now>=latest && now-latest>maxAge))return false;
        std::lock_guard<std::mutex> lock(guard);
        for(const auto& blow:rows)
            if(blow.epoch==epoch && blow.at && now>=blow.at && now-blow.at<=maxAge)return true;
        return false;
    }
    template<class F> void deliver(uint64_t epoch,uint64_t now,F publish){
        if(!waiting.load(std::memory_order_acquire))return;
        std::lock_guard<std::mutex> lock(guard);
        bool remaining=false;
        for(auto &r:rows)if(r.pending){
            if(r.epoch!=epoch||now<r.at||now-r.at>175||publish(r))r.pending=false;
            else remaining=true;
        }
        waiting.store(remaining,std::memory_order_release);
    }
};
struct Event {uint64_t at=0,stream=0;uintptr_t attacker=0;avatar_rig::Owner owner{};V axis{};unsigned profile=0;};
using Events=std::array<Event,8>;
class Mailbox {
    std::mutex guard;
    Events slots{};
    size_t next=0;
    std::atomic<uint64_t> recent{0},shown{0};
public:
    bool active(uint64_t now)const{
        const uint64_t at=recent.load(std::memory_order_acquire);
        return at&&now>=at&&now-at<lifetimeMs;
    }
    bool publish(avatar_rig::Owner owner,uintptr_t attacker,uint64_t stream,uint64_t at,
                 int nativeOutcome,V blade,V inward,bool twoHands){
        V way,move,axis;
        const float angle=strength(nativeOutcome)*(twoHands?.6f:1.f);
        if(!owner.valid()||!attacker||!stream||!at||!angle||
           !contact_geometry::normal(blade,way)||!contact_geometry::normal(inward,move))return false;
        const V tangent=contact_geometry::cross(way,move);
        if(length(tangent)<=.05f||!contact_geometry::normal(tangent,axis))return false;
        std::lock_guard<std::mutex> lock(guard);
        for(const auto &old:slots)
            if(old.at&&old.owner.matches(owner)&&old.attacker==attacker&&old.stream==stream)return false;
        slots[next++%slots.size()]={at,stream,attacker,owner,axis,profileFor(nativeOutcome,twoHands)};
        recent.store(std::max(at,recent.load(std::memory_order_relaxed)),std::memory_order_release);
        return true;
    }
    void noteShown(const Events &events,avatar_rig::Owner owner,uint64_t at,uint64_t after){
        uint64_t applied=0;
        for(const auto &e:events)if(e.at>after&&e.at<=at&&at-e.at<lifetimeMs&&e.owner.matches(owner))applied=std::max(applied,e.at);
        if(applied>shown.load(std::memory_order_relaxed))shown.store(applied,std::memory_order_release);
    }
    uint64_t lastShown()const{return shown.load(std::memory_order_acquire);}
    void read(Events &last){
        std::unique_lock<std::mutex> lock(guard,std::try_to_lock);
        if(lock.owns_lock())last=slots;
    }
};
inline V angleAt(const Events &events,avatar_rig::Owner owner,uint64_t now,uint64_t after=0){
    static const SpringProfiles spring;
    V total{};
    for(const auto &e:events)if(e.at>after&&e.at<=now&&now-e.at<lifetimeMs&&e.owner.matches(owner))
        total=add(total,mul(e.axis,spring.turn[e.profile][now-e.at]));
    const float magnitude=length(total);
    if(magnitude>maxTurn)total=mul(total,maxTurn/magnitude);
    return total;
}
}
