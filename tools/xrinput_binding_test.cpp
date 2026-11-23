// Runs the real xin::init against a strict published Steam Frame profile.
// Header selected by include directory; no OpenXR loader/runtime or device.
#include <windows.h>
#include <openxr/openxr.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
#include <map>
#include <set>
#include "gotvr_shared.h"
using u32=uint32_t;using u64=uint64_t;
static GvShared shared{};static GvShared *S=&shared;
static XrInstance inst{};static XrSession sess{};static XrSpace local{};
static PFN_xrGetInstanceProcAddr gipa{};static PFN_xrLocateSpace xrLocateSpace_{};
static void logf(const char*,...){}
static bool ok(XrResult r,const char*){return XR_SUCCEEDED(r);}
#include "xrinput.h"
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);std::exit(1);}}while(0)
static std::map<std::string,XrPath> paths;
static std::map<XrPath,std::string> names;
static unsigned actions=0,spaces=0,attached=0,frameCalls=0,frameTouches=0,indexForce=0,touchCalls=0;
static std::set<std::string> framePaths;
static XrResult XRAPI_CALL stringPath(XrInstance,const char *s,XrPath *p){
    auto i=paths.find(s);if(i==paths.end()){XrPath n=paths.size()+1;paths[s]=n;names[n]=s;*p=n;}else *p=i->second;return XR_SUCCESS;
}
static XrResult XRAPI_CALL createSet(XrInstance,const XrActionSetCreateInfo *i,XrActionSet *s){CHECK(i->priority==0);*s=(XrActionSet)(uintptr_t)99;return XR_SUCCESS;}
static XrResult XRAPI_CALL createAction(XrActionSet,const XrActionCreateInfo *i,XrAction *a){
    CHECK(actions<xin::A_N);CHECK(i->actionType==xin::kActs[actions].type);CHECK(i->countSubactionPaths==2);
    CHECK(std::strcmp(i->actionName,xin::kActs[actions].name)==0);*a=(XrAction)(uintptr_t)(100+actions++);return XR_SUCCESS;
}
static XrResult XRAPI_CALL createSpace(XrSession,const XrActionSpaceCreateInfo *i,XrSpace *s){CHECK(i->poseInActionSpace.orientation.w==1);*s=(XrSpace)(uintptr_t)(200+spaces++);return XR_SUCCESS;}
static XrResult XRAPI_CALL attach(XrSession,const XrSessionActionSetsAttachInfo *i){CHECK(i->countActionSets==1);++attached;return XR_SUCCESS;}
static XrResult XRAPI_CALL suggest(XrInstance,const XrInteractionProfileSuggestedBinding *i){
    const auto &profile=names.at(i->interactionProfile);
    if(profile=="/interaction_profiles/oculus/touch_controller")++touchCalls;
    if(profile=="/interaction_profiles/valve/index_controller")for(unsigned b=0;b<i->countSuggestedBindings;b++){
        const auto &p=names.at(i->suggestedBindings[b].binding);if(p.find("/input/squeeze/force")!=std::string::npos)++indexForce;
    }
    if(profile!="/interaction_profiles/valve/frame_controller_valve")return XR_SUCCESS;
    ++frameCalls;frameTouches=0;
    for(unsigned b=0;b<i->countSuggestedBindings;b++){
        const auto &binding=i->suggestedBindings[b];const auto &p=names.at(binding.binding);
        if(!framePaths.count(p))return XR_ERROR_PATH_UNSUPPORTED;
        if(binding.action==xin::act[xin::A_THUMBTOUCH]||binding.action==xin::act[xin::A_TRIGTOUCH])++frameTouches;
        CHECK(binding.action!=xin::act[xin::A_SQZFORCE]);
    }
    return XR_SUCCESS;
}
static void XRAPI_CALL unused(){}
static XrResult XRAPI_CALL proc(XrInstance,const char *n,PFN_xrVoidFunction *p){
#define ENTRY(name,fn) if(!std::strcmp(n,name)){*p=(PFN_xrVoidFunction)fn;return XR_SUCCESS;}
    ENTRY("xrStringToPath",stringPath)ENTRY("xrCreateActionSet",createSet)ENTRY("xrCreateAction",createAction)
    ENTRY("xrCreateActionSpace",createSpace)ENTRY("xrAttachSessionActionSets",attach)ENTRY("xrSuggestInteractionProfileBindings",suggest)
#undef ENTRY
    // init only loads the remaining frame-time functions; it does not call them.
    *p=unused;return XR_SUCCESS;
}
static void prepare(bool frame){
    actions=spaces=attached=frameCalls=frameTouches=indexForce=touchCalls=0;
    paths.clear();names.clear();xin::enabledExt.clear();if(frame)xin::enabledExt.push_back("XR_VALVE_frame_controller_interaction");
    xin::ready=false;gipa=proc;
}
int main(){
    // Valve's published profile: all supported component paths, with no squeeze/force.
    const char *common[]={"input/system/touch","input/system/click","input/bumper/touch","input/bumper/click",
      "input/squeeze/touch","input/squeeze/click","input/squeeze/value","input/trigger/touch","input/trigger/click","input/trigger/value",
      "input/thumbstick/touch","input/thumbstick/click","input/thumbstick/x","input/thumbstick/y","input/thumbstick",
      "input/grip/pose","input/aim/pose","output/haptic"};
    for(const char*h:{"left","right"})for(const char*c:common)framePaths.insert(std::string("/user/hand/")+h+"/"+c);
    for(const char*b:{"dpad_up","dpad_down","dpad_left","dpad_right","view"})for(const char*c:{"click","touch"})framePaths.insert(std::string("/user/hand/left/input/")+b+"/"+c);
    for(const char*b:{"a","b","x","y","menu"})for(const char*c:{"click","touch"})framePaths.insert(std::string("/user/hand/right/input/")+b+"/"+c);
    prepare(true);CHECK(xin::init());CHECK(actions==xin::A_N&&spaces==4&&attached==1);
    CHECK(frameCalls==1);CHECK(frameTouches==8);CHECK(indexForce==2);CHECK(touchCalls==1);
    prepare(false);CHECK(xin::init());CHECK(frameCalls==0);CHECK(indexForce==2&&touchCalls==1&&attached==1);
    std::puts("xrinput actual init: PASS (strict Frame proposal accepts once with all 8 touch bindings; Index force/Touch preserved; extension absent skips Frame)");
}
