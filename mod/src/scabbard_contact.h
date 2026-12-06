#pragma once
#include "scabbard_slide.h"
#include "contact_runtime.h"

namespace scabbard_contact {
using namespace contact_constraints;
using scabbard_slide::Pose;
using contact_geometry::cross;
enum class Shape { Case, Seated, Loose };

struct Path {
    Pose from,to;
    fbik::Rot rotation;
    float angle;
    Path(const Pose& a,const Pose& b):from(a),to(b){
        rotation=fbik::frameTo(&a.out.x,&a.side.x,&b.out.x,&b.side.x);
        angle=std::acos(std::clamp((rotation.m[0]+rotation.m[4]+rotation.m[8]-1)*.5f,-1.f,1.f));
    }
    Pose at(float t)const{
        if(t<=0)return from;
        if(t>=1)return to;
        auto r=fbik::scaled(rotation,t);
        return {add(from.guard,mul(sub(to.guard,from.guard),t)),
                contact_runtime::BladeTurn::rotate(r,from.out),contact_runtime::BladeTurn::rotate(r,from.side)};
    }
};
// Rounded sections of the authored Sakai Storm casing, relative to the guard.
template<class Emit>
inline bool casing(const Pose& p,float blade,Emit emit){
    const float scale=blade/.7625f;
    const V wide=cross(p.side,p.out);
    auto endpoint=[&](float z,float y){return add(mul(p.out,-z*scale),mul(wide,y*scale));};
    auto panel=[&](float z0,float y0,float z1,float y1,float width,float radius,bool grip){
        return emit(endpoint(z0,y0),endpoint(z1,y1),width*scale,radius*scale,
                    (std::hypot(z1-z0,y1-y0)+.00005f)*scale,grip);
    };
    return panel(.012f,.001f,.16f,-.002f,.009f,.014f,true) &&
           panel(.16f,-.002f,.35f,-.005f,.008f,.014f,false) &&
           panel(.35f,-.005f,.58f,.012f,.008f,.014f,false) &&
           panel(.58f,.012f,.766f,.041f,.008f,.014f,false);
}
struct Envelope {
    contact_runtime::Group group;
    // Arms gripping the case/guard can touch those fittings. A free hand
    // and the far end of the case remain solid, even while drawing.
    unsigned mask[State::capacity]{};
    bool present[State::capacity]{};
    unsigned casingPoints=0;
    bool build(const Pose& p,Shape form,float lengthBlade,float hilt,float exposed,unsigned gripMask,float bowError){
        if(!scabbard_slide::validPose(p)||!std::isfinite(lengthBlade)||lengthBlade<.22f||lengthBlade>1.3f||
           !std::isfinite(hilt)||hilt<.05f||hilt>.6f||!std::isfinite(exposed))return false;
        const V wide=cross(p.side,p.out);
        // Build each fitting around the guard. At the castle the absolute
        // Y coordinate is ~3,930 m; rounding two world-space ends before
        // measuring a 14 mm panel could make the fixed mesh length invalid.
        // Translate only its completed sample centres into scene coordinates.
        auto at=[&](float z,float offset){return add(mul(p.out,z),mul(wide,offset));};
        // Keep section count independent of the pose and stroke depth.
        auto panel=[&](V a,V b,float width,float radius,float span,unsigned exempt,bool visible=true){
            unsigned start=group.count;
            if(!group.capsule({a,b,radius,span,false,mul(wide,width)}))return false;
            for(unsigned i=start;i<group.count;++i){auto &point=group.points[i];
                point.position=add(p.guard,point.position);
                point.radius+=bowError;point.skin+=bowError;mask[i]=exempt;present[i]=visible;}
            return true;
        };
        if(form!=Shape::Loose){
            if(!casing(p,lengthBlade,[&](V a,V b,float w,float r,float span,bool grip){
                return panel(a,b,w,r,span,grip?(gripMask&1u):0u);
            }))return false;
        }
        casingPoints=group.count;
        if(form==Shape::Case)return true;
        const float extension=form==Shape::Loose?0.f:std::clamp(exposed,0.f,lengthBlade);
        const float scale=lengthBlade/.7625f;
        auto steel=[&](float a,float y,float b,float y2,float w,float r){
            const float span=(std::hypot(b-a,y2-y)+.00005f)*scale;
            // The hand grips the outside of the sheath. Steel behind the
            // mouth is enclosed and cannot independently block that hand's
            // withdrawal. Emerging panels start exactly at the mouth; their
            // fixed sample count keeps the contact continuous during a draw.
            const float visible=form==Shape::Loose?b:extension/scale;
            const float start=std::min(visible,a),end=std::min(visible,b);
            const float alpha=std::clamp((end-a)/(b-a),0.f,1.f);
            return panel(at(extension-start*scale,y*scale),
                         at(extension-end*scale,(y+(y2-y)*alpha)*scale),
                         w*scale,r*scale,span,0,visible>a);};
        if(!steel(0,-.003f,.32f,-.0025f,.0144f,.0032f)||
           !steel(.32f,-.0025f,.63f,.021f,.0132f,.0031f)||
           !steel(.63f,.021f,.735f,.039f,.0105f,.0028f)||
           !steel(.735f,.039f,.7625f,.0515f,.0045f,.0016f))return false;
        if(!panel(at(extension+.014f,0),at(extension+hilt-.014f,.012f),.0053f,.014f,
                  std::hypot(hilt-.028f,.012f)+.00005f,gripMask))return false;
        for(int i=-1;i<=1;++i){
            const float half=i?.027f:.035f;const V middle=at(extension,i*.03f);
            if(!panel(sub(middle,mul(p.side,half)),add(middle,mul(p.side,half)),.014f,.0044f,
                      2*half+.00005f,gripMask))return false;
        }
        return true;
    }
};
inline bool sweep(const contact_scene::Scene& scene,const Path& path,Shape form,float blade,float hilt,
                  float oldExtension,float newExtension,unsigned gripMask,uint64_t now,
                  contact_scene::SweptBounds& tested,Hit &stop,bool pairOnly=false,bool *struckCasing=nullptr,
                  const V *playerShift=nullptr,bool sharedRootTravel=false){
    stop={};if(struckCasing)*struckCasing=false;
    if(!std::isfinite(path.angle)||!std::isfinite(newExtension)||!std::isfinite(oldExtension))return false;
    const float reach=std::max(blade*1.06f,hilt+std::max(oldExtension,newExtension)+.07f);
    const float maxAngle=2*std::acos(std::clamp(1.f-.0005f/std::max(.2f,reach),0.f,1.f));
    const unsigned slices=std::max(1u,unsigned(std::ceil(path.angle/maxAngle)));
    if(slices>64)return false;
    const float chordError=reach*(1-std::cos(path.angle/(2*slices)));
    Envelope old;
    if(!old.build(path.from,form,blade,hilt,oldExtension,gripMask,chordError))return false;
    contact_scene::QueryContext ctx{&scene,scene.epoch,now,false,true};
    ctx.staticWorldOnly=form==Shape::Loose&&!pairOnly;ctx.samePosePresentation=true;ctx.tested=&tested;
    ctx.allowRigidPanelDeparture=true;
    // Only used for pure shared root translation: the case and every
    // player collider move together, so their relative path is empty.
    ctx.externalOnly=sharedRootTravel;
    for(unsigned k=1;k<=slices;++k){
        const float t=float(k)/slices;
        V shifts[2];
        if(playerShift){
            const V delta=sub(playerShift[1],playerShift[0]);
            shifts[0]=add(playerShift[0],mul(delta,float(k-1)/slices));
            shifts[1]=add(playerShift[0],mul(delta,t));ctx.playerFrameShift=shifts;
        }
        Envelope next;
        if(!next.build(path.at(t),form,blade,hilt,oldExtension+(newExtension-oldExtension)*t,gripMask,chordError)||
           next.group.count!=old.group.count)return false;
        Sweep casts[State::capacity];Hit hits[State::capacity]{};
        for(unsigned i=0;i<old.group.count;++i){
            const auto &a=old.group.points[i],&b=next.group.points[i];
            casts[i]={a.position,b.position,b.radius,Part::Weapon,now,now,&a,&b};
        }
        for(unsigned i=0;i<old.group.count;){
            if(!old.present[i]&&!next.present[i]){++i;continue;}
            unsigned end=i+1;
            while(end<old.group.count&&old.mask[end]==old.mask[i]&&(old.present[end]||next.present[end]))++end;
            ctx.posedWeaponArms=old.mask[i];
            if(!contact_scene::query(&ctx,casts+i,end-i,hits+i))return false;
            i=end;
        }
        for(unsigned i=0;i<old.group.count;++i){
            auto h=hits[i];if(!h.touching)continue;
            h.fraction=(float(k-1)+h.fraction)/slices;
            if(!stop.touching||h.fraction<stop.fraction){
                stop=h;if(struckCasing)*struckCasing=i<next.casingPoints;
            }
        }
        if(stop.touching)return true;
        old=next;
    }
    return true;
}
}
