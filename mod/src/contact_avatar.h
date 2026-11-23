#pragma once
#include "contact_pose.h"
#include "fingers.h"
#include <array>

// Body-only geometry from positively identified skeletal chains. No attached
// item bounds, hand descendants, highest-joint guesses or native broadphase
// actor shapes are used. Weapon contacts never move this body or its camera.
namespace contact_avatar {
using namespace contact_scene;
struct Head {
    int neck=-1,head=-1,count=0;V local{},baseLocal{};
    bool capture(const float *pose,int n,const int16_t *parents,int neckJoint,int headJoint,
                 const float *node,float units,int stableAncestor=-1);
};
struct Rig {
    uintptr_t owner=0;uint64_t epoch=0,time=0;
    const float *pose=nullptr,*node=nullptr;const int16_t *parents=nullptr;int count=0;
    const fbik::Arm *arms=nullptr;const fbik::Leg *legs=nullptr;
    float units=0;V originNative{};Kind kind=Kind::Player;const Head *head=nullptr;
};
struct Part {V a{},b{};float radius=0;unsigned mask=3;};
struct Geometry {std::array<Part,10> part{};unsigned count=0;};
inline bool ancestor(const int16_t *parents,int count,int parent,int child){
    if(parent<0||child<0||parent>=count||child>=count||parent==child)return false;
    for(int j=parents[child];j>=0;j=parents[j])if(j==parent)return true;
    return false; // caller first checks the ordered parent table
}
inline bool Head::capture(const float *pose,int n,const int16_t *parents,int neckJoint,int headJoint,
                          const float *node,float units,int stableAncestor){
    *this={};contact_pose::Basis basis,body;
    if(!pose||!parents||n<=0||n>fbik::MAXJ||!fbik::parentsOk(parents,n)||
       headJoint<0||headJoint>=n||!fbik::shownJ(pose,headJoint)||!body.set(node,units))return false;
    const auto b=fbik::P(pose,headJoint);
    const auto select=[&](int candidate){
        if(!ancestor(parents,n,candidate,headJoint)||!basis.set(pose+size_t(candidate)*16,1))return false;
        const auto a=fbik::P(pose,candidate);const V delta{b[0]-a[0],b[1]-a[1],b[2]-a[2]};
        const float height=body.metres(length(delta));
        if(!finite(delta)||height<.08f||height>.5f)return false;
        // The anatomical neck may itself be among the collapsed head joints.
        // Preserve BOTH native capsule endpoints relative to a surviving ancestor;
        // using that ancestor as the capsule base would enlarge the head to torso size.
        const int anchor=stableAncestor>=0?stableAncestor:candidate;
        if(anchor!=candidate&&!ancestor(parents,n,anchor,candidate))return false;
        if(!basis.set(pose+size_t(anchor)*16,1))return false;
        const auto origin=fbik::P(pose,anchor);
        neck=anchor;head=headJoint;count=n;
        baseLocal=basis.modelVector({a[0]-origin[0],a[1]-origin[1],a[2]-origin[2]});
        local=basis.modelVector({b[0]-origin[0],b[1]-origin[1],b[2]-origin[2]});
        return finite(local)&&finite(baseLocal);
    };
    if(select(neckJoint))return true;
    // A legacy head-hiding target can be an unrelated joint (the saved adult
    // target can even follow the head in index order). It is not an anatomical
    // neck. Use only the positively identified head's OWN native ancestors.
    for(int candidate=parents[headJoint];candidate>=0;candidate=parents[candidate])
        if(select(candidate))return true;
    *this={};return false;
}
struct HandVolume {
    bool ready=false;int wrist=-1;V center{};float radius=0,scale=0;
    struct Endpoint{int joint=-1,previous=-1;};Endpoint endpoints[64]{};unsigned n=0;
    // A fixed bind-space volume avoids resetting a continuous sweep whenever
    // the fingers curl or floating-point wrist rotation changes its AABB.
    bool capture(const float *pose,int count,const int16_t *parents,const fing::Hand &fingers,
                 const float *node,float units){
        *this={};contact_pose::Basis body,hand;
        if(!pose||!parents||count<=0||count>fbik::MAXJ||!fbik::parentsOk(parents,count)||
           !fingers.ok||fingers.hand<0||fingers.hand>=count||fingers.nf<1||fingers.nf>fing::MAXF||
           fingers.nq<1||fingers.nq>fing::MAXH||!body.set(node,units)||
           !hand.set(pose+size_t(fingers.hand)*16,units))return false;
        V points[64]{};unsigned size=1;wrist=fingers.hand;
        for(int finger=0;finger<fingers.nf;++finger){
            const auto &chain=fingers.f[finger];
            if(chain.first<0||chain.n>fing::MAXC||chain.n-chain.first<2)return false;
            for(int k=chain.first;k<chain.n;++k){
                const int j=chain.j[k];int slot=-1;
                if(size>=63||!ancestor(parents,count,wrist,j))return false;
                for(int s=1;s<fingers.nq;++s)if(fingers.q[s]==j&&fingers.isF[s]){if(slot>=0)return false;slot=s;}
                if(slot<0||(k>chain.first&&!ancestor(parents,count,chain.j[k-1],j)))return false;
                const auto &p=fingers.rel[slot];points[size++]={p.t[0],p.t[1],p.t[2]};
                if(!finite(points[size-1]))return false;endpoints[n++]={j,-1};
            }
            // Extend beyond the final phalanx base to include its visible tip.
            points[size]=add(points[size-1],mul(sub(points[size-1],points[size-2]),.75f));++size;
            endpoints[n++]={chain.j[chain.n-1],chain.j[chain.n-2]};
        }
        V minimum{},maximum{};
        for(unsigned i=1;i<size;++i)for(unsigned a=0;a<3;++a){
            (&minimum.x)[a]=std::min((&minimum.x)[a],(&points[i].x)[a]);
            (&maximum.x)[a]=std::max((&maximum.x)[a],(&points[i].x)[a]);
        }
        center=mul(add(minimum,maximum),.5f);float localRadius=0;
        for(unsigned i=0;i<size;++i)localRadius=std::max(localRadius,length(sub(points[i],center)));
        scale=std::sqrt(hand.square*body.square)/units;radius=localRadius*scale+.02f;
        ready=finite(center)&&std::isfinite(radius)&&radius>=.02f&&radius<=.20f;return ready;
    }
    bool apply(const float *pose,int count,const float *node,float units,contact_runtime::Hand &out)const{
        out=contact_runtime::Hand();contact_pose::Basis body,hand;
        if(!ready||!pose||wrist<0||wrist>=count||!body.set(node,units)||
           !hand.set(pose+size_t(wrist)*16,units))return false;
        const float nowScale=std::sqrt(hand.square*body.square)/units;
        if(fabsf(nowScale-scale)>scale*.001f)return false; // rig/scale change needs new ownership epoch
        const auto hp=pose+size_t(wrist)*16;
        const auto local=worldPoint(center,hp,{},1);
        const auto palm=worldPoint(local,node,{},units);
        // Confirm the posed fingers fit the bound; a wrong analysis or an
        // unusual authored pose cannot silently leave uncovered fingertips.
        for(unsigned i=0;i<n;++i){
            const auto &e=endpoints[i];if(e.joint<0||e.joint>=count||e.previous>=count)return false;
            const auto p=fbik::P(pose,e.joint);V at{p[0],p[1],p[2]};
            if(e.previous>=0){const auto q=fbik::P(pose,e.previous);at=add(at,mul(sub(at,{q[0],q[1],q[2]}),.75f));}
            at=worldPoint(at,node,{},units);
            if(!finite(at)||length(sub(at,palm))>radius)return false;
        }
        out.valid=true;out.wrist=worldPoint({hp[12],hp[13],hp[14]},node,{},units);
        out.palm=palm;out.radius=radius;return finite(out.wrist)&&finite(out.palm);
    }
};
inline bool geometry(const Rig &r,Geometry &out){
    out={};contact_pose::Basis basis;
    if(!r.owner||r.owner>0x0000ffffffffffffull||!r.epoch||!r.time||!r.pose||!r.node||
       !r.parents||!r.arms||!r.legs||r.count<=0||r.count>fbik::MAXJ||!finite(r.originNative)||
       (r.kind!=Kind::Player&&r.kind!=Kind::Living&&r.kind!=Kind::Other)||
       !fbik::parentsOk(r.parents,r.count)||!basis.set(r.node,r.units))return false;
    V shoulder[2],elbow[2],wrist[2],hip[2],knee[2],ankle[2];
    const auto point=[&](int j,V &p){
        if(j<0||j>=r.count)return false;
        const auto m=r.pose+size_t(j)*16;
        for(unsigned k=0;k<16;++k)if(!std::isfinite(m[k]))return false;
        // Bone positions are still useful when a skin joint is collapsed, but
        // a collapsed limb cannot establish a body-only chain by itself.
        if(!fbik::shownJ(r.pose,j))return false;
        p=worldPoint({m[12],m[13],m[14]},r.node,r.originNative,r.units);return finite(p);
    };
    for(unsigned h=0;h<2;++h){
        const auto &a=r.arms[h];const auto &l=r.legs[h];
        if(!ancestor(r.parents,r.count,a.clav,a.sh)||!ancestor(r.parents,r.count,a.sh,a.el)||
           !ancestor(r.parents,r.count,a.el,a.hand)||!ancestor(r.parents,r.count,l.hip,l.knee)||
           !ancestor(r.parents,r.count,l.knee,l.foot)||
           !point(a.sh,shoulder[h])||!point(a.el,elbow[h])||!point(a.hand,wrist[h])||
           !point(l.hip,hip[h])||!point(l.knee,knee[h])||!point(l.foot,ankle[h]))return false;
    }
    // One actor's left/right chains cannot be aliases or descendants of each
    // other. Reject a wrong rig map rather than accidentally enclosing its gear.
    if(r.arms[0].sh==r.arms[1].sh||r.legs[0].hip==r.legs[1].hip||
       ancestor(r.parents,r.count,r.arms[0].sh,r.arms[1].sh)||
       ancestor(r.parents,r.count,r.arms[1].sh,r.arms[0].sh)||
       ancestor(r.parents,r.count,r.legs[0].hip,r.legs[1].hip)||
       ancestor(r.parents,r.count,r.legs[1].hip,r.legs[0].hip))return false;
    const auto middle=[](V a,V b){return mul(add(a,b),.5f);};
    const float width=length(sub(shoulder[0],shoulder[1]));
    const V pelvis=middle(hip[0],hip[1]),chest=middle(shoulder[0],shoulder[1]);
    const float torso=length(sub(chest,pelvis));
    if(width<.08f||width>1.5f||torso<.12f||torso>2.f)return false;
    // Deliberately bounded body proxies, scaled from this rig's dimensions.
    // These are collision volumes, not a claim of exact cloth/skin geometry.
    Geometry candidate;candidate.part[candidate.count++]={pelvis,chest,width*.42f,3};
    const auto limb=[&](V a,V b,float ratio,unsigned mask){
        const float extent=length(sub(a,b));if(extent<.05f||extent>1.5f)return false;
        candidate.part[candidate.count++]={a,b,extent*ratio,mask};return true;
    };
    for(unsigned h=0;h<2;++h){
        // Hands may contact another actor's arms, but never their own IK arms.
        const unsigned armsMask=r.kind==Kind::Player?2u:3u;
        if(!limb(shoulder[h],elbow[h],.18f,armsMask)||!limb(elbow[h],wrist[h],.13f,armsMask)||
           !limb(hip[h],knee[h],.19f,3)||!limb(knee[h],ankle[h],.13f,3))return false;
    }
    if(r.head){
        const auto &h=*r.head;contact_pose::Basis neckBasis;
        if(h.count!=r.count||!ancestor(r.parents,r.count,h.neck,h.head)||
           !neckBasis.set(r.pose+size_t(h.neck)*16,1))return false;
        // The head is deliberately collapsed before final IK. Reconstruct only
        // its collision proxy from a pre-hide, neck-relative sample; never unhide
        // or modify a skin joint. The final neck carries body motion and scale.
        const auto neck=r.pose+size_t(h.neck)*16;
        const V n=worldPoint(worldPoint(h.baseLocal,neck,{},1),r.node,r.originNative,r.units);
        const V top=worldPoint(worldPoint(h.local,neck,{},1),r.node,r.originNative,r.units);
        const V extent=sub(top,n);const float height=length(extent);
        if(!finite(n)||!finite(top)||height<.08f||height>.5f)return false;
        candidate.part[candidate.count++]={add(n,mul(extent,.4f)),add(n,mul(extent,.6f)),height*.4f,3};
    }
    out=candidate;return true;
}
inline bool frame(const Part &part,contact_motion::Frame &out){
    V axis;if(!normal(sub(part.b,part.a),axis))return false;
    V crossAxis=std::fabs(axis.z)<.9f?V{0,0,1}:V{0,1,0};
    V right;if(!normal(cross(crossAxis,axis),right))return false;
    out.origin=mul(add(part.a,part.b),.5f);out.axis[0]=mul(right,part.radius);
    out.axis[1]=mul(cross(axis,right),part.radius);out.axis[2]=mul(sub(part.b,part.a),.5f);return true;
}
// The solver queried the original arm, but IK changes its shape. Validate all
// enabled final hand/item volumes against the resulting body before committing
// that pose. This has no builder/history side effects and no native pointers.
inline bool clearFinal(const Rig &rig,const contact_runtime::Frame &targets,const contact_runtime::Output &solved){
    Geometry body;if(!geometry(rig,body))return false;
    const auto origin=mul(rig.originNative,1/rig.units);
    for(unsigned h=0;h<2;++h){
        const auto &hand=targets.hand[h];
        if(!hand.valid||hand.weapons>8||!finite(solved.translation[h]))return false;
        if((targets.hands||(targets.weapons&&hand.weapons))&&!solved.valid[h])return false;
        const auto clear=[&](V a,V b,float radius,contact_constraints::Part part){
            if(!finite(a)||!finite(b)||!std::isfinite(radius)||radius<=.0005f)return false;
            a=sub(add(a,solved.translation[h]),origin);b=sub(add(b,solved.translation[h]),origin);
            for(unsigned j=0;j<body.count;++j){
                const auto &bodyPart=body.part[j];
                if(!(bodyPart.mask&(part==contact_constraints::Part::Hand?1u:2u))||
                   !accepts(part,rig.kind,targets.hands,targets.weapons))continue;
                // A sphere swept along the item's axis is the exact static
                // capsule/capsule overlap. The conservative continuous-sweep
                // sample balls are deliberately larger; validating those here
                // falsely rejects native grips by sub-millimetre overlaps.
                Touch hit;const auto status=capsule(a,b,radius-.0005f,bodyPart.a,bodyPart.b,bodyPart.radius,hit);
                if(status!=Status::Miss){
#ifdef CONTACT_VALIDATION_TRACE
                    fprintf(stderr,"final body: hand %u part %d body %u overlap status %d\n",h,int(part),j,int(status));
#endif
                    return false;
                }
            }
            return true;
        };
        if(targets.hands&&!clear(hand.palm,hand.palm,hand.radius,contact_constraints::Part::Hand))return false;
        if(targets.weapons)for(unsigned i=0;i<hand.weapons;++i){const auto &w=hand.weapon[i];
            if(!clear(w.a,w.b,w.radius,contact_constraints::Part::Weapon))return false;}
    }
    return true;
}
class Builder {
    Geometry previous{};uintptr_t owner=0;uint64_t epoch=0,time=0;Kind kind=Kind::Other;
    V origin{};float units=0;
public:
    void reset(){previous={};owner=epoch=time=0;units=0;}
    bool append(const Rig &rig,Scene &scene,unsigned deferredArms=0){
        Geometry current;
        if(deferredArms>3||!scene.complete||scene.epoch!=rig.epoch||rig.time<scene.time||
           rig.time-scene.time>100000000ull||!geometry(rig,current)) {reset();return false;}
        const auto requestedOrigin=mul(rig.originNative,1/rig.units);
        if(length(sub(scene.origin,requestedOrigin))>.0001f||
           (!scene.motion.empty()&&scene.motion.size()!=scene.surfaces.size())){reset();return false;}
        const bool continuous=owner==rig.owner&&epoch==rig.epoch&&kind==rig.kind&&units==rig.units&&
            origin.x==rig.originNative.x&&origin.y==rig.originNative.y&&origin.z==rig.originNative.z&&
            previous.count==current.count&&rig.time>time&&rig.time-time<=100000000ull;
        if(scene.motion.empty())scene.motion.resize(scene.surfaces.size(),contact_motion::Sample::stationary());
        for(unsigned i=0;i<current.count;++i){
            const auto &p=current.part[i];auto surface=std::make_shared<Surface>();
            surface->id=(1ull<<63)|(uint64_t(rig.owner)<<5)|i;
            surface->kind=rig.kind;surface->form=Form::Capsule;surface->parts=p.mask;
            // A moved hand also moves this arm. Solving against its OLD shape
            // can demand an offset opposite the wall and make the constraints
            // impossible. Only these driven arms defer to mandatory clearFinal;
            // the torso, legs and stationary arm remain in the initial solve.
            const unsigned arm=(i==1||i==2)?1u:(i==5||i==6)?2u:0u;
            if(rig.kind==Kind::Player&&(deferredArms&arm))surface->parts&=~2u;
            surface->a=p.a;surface->b=p.b;surface->radius=p.radius;
            surface->bodyHistory=true;surface->bodyTime=rig.time;
            if(continuous){surface->bodyPreviousTime=time;surface->bodyPreviousA=previous.part[i].a;
                surface->bodyPreviousB=previous.part[i].b;surface->bodyPreviousRadius=previous.part[i].radius;}
            contact_motion::Sample motion;contact_motion::Frame a,b;
            if(continuous&&previous.part[i].mask==p.mask&&frame(previous.part[i],a)&&frame(p,b))
                motion=contact_motion::between(a,b,rig.time-time);
            scene.surfaces.push_back(std::move(surface));scene.motion.push_back(motion);
        }
        previous=current;owner=rig.owner;epoch=rig.epoch;time=rig.time;units=rig.units;
        kind=rig.kind;origin=rig.originNative;return true;
    }
};
}
