// Actual host placement code. No runtime, headset, window or GPU is started.
#define wWinMain unusedHostEntry
#include "../mod/src/host.cpp"
#undef wWinMain
int main(){int failures=0;
 for(bool native:{false,true})for(bool afw:{false,true}) {
  failures+=menuBackgroundEnabled(0,native,afw)!=(native&&!afw);
  failures+=!menuBackgroundEnabled(1,native,afw);
  failures+=menuBackgroundEnabled(2,native,afw);
  failures+=!menuBackgroundEnabled(3,native,afw); // preserve legacy nonzero values
 }
 for(unsigned flags=0;flags<16;flags++){
  XrSpaceLocation p{XR_TYPE_SPACE_LOCATION};p.locationFlags=flags;
  XrViewState v{XR_TYPE_VIEW_STATE};v.viewStateFlags=flags;
  const bool both=(flags&3)==3;
  failures+=xr_pose_validity::space(XR_SUCCESS,p)!=both;
  failures+=xr_pose_validity::views(XR_SUCCESS,2,v)!=both;
  failures+=xr_pose_validity::space(XR_ERROR_RUNTIME_FAILURE,p);
  failures+=xr_pose_validity::views(XR_ERROR_RUNTIME_FAILURE,2,v);
  failures+=xr_pose_validity::views(XR_SUCCESS,1,v);
 }
 static GvShared shared{};S=&shared;S->theaterDist=3;S->theaterHeight=.1f;
 // Native scene overscan must not enlarge cinematic bars/subtitles beyond the
 // lens. Both shared and per-eye UI paths use this actual host selector.
 Shown overscan{};overscan.valid=true;overscan.pose.q[3]=1;
 overscan.fov[0]=overscan.fov[3]=-1.f;overscan.fov[1]=overscan.fov[2]=1.f;
 XrView visible{XR_TYPE_VIEW};visible.pose.orientation.w=1;
 visible.pose.position.y=1.7f;visible.fov={-.75f,.75f,.7f,-.7f};
 XrPosef uiPose{};float uiFov[4]{};
 failures+=!fullUiView(overscan,visible,true,uiPose,uiFov);
 failures+=uiFov[0]!=-.75f||uiFov[2]!=.7f||uiPose.position.y!=1.7f;
 const float uiQ[4]={0,0,0,1},uiEyes[2][3]={{-.032f,1.7f,0},{.032f,1.7f,0}};
 float pairFov[2][4];memcpy(pairFov[0],uiFov,16);memcpy(pairFov[1],uiFov,16);
 float uiPos[3],uiW=0,uiH=0;
 failures+=!uiq::sharedFull(uiQ,uiEyes,pairFov,2.f,1.04f,uiPos,uiW,uiH);
 failures+=uiH<4.f*tanf(.7f)||uiH>=4.f*tanf(1.f); // covers visible fade; excludes oversized render margin
 failures+=!fullUiView(overscan,visible,false,uiPose,uiFov)||uiFov[2]!=1.f;
 overscan.flags=GV_SLOT_FLAT;failures+=fullUiView(overscan,visible,false,uiPose,uiFov);
 local=(XrSpace)(uintptr_t)1;viewSp=(XrSpace)(uintptr_t)2;
 XrCompositionLayerQuad q{XR_TYPE_COMPOSITION_LAYER_QUAD};XrPosef bad{};
 bad.orientation={NAN,NAN,NAN,NAN};bad.position={NAN,NAN,NAN};
 screenPose(q,false,bad,0);
 failures+=qPlaced||q.space!=viewSp||q.pose.orientation.w!=1||q.pose.position.z!=-3||!std::isfinite(q.pose.position.y);
 XrPosef good{{0,0,0,1},{4,1.7f,5}};screenPose(q,true,good,0);
 failures+=!qPlaced||q.space!=local||fabsf(q.pose.position.x-4)>.0001f||fabsf(q.pose.position.z-2)>.0001f;
 good.position.x=8;screenPose(q,true,good,0);failures+=fabsf(q.pose.position.x-4)>.0001f;
 screenPose(q,false,bad,0);failures+=qPlaced||q.space!=viewSp;
 screenPose(q,true,good,0);failures+=!qPlaced||q.space!=local||fabsf(q.pose.position.x-8)>.0001f;
 good.position.x=9;screenPose(q,true,good,0);failures+=fabsf(q.pose.position.x-8)>.0001f; // head movement does not re-anchor a visible screen
 good.position.x=10;screenPose(q,true,good,1);failures+=fabsf(q.pose.position.x-10)>.0001f;
 wPlaced=false;good.position.x=4;
 auto panel=worldPanelPose(good,2,0);failures+=fabsf(panel.position.x-4)>.0001f;
 // Calls may be separated by arbitrary stalls: only an explicit context reset
 // or recenter can move a world-locked panel to the current head position.
 good.position.x=8;panel=worldPanelPose(good,2,0);failures+=fabsf(panel.position.x-4)>.0001f;
 panel=worldPanelPose(good,2,1);failures+=fabsf(panel.position.x-8)>.0001f;
 wPlaced=false;good.position.x=10;panel=worldPanelPose(good,2,1);failures+=fabsf(panel.position.x-10)>.0001f;
 // Exercise the real effect scheduler with an existing uploaded image. A failed
 // acquisition must not consume the dirty signature, even at settled full black.
 fx::tried=true;fx::sc.sc=(XrSwapchain)(uintptr_t)1;
 for(auto &upload:fx::up)upload=(ID3D12Resource*)(uintptr_t)1;
 fx::haveImage=true;fx::on=false;fx::drawnFade=.5f;fx::drawnRequest=1;
 fx::lastDrawSig=5000;fx::transition={};
 S->sceneFadeRequest=1;S->sceneFadeApplied=0;
 fx::want(1000,false);
 for(int i=1;i<=5;i++)fx::want(1000+i*50,false);
 failures+=fx::fade!=1.f;
 failures+=!fx::want(1300,false); // previous want wasn't acquired/recorded
 failures+=fx::lastDrawSig!=5000;
 fx::drawnFade=1.f;fx::drawnRequest=1;
 failures+=!fx::blackReceipt();
 S->sceneFadeRequest=2;
 failures+=!fx::want(1350,false);
 failures+=fx::blackReceipt(); // old black image cannot acknowledge request 2
 for(auto &upload:fx::up)upload=nullptr;
 fx::sc.sc=XR_NULL_HANDLE;
 printf("XR validity flags, failed locate, inferred-valid poses, poisoned position, startup menu, loss/recovery/recenter: %d failures\n",failures);
 return failures?1:0;
}
