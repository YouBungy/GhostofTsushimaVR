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
#include <cstdarg>
#include "gotvr_shared.h"
using u32=uint32_t;using u64=uint64_t;
static wchar_t g_dir[MAX_PATH]=L".";
static GvShared shared{};static GvShared *S=&shared;
static XrInstance inst{};static XrSession sess{};static XrSpace local{};
static PFN_xrGetInstanceProcAddr gipa{};static PFN_xrLocateSpace xrLocateSpace_{};
static std::vector<std::string> messages;
static void logf(const char *format,...){char line[512];va_list args;va_start(args,format);vsnprintf(line,sizeof line,format,args);va_end(args);messages.push_back(line);}
static bool ok(XrResult r,const char*){return XR_SUCCEEDED(r);}
#include "xrinput.h"
#define CHECK(x) do{if(!(x)){std::fprintf(stderr,"FAIL %d: %s\n",__LINE__,#x);std::exit(1);}}while(0)
static std::map<std::string,XrPath> paths;
static std::map<XrPath,std::string> names;
static unsigned actions=0,spaces=0,attached=0,frameCalls=0,frameTouches=0,indexForce=0,touchCalls=0;
static std::set<std::string> framePaths;
static unsigned failedSpaces=0;static bool failureWrites=false;
static XrResult XRAPI_CALL stringPath(XrInstance,const char *s,XrPath *p){
    auto i=paths.find(s);if(i==paths.end()){XrPath n=paths.size()+1;paths[s]=n;names[n]=s;*p=n;}else *p=i->second;return XR_SUCCESS;
}
static XrResult XRAPI_CALL createSet(XrInstance,const XrActionSetCreateInfo *i,XrActionSet *s){CHECK(i->priority==0);*s=(XrActionSet)(uintptr_t)99;return XR_SUCCESS;}
static XrResult XRAPI_CALL createAction(XrActionSet,const XrActionCreateInfo *i,XrAction *a){
    CHECK(actions<xin::A_N);CHECK(i->actionType==xin::kActs[actions].type);CHECK(i->countSubactionPaths==2);
    CHECK(std::strcmp(i->actionName,xin::kActs[actions].name)==0);*a=(XrAction)(uintptr_t)(100+actions++);return XR_SUCCESS;
}
static XrResult XRAPI_CALL createSpace(XrSession,const XrActionSpaceCreateInfo *i,XrSpace *s){
 CHECK(i->poseInActionSpace.orientation.w==1);const unsigned n=spaces++;
 CHECK(i->subactionPath==xin::handPath[n/2]);CHECK(i->action==xin::act[(n&1)?xin::A_AIM:xin::A_GRIP]);
 if(failedSpaces&(1u<<n)){if(failureWrites)*s=(XrSpace)(uintptr_t)9999;return XR_ERROR_RUNTIME_FAILURE;}
 *s=(XrSpace)(uintptr_t)(200+n);return XR_SUCCESS;
}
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
static void bindingChecks(){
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
    for(const char *h:{"left","right"}){
        framePaths.erase(std::string("/user/hand/")+h+"/input/bumper/click");
        framePaths.insert(std::string("/user/hand/")+h+"/input/shoulder/click");
    }
    prepare(true);CHECK(xin::init());CHECK(frameCalls==2&&frameTouches==8);
    for(const char *h:{"left","right"})framePaths.erase(std::string("/user/hand/")+h+"/input/shoulder/click");
    prepare(true);CHECK(xin::init());CHECK(frameCalls==3&&frameTouches==8);
    prepare(false);CHECK(xin::init());CHECK(frameCalls==0);CHECK(indexForce==2&&touchCalls==1&&attached==1);
    std::puts("xrinput actual init: PASS (strict Frame proposal accepts once with all 8 touch bindings; Index force/Touch preserved; extension absent skips Frame)");
}

