#pragma once
#include "contact_geometry.h"

// Contact-point motion measured between OWNED physics snapshots. Geometry and
// camera poses are not advanced here. The finite difference uses the same point
// on the collider in both samples, so a rotating surface has a different speed
// at its rim than at its centre. Missing continuity is unknown, not zero speed.
namespace contact_motion {
using namespace contact_geometry;
struct Frame { V origin{},axis[3]{{1,0,0},{0,1,0},{0,0,1}}; };
// Move the old sample into the current capsule's frame. This cancels shared
// locomotion before testing a weapon against its owner's arm: otherwise the
// previous sword position can start INSIDE the arm that just moved past it.
// Endpoints are owned, time-matched body samples, never extrapolated velocity.
inline bool capsulePoint(V oldA,V oldB,V nowA,V nowB,V point,V &out){
    V oldAxis,nowAxis;
    const float oldLength=length(sub(oldB,oldA)),nowLength=length(sub(nowB,nowA));
    if(!finite(point)||!normal(sub(oldB,oldA),oldAxis)||!normal(sub(nowB,nowA),nowAxis)||
       fabsf(oldLength-nowLength)>std::max(oldLength,nowLength)*.001f)return false;
    const V offset=sub(point,mul(add(oldA,oldB),.5f));
    const float cosine=std::clamp(dot(oldAxis,nowAxis),-1.f,1.f);V rotated;
    if(cosine<-.9999f){
        V axis;const V reference=fabsf(oldAxis.z)<.9f?V{0,0,1}:V{0,1,0};
        if(!normal(cross(oldAxis,reference),axis))return false;
        rotated=sub(mul(axis,2*dot(axis,offset)),offset);
    }else{
        const V axis=cross(oldAxis,nowAxis);
        rotated=add(offset,add(cross(axis,offset),mul(cross(axis,cross(axis,offset)),1/(1+cosine))));
    }
    out=add(mul(add(nowA,nowB),.5f),rotated);return finite(out);
}
struct Sample {
    bool known=false;
    V atOrigin{},gradient[3]{},origin{};
    static Sample stationary(){Sample out;out.known=true;return out;}
    bool velocity(V point,V &out)const{
        out={};if(!known||!finite(point))return false;
        const V local=sub(point,origin);
        out=add(atOrigin,add(add(mul(gradient[0],local.x),mul(gradient[1],local.y)),mul(gradient[2],local.z)));
        if(!finite(out)||length(out)>40.f){out={};return false;}
        return true;
    }
};
inline Sample between(const Frame &previous,const Frame &current,uint64_t elapsed){
    if(elapsed<1000000ull||elapsed>100000000ull||!finite(previous.origin)||!finite(current.origin))return contact_motion::Sample();
    for(unsigned i=0;i<3;++i)if(!finite(previous.axis[i])||!finite(current.axis[i]))return contact_motion::Sample();
    const double determinant=preciseDot(current.axis[0],cross(current.axis[1],current.axis[2]));
    const double oldDet=preciseDot(previous.axis[0],cross(previous.axis[1],previous.axis[2]));
    if(!std::isfinite(determinant)||!std::isfinite(oldDet)||std::fabs(determinant)<1e-10||determinant*oldDet<=0)return contact_motion::Sample();
    // A resized/deformed collider is not rigid-body motion. In particular, a
    // reused slot after a rig/weapon change must not manufacture a hard bump.
    for(unsigned i=0;i<3;++i)for(unsigned j=i;j<3;++j){
        const double a=preciseDot(previous.axis[i],previous.axis[j]);
        const double b=preciseDot(current.axis[i],current.axis[j]);
        const double scale=std::sqrt(preciseDot(current.axis[i],current.axis[i])*preciseDot(current.axis[j],current.axis[j]));
        if(!std::isfinite(scale)||scale<1e-10||std::fabs(a-b)>scale*.001)return contact_motion::Sample();
    }
    const V reciprocal[3]={mul(cross(current.axis[1],current.axis[2]),float(1/determinant)),
        mul(cross(current.axis[2],current.axis[0]),float(1/determinant)),
        mul(cross(current.axis[0],current.axis[1]),float(1/determinant))};
    const float invTime=float(1e9/double(elapsed));
    Sample result;result.origin=current.origin;result.atOrigin=mul(sub(current.origin,previous.origin),invTime);
    if(!finite(result.atOrigin)||length(result.atOrigin)>40.f)return contact_motion::Sample();
    for(unsigned axis=0;axis<3;++axis){
        V direction{};(&direction.x)[axis]=1;
        const V oldDirection=add(add(mul(previous.axis[0],(&reciprocal[0].x)[axis]),
            mul(previous.axis[1],(&reciprocal[1].x)[axis])),mul(previous.axis[2],(&reciprocal[2].x)[axis]));
        result.gradient[axis]=mul(sub(direction,oldDirection),invTime);
        if(!finite(result.gradient[axis]))return contact_motion::Sample();
    }
    result.known=true;return result;
}
}
