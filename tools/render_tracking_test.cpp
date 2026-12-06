#include "../mod/src/render_tracking.h"
#include "../mod/src/view_turn.h"
#include <cstdio>
int main(){
 static GvShared shared{};render_tracking::Cache cache;render_tracking::Sample sample;int errors=0;
 auto check=[&](bool ok,const char *label){if(!ok){errors++;printf("FAIL %s\n",label);}};
 check(render_tracking::earlyOwns(20,20,true) && render_tracking::earlyOwns(20,21,true),"native early anchor owns both virtual eye IDs");
 {
     render_tracking::BodyCenter center;
     float root[]={100.f,200.f,0.f}, pivot[]={107.f,190.f,161.f}, eye[]={118.f,197.f,165.f};
     float job[]={145.f,200.f,3.f},out[3]{};
     center.capture(eye,root,pivot,10.f,170.f,true);
     check(center.locate(job,100.f,70.f,170.f,false,out) && out[0]==163.f && out[1]==197.f && out[2]==168.f,
           "torso follows the accepted locomotion step and ignores independent native camera yaw");
     job[0]=55.f;
     check(center.locate(job,100.f,70.f,170.f,false,out) && out[0]==73.f,
           "torso and retained eye follow a movement correction back toward the NPC");
     check(center.locate(job,100.f,30.f,-100.f,false,out) && std::fabs(out[0]-55.f)<.001f && std::fabs(out[1]-201.f)<.001f,
           "manual turn rotates room-scale offset about the captured camera");
     center.capture(eye,root,pivot,10.f,170.f,false);
     check(center.locate(root,100.f,100.f,170.f,false,out) && std::fabs(out[0]-100.f)<.001f && std::fabs(out[1]-201.f)<.001f,
           "independently simulated view follows its selected camera hold");
     check(center.locate(root,100.f,100.f,170.f,true,out) && out[0]==eye[0] && out[1]==eye[1],
           "held camera keeps its published orientation");
     job[0]=200.f;job[2]=0.f;
     check(!center.locate(job,100.f,0.f,0.f,true,out),"discontinuous root never moves the torso");
     job[0]=NAN;
     check(!center.locate(job,100.f,0.f,0.f,true,out),"invalid root cannot place the torso");
     center.capture(eye,nullptr,pivot,10.f,170.f,false);
     check(center.locate(job,100.f,-90.f,0.f,false,out) && std::memcmp(out,eye,sizeof eye)==0,
           "freshly composed view keeps its world position");
 }
 // The actual restore used by buildPacket must discard a newer host/body sample
 // while preserving eye-specific projection and the current render identifier.
 struct Packet {unsigned frame=20,epoch=3;bool valid=true;int phase=0,eye=0;
                float pose=0,fov[4]{},root=0,leftHand=0,rightHand=0;};
 struct Pair {bool ok=true;unsigned epoch=3;float e[2]={-3.2f,3.2f},f[2][4]={{-.9f,.8f},{-.8f,.9f}};} eyes;
 Packet first{},second{};unsigned tick=10;
 const float motion[]={0,.15f,.3f,.5f,1.5f,2.2f,.6f,.15f,0,0,0,-.15f};
 for(float dx:motion){
     first.root+=dx;first.leftHand=first.root-.21f;first.rightHand=first.root+.24f;
     second.frame=first.frame+1;second.root=40;second.leftHand=-2;second.rightHand=8;
     const bool swap=(tick%2)==0;const int eye=swap?0:1;
     check(render_tracking::restoreSecondEye(second,first,eyes,true,1,swap,tick,tick)&&
           second.frame==first.frame+1&&second.phase==1&&second.eye==eye&&
           second.root==first.root&&second.leftHand==first.leftHand&&second.rightHand==first.rightHand&&
           second.pose==eyes.e[eye]&&second.fov[0]==eyes.f[eye][0]&&second.fov[1]==eyes.f[eye][1],
           "frozen eye retains full simulated pose, with its own eye and projection");
     first.frame+=2;++tick;
 }
 second.frame=first.frame+1;
 check(!render_tracking::restoreSecondEye(second,first,eyes,false,1,false,tick,tick)&&
       !render_tracking::restoreSecondEye(second,first,eyes,true,0,false,tick,tick)&&
       !render_tracking::restoreSecondEye(second,first,eyes,true,1,false,tick,tick+1),
       "other mode, simulation phase and new tick are excluded");
 second.epoch++;
 check(!render_tracking::restoreSecondEye(second,first,eyes,true,1,false,tick,tick),"does not restore across a changed reference");
 second.epoch=first.epoch;eyes.ok=false;
 check(!render_tracking::restoreSecondEye(second,first,eyes,true,1,false,tick,tick),"missing stereo pair is not replayed");
 check(!render_tracking::earlyOwns(20,22,true),"next native simulation cannot retain preceding pair anchor");
 check(!render_tracking::earlyOwns(20,21,false),"AFW still owns just one eye render per simulation");
 check(render_tracking::earlyOwns(0xffffffffu,0,true),"pair ownership handles ID wrap");
 check(render_tracking::earlyAnchorFresh(22,21) && render_tracking::earlyAnchorFresh(22,20),"previous pair's right or left anchor is fresh");
 check(!render_tracking::earlyAnchorFresh(22,19) && !render_tracking::earlyAnchorFresh(22,23) && !render_tracking::earlyAnchorFresh(22,22),"stale future and same-frame anchors rejected");
 check(render_tracking::earlyAnchorFresh(0,0xffffffffu),"anchor freshness handles ID wrap");
 // Native camera changes must not counter-turn a retained camera basis.
 check(render_tracking::anchorHold(-30,0,0)+30==0,"retained native yaw keeps paired compensation");
 check(render_tracking::anchorHold(-30,0,45)+30==45,"manual snap advances retained basis");
 check(std::fabs(render_tracking::anchorHold(20,179,-179)-22)<.001f,"turn wrap preserves two-degree increment");
 check(std::fabs(render_tracking::anchorHold(179,0,5)+176)<.001f,"compensation wraps without discontinuity");
 // A retained camera may capture before or after a player turn. Both states
 // must advance to the same final view, never double-count a partial turn.
 view_turn::State turns;const auto before=turns.read();turns.add(30,true);
 const auto after=turns.read();
 check(render_tracking::anchorHold(before.hold,before.turn,after.turn)==30 &&
       render_tracking::anchorHold(after.hold,after.turn,after.turn)==30,"retained anchor never applies a snap twice");
 turns.add(-12,false);const auto compensated=turns.read();
 check(compensated.turn==30 && render_tracking::anchorHold(after.hold,after.turn,compensated.turn)==30,
       "new native-camera compensation cannot rotate the retained anchor");
 shared.poseValid=1;shared.inActive=1;shared.displayTime=shared.inTime=1000000000;
 shared.poseFrame=1;shared.inSamples=1;shared.head.p[0]=1;shared.hand[0].grip.p[0]=10;
 check(cache.read(shared,1,sample)==render_tracking::Result::matched && sample.head.p[0]==1 && sample.hand[0].grip.p[0]==10,"matched head and hands");
 shared.displayTime+=11000000;shared.poseFrame=2;shared.head.p[0]=2;
 check(cache.read(shared,1,sample)==render_tracking::Result::reused && sample.ticket==1 && sample.head.p[0]==1 && sample.hand[0].grip.p[0]==10,"new head with old hands retains complete prior sample");
 shared.inTime=shared.displayTime;shared.inSamples=2;shared.hand[0].grip.p[0]=20;
 check(cache.read(shared,1,sample)==render_tracking::Result::matched && sample.ticket==2 && sample.head.p[0]==2 && sample.hand[0].grip.p[0]==20,"next complete packet advances together");
 shared.inTime+=11000000;shared.hand[0].grip.p[0]=30;
 check(cache.read(shared,1,sample)==render_tracking::Result::reused && sample.hand[0].grip.p[0]==20,"new hands with old head also refuses mixing");
 check(cache.read(shared,2,sample)==render_tracking::Result::headOnly && !sample.inputsValid && !sample.active,"epoch does not reuse previous tracking");
 shared.inTime=shared.displayTime;cache.read(shared,2,sample);shared.displayTime+=60000000;
 check(cache.read(shared,2,sample)==render_tracking::Result::headOnly && !sample.active,"old cache expires without suppressing the view");
 shared.inActive=0;
 check(cache.read(shared,2,sample)==render_tracking::Result::matched && !sample.active,"focus loss accepts head with neutral input");
 shared.inActive=1;shared.theaterRecenter++;
 check(cache.read(shared,2,sample)==render_tracking::Result::headOnly,"recenter invalidates cached spatial sample");
 shared.poseSeq=1;
 check(cache.read(shared,2,sample)==render_tracking::Result::unavailable,"in-progress view publication is not consumed");
 printf("Render-owned tracking snapshots: %d errors\n",errors);return errors?1:0;
}
