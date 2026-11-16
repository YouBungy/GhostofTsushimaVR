#pragma once
#include <cstdint>
namespace afw_history {
// Recentring can leave a late old-epoch image with a larger completion fence.
// Prefer usable current geometry before comparing completion order. Old images
// remain available only as native rotational fallback while history warms up.
template<class Record> bool prefer(const Record& candidate,const Record& held,uint32_t epoch){
 if(!candidate.valid)return false;
 if(!held.valid)return true;
 const bool c=candidate.epoch==epoch,h=held.epoch==epoch;
 return c!=h ? c : candidate.fence>=held.fence;
}
template<class Record> bool current(const Record& r,uint32_t epoch){return r.valid && r.epoch==epoch;}
}
