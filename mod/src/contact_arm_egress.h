#pragma once
#include "contact_runtime.h"
#include <array>

// Certify an anatomical capsule leaving a closed convex piece of static scenery.
// For an initially embedded capsule keep its original signed clearance. For an
// initially clear capsule require a separating plane for its entire path.
namespace contact_arm_egress {
using namespace contact_geometry;
using contact_mesh::Triangle;
struct Hull {
    std::vector<V> vertices,faceNormals,edgeAxes;
    std::vector<Triangle> faces;
    struct Edge { unsigned a,b; unsigned uses=0; int winding=0; };
    std::vector<Edge> edges;
    static void axis(std::vector<V>& out,V x){
        if(!normal(x,x))return;for(V v:out)if(dot(x,v)>.9999997f)return;out.push_back(x);
    }
    bool clear(V a,V b,V c,V d,float skin,float curvature)const{
        float original=-1e9f,continuous=-1e9f;
        const auto consider=[&](V axis){
            V n;if(!normal(axis,n))return;
            float plane=-1e9f;for(V v:vertices)plane=std::max(plane,dot(n,sub(v,a)));
            const float x=0,y=dot(n,sub(b,a)),u=dot(n,sub(c,a)),v=dot(n,sub(d,a));
            original=std::max(original,std::min(x,y)-plane);
            // Endpoints curve by at most K*t*(1-t) between the two measured
            // limb orientations. Use the minimum over the entire interval.
            const auto minimum=[&](float p,float q){
                if(curvature<1e-8f)return std::min(p,q);
                const float t=std::clamp((p-q+curvature)/(2*curvature),0.f,1.f);
                return p+t*(q-p)-curvature*t*(1.f-t);
            };
            continuous=std::max(continuous,std::min(minimum(x,u),minimum(y,v))-plane);
        };
        for(V n:faceNormals){consider(n);if(continuous>=skin+.000008f)return true;}
        const V shaft=sub(b,a);
        for(V edge:edgeAxes){V n=cross(edge,shaft);consider(n);consider(mul(n,-1.f));}
        // Outside a hull the closest points may be at a vertex, edge or face.
        if(continuous>=skin+.000008f)return true;
        if(original>=0){
            for(const auto& f:faces)for(V p:{a,b})consider(sub(p,closestTriangle(p,f.a,f.b,f.c)));
            for(V p:vertices)consider(sub(closestSegment(p,a,b),p));
            for(const auto& edge:edges){float s,t;consider(contact_scene::closestLinks(a,b,vertices[edge.a],vertices[edge.b],s,t));}
        }
        return original>-1e8f && continuous>=std::min(skin,original)-.000008f;
    }
};

// Only a compact, closed, consistently oriented convex shell may grant an
// exception for an existing overlap. Separate shells can share one native mesh.
struct Pieces {
    std::vector<Hull> hulls;
    bool build(const std::vector<Triangle>& faces){
        if(faces.empty()||faces.size()>384)return false;
        std::vector<V> points;std::vector<std::array<unsigned,3>> indices;
        std::vector<unsigned> parent;
        const auto vertex=[&](V x){for(unsigned i=0;i<points.size();++i)if(length(sub(x,points[i]))<.00001f)return i;
            const unsigned i=unsigned(points.size());points.push_back(x);parent.push_back(i);return i;};
        const auto root=[&](unsigned x){while(parent[x]!=x){parent[x]=parent[parent[x]];x=parent[x];}return x;};
        for(const auto& f:faces){
            std::array<unsigned,3> ids{vertex(f.a),vertex(f.b),vertex(f.c)};
            if(ids[0]==ids[1]||ids[1]==ids[2]||ids[0]==ids[2])return false;
            parent[root(ids[1])]=root(ids[0]);parent[root(ids[2])]=root(ids[0]);indices.push_back(ids);
        }
        std::vector<int> group(points.size(),-1);std::vector<unsigned> local(points.size());
        for(unsigned i=0;i<points.size();++i){
            const unsigned r=root(i);if(group[r]<0){group[r]=int(hulls.size());hulls.emplace_back();}
            auto& v=hulls[group[r]].vertices;local[i]=unsigned(v.size());v.push_back(points[i]);
        }
        for(unsigned k=0;k<faces.size();++k){
            const auto& ids=indices[k];auto& hull=hulls[group[root(ids[0])]];const auto& f=faces[k];
            V n;if(!normal(cross(sub(f.b,f.a),sub(f.c,f.a)),n))return false;
            float low=0.f,high=0.f;
            for(V p:hull.vertices){const float d=dot(sub(p,f.a),n);low=std::min(low,d);high=std::max(high,d);}
            if(low<-.000025f&&high>.000025f)return false;
            if(high>.000025f)n=mul(n,-1.f);
            hull.faces.push_back(f);Hull::axis(hull.faceNormals,n);
            for(unsigned j=0;j<3;++j){
                const unsigned a=local[ids[j]],b=local[ids[(j+1)%3]],low=std::min(a,b),high=std::max(a,b);
                auto it=std::find_if(hull.edges.begin(),hull.edges.end(),[&](const Hull::Edge &e){return e.a==low&&e.b==high;});
                if(it==hull.edges.end()){hull.edges.push_back({low,high,1,a==low?1:-1});}
                else {++it->uses;it->winding+=a==low?1:-1;}
            }
        }
        for(auto& hull:hulls){
            if(hull.vertices.size()<4||hull.faceNormals.size()<4)return false;
            for(auto edge:hull.edges){
                if(edge.uses!=2||edge.winding!=0)return false;
                Hull::axis(hull.edgeAxes,sub(hull.vertices[edge.b],hull.vertices[edge.a]));
            }
        }
        return true;
    }
};
inline bool clear(const contact_runtime::Frame& from,const contact_runtime::Frame& to,unsigned hand,
                  const contact_scene::Scene& world,contact_scene::SweptBounds& tested,float forearmRatio){
    using contact_scene::Kind;
    if(hand>1||!world.complete||world.playerOnly)return false;
    const auto &a=from.hand[hand],&b=to.hand[hand];
    if(!a.elbowTracked||!b.elbowTracked)return false;
    const V old[]={add(a.wrist,a.reach.center),a.elbow,a.wrist},end[]={add(b.wrist,b.reach.center),b.elbow,b.wrist};
    for(unsigned k=0;k<2;++k){
        const V dir=sub(old[k+1],old[k]),now=sub(end[k+1],end[k]);V u,v;
        if(!normal(dir,u)||!normal(now,v))return false;
        const float len=std::max(length(dir),length(now)),skin=len*(k?forearmRatio:.18f);
        const float angle=std::acos(std::clamp(dot(u,v),-1.f,1.f));
        const float curve=.5f*(len*angle*angle+2.f*std::fabs(length(dir)-length(now))*angle);
        const V a0=sub(old[k],world.origin),b0=sub(old[k+1],world.origin),a1=sub(end[k],world.origin),b1=sub(end[k+1],world.origin);
        contact_constraints::Sweep broad{mul(add(a0,b0),.5f),mul(add(a1,b1),.5f),.5f*len+skin+curve*.25f,contact_constraints::Part::Hand};
        contact_scene::SweptBounds region;region.include(broad);tested.include(broad);
        if(!region.coveredBy(world))return false;
        for(unsigned i=0;i<world.surfaces.size();++i){
            const auto& shape=world.surfaces[i];if(!shape)return false;
            if(shape->kind!=Kind::World||!(shape->parts&1))continue;
            if(shape->form!=contact_scene::Form::Mesh||(shape->solidTree&&!shape->wholeSolidMesh)){
                Touch hit;if(shape->sweep(broad,hit)!=Status::Miss)return false;
                continue;
            }
            if(!shape->mesh.intersectsPath(broad.from,broad.to,broad.radius))continue;
            if(shape->moving||shape->bodyHistory)return false;
            if(i>=world.motion.size())return false;
            const auto& m=world.motion[i];if(!m.known||m.translates||length(m.atOrigin)>.00001f)return false;
            for(V deriv:m.gradient)if(length(deriv)>.00001f)return false;
            struct Cached { std::weak_ptr<const contact_scene::Surface> shape; Pieces pieces; bool ok=false; };
            static thread_local Cached cached[4];static thread_local unsigned next=0;
            Cached* found=nullptr;
            for(auto& p:cached)if(auto held=p.shape.lock();held&&held.get()==shape.get()){found=&p;break;}
            if(!found){found=&cached[next++%4];found->shape=shape;found->pieces.hulls.clear();found->ok=found->pieces.build(shape->mesh.facets());}
            if(!found->ok)return false;
            for(const auto& hull:found->pieces.hulls)if(!hull.clear(a0,b0,a1,b1,skin,curve))return false;
        }
    }
    return true;
}
}
