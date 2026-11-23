#pragma once
#include "contact_feedback.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

// Kinematic contact resolution in METRES. The tracked target remains immutable;
// only the wrist target given to IK is translated. Never feed the resolved pose
// back as tracking, move the camera, or calculate impact speed from a clamped hand.
// Geometry queries must perform a volume sweep, not disguise a centre ray as one.
namespace contact_constraints {
using V=contact_feedback::Vec3;
inline V add(V a,V b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
inline V sub(V a,V b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline V mul(V a,float s){return {a.x*s,a.y*s,a.z*s};}
inline float dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline float length(V a){return std::sqrt(dot(a,a));}
using contact_feedback::finite;
inline bool unit(V a){const auto q=dot(a,a);return finite(a)&&q>.98f&&q<1.02f;}

enum class Kind { World,Player,Living,Other,ActorAttachment };
enum class Part { Hand,Weapon };
inline bool accepts(Part part,Kind kind,bool hands,bool weapons){
    // Owner rule: new physical constraints must never stop hands or held items
    // on another actor's weapon, or change the existing parry/combat path.
    // Unclassified attachments are excluded conservatively, not guessed to be
    // body geometry. Native body colliders retain their own classification.
    if(kind==Kind::ActorAttachment)return false;
    return part==Part::Hand ? hands : weapons&&kind!=Kind::Living;
}
struct Point { V position{}; float radius=0; Part part=Part::Hand; };
struct Sweep {
    V from{},to{};float radius=0;Part part=Part::Hand;
    uint64_t fromTime=0,toTime=0; // owned body samples; zero is a static geometry query
};
struct Hit {
    bool touching=false;
    float fraction=1;             // centre sweep time, inclusive [0,1]
    V point{},normal{},surfaceVelocity{};
    uint64_t surface=0;           // stable owner, NOT triangle index
    Kind kind=Kind::World;
    bool motionKnown=true;
};
// Return false when unavailable/invalid, not for a successful miss. Normal is
// outward, point is ON the obstacle (not the swept sphere's centre).
using Query=bool (*)(void*,const Sweep*,unsigned,Hit*);
struct Plane { V normal{};float minimum=0; };
inline bool project(V &translation,const Plane *planes,unsigned count) {
    // All constraints, in deterministic order; deepest-only alternates at corners
    // and averaging makes contact softer when more points touch the same surface.
    if(count>64 || (count&&!planes) || !finite(translation))return false;
    for(unsigned pass=0;pass<16;++pass) {
        float largest=0;
        for(unsigned i=0;i<count;++i) {
            const auto &p=planes[i];
            if(!unit(p.normal)||!std::isfinite(p.minimum))return false;
            const float depth=p.minimum-dot(p.normal,translation);
            if(depth>0)translation=add(translation,mul(p.normal,depth));
            largest=std::max(largest,depth);
        }
        if(largest<=.0001f)return true;
    }
    // Opposed/incompatible surfaces cannot be solved by inventing a large offset.
    for(unsigned i=0;i<count;++i)if(planes[i].minimum-dot(planes[i].normal,translation)>.0005f)return false;
    return finite(translation);
}

struct Result {
    bool valid=false, constrained=false;
    V translation{};
    contact_feedback::Contact contacts[16]{};unsigned count=0;
};
struct Frame {
    uint64_t epoch=0,sample=0;     // sample is the actual pose time in nanoseconds
    bool hands=false,weapons=false,valid=false;
    const Point *points=nullptr;unsigned count=0;
    // Optional recovery placement, supplied by the body/held-item adapter. It
    // translates the WHOLE rigid group; every enabled volume is checked before
    // use. A chest/shoulder position is not assumed clear merely by its name.
    V seedTranslation{};bool hasSeed=false;
};
struct State {
    static constexpr unsigned capacity=64; // joined bow + arrow + both hand volumes
    uint64_t epoch=0,sample=0;
    unsigned count=0;bool have=false,hands=false,weapons=false;
    Point raw[capacity]{};V accepted[capacity]{};
    Result last{};
    void reset(){*this=State();}
    Result step(const Frame &frame,Query query,void *context) {
        if(!frame.valid||(!frame.hands&&!frame.weapons)||!query||!frame.points||
           !frame.sample||!frame.count||frame.count>capacity){reset();return Result();}
        for(unsigned i=0;i<frame.count;++i) {
            const auto &p=frame.points[i];
            if(!finite(p.position)||!std::isfinite(p.radius)||p.radius<=0||p.radius>.25f||
               (p.part!=Part::Hand&&p.part!=Part::Weapon)){reset();return Result();}
        }
        const bool fresh=!have||epoch!=frame.epoch||frame.sample<sample||
            frame.sample-sample>250000000ull||count!=frame.count||hands!=frame.hands||weapons!=frame.weapons;
        if(!fresh&&frame.sample==sample)return last; // stereo replay, no second physics step
        float dt=fresh?0:float(frame.sample-sample)*1e-9f;
        bool discontinuity=fresh;
        if(!fresh)for(unsigned i=0;i<count;++i) {
            const auto &a=raw[i],&b=frame.points[i];
            // Geometry/held-item changes need a new episode, even if count matches.
            if(a.part!=b.part||a.radius!=b.radius||length(sub(b.position,a.position))>40.f*dt)
                discontinuity=true;
        }
        if(discontinuity) {
            // A sweep starting inside a native solid may report no entry. Never
            // bless the tracked pose as an accepted starting point without an
            // overlap query. On recovery, test the complete translated weapon,
            // not just its wrist, then sweep toward the immutable raw target.
            const auto clear=[&](V translation){
                Sweep checks[capacity]{};Hit overlaps[capacity]{};unsigned n=0;
                for(unsigned i=0;i<frame.count;++i){const auto &p=frame.points[i];
                    if(!accepts(p.part,Kind::World,frame.hands,frame.weapons))continue;
                    const V position=add(p.position,translation);
                    checks[n++]={position,position,p.radius,p.part,frame.sample,frame.sample};
                }
                if(!n||!query(context,checks,n,overlaps))return false;
                for(unsigned i=0;i<n;++i)if(overlaps[i].touching)return false;
                return true;
            };
            V seed{};
            if(!clear(seed)){
                if(!frame.hasSeed||!finite(frame.seedTranslation)||length(frame.seedTranslation)>1.f||
                   !clear(frame.seedTranslation)){reset();return Result();}
                seed=frame.seedTranslation;
            }
            reset();have=true;epoch=frame.epoch;count=frame.count;dt=0;
            hands=frame.hands;weapons=frame.weapons;
            for(unsigned i=0;i<count;++i){raw[i]=frame.points[i];accepted[i]=add(raw[i].position,seed);}
        }
        Sweep sweeps[capacity]{};Hit hits[capacity]{};unsigned map[capacity]{},n=0;
        for(unsigned i=0;i<count;++i) {
            const auto &p=frame.points[i];
            if(!accepts(p.part,Kind::World,frame.hands,frame.weapons))continue;
            map[n]=i;sweeps[n++]={accepted[i],p.position,p.radius,p.part,dt>0?sample:frame.sample,frame.sample};
        }
        if(!n){reset();return Result();}
        Result result{};Plane planes[64]{};unsigned np=0;bool settled=false;
        // Resolve, then query the corrected path again. A closest-hit query can
        // hide a second wall behind the first; a single pass alternates at corners.
        for(unsigned iteration=0;iteration<8;++iteration){
          for(unsigned q=0;q<n;++q){sweeps[q].to=add(frame.points[map[q]].position,result.translation);hits[q]={};}
          if(!query(context,sweeps,n,hits)){reset();return Result();}
          for(unsigned q=0;q<n;++q) {
            const auto &h=hits[q];const auto i=map[q];const auto &p=frame.points[i];
            if(!h.touching)continue;
            if(!h.surface||!std::isfinite(h.fraction)||h.fraction<0||h.fraction>1||
               !finite(h.point)||!unit(h.normal)||!finite(h.surfaceVelocity)||
               !accepts(p.part,h.kind,frame.hands,frame.weapons)){reset();return Result();}
            const V normal=mul(h.normal,1/std::sqrt(dot(h.normal,h.normal)));
            const Plane plane{normal,dot(normal,sub(h.point,p.position))+p.radius+.001f};
            unsigned planeIndex=0;
            for(;planeIndex<np;++planeIndex)if(length(sub(planes[planeIndex].normal,normal))<.000001f)break;
            if(planeIndex<np)planes[planeIndex].minimum=std::max(planes[planeIndex].minimum,plane.minimum);
            else {if(np==64){reset();return Result();}planes[np++]=plane;}
            // Recovery/enable is a placement, not a physical impact. Even a
            // moving obstacle must not turn it into a haptic hit.
            const V velocity=dt>0?mul(sub(p.position,raw[i].position),1.f/dt):h.surfaceVelocity;
            const contact_feedback::Contact c{h.surface,velocity,h.surfaceVelocity,normal,h.motionKnown};
            // Multiple blade samples on one wall are one episode. Keep its
            // fastest incoming point for feedback, while solving every plane.
            unsigned j=0;for(;j<result.count;++j)if(result.contacts[j].surface==h.surface)break;
            if(j==result.count){if(j==16){reset();return Result();}result.contacts[result.count++]=c;}
            else if(contact_feedback::approachSpeed(c)>contact_feedback::approachSpeed(result.contacts[j]))result.contacts[j]=c;
          }
          const V before=result.translation;
          if(!project(result.translation,planes,np)||length(result.translation)>1.f){reset();return Result();}
          if(length(sub(before,result.translation))<=.00001f){settled=true;break;}
        }
        if(!settled){reset();return Result();}
        result.valid=true;result.constrained=length(result.translation)>.00001f;
        sample=frame.sample;
        for(unsigned i=0;i<count;++i){raw[i]=frame.points[i];accepted[i]=add(raw[i].position,result.translation);}
        last=result;return result;
    }
};
}
