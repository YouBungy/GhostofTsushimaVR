#pragma once
#include "contact_constraints.h"

// Only pose-job facts. A single observation ends at the actual skin palette,
// including contact and recoil, and never drives interaction or animation.
namespace grip_trace {
using namespace contact_constraints;
struct Pose {
    uint64_t sample=0,arm=0,rig=0;
    unsigned origin=0,epoch=0,flags=0;
    V input{},target{},fist{},tip{},aim{},weighted{},axis{};
    float offHilt=0;V beforeContact{};unsigned path=0,blocked=32;
};
struct Row {
    uint64_t time=0;float dt=0,raw=0,want=0,hand=0,tip=0,err=0,hilt=0,turn=0,weighted=0,shown=0,skew=0;
    unsigned flags=0;float pre=-1;unsigned path=0,blocked=32;
};
struct Watch {
    Pose prev{};Row before{},prior{},peak{},after{};
    uint64_t lastLog=0,begin=0;
    unsigned n=0,repeats=0,missing=0,async=0;
    float worst=0;
    unsigned angularHolds=0,consecutive=0,longest=0,pairs=0;
    float pairDelta=0;
    void clear(){*this={};}
    void lost(){++missing;prev={};before={};consecutive=0;}
    static float arc(V a,V b){return length(sub(a,b))*57.29578f;}
    bool sample(const Pose& p,uint64_t now){
        if(!p.sample || !finite(p.input)||!finite(p.target)||!finite(p.fist)||!finite(p.tip)||
           !unit(p.axis)||!unit(p.aim)||!unit(p.weighted)||!std::isfinite(p.offHilt)){
            lost();return false;
        }
        if(prev.sample && (p.epoch!=prev.epoch||p.origin!=prev.origin||p.rig!=prev.rig||
           p.sample<prev.sample||p.sample-prev.sample>100000000ull))clear();
        if(!begin)begin=now;
        if(!prev.sample){prev=p;return false;}
        if(p.sample==prev.sample){
            ++repeats;
            if(p.flags&128u){++pairs;pairDelta=std::fmax(pairDelta,arc(prev.axis,p.axis));}
            return false;
        }
        Row r;r.time=now;r.dt=(p.sample-prev.sample)*1e-6f;r.path=p.path;r.blocked=p.blocked;
        r.flags=p.flags;r.raw=length(sub(p.input,prev.input));
        r.want=length(sub(p.target,prev.target));r.hand=length(sub(p.fist,prev.fist));
        r.tip=length(sub(p.tip,prev.tip));r.err=length(sub(p.target,p.fist));r.hilt=p.offHilt;
        r.turn=arc(prev.aim,p.aim);r.weighted=arc(prev.weighted,p.weighted);r.shown=arc(prev.axis,p.axis);
        if(unit(prev.beforeContact)&&unit(p.beforeContact)){
            r.pre=arc(prev.beforeContact,p.beforeContact);
            // Retain the raw count even when a later sample scores higher.
            // This identifies an unchanged rendered axis, not its cause.
            if(r.pre>2.f && r.shown<.05f){
                ++angularHolds;longest=std::max(longest,++consecutive);
            }else consecutive=0;
        }else consecutive=0;
        r.skew=p.arm?float(int64_t(p.sample)-int64_t(p.arm))*1.e-6f:-999.f;
        if(p.arm!=p.sample)++async;
        ++n;
        const float halt=(r.raw>r.dt*.045f && r.want>r.dt*.04f && r.hand<.25f*r.want)?r.want:0.f;
        const float stuck=(r.weighted>r.dt*.13f && r.shown<r.weighted*.22f)?r.weighted:0.f;
        const float score=std::fmax(halt*10,stuck*4)+std::fmax(r.hilt*2,r.err);
        if(peak.time&&!after.time)after=r;
        if(!peak.time||score>worst){prior=before;peak=r;worst=score;after={};}
        before=r;prev=p;
        return after.time && now>=lastLog+1000 && (worst>=10 || (now>=begin+4000));
    }
    void emitted(uint64_t now){
        n=repeats=missing=async=angularHolds=pairs=0;longest=consecutive;pairDelta=0;prior=peak=after={};worst=0;lastLog=begin=now;
    }
};
}
