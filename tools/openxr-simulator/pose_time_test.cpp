// Build with the patched simulator src directory on the include path.
#include "runtime.cpp"
#include <cstdio>
#include <cstdlib>
static void check(bool ok,const char* why){if(!ok){fprintf(stderr,"FAIL: %s\n",why);exit(1);}}
static float distance(XrQuaternionf a,XrQuaternionf b){return fabsf(a.x-b.x)+fabsf(a.y-b.y)+fabsf(a.z-b.z)+fabsf(a.w-b.w);}
int main(){
 mcp::ControllerPoseCommand parsed;json::Object jsonCommand("{\"velocityX\":0.025,\"velocityY\":-0.0125,\"durationSeconds\":0.75}");
 mcp::ReadControllerSweep(jsonCommand,parsed);
 check(fabsf(parsed.velocityX-.025f)<1e-7f && fabsf(parsed.velocityY+.0125f)<1e-7f && parsed.durationSeconds==.75f,"fractional sweep command values survive parsing");
 uint64_t inputSeen=0,captureSeen=0;
 check(mcp::CommandsDue(inputSeen),"initial input poll");
 check(mcp::CommandsDue(captureSeen),"initial capture poll");
 check(!mcp::CommandsDue(inputSeen),"no redundant input poll");
 mcp::g_commandGeneration.fetch_add(1);
 check(mcp::CommandsDue(captureSeen),"presenter observes new command first");
 check(mcp::CommandsDue(inputSeen),"presenter must not consume input notification");
 mcp::g_commandGeneration.fetch_add(1);
 check(mcp::CommandsDue(inputSeen),"input observes next command first");
 check(mcp::CommandsDue(captureSeen),"input must not consume capture notification");
 check(!mcp::CommandsDue(captureSeen),"notification acknowledged per consumer");
 rt::g_session.handle=(XrSession)1;
 const XrSpace local=(XrSpace)2,view=(XrSpace)3;
 rt::g_referenceSpaces[local]={XR_REFERENCE_SPACE_TYPE_LOCAL,pose_math::Identity()};
 rt::g_referenceSpaces[view]={XR_REFERENCE_SPACE_TYPE_VIEW,pose_math::Identity()};
 rt::g_poseSweepEnabled=true;
 const XrTime start=9000000000000000LL; // 104 days uptime, nanosecond clock
 rt::g_poseSweepStartT=start;
 rt::g_poseSweepFreq=.25f;
 XrViewLocateInfo li{XR_TYPE_VIEW_LOCATE_INFO};li.viewConfigurationType=XR_VIEW_CONFIGURATION_TYPE_PRIMARY_STEREO;li.space=local;
 XrViewState vs{XR_TYPE_VIEW_STATE};uint32_t count=0;
 XrQuaternionf previous{};float maxDelta=0,minDelta=1;
 for(int i=0;i<90;++i){
  li.displayTime=start+int64_t(i)*11111111;
  XrView eyes[2]={{XR_TYPE_VIEW},{XR_TYPE_VIEW}};
  check(xrLocateViews_runtime(rt::g_session.handle,&li,&vs,2,&count,eyes)==XR_SUCCESS,"locate views");
  XrSpaceLocation location{XR_TYPE_SPACE_LOCATION};
  check(xrLocateSpace_runtime(view,local,li.displayTime,&location)==XR_SUCCESS,"locate VIEW space");
  check(distance(location.pose.orientation,eyes[0].pose.orientation)<1e-6f,"VIEW and eyes must share requested time");
  check(distance(eyes[0].pose.orientation,eyes[1].pose.orientation)<1e-6f,"eyes share time");
  check(rt::g_locateTime==0,"locate scope restores preview clock");
  if(i){float d=distance(previous,eyes[0].pose.orientation);maxDelta=std::max(maxDelta,d);minDelta=std::min(minDelta,d);}
  previous=eyes[0].pose.orientation;
  XrView repeated[2]={{XR_TYPE_VIEW},{XR_TYPE_VIEW}};
  check(xrLocateViews_runtime(rt::g_session.handle,&li,&vs,2,&count,repeated)==XR_SUCCESS,"repeat locate");
  check(distance(repeated[0].pose.orientation,previous)==0,"same timestamp reproducible");
 }
 check(minDelta>0.0001f,"no quantized plateaus at long uptime");check(maxDelta<.02f,"no discontinuities at 90 Hz");
 li.space=view;li.displayTime=start+123456789;
 XrView relative[2]={{XR_TYPE_VIEW},{XR_TYPE_VIEW}};
 check(xrLocateViews_runtime(rt::g_session.handle,&li,&vs,2,&count,relative)==XR_SUCCESS,"VIEW-relative locate");
 check(distance(relative[0].pose.orientation,pose_math::Identity().orientation)<1e-6f,"VIEW-relative orientation identity");
 rt::g_headYaw=0;rt::g_controllerSweep[0]={start,1.0,{.1f,0,0}};
 XrPosef last{};
 for(int i=0;i<90;++i){
  rt::LocateTimeScope sample(start+int64_t(i)*11111111);
  XrPosef p{},again{};rt::GetControllerPose(rt::g_leftController,&p);rt::GetControllerPose(rt::g_leftController,&again);
  check(p.position.x==again.position.x,"controller same timestamp reproducible");
  if(i)check(fabsf((p.position.x-last.position.x)-.1f/90.f)<1e-7f,"constant controller delta without file-command quantization");
  last=p;
 }
 {rt::LocateTimeScope sample(start-1000000000);XrPosef p{};rt::GetControllerPose(rt::g_leftController,&p);check(fabsf(p.position.x-rt::g_headPos.x-rt::g_leftController.posOffset.x)<1e-7f,"no motion before trajectory start");}
 {rt::LocateTimeScope sample(start+2000000000);XrPosef p{};rt::GetControllerPose(rt::g_leftController,&p);check(fabsf(p.position.x-rt::g_headPos.x-rt::g_leftController.posOffset.x-.1f)<1e-7f,"bounded trajectory holds endpoint");}
 printf("PASS: independent command consumers; actual locate entry points, 90 timestamped frames, delta %.8f..%.8f; constant controller sweep, long uptime, repeated time, view base\n",minDelta,maxDelta);
}
