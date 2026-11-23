#pragma once
#include "contact_geometry.h"

// The native solid tree uses six-byte {plane, negative, positive} nodes.
// Negative missing children are solid; positive missing children are empty.
// The zero-radius traversal is a segment/solid test. A nonzero radius gives a
// CONSERVATIVE volume candidate: offset halfspaces include sharp outer corners.
// Its output must be refined against actual faces/edges before tactile feedback.
// Keeping this distinction explicit prevents a broad-phase candidate becoming a
// fabricated impact. No native calls, allocations, or writes are made here.
namespace contact_bsp {
using namespace contact_geometry;
struct Node { uint16_t plane;int16_t negative,positive; };
static_assert(sizeof(Node)==6);
struct Plane { V normal{};float distance=0; };
using Read=bool (*)(void*,int,Node&,Plane&); // returns a normalized WORLD plane
struct Interval {
    float enter=0,leave=1;V normal{};float distance=0;bool entered=false;
};
inline bool clip(Interval &i,V from,V to,const Plane &p,float radius,bool negative){
    const V n=negative?p.normal:mul(p.normal,-1);
    const float d=(negative?p.distance:-p.distance)+radius;
    const double a=double(n.x)*from.x+double(n.y)*from.y+double(n.z)*from.z-d;
    const double b=double(n.x)*to.x+double(n.y)*to.y+double(n.z)*to.z-d;
    if(a>0&&b>0)return false;
    if(a<=0&&b<=0)return true;
    const float t=float(a/(a-b));
    if(a>0){if(t>=i.enter){i.enter=t;i.normal=n;i.distance=d-radius;i.entered=true;}}
    else i.leave=std::min(i.leave,t);
    return i.enter<=i.leave;
}
struct Result { bool touching=false,startsInside=false;Touch touch{};unsigned visited=0; };
enum class ResultCode { Ok,Invalid,Limit };
inline ResultCode candidate(Read read,void *context,int root,V from,V to,float radius,Result &out){
    out={};
    if(!read||root<0||root>32767||!finite(from)||!finite(to)||!std::isfinite(radius)||radius<0)return ResultCode::Invalid;
    struct Work {int index;bool solid;unsigned depth;Interval interval;};
    Work stack[128];unsigned count=1,visited=0;stack[0]={root,false,0,{}};
    Result result{};
    while(count){
        const Work w=stack[--count];
        if(result.touching && w.interval.enter>result.touch.fraction)continue;
        if(w.index<0){
            if(!w.solid)continue;
            if(!w.interval.entered){result.startsInside=true;result.touching=true;result.touch={0,{},{}};break;}
            if(!result.touching||w.interval.enter<result.touch.fraction){
                const auto center=add(from,mul(sub(to,from),w.interval.enter));
                result.touching=true;result.touch={w.interval.enter,sub(center,mul(w.interval.normal,radius)),w.interval.normal};
            }
            continue;
        }
        if(++visited>4096||w.depth>=127||count+2>128)return ResultCode::Limit;
        Node node{};Plane plane{};
        if(!read(context,w.index,node,plane)||!unit(plane.normal)||!std::isfinite(plane.distance)||
           node.negative==w.index||node.positive==w.index)return ResultCode::Invalid;
        // Stack order near first is an optimization only. Both halfspaces are
        // evaluated; radius overlaps the split plane instead of shrinking solids.
        Work negative{node.negative,true,w.depth+1,w.interval},positive{node.positive,false,w.depth+1,w.interval};
        const bool neg=clip(negative.interval,from,to,plane,radius,true);
        const bool pos=clip(positive.interval,from,to,plane,radius,false);
        if(neg&&pos){
            if(negative.interval.enter<=positive.interval.enter){stack[count++]=positive;stack[count++]=negative;}
            else {stack[count++]=negative;stack[count++]=positive;}
        }else if(neg)stack[count++]=negative;else if(pos)stack[count++]=positive;
    }
    result.visited=visited;out=result;return ResultCode::Ok;
}
}
