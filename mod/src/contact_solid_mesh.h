#pragma once
#include "contact_bsp.h"

// Converts a bounded native BSP solid into convex-cell faces. This is a scene
// preparation step, NOT something to repeat per eye, hand point, or render frame.
// Sphere sweeps then test actual triangles, including their rounded edges and
// vertices, rather than treating inflated BSP halfspaces as final contact.
// Internal partition faces are harmless for an outside-to-solid first entry;
// initial centres inside the solid must be refused/primed by the scene adapter.
namespace contact_solid_mesh {
using contact_bsp::Node;
using contact_bsp::Plane;
using contact_bsp::Read;
using namespace contact_geometry;
struct Triangle {V a{},b{},c{};};
using Emit=bool(*)(void*,const Triangle&);
using NotePlane=void(*)(void*,unsigned); // One matching entry per emitted triangle, when requested.
enum class BuildResult { Ok,Invalid,Limit,OutputFull };
struct Builder {
    static constexpr unsigned maxDepth=128,maxPolygon=136,maxNodes=8192,maxTriangles=65536;
    Read read=nullptr;void *reader=nullptr;Emit emit=nullptr;void *sink=nullptr;
    V middle{},half{};float span=0;
    Plane path[maxDepth+6]{};int ancestry[maxDepth]{};
    unsigned visited=0,triangles=0;
    NotePlane notePlane=nullptr;uint16_t partPlusOne[maxDepth+6]{};
    unsigned sourcePlane(unsigned face,unsigned count)const{
        // A clipped bounding face may coincide with an authored split plane.
        // Resolve it only if the contributing planes identify one native part.
        unsigned part=~0u;
        for(unsigned j=0;j<count;++j){
            if(!partPlusOne[j]||length(sub(path[face].normal,path[j].normal))>=1e-6f||
               std::fabs(path[face].distance-path[j].distance)>=1e-6f)continue;
            const unsigned candidate=partPlusOne[j]-1;
            if(part!=~0u&&part!=candidate)return ~0u;
            part=candidate;
        }
        return part;
    }
    bool validPlane(const Plane &p){return unit(p.normal)&&std::isfinite(p.distance);}
    BuildResult cell(unsigned count){
        for(unsigned face=0;face<count;++face){
            const auto &p=path[face];bool duplicate=false;
            for(unsigned j=0;j<face;++j)if(length(sub(p.normal,path[j].normal))<1e-6f&&std::fabs(p.distance-path[j].distance)<1e-6f)duplicate=true;
            if(duplicate)continue;
            const V center=add(middle,mul(p.normal,p.distance-dot(p.normal,middle)));
            const V seed=std::fabs(p.normal.x)<.8f?V{1,0,0}:V{0,1,0};V u;
            if(!normal(cross(p.normal,seed),u))return BuildResult::Invalid;
            const V v=mul(cross(p.normal,u),span);u=mul(u,span);
            V polygon[2][maxPolygon]{};
            polygon[0][0]=sub(sub(center,u),v);polygon[0][1]=sub(add(center,u),v);
            polygon[0][2]=add(add(center,u),v);polygon[0][3]=add(sub(center,u),v);
            unsigned n=4,active=0;
            for(unsigned cut=0;cut<count&&n;++cut){
                if(cut==face)continue;const auto &q=path[cut];unsigned next=0;
                auto push=[&](V point){
                    if(next&&length(sub(polygon[1-active][next-1],point))<1e-6f)return true;
                    if(next==maxPolygon)return false;polygon[1-active][next++]=point;return true;
                };
                for(unsigned i=0;i<n;++i){
                    const V a=polygon[active][i],b=polygon[active][(i+1)%n];
                    const double da=double(q.normal.x)*a.x+double(q.normal.y)*a.y+double(q.normal.z)*a.z-q.distance;
                    const double db=double(q.normal.x)*b.x+double(q.normal.y)*b.y+double(q.normal.z)*b.z-q.distance;
                    const bool ia=da<=1e-6,ib=db<=1e-6;
                    if(ia&&!push(a))return BuildResult::Limit;
                    if(ia!=ib){const float t=float(std::clamp(da/(da-db),0.0,1.0));
                        if(!push(add(a,mul(sub(b,a),t))))return BuildResult::Limit;}
                }
                if(next>1&&length(sub(polygon[1-active][0],polygon[1-active][next-1]))<1e-6f)--next;
                n=next;active=1-active;
            }
            const unsigned part=notePlane&&n>=3?sourcePlane(face,count):~0u;
            for(unsigned i=1;i+1<n;++i){
                const Triangle t{polygon[active][0],polygon[active][i],polygon[active][i+1]};
                if(length(cross(sub(t.b,t.a),sub(t.c,t.a)))<1e-10f)continue;
                if(++triangles>maxTriangles)return BuildResult::Limit;
                if(!emit(sink,t))return BuildResult::OutputFull;
                if(notePlane)notePlane(sink,part);
            }
        }
        return BuildResult::Ok;
    }
    BuildResult walk(int index,bool solid,unsigned depth){
        if(index<0)return solid?cell(depth+6):BuildResult::Ok;
        if(depth>=maxDepth||++visited>maxNodes)return BuildResult::Limit;
        for(unsigned i=0;i<depth;++i)if(ancestry[i]==index)return BuildResult::Invalid;
        ancestry[depth]=index;Node node{};Plane p{};
        if(!read(reader,index,node,p)||!validPlane(p))return BuildResult::Invalid;
        partPlusOne[depth+6]=uint16_t(node.plane+1);
        const double center=preciseDot(p.normal,middle)-p.distance;
        const double extent=std::fabs(p.normal.x)*half.x+std::fabs(p.normal.y)*half.y+std::fabs(p.normal.z)*half.z;
        if(center-extent>1e-5){path[depth+6]={mul(p.normal,-1),-p.distance};return walk(node.positive,false,depth+1);}
        if(center+extent<-1e-5){path[depth+6]=p;return walk(node.negative,true,depth+1);}
        path[depth+6]=p;
        auto code=walk(node.negative,true,depth+1);if(code!=BuildResult::Ok)return code;
        path[depth+6]={mul(p.normal,-1),-p.distance};
        return walk(node.positive,false,depth+1);
    }
};
inline BuildResult build(Read read,void *reader,int root,V minimum,V maximum,Emit emit,void *sink,NotePlane notePlane=nullptr){
    if(!read||!emit||root<0||root>32767||!finite(minimum)||!finite(maximum)||
       minimum.x>=maximum.x||minimum.y>=maximum.y||minimum.z>=maximum.z)return BuildResult::Invalid;
    Builder b;b.read=read;b.reader=reader;b.emit=emit;b.sink=sink;b.notePlane=notePlane;
    b.middle=mul(add(minimum,maximum),.5f);b.half=mul(sub(maximum,minimum),.5f);b.span=length(sub(maximum,minimum));
    if(!std::isfinite(b.span)||b.span<=0||b.span>1e6f)return BuildResult::Invalid;
    b.path[0]={{1,0,0},maximum.x};b.path[1]={{-1,0,0},-minimum.x};
    b.path[2]={{0,1,0},maximum.y};b.path[3]={{0,-1,0},-minimum.y};
    b.path[4]={{0,0,1},maximum.z};b.path[5]={{0,0,-1},-minimum.z};
    return b.walk(root,false,0);
}
}
