#include "../mod/src/render_tracking.h"
#include "../mod/src/view_turn.h"
#include <cstdio>
int main(){
 static GvShared shared{};render_tracking::Cache cache;render_tracking::Sample sample;int errors=0;
 auto check=[&](bool ok,const char *label){if(!ok){errors++;printf("FAIL %s\n",label);}};
 check(render_tracking::earlyOwns(20,20,true) && render_tracking::earlyOwns(20,21,true),"native early anchor owns both virtual eye IDs");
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