static unsigned queried[2][2],located[2][2];
static XrResult XRAPI_CALL sync(XrSession,const XrActionsSyncInfo*){return XR_SUCCESS;}
static xin::Act pressed=xin::A_PRIMARY;
static XrResult XRAPI_CALL boolState(XrSession,const XrActionStateGetInfo *i,XrActionStateBoolean *s){s->isActive=XR_TRUE;s->currentState=i->action==xin::act[pressed];return XR_SUCCESS;}
static XrResult XRAPI_CALL real(XrSession,const XrActionStateGetInfo*,XrActionStateFloat *s){s->isActive=XR_FALSE;return XR_SUCCESS;}
static XrResult XRAPI_CALL vector2(XrSession,const XrActionStateGetInfo*,XrActionStateVector2f *s){s->isActive=XR_FALSE;return XR_SUCCESS;}
static XrResult XRAPI_CALL pose(XrSession,const XrActionStateGetInfo *i,XrActionStatePose *s){
 const int h=i->subactionPath==xin::handPath[1],k=i->action==xin::act[xin::A_AIM];++queried[h][k];s->isActive=XR_TRUE;return XR_SUCCESS;
}
static XrResult XRAPI_CALL locate(XrSpace sp,XrSpace,XrTime,XrSpaceLocation *s){
 const uintptr_t n=(uintptr_t)sp;CHECK(n>=200&&n<204);CHECK(!(failedSpaces&(1u<<(n-200))));++located[(n-200)/2][(n-200)%2];
 s->locationFlags=XR_SPACE_LOCATION_POSITION_VALID_BIT|XR_SPACE_LOCATION_ORIENTATION_VALID_BIT|XR_SPACE_LOCATION_POSITION_TRACKED_BIT|XR_SPACE_LOCATION_ORIENTATION_TRACKED_BIT;
 s->pose.orientation.w=1;s->pose.position={.1f,.2f,.3f};return XR_SUCCESS;
}
int main(){
 bindingChecks();unsigned cases=0;
 for(bool write:{false,true})for(unsigned failures:{1u,2u,4u,8u,15u}){
  prepare(false);messages.clear();failedSpaces=failures;failureWrites=write;
  for(int h=0;h<2;++h)xin::gripSp[h]=xin::aimSp[h]=(XrSpace)(uintptr_t)7777;
  CHECK(xin::init());CHECK(xin::ready&&spaces==4&&attached==1&&actions==xin::A_N);
  for(unsigned h=0;h<2;++h)for(unsigned k=0;k<2;++k){
   const bool failed=failures&(1u<<(h*2+k));const auto sp=k?xin::aimSp[h]:xin::gripSp[h];
   CHECK(sp==(failed?XR_NULL_HANDLE:(XrSpace)(uintptr_t)(200+h*2+k)));
   if(failed){const std::string expected=std::string("controllers: ")+(h?"right":"left")+" "+(k?"aim_pose":"grip_pose")+" action space creation failed (";
    bool logged=false;for(const auto &m:messages)if(m.find(expected)==0)logged=true;CHECK(logged);}
  }
  memset(queried,0,sizeof queried);memset(located,0,sizeof located);shared={};
  xin::sSync=sync;xin::sBool=boolState;xin::sFloat=real;xin::sVec2=vector2;xin::sPose=pose;
  xin::sHapOn=nullptr;xin::sHapOff=nullptr;xin::profDirty=false;xrLocateSpace_=locate;
  xin::frame(1000000000+cases*11111111,true,[](auto commit){commit();});
  CHECK(S->inActive);for(unsigned h=0;h<2;++h){
   CHECK(S->hand[h].buttons==GV_BTN_PRIMARY);for(unsigned k=0;k<2;++k){
    const bool failed=failures&(1u<<(h*2+k));CHECK(queried[h][k]==unsigned(!failed)&&located[h][k]==unsigned(!failed));
    CHECK(bool(S->hand[h].poseValid&(1u<<k))==!failed);
   }
  }++cases;
 }
 for(auto &name:S->inProfile)std::strcpy(name,"/interaction_profiles/valve/frame_controller_valve");
 struct Case{xin::Act a;unsigned side,pad,canonical;};
 const Case split[]={{xin::A_PAD_UP,0,1,GV_BTN_SECONDARY},{xin::A_PRIMARY,0,2,GV_BTN_PRIMARY},
    {xin::A_PAD_LEFT,0,4,GV_BTN_SECONDARY},{xin::A_PAD_RIGHT,0,8,GV_BTN_SECONDARY},{xin::A_MENU,0,32,GV_BTN_MENU},
    {xin::A_PAD_MENU,1,16,0},{xin::A_PRIMARY,1,0x1000,GV_BTN_PRIMARY},{xin::A_SECONDARY,1,0x2000,GV_BTN_SECONDARY},
    {xin::A_PAD_X,1,0x4000,GV_BTN_SECONDARY},{xin::A_PAD_Y,1,0x8000,GV_BTN_SECONDARY},
    {xin::A_PAD_SHOULDER,0,0x100,0},{xin::A_PAD_SHOULDER,1,0x200,0}};
 for(const auto &c:split){pressed=c.a;xin::frame(2000000000+cases++*11111111,true,[](auto commit){commit();});
    const auto b=S->hand[c.side].buttons;CHECK((b>>16)==c.pad);CHECK((b&0xffffu)==(c.canonical|GV_BTN_FRAME_PAD));}
 std::puts("PASS: split Frame gamepad buttons and first-person aliases, both shoulder path spellings and fallback");
 std::printf("xrinput actual init/frame space failures: %u cases PASS (each grip/aim, stale/untrusted output, exact logs, buttons/opposite poses preserved)\n",cases);
}
