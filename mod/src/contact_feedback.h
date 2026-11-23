#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

// Collision feedback consumes accepted contacts, never raw controller motion.
// All velocities are metres/second in the same frame. The collider's outward
// normal points toward the hand/weapon. Use the contact-point velocity (including
// weapon rotation), minus the contacted surface's velocity.
namespace contact_feedback {
struct Vec3 { float x=0, y=0, z=0; };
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
inline Pulse impact(float speed, float strength=1) {
    if (!std::isfinite(speed) || !std::isfinite(strength) || speed<.10f || strength<=0) return {};
    const float severity=std::clamp((speed-.10f)/2.90f,0.0f,1.0f);
    return {std::clamp((.12f+.88f*severity)*strength,0.0f,1.0f),
            uint32_t(12.0f+53.0f*severity)};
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
    bool motionKnown=true;
};
inline float approachSpeed(const Contact &contact){
    return contact.motionKnown?approachSpeed(contact.velocity,contact.surfaceVelocity,contact.normal):0;
}

// A hand/weapon can touch several surfaces at once. Keep all contacts in the
// episode, not just whichever normal happens to be strongest this frame. That
// prevents a corner or a multi-part weapon from creating repeated false bumps.
struct BatchGate {
    static constexpr unsigned capacity=16;
    struct Seen { uint64_t surface=0, absentAt=0; bool absent=false; } seen[capacity]{};
    uint64_t sample=0, epoch=0, pulseAt=0;
    bool have=false, emitted=false;
    void reset() { *this={}; }
    Pulse step(uint64_t now, uint64_t identity, bool enabled, bool valid,
               const Contact *contacts, unsigned count, float strength=1) {
        if (!enabled || !valid || count>capacity || (count && !contacts)) { reset(); return {}; }
        for (unsigned i=0;i<count;++i) {
            const auto &c=contacts[i];
            const float n2=c.normal.x*c.normal.x+c.normal.y*c.normal.y+c.normal.z*c.normal.z;
            if (!c.surface || !finite(c.velocity) || !finite(c.surfaceVelocity) ||
                !finite(c.normal) || !std::isfinite(n2) || n2<1e-10f) { reset(); return {}; }
        }
        const bool fresh=!have || identity!=epoch || now<sample || now-sample>250;
        if (!fresh && now==sample) return {};
        if (fresh) { reset(); have=true; epoch=identity; }
        sample=now;
        float hardest=0;
        // Reserve continuing contacts before inserting any new ones. Input
        // order must not evict an existing surface at the capacity boundary.
        for (auto &s:seen) {
            if (!s.surface) continue;
            bool present=false;
            for (unsigned i=0;i<count;++i) if (contacts[i].surface==s.surface) { present=true; break; }
            if (s.absent && now-s.absentAt>=25) s={};
            else if (present) s.absent=false;
            else if (!s.absent) { s.absent=true; s.absentAt=now; }
        }
        for (unsigned i=0;i<count;++i) {
            const auto &c=contacts[i]; bool known=false;
            for (const auto &s:seen) if (s.surface==c.surface) { known=true; break; }
            if (known) continue;
            for (unsigned j=i;j<count;++j) if (contacts[j].surface==c.surface)
                hardest=std::max(hardest,approachSpeed(contacts[j]));
            Seen *slot=nullptr;
            for (auto &s:seen) if (!s.surface) { slot=&s; break; }
            if (!slot) { reset(); return {}; } // incomplete contact history is not a new impact
            *slot={c.surface,0,false};
        }
        if (fresh || (emitted && now-pulseAt<90)) return {};
        const auto p=impact(hardest,strength);
        if (p.milliseconds) { pulseAt=now; emitted=true; }
        return p;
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
    Pulse take(uint64_t now) {
        const auto ms=level(now)>0 ? uint32_t(until-now) : 0u;
        const Pulse p{ms ? amplitude : 0,ms}; reset(); return p;
    }
};
} // namespace contact_feedback
