#pragma once
#include "contact_scene.h"
#include <mutex>

// The animation-side boundary consumes an OWNED scene and final, caught-up
// world-space targets. It has no engine pointers, camera writes or native calls.
// The game's adapter supplies a body-tick time in the same monotonic clock as
// scene acquisition. An OpenXR prediction timestamp is NOT that clock.
namespace contact_runtime {
using contact_constraints::V;
using contact_constraints::Point;
using contact_constraints::Part;
using contact_constraints::Kind;
using contact_constraints::State;
using contact_constraints::Result;
using contact_constraints::finite;
using contact_constraints::length;
using contact_constraints::add;
using contact_constraints::sub;
using contact_constraints::mul;
using Scene=contact_scene::Scene;
struct Capsule {
    V a{},b{};float radius=0;
    // Optional fixed maximum length for a rigid, owned item. Sampling from its
    // actual length on every pose makes rounding at an interval boundary change
    // point count/radii and repeatedly reset continuous contact history.
    float lengthBound=0;
};
struct Hand {
    bool valid=false;
    V wrist{},palm{};float radius=.045f;
    uint64_t item=0; // held-item generation, not just its shape/point count
    Capsule weapon[8]{};unsigned weapons=0;
};
struct Frame {
    uint64_t epoch=0,tick=0,time=0; // body tick ID and monotonic nanoseconds
    bool hands=false,weapons=false;
    Hand hand[2];
    // The adapter explicitly joins a right-held hilt or a left-held bow/nocked
    // arrow. Both hands and every connected item then belong to one solve.
    // Merely touching a second item is not authorization to join the hands.
    bool support=false;
    unsigned holder=1;
};
struct Output {
    bool valid[2]{};
    V translation[2]{};
    Result contact[2]{};
    bool repeated=false;
};

// A complete source acquisition replaces the scene; a failed acquisition
// invalidates it instead of presenting a partially populated world as clear.
// Readers never wait for a native query or for BVH construction. The producer
// prepares outside this lock, and the reader's try-lock refuses a busy exchange.
class Exchange {
    std::mutex lock;
    std::shared_ptr<const Scene> current;
    uint64_t epoch=0,time=0;
public:
    bool publish(uint64_t generation,uint64_t sample,std::shared_ptr<const Scene> scene){
        std::lock_guard<std::mutex> guard(lock);
        if(!generation||!sample||generation<epoch||(epoch==generation&&sample<time))return false;
        epoch=generation;time=sample;
        const bool valid=scene&&scene->complete&&scene->epoch==epoch&&scene->time==time;
        current=valid?std::move(scene):nullptr;
        return valid;
    }
    std::shared_ptr<const Scene> read(uint64_t generation,uint64_t sample){
        std::unique_lock<std::mutex> guard(lock,std::try_to_lock);
        if(!guard.owns_lock()||generation!=epoch||sample<time||sample-time>100000000ull)return {};
        return current;
    }
};

struct Group {
    Point points[State::capacity]{};unsigned count=0;
    bool append(V p,float r,Part part){
        if(!finite(p)||!std::isfinite(r)||r<=0||r>.25f||count==State::capacity)return false;
        points[count++]={p,r,part};return true;
    }
    bool capsule(const Capsule &c){
        if(!finite(c.a)||!finite(c.b)||!std::isfinite(c.radius)||c.radius<=0||c.radius>.20f)return false;
        const float distance=length(sub(c.b,c.a));
        if(!std::isfinite(distance)||distance>3.f)return false;
        const float span=c.lengthBound>0?c.lengthBound:distance;
        if(!std::isfinite(c.lengthBound)||c.lengthBound<0||span>3.f||span<distance)return false;
        if(distance<.00001f)return append(c.a,c.radius,Part::Weapon);
        const unsigned intervals=unsigned(std::ceil(span/(2*c.radius)));
        if(intervals+1>State::capacity-count)return false;
        // Cover the WHOLE capsule, including the gaps between samples. At the
        // midpoint of each interval the capsule's outer radius is still covered.
        // Uninflated point samples can let a thin wall pass between blade points.
        const float halfStep=span/(2*intervals);
        const float radius=std::sqrt(c.radius*c.radius+halfStep*halfStep);
        for(unsigned i=0;i<=intervals;++i)
            if(!append(add(c.a,mul(sub(c.b,c.a),float(i)/intervals)),radius,Part::Weapon))return false;
        return true;
    }
    bool append(const Hand &h,bool hands,bool weapons){
        if(!h.valid||!finite(h.wrist)||!finite(h.palm)||h.weapons>8)return false;
        if(hands&&!append(h.palm,h.radius,Part::Hand))return false;
        if(weapons){
            if(h.weapons&&!h.item)return false;
            for(unsigned i=0;i<h.weapons;++i)if(!capsule(h.weapon[i]))return false;
        }
        return true;
    }
};

class Resolver {
    State state[2];
    uint64_t epoch=0,tick=0,time=0,item[2]{};
    bool support=false,hands=false,weapons=false;unsigned holder=1;
    Output last{};
    Frame previous{};
    static bool same(V a,V b){return a.x==b.x&&a.y==b.y&&a.z==b.z;}
    static bool same(const Hand &a,const Hand &b){
        if(a.valid!=b.valid||a.item!=b.item||a.weapons!=b.weapons||a.weapons>8)return false;
        if(!a.valid)return true;
        if(!same(a.wrist,b.wrist)||!same(a.palm,b.palm)||a.radius!=b.radius)return false;
        for(unsigned i=0;i<a.weapons;++i)if(!same(a.weapon[i].a,b.weapon[i].a)||
            !same(a.weapon[i].b,b.weapon[i].b)||a.weapon[i].radius!=b.weapon[i].radius||
            a.weapon[i].lengthBound!=b.weapon[i].lengthBound)return false;
        return true;
    }
public:
    void reset(){state[0].reset();state[1].reset();epoch=tick=time=item[0]=item[1]=0;
        support=hands=weapons=false;holder=1;last=contact_runtime::Output();previous={};}
    Output step(const Frame &f,const std::shared_ptr<const Scene> &scene){
        if(!f.epoch||!f.tick||!f.time||f.holder>1||(!f.hands&&!f.weapons)||!scene||!scene->complete||
           scene->epoch!=f.epoch||!scene->time||f.time<scene->time||f.time-scene->time>100000000ull){reset();return contact_runtime::Output();}
        const bool changed=epoch!=f.epoch||hands!=f.hands||weapons!=f.weapons||support!=f.support||(f.support&&holder!=f.holder)||
            item[0]!=f.hand[0].item||item[1]!=f.hand[1].item;
        if(!changed&&tick==f.tick){
            // Reuse is for the SAME publication, not another pose relabelled as
            // the second eye. Tracking loss or torn targets cannot reuse a grip.
            if(f.time!=time||!same(f.hand[0],previous.hand[0])||!same(f.hand[1],previous.hand[1])){reset();return contact_runtime::Output();}
            auto result=last;result.repeated=true;return result;
        }
        if(changed||f.tick<tick||f.time<=time||f.time-time>250000000ull){state[0].reset();state[1].reset();}
        Output out;
        contact_scene::QueryContext context{scene.get(),f.epoch,f.time,f.hands,f.weapons};
        const auto solve=[&](unsigned side,const Group &group){
            contact_constraints::Frame frame{f.epoch,f.time,f.hands,f.weapons,true,group.points,group.count};
            auto result=state[side].step(frame,contact_scene::query,&context);
            out.valid[side]=result.valid;out.translation[side]=result.translation;out.contact[side]=result;
        };
        const unsigned primary=f.support?f.holder:1,secondary=1-primary;
        Group group;
        const bool joined=f.support&&f.hand[primary].valid&&f.hand[secondary].valid&&f.hand[primary].item;
        if(f.support&&!joined){reset();return contact_runtime::Output();}
        if(group.append(f.hand[primary],f.hands,f.weapons)&&
           (!joined||group.append(f.hand[secondary],f.hands,f.weapons)))solve(primary,group);
        else state[primary].reset();
        if(joined){out.valid[secondary]=out.valid[primary];out.translation[secondary]=out.translation[primary];
            out.contact[secondary]=out.contact[primary];state[secondary].reset();}
        else {Group other;if(other.append(f.hand[secondary],f.hands,f.weapons))solve(secondary,other);else state[secondary].reset();}
        epoch=f.epoch;tick=f.tick;time=f.time;support=f.support;holder=f.holder;hands=f.hands;weapons=f.weapons;
        for(unsigned i=0;i<2;++i)item[i]=f.hand[i].item;
        last=out;previous=f;return out;
    }
};
}
