#pragma once
/* Source-faithful port of TsushimaVR src/game/HandTouch.h contact response.
   Upstream 9ddd89e7c23edc17d029be7d778239dab74da671 (endynamoo/tsushimavr).
   Resolve/Apply and Hand::Update's Begin + LetGo/Hold/Finish are retained.
   Adapter: metres, variable swept shapes, offset-space planes. Geometry discovery
   remains our volume sweep; donor point rays and unchecked re-seeding are NOT used.
MIT License

Copyright (c) 2026 endynamoo

Permission is hereby granted, free of charge, to any person obtaining a copy
of this software and associated documentation files (the "Software"), to deal
in the Software without restriction, including without limitation the rights
to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
copies of the Software, and to permit persons to whom the Software is
furnished to do so, subject to the following conditions:

The above copyright notice and this permission notice shall be included in all
copies or substantial portions of the Software.

THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
SOFTWARE.
*/
#include "contact_feedback.h"
#include <algorithm>
#include <cmath>

namespace contact_handtouch {
using V=contact_feedback::Vec3;
inline float Dot(V a,V b){return a.x*b.x+a.y*b.y+a.z*b.z;}
inline V Add(V a,V b){return {a.x+b.x,a.y+b.y,a.z+b.z};}
inline V Sub(V a,V b){return {a.x-b.x,a.y-b.y,a.z-b.z};}
inline V Mul(V a,float s){return {a.x*s,a.y*s,a.z*s};}
inline float Distance(V a,V b){const V d=Sub(a,b);return std::sqrt(Dot(d,d));}
inline constexpr float kMost=.60f,kFade=.12f;
// The measured shape support has already been folded into minimum. This is
// exactly the upstream radius - Dot(points[plane.point] + out - at, outNormal).
struct Plane { V normal{};float minimum=0; };
inline void Resolve(V &out,const Plane* planes,unsigned count,unsigned rounds=12){
    for(unsigned round=0;round<rounds;++round){
        float worst=0;
        for(unsigned i=0;i<count;++i){
            const Plane &plane=planes[i];
            const float in=plane.minimum-Dot(out,plane.normal);
            if(in>0){worst=std::fmax(worst,in);out=Add(out,Mul(plane.normal,in));}
        }
        if(worst<.0001f)break;
    }
}
struct Contact { unsigned count=0;Plane planes[64]{};V extra{}; };
inline V Apply(const Contact &contact){
    // Offset-space equivalent of shifting all newer hand points by extra,
    // resolving their penetration, then adding extra back.
    V out=contact.extra;
    Resolve(out,contact.planes,contact.count);
    if(!(std::sqrt(Dot(out,out))<=2*kMost))out={};
    return out;
}
class Response {
public:
    const Contact& contact()const{return contact_;}
    V offset()const{return offset_;}
    bool touching()const{return touching_;}
    // Update's immutable raw-point travel is supplied by the sweep adapter,
    // including articulated finger movement; never use corrected pose travel.
    void Begin(float dt,float own){
        own_=std::max(0.f,own);
        const float keep=std::exp(-dt/kFade);
        glide_=Mul(glide_,keep);
    }
    void LetGo(){glide_=Add(glide_,offset_);offset_={};touching_=false;}
    void Hold(V off){
        // Retain the last free knuckle/group position only after our whole
        // geometry and reach checks. Upstream's 60cm escape cannot teleport
        // through a wall here: the adapter independently validates every result.
        if(!(std::sqrt(Dot(off,off))<=kMost)){LetGo();Finish(0,nullptr,{});return;}
        Finish(0,nullptr,off);contact_.extra=Add(contact_.extra,off);touching_=true;
    }
    void Finish(unsigned count,const Plane* planes,V to){
        contact_.count=count;
        for(unsigned i=0;i<count;++i)contact_.planes[i]=planes[i];
        const float change=Distance(offset_,to);
        if(Dot(to,to)<Dot(offset_,offset_) && change>own_+.005f)
            glide_=Add(glide_,Sub(offset_,to));
        offset_=to;contact_.extra=glide_;touching_=Dot(offset_,offset_)>.000001f;
    }
    // Only a successful final publication may override the response history.
    // Rejected candidates must not leave a hidden follower pulling next frame.
    void Accept(V shown){glide_=Sub(shown,offset_);contact_.extra=glide_;}
    // IK/held-grip retention may move the final wrist for reasons unrelated
    // to this world-edge follower. Publication may shorten the existing
    // follower, but must never manufacture new glide from that displacement.
    void Published(V shown){
        const float size=std::sqrt(Dot(glide_,glide_));
        if(size>0){
            const V direction=Mul(glide_,1.f/size);
            const float kept=std::clamp(Dot(Sub(shown,offset_),direction),0.f,size);
            glide_=Mul(direction,kept);
        }
        contact_.extra=glide_;
    }
    void Seed(V offset){*this=Response();offset_=offset;touching_=Dot(offset,offset)>.000001f;}
private:
    float own_=0;V offset_{},glide_{};Contact contact_{};bool touching_=false;
};
}
