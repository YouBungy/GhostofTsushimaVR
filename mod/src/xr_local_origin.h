#pragma once
#include <openxr/openxr.h>
#include <array>
#include <cstdint>
#include <limits>

namespace xr_local_origin {
enum class Add { ignored, added, duplicate, resync, refused };
struct Timeline {
    struct Boundary { XrTime time; uint32_t origin; };
    static constexpr unsigned capacity=32;
    XrSession session=XR_NULL_HANDLE;
    std::array<Boundary,capacity> pending{};
    unsigned count=0;
    uint32_t base=0,next=0,recoveryOrigin=0;
    XrTime floor=std::numeric_limits<XrTime>::min();
    bool failed=false,recovery=false;
    bool renew() {
        if(recovery)return true;
        if(next>=UINT32_MAX-1){failed=true;return false;}
        recoveryOrigin=++next;recovery=true;return true;
    }
    void reset(XrSession owner,uint32_t initial=0,bool publishedBefore=false) {
        *this={};session=owner;base=next=initial;
        if(owner!=XR_NULL_HANDLE && publishedBefore)renew();
    }
    Add add(const XrEventDataReferenceSpaceChangePending& event) {
        if(session==XR_NULL_HANDLE || event.session!=session || event.referenceSpaceType!=XR_REFERENCE_SPACE_TYPE_LOCAL)return Add::ignored;
        if(failed)return Add::refused;
        // A late event can change the basis of coordinates already consumed.
        // Do not infer duplication or rebase unknown history. Publish a fresh
        // origin with the next valid display-time packet and forget old poses.
        if(event.changeTime<=floor){
            return renew()?Add::resync:Add::refused;
        }
        unsigned at=0;while(at<count && pending[at].time<event.changeTime)++at;
        if(at<count && pending[at].time==event.changeTime)return Add::duplicate;
        if(count==capacity || next>=UINT32_MAX-1){failed=true;return Add::refused;}
        for(unsigned i=count;i>at;--i)pending[i]=pending[i-1];
        pending[at]={event.changeTime,++next};++count;return Add::added;
    }
    bool at(XrTime time,uint32_t& origin) const {
        if(failed || session==XR_NULL_HANDLE || time<floor)return false;
        origin=base;
        for(unsigned i=0;i<count && pending[i].time<=time;++i)origin=pending[i].origin;
        return true;
    }
    bool select(XrTime display,XrTime requested,XrTime& target,uint32_t& origin) {
        if(recovery){
            if(failed || session==XR_NULL_HANDLE || display<floor || requested<display)return false;
            target=display;origin=recoveryOrigin;return true;
        }
        uint32_t predicted=0;
        if(requested<display || !at(display,origin) || !at(requested,predicted))return false;
        // Preserve the learned/configured lead. Only the frame straddling a
        // known LOCAL boundary uses display time, so all its spatial poses
        // belong to the same origin the compositor will use for this frame.
        target=predicted==origin?requested:display;
        return true;
    }
    // Called only inside publication of the matching valid pose packet.
    void commit(XrTime display) {
        if(failed || session==XR_NULL_HANDLE)return;
        unsigned crossed=0;while(crossed<count && pending[crossed].time<=display)++crossed;
        if(recovery){base=recoveryOrigin;recovery=false;}
        else if(crossed)base=pending[crossed-1].origin;
        for(unsigned i=crossed;i<count;++i)pending[i-crossed]=pending[i];count-=crossed;
        floor=display;
    }
};
// Flat images have no captured LOCAL eye pose; their screen placement is
// invalidated separately. Unknown-origin spatial publications are refused.
inline bool image(bool valid,bool flat,uint32_t captured,uint32_t display,bool timelineValid) {
    return valid && (flat || (timelineValid && captured==display));
}
}
