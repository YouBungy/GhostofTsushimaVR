#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include "contact_material.h"
#include "third_party/tsushimavr/TouchBuzz.h"

// Collision feedback consumes accepted contacts, never raw controller motion.
// All velocities are metres/second in the same frame. The collider's outward
// normal points toward the hand/weapon. Use the contact-point velocity (including
// weapon rotation), minus the contacted surface's velocity.
namespace contact_feedback {
struct Vec3 {
    float x=0, y=0, z=0;
    float &operator[](unsigned i){return i==0?x:(i==1?y:z);}
    float operator[](unsigned i)const{return i==0?x:(i==1?y:z);}
};
inline bool finite(Vec3 v) {
    return std::isfinite(v.x) && std::isfinite(v.y) && std::isfinite(v.z);
}
// World-space angular velocity is radians/second. A stationary wrist can still
// drive the tip of a rotating blade into a wall; wrist speed alone misses it.
inline Vec3 pointVelocity(Vec3 linear, Vec3 angular, Vec3 offset) {
    return {linear.x+angular.y*offset.z-angular.z*offset.y,
            linear.y+angular.z*offset.x-angular.x*offset.z,
            linear.z+angular.x*offset.y-angular.y*offset.x};
}
inline float approachSpeed(Vec3 pointVelocity, Vec3 surfaceVelocity, Vec3 normal) {
    if (!finite(pointVelocity) || !finite(surfaceVelocity) || !finite(normal)) return 0;
    const float length=std::sqrt(normal.x*normal.x+normal.y*normal.y+normal.z*normal.z);
    if (!std::isfinite(length) || length<1e-5f) return 0;
    const float speed=-((pointVelocity.x-surfaceVelocity.x)*normal.x+
                        (pointVelocity.y-surfaceVelocity.y)*normal.y+
                        (pointVelocity.z-surfaceVelocity.z)*normal.z)/length;
    return std::isfinite(speed) ? std::max(0.0f,speed) : 0;
}
struct Pulse { float amplitude=0; uint32_t milliseconds=0; };
struct ImpactSound {
    uint64_t surface=0;
    contact_material::Kind material=contact_material::Kind::None;
    bool hand=false;
    float speed=0;
    Vec3 position{};
    bool scabbard=false;
};
inline Pulse impact(float speed, float strength=1) {
    if (!std::isfinite(speed) || !std::isfinite(strength) || speed<.18f || strength<=0) return {};
    const float severity=std::clamp((speed-.18f)/2.82f,0.0f,1.0f);
    return {std::clamp((.06f+.36f*severity)*strength,0.0f,.42f),
            uint32_t(21.f+11.f*severity)};
}

// One state per physical hand; feed the strongest accepted contact once per
// fresh body update. Replayed stereo poses must not call this again. A held
// contact is a single episode even when the tracked controller keeps moving
// beyond the constrained hand. Brief solver gaps do not create repeated taps.
struct Gate {
    bool have=false, touching=false, emitted=false;
    uint64_t lastSample=0, lastPulse=0, clearSince=0, surface=0;
    void reset() { *this={}; }
    Pulse step(uint64_t now, bool enabled, bool sampleValid, bool contact,
               uint64_t surfaceId, float normalSpeed, float strength=1) {
        if (!enabled || !sampleValid || !std::isfinite(normalSpeed)) { reset(); return {}; }
        if (have && now==lastSample) return {}; // duplicate tick / second eye
        if (!have || now<lastSample || now-lastSample>250) {
            reset(); have=true; lastSample=now; touching=contact;
            surface=surfaceId; clearSince=contact ? 0 : now;
            return {}; // acquire/recenter/tracking recovery is not an impact
        }
        lastSample=now;
        if (!contact) {
            if (!clearSince) clearSince=now;
            if (now-clearSince>=25) { touching=false; surface=0; }
            return {};
        }
        clearSince=0;
        const bool entered=!touching || (surfaceId && surface && surfaceId!=surface);
        touching=true; surface=surfaceId;
        if (!entered || (emitted && now-lastPulse<90)) return {};
        const Pulse p=impact(normalSpeed,strength);
        if (p.milliseconds) { emitted=true; lastPulse=now; }
        return p;
    }
};

struct Contact {
    uint64_t surface=0; // stable owner identity, not a triangle/mesh-part index
    Vec3 velocity{}, surfaceVelocity{}, normal{};
    bool motionKnown=true, awaitingSecondSample=false;
    float maxSlide=0; // fastest tangential contact on this same surface
    float shownSlide=-1; // resolved material speed, if the solver has a previous pose
    bool handImpact=false,handDrag=false;
    contact_material::Kind sound=contact_material::Kind::None; Vec3 position{};
    bool supportPalmImpact=false,supportPalmDrag=false;
    bool impactMasked=false,dragMasked=false,soundMasked=false;
    float impactScale()const{return impactMasked?0.f:(handImpact?.5f:1.f);}
    float dragScale()const{return dragMasked?0.f:(handDrag?.35f:1.f);}
};
// Both controllers can feel one two-handed weapon, but a palm contact belongs
// to the hand that touched. The two winners can differ on the same surface.
// Give shared steel one spatial sound at its actual world contact point.
template<unsigned N>
inline unsigned gripMotorContacts(const Contact *source,unsigned count,bool support,Contact (&out)[N]) {
    if(count>N || (count && !source))return 0;
    unsigned used=0;
    for(unsigned i=0;i<count;++i){
        Contact c=source[i];
        // A solver-only correction stays silent when routing the same
        // contact to the other grip. Routing can only add exclusions.
        c.impactMasked|=c.handImpact && c.supportPalmImpact!=support;
        c.dragMasked|=c.handDrag && c.supportPalmDrag!=support;
        c.soundMasked|=c.impactMasked || (!c.handImpact && support);
        if(!c.impactMasked || !c.dragMasked)out[used++]=c;
    }
    return used;
}
inline float approachSpeed(const Contact &contact){
    return contact.motionKnown?approachSpeed(contact.velocity,contact.surfaceVelocity,contact.normal):0;
}

inline float slidingSpeed(const Contact &c) {
    if (!c.motionKnown) return 0;
    if (c.shownSlide>=0) return c.shownSlide;
    const Vec3 v{c.velocity.x-c.surfaceVelocity.x,c.velocity.y-c.surfaceVelocity.y,c.velocity.z-c.surfaceVelocity.z};
    const float n2=c.normal.x*c.normal.x+c.normal.y*c.normal.y+c.normal.z*c.normal.z;
    if (!finite(v) || !std::isfinite(n2) || n2<1e-10f) return 0;
    const float along=(v.x*c.normal.x+v.y*c.normal.y+v.z*c.normal.z)/n2;
    const Vec3 t{v.x-along*c.normal.x,v.y-along*c.normal.y,v.z-along*c.normal.z};
    return std::max(c.maxSlide,std::sqrt(t.x*t.x+t.y*t.y+t.z*t.z));
}
inline float scrapeLevel(float speed) {
    if (!std::isfinite(speed) || speed<=.10f) return 0;
    const float u=std::clamp((speed-.10f)/1.4f,0.f,1.f);
    return .16f*u;
}

// Continuous levels at or below .02 are silent in the OpenXR mixer. Map
// confirmed sliding above that floor, leaving room for a separate impact.
// The physical gate below still owns release, speed and hand/item weighting.
inline float motorScrape(float level) {
    if(!std::isfinite(level)||level<.005f)return 0;
    return .022f+.088f*std::clamp((level-.005f)/.155f,0.f,1.f);
}

// A hand/weapon can touch several surfaces at once. Keep all contacts in the
// episode, not just whichever normal happens to be strongest this frame. That
// prevents a corner or a multi-part weapon from creating repeated false bumps.
struct BatchGate {
    static constexpr unsigned capacity=16;
    struct Seen {
        uint64_t surface=0,absentAt=0;bool absent=false;
        uint64_t pendingAt=0;Vec3 incoming{},normal{};float scale=1;
        contact_material::Kind sound=contact_material::Kind::None,sourceMaterial=contact_material::Kind::None;
        bool hand=false,supportHand=false; Vec3 position{};
        uint64_t measuredAt=0;
        Vec3 measuredPoint{},measuredNormal{};
        contact_material::Kind material=contact_material::Kind::None;
        float slide=0;
        bool palm=false,support=false;
        void observe(uint64_t time,const Contact &c){
            if(!c.motionKnown||c.shownSlide<0||!finite(c.position))return;
            measuredAt=time;measuredPoint=c.position;measuredNormal=c.normal;material=c.sound;
            slide=c.shownSlide;palm=c.handImpact;support=c.supportPalmImpact;
        }
        bool continues(uint64_t previous,float dt,const Contact &c)const{
            if(!absent || !previous || measuredAt!=previous || !c.motionKnown || c.shownSlide<0 ||
               c.sound==contact_material::Kind::None || material!=c.sound || c.handImpact!=palm ||
               (palm&&c.supportPalmImpact!=support) || !finite(c.position))return false;
            const auto dot=[](Vec3 a,Vec3 b){return a.x*b.x+a.y*b.y+a.z*b.z;};
            const float n2=dot(measuredNormal,measuredNormal),product=dot(measuredNormal,c.normal);
            if(product<=0 || product*product<.99f*n2*dot(c.normal,c.normal))return false;
            const Vec3 gap{c.position.x-measuredPoint.x,c.position.y-measuredPoint.y,c.position.z-measuredPoint.z};
            // A different coplanar tile counts as a continuation only if the
            // measured sliding point could physically reach it in this sample.
            const float normalGap=dot(gap,measuredNormal);
            const float step=.004f+std::min(.16f,std::max(slide,c.shownSlide)*dt);
            return normalGap*normalGap<=.003f*.003f*n2 && dot(gap,gap)<=step*step;
        }
    } seen[capacity]{};
    // Retain short absence hysteresis without holding an active slot hostage.
    // When even this history saturates, silence uncertain onsets only until
    // the displaced record would have expired. Held-contact state stays live.
    struct Released { uint64_t surface=0,until=0; } released[capacity*2]{};
    uint64_t overflowUntil=0;
    Seen *admit(uint64_t surface,uint64_t now,bool &resumed){
        resumed=now<overflowUntil;
        for(auto &r:released)if(r.surface==surface){
            resumed|=now<r.until;r={};break;
        }
        Seen *slot=nullptr;
        for(auto &s:seen){
            if(!s.surface){slot=&s;break;}
            if(s.absent&&(!slot||s.absentAt<slot->absentAt))slot=&s;
        }
        if(!slot)return nullptr;
        if(slot->surface){
            Released *old=&released[0];
            for(auto &r:released){
                if(r.until<=now){old=&r;break;}
                if(r.until<old->until)old=&r;
            }
            overflowUntil=std::max(overflowUntil,old->until);
            *old={slot->surface,slot->absentAt+75};
        }
        *slot={};slot->surface=surface;
        return slot;
    }
    uint64_t sampleNs=0, epoch=0, pulseAt=0;
    bool have=false, emitted=false;
    float scrape=0;
    tsv::touchbuzz::Hand scrapeSmoothing{};
    void reset() { *this={}; }
    bool discontinuous(uint64_t timeNs, uint64_t identity) const {
        return !have || identity!=epoch || timeNs<sampleNs || timeNs-sampleNs>250000000ull;
    }
    Pulse step(uint64_t nowMs, uint64_t identity, bool enabled, bool valid,
               const Contact *contacts, unsigned count, float strength=1) {
        return stepAt(nowMs*1000000ull,identity,enabled,valid,contacts,count,strength);
    }
    // The solver can accept two different poses within one Windows uptime tick.
    Pulse stepAt(uint64_t timeNs, uint64_t identity, bool enabled, bool valid,
                 const Contact *contacts, unsigned count, float strength=1, ImpactSound *onset=nullptr, ImpactSound *secondOnset=nullptr) {
        if (onset) *onset={};
        if (secondOnset) *secondOnset={};
        if (!enabled || !valid || count>capacity || (count && !contacts)) { reset(); return {}; }
        for (unsigned i=0;i<count;++i) {
            const auto &c=contacts[i];
            const float n2=c.normal.x*c.normal.x+c.normal.y*c.normal.y+c.normal.z*c.normal.z;
            if (!c.surface || !finite(c.velocity) || !finite(c.surfaceVelocity) ||
                !finite(c.normal) || !std::isfinite(n2) || n2<1e-10f) { reset(); return {}; }
        }
        const bool fresh=discontinuous(timeNs,identity);
        if (!fresh && timeNs==sampleNs) return {};
        if (fresh) { reset(); have=true; epoch=identity; }
        const float dt=fresh?0.f:float(timeNs-sampleNs)*1e-9f;
        const uint64_t previousTime=sampleNs;
        const float previousScrape=scrape;
        sampleNs=timeNs;
        const uint64_t now=timeNs/1000000ull;
        scrape=0;
        Pulse hardest{};
        struct RankedSound { ImpactSound hit{}; float gain=0; };
        RankedSound sounds[2]{};
        const auto bump=[&](uint64_t surface,float speed,float scale,contact_material::Kind material,bool hand,Vec3 position){
            const Pulse candidate=impact(speed,strength*scale);
            if (candidate.amplitude>hardest.amplitude) hardest=candidate;
            if (!onset || material==contact_material::Kind::None || !finite(position)) return;
            const float gain=contact_material::audibleGain(speed,hand);
            if(gain<=.001f)return;
            // Adjacent sample points on one object share its onset. Two genuine
            // surfaces in this body tick may each have an audible contact.
            for(auto &prior:sounds)if(prior.hit.surface==surface){
                if(gain<=prior.gain)return;
                prior={};break;
            }
            const RankedSound event{{surface,material,hand,speed,position},gain};
            if(gain>sounds[0].gain){
                if(sounds[0].hit.surface)sounds[1]=sounds[0];
                sounds[0]=event;
            }else if(gain>sounds[1].gain)sounds[1]=event;
        };
        // Reserve continuing contacts before inserting any new ones. Input
        // order must not evict an existing surface at the capacity boundary.
        for (auto &s:seen) {
            if (!s.surface) continue;
            bool present=false;
            for (unsigned i=0;i<count;++i) if (contacts[i].surface==s.surface) { present=true; break; }
            if (s.absent && now-s.absentAt>=75) s={};
            else if (present) s.absent=false;
            else if (!s.absent) { s.absent=true; s.absentAt=now; s.pendingAt=0; }
        }
        for (unsigned i=0;i<count;++i) {
            const auto &c=contacts[i];Seen *slot=nullptr;
            for(auto &s:seen)if(s.surface==c.surface){slot=&s;break;}
            if(!slot&&!fresh)for(auto &s:seen)if(s.continues(previousTime,dt,c)){
                s={};s.surface=c.surface;slot=&s;break;
            }
            // Adjacent colliders can form one continuous wall. A change of
            // collider identity must not interrupt measured material sliding.
            const bool continuedSlide=previousScrape>0 && c.shownSlide>0;
            if(!fresh && c.motionKnown && (slot||continuedSlide))
                scrape=std::max(scrape,scrapeLevel(slidingSpeed(c))*strength*c.dragScale());
            if(slot){
                // The native collector needs two samples to measure a new
                // obstacle. Keep the actual incoming velocity for at most
                // 50 ms so a short, verified impact can survive that delay.
                if(slot->pendingAt){
                    bool waiting=false;
                    if(now-slot->pendingAt<=50)for(unsigned j=0;j<count;++j){
                        const Contact &next=contacts[j];
                        if(next.surface!=slot->surface || next.handImpact!=slot->hand ||
                           (slot->hand && next.supportPalmImpact!=slot->supportHand) ||
                           next.sound!=slot->sourceMaterial)continue;
                        // The confirmed contact may have become a pose-only
                        // correction since the provisional sample was taken.
                        if(next.impactMasked)continue;
                        if(!next.motionKnown){waiting|=next.awaitingSecondSample;continue;}
                        const float alignment=slot->normal.x*next.normal.x+slot->normal.y*next.normal.y+slot->normal.z*next.normal.z;
                        const auto norm2=[](Vec3 v){return v.x*v.x+v.y*v.y+v.z*v.z;};
                        if(alignment<=0 || alignment*alignment<=.81f*norm2(slot->normal)*norm2(next.normal))continue;
                        bump(slot->surface,approachSpeed(slot->incoming,next.surfaceVelocity,slot->normal),slot->scale,next.soundMasked?contact_material::Kind::None:slot->sound,slot->hand,slot->position);
                        waiting=false;break;
                    }
                    if(!waiting)slot->pendingAt=0;
                }
                slot->observe(timeNs,c);
                continue;
            }
            bool resumed=false;
            slot=admit(c.surface,now,resumed);
            if(!slot)continue;
            if(resumed){slot->observe(timeNs,c);continue;}
            bool measured=false;float approach=0;
            for(unsigned j=i;j<count;++j)if(contacts[j].surface==c.surface){
                const auto &hit=contacts[j];
                const auto material=hit.soundMasked?contact_material::Kind::None:hit.sound;
                if(hit.motionKnown){measured=true;bump(hit.surface,approachSpeed(hit),hit.impactScale(),material,hit.handImpact,hit.position);}
                else if(hit.awaitingSecondSample&&!hit.impactMasked){
                    const float speed=approachSpeed(hit.velocity,{},hit.normal);
                    if(speed>approach){approach=speed;slot->incoming=hit.velocity;slot->normal=hit.normal;slot->scale=hit.impactScale();slot->sound=material;
                        slot->sourceMaterial=hit.sound;slot->hand=hit.handImpact;slot->supportHand=hit.supportPalmImpact;slot->position=hit.position;}
                }
            }
            if(!fresh&&!measured&&approach>=.18f)slot->pendingAt=now;
            slot->observe(timeNs,c);
        }
        // Direct MIT upstream port: endynamoo/tsushimavr TouchBuzz::Hand
        // (pinned source and license beside the header). It smooths only real
        // material sliding, never the impact onset. Rest/release resets the
        // filter immediately; upstream's proximity/pressure buzz is NOT used.
        // Upstream operates in normalized motor units. Our scrape lane has
        // only .16 headroom; normalize first so a gentle palm does not acquire
        // an extra deadband solely because that lane is intentionally quieter.
        if(scrape>0) scrape=.16f*scrapeSmoothing.Update(scrape/.16f,dt);
        else scrapeSmoothing={};
        // Two distinct objects can be struck inside the motor's recovery time.
        if (onset && !fresh) *onset=sounds[0].hit;
        if (secondOnset && !fresh) *secondOnset=sounds[1].hit;
        if (fresh || (emitted && now-pulseAt<130)) return {};
        if (hardest.milliseconds) { pulseAt=now; emitted=true; }
        return hardest;
    }
};

// Short feedback has its own floor and cannot replace a grab/charge envelope.
// The caller serializes access when a physics/animation worker publishes it.
struct Envelope {
    float amplitude=0;
    uint64_t began=0, until=0;
    void reset() { *this={}; }
    float level(uint64_t now) const { return now>=began && now<until ? amplitude : 0; }
    void add(uint64_t now, Pulse p) {
        if (!p.milliseconds || !std::isfinite(p.amplitude) || p.amplitude<=0) return;
        if (level(now)>p.amplitude) return; // never extend a stronger pulse with a weaker one
        began=now; until=now+std::min(p.milliseconds,65u); amplitude=std::clamp(p.amplitude,0.0f,1.0f);
    }
    // The XR input consumer can poll slower than a gentle tap's duration.
    // Deliver that tap once with its authored duration, but never replay a stale hit.
    Pulse takeImpact(uint64_t now) {
        const bool recent=until>began && now>=began && now-began<=60;
        const Pulse result{recent?amplitude:0, recent?uint32_t(until-began):0u};
        reset(); return result;
    }
    Pulse take(uint64_t now) {
        const auto ms=level(now)>0 ? uint32_t(until-now) : 0u;
        const Pulse p{ms ? amplitude : 0,ms}; reset(); return p;
    }
};
} // namespace contact_feedback
