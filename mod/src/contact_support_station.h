#pragma once
#include "contact_runtime.h"

// A visual support target may slide along the existing adult hilt interval.
// The ordinary full-body contact solver remains responsible for the resulting pose.
namespace contact_support_station {
using namespace contact_constraints;
struct Planner {
    uint64_t rig=0,item=0,time=0;
    float shown=0,held=0,previousClear=.09f;
    bool preloaded=false,grasped=false;
    bool eligible(bool down,float squeeze)const {
        return down ? preloaded&&(!grasped||held!=0.f) : std::isfinite(squeeze)&&squeeze>.15f&&squeeze<=.65f;
    }
    float step(uint64_t owner,uint64_t weapon,uint64_t now,const contact_scene::Scene& scene,
               const contact_runtime::Hand& hand,V direction,float desired,bool down,float squeeze){
        if(!owner||!weapon||!now||!std::isfinite(desired)||desired<8.f||desired>14.f||
           !hand.valid||!hand.palmTracked||!hand.shape.count||!contact_geometry::normal(direction,direction)){
            *this={};return desired;
        }
        if(rig!=owner||item!=weapon||time>now||(time&&now-time>100000000ull)){
            *this={};rig=owner;item=weapon;
        }
        if(!eligible(down,squeeze)){*this={};return desired;}
        if(now==time)return shown?shown:desired;
        const float dt=time?float(double(now-time)*1.e-9):0.f;
        time=now;
        if(!shown)shown=desired;
        if(!down) {preloaded=true;grasped=false;held=0;}
        const auto advance=[&](float to){
            shown+=std::clamp(to-shown,-40.f*dt,40.f*dt);
            return shown;
        };
        if(down&&grasped)return held?advance(held):desired;
        const V lo=add(hand.palm,mul(direction,.01f*(8.f-desired)));
        const V hi=add(hand.palm,mul(direction,.01f*(14.f-desired)));
        const float bound=hand.shape.bound+.09f;
        const Sweep extent{lo,hi,bound,Part::Hand};
        contact_scene::SweptBounds area;area.include({sub(lo,scene.origin),sub(hi,scene.origin),bound,Part::Hand});
        if(!scene.complete||scene.playerOnly||scene.surfaces.size()>64||!scene.contains(extent)||!area.coveredBy(scene)){
            *this={};return desired;
        }
        const contact_scene::Surface* nearby[3]{};unsigned n=0;
        const V a=sub(lo,scene.origin),b=sub(hi,scene.origin);
        for(const auto& ptr:scene.surfaces){
            if(!ptr||ptr->kind!=Kind::World||!(ptr->parts&1u))continue;
            const auto& wall=*ptr;
            bool closeEnough=true;
            if(wall.form==contact_scene::Form::Mesh){
                float entry=0;
                closeEnough=wall.traceSolid?contact_mesh::intersects(wall.traceBounds,a,b,bound,1,entry):wall.mesh.intersectsPath(a,b,bound);
            }else if(wall.form==contact_scene::Form::Capsule){
                for(unsigned k=0;k<3;++k)
                    if(std::max(a[k],b[k])+bound+wall.radius<std::min(wall.a[k],wall.b[k])||
                       std::min(a[k],b[k])-bound-wall.radius>std::max(wall.a[k],wall.b[k]))closeEnough=false;
            }
            if(!closeEnough)continue;
            // A complex solid or moving/very dense patch is handled by the normal
            // solver. This optional visual choice must never initiate a native query.
            if(wall.moving||wall.bodyHistory||wall.solidTree||
               (wall.form==contact_scene::Form::Mesh&&wall.mesh.facets().size()>256)||n==3){*this={};return desired;}
            nearby[n++]=&wall;
        }
        if(!n){previousClear=.09f;if(down){grasped=true;held=0;}return advance(desired);}
        contact_scene::MovingLink links[2*contact_scene::HandShape::capacity];
        const unsigned count=contact_scene::handLinks(&hand.shape,&hand.shape,hand.palm,hand.palm,hand.radius,links);
        bool valid=true;
        const auto clearance=[&](float station){
            float gap=.09f;
            const V origin=sub(scene.origin,mul(direction,.01f*(station-desired)));
            for(unsigned i=0;i<n;++i)for(unsigned j=0;j<count;++j){
                const auto& part=links[j];
                const auto p=sub(part.a,origin),q=sub(part.b,origin);
                contact_geometry::Touch hit{};
                const auto status=nearby[i]->sweep({p,q,part.radius+.09f,Part::Hand},hit);
                if(status==contact_geometry::Status::Invalid){valid=false;return gap;}
                if(status!=contact_geometry::Status::Hit)continue;
                const auto close=contact_geometry::closestSegment(hit.point,p,q);
                gap=std::min(gap,dot(sub(close,hit.point),hit.normal)-part.radius);
            }
            return gap;
        };
        const float separation=clearance(desired);
        const float distance=.01f*std::max(14.f-desired,desired-8.f);
        const float horizon=std::min(.15f,distance/.40f+dt);
        const float closing=dt>0?std::clamp((previousClear-separation)/dt,0.f,1.2f):0;
        const float required=.012f+closing*horizon;
        previousClear=separation;
        float goal=desired;
        if(valid&&separation<required){
            const float low=clearance(8),high=clearance(14);
            if(std::max(low,high)>separation+.0002f){
                goal=high>low?14.f:8.f;
                if(std::max(low,high)>required){
                    float closeEnough=desired;
                    for(unsigned i=0;i<2;++i){
                        const float mid=(closeEnough+goal)*.5f;
                        if(clearance(mid)>=required)goal=mid;else closeEnough=mid;
                    }
                }
            }
        }
        if(!valid){*this={};return desired;}
        if(down){grasped=true;held=std::fabs(goal-desired)>.01f?goal:0.f;}
        return advance(goal);
    }
};
}

