#pragma once
#include "contact_runtime.h"
#include "contact_palm_egress.h"

namespace contact_sword_path {
// A holding palm may graze the free forearm partway through an otherwise
// clear bend. Only the free wrist can yield. Scale its movement by where
// along the forearm and when in the sweep the two actually met.
inline bool freeWristEscape(uint64_t owner,const contact_runtime::Frame &previous,
                            const contact_runtime::Frame &next,unsigned free,
                            const contact_constraints::Hit &touch,contact_constraints::V &correction){
    using namespace contact_constraints;
    if(free>1||previous.support||next.support||next.holder!=1-free)return false;
    const auto forearm=(1ull<<63)|(owner<<5)|(2u+4u*free);
    if(!touch.touching||touch.kind!=Kind::Player||touch.surface!=forearm||touch.fraction<.1f)return false;
    const auto &oldFore=previous.hand[free];
    const auto &newFore=next.hand[free];
    const auto mix=[](V a,V b,float t){return add(a,mul(sub(b,a),t));};
    const V elbow=mix(oldFore.elbow,newFore.elbow,touch.fraction);
    const V wrist=mix(oldFore.wrist,newFore.wrist,touch.fraction);
    const V arm=sub(wrist,elbow);const float size=dot(arm,arm);
    if(size<.001f)return false;
    const float along=std::clamp(dot(sub(touch.point,elbow),arm)/size,0.f,1.f);
    if(along<.2f)return false;
    const V bodyStep=mix(sub(newFore.elbow,oldFore.elbow),sub(newFore.wrist,oldFore.wrist),along);
    const V handStep=add(sub(next.hand[1-free].palm,previous.hand[1-free].palm),touch.contactOffsetDelta);
    const float into=std::max(0.f,-dot(sub(handStep,bodyStep),touch.normal));
    const float gap=(.0015f+into*(1.f-touch.fraction))/(along*touch.fraction);
    correction=mul(touch.normal,-std::min(.035f,gap));
    return finite(correction);
}
}
