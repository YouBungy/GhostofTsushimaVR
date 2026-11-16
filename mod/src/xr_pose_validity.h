#pragma once
#include <openxr/openxr.h>
namespace xr_pose_validity {
inline bool space(XrResult result,const XrSpaceLocation& location) {
 constexpr XrSpaceLocationFlags required=XR_SPACE_LOCATION_ORIENTATION_VALID_BIT|XR_SPACE_LOCATION_POSITION_VALID_BIT;
 return XR_SUCCEEDED(result) && (location.locationFlags&required)==required;
}
inline bool views(XrResult result,uint32_t count,const XrViewState& state) {
 constexpr XrViewStateFlags required=XR_VIEW_STATE_ORIENTATION_VALID_BIT|XR_VIEW_STATE_POSITION_VALID_BIT;
 return XR_SUCCEEDED(result) && count==2 && (state.viewStateFlags&required)==required;
}
// VALID is sufficient: inferred but valid poses remain usable during a brief
// loss of optical tracking. TRACKED alone never makes undefined data usable.
}
