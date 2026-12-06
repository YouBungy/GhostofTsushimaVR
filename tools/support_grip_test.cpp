#include "../mod/src/support_grip.h"
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <initializer_list>

using namespace support_grip;
static void check(bool result) { if(!result) std::abort(); }
int main() {
    float left[3]={0,1.1f,0},right[3]={.1f,1.1f,0};
    auto readHands=[&](unsigned lf=21u,float squeeze=1.f,unsigned rf=21u) {
        return read(true,lf,squeeze,left,rf,right);
    };
    auto cause=[](const Sample &s){return reason(s,true,false,false,true,true,true,true);};
    Grace g;
    check(cause(readHands())==Reason::None);
    // Valid, tracked pose while the squeeze action stops contributing.
    auto inactive=readHands(5,0);check(cause(inactive)==Reason::NoAction);
    check(g.update(cause(inactive),100,300).end==Reason::None);
    check(g.update(cause(readHands()),111,300).recovered==Reason::NoAction);
    // Grip opened deliberately while the left position is unavailable.
    check(g.update(cause(readHands(16,.1f)),112,300).end==Reason::Released);
    // Full squeeze, fast stroke, one over-threshold sample and back to the handle.
    right[0]=.96f;check(cause(readHands())==Reason::Far);
    check(g.update(cause(readHands()),139,300).end==Reason::None);
    right[0]=.13f;check(g.update(cause(readHands()),161,300).recovered==Reason::Far);
    // Missing positions cannot manufacture a large separation.
    right[0]=15.f;check(cause(readHands(21,1,17))==Reason::RightPose);
    right[0]=std::numeric_limits<float>::quiet_NaN();check(cause(readHands())==Reason::RightPose);
    right[0]=.91f;check(g.update(cause(readHands()),200,300).end==Reason::None);
    check(g.update(cause(readHands()),499,300).end==Reason::None);
    check(g.update(cause(readHands()),500,300).end==Reason::Far);
    check(g.update(cause(readHands()),550,0).end==Reason::Far);
    // A timeout remains bounded if different parts of the input disappear successively.
    check(g.update(Reason::Rail,600,300).end==Reason::None);
    check(g.update(Reason::RightPose,865,300).end==Reason::None);
    check(g.update(Reason::NoAction,900,300).end==Reason::NoAction);
    const auto absent=read(false,21,0,left,21,right);
    check(cause(absent)==Reason::NoAction);
    check(g.update(reason(absent,false,false,false,false,false,false,false),1,300).end==Reason::Stowed);
    check(g.update(reason(absent,true,true,false,false,false,false,false),2,300).end==Reason::Sheath);
    check(g.update(reason(absent,true,false,true,false,false,false,false),3,300).end==Reason::OtherItem);
    // Only distances matter, including at a different tracking origin.
    left[0]=70.f;right[0]=70.12f;check(std::fabs(readHands().separationCm-12.f)<.005f);
    check(cause(readHands(21,.35f))==Reason::None);check(cause(readHands(21,.349f))==Reason::Released);
    check(reason(readHands(),true,false,false,true,true,false,true)==Reason::Blade);
    check(reason(readHands(),true,false,false,true,true,true,false)==Reason::Rail);
    // Actual bridged intervals in the intro report. The primary controller
    // stays live through each gap, including a right-handed quarter turn.
    for(int gap : {16,47,110}) {
        Steering pose;
        float owner[16]={1,0,0,0, 0,1,0,0, 0,0,1,0, 0,0,0,1};
        float target[]={.6f,.8f,0};
        pose.step(owner,true,.016f,target);
        check(target[0]==.6f && target[1]==.8f);
        owner[0]=0;owner[1]=1;owner[4]=-1;owner[5]=0;owner[12]=9;
        for(int ms=0;ms<gap;ms+=16){
            float neutral[]={-1,0,0};
            pose.step(owner,false,.016f,neutral);
            check(neutral[0]<-.79f && neutral[1]>0 && neutral[1]<.6f);
        }
        for(int i=0;i<7;++i){
            float live[]={-.8f,-.6f,0};
            pose.step(owner,true,.016f,live);
            if(!i)check(live[1]>-.35f);
            if(i==6)check(std::fabs(live[1]+.6f)<1e-5f);
        }
    }
    Sample reach{true,true,true,1,90};check(usable(reach));
    reach.separationCm=90.1f;check(!usable(reach));
    check(!usable(inactive) && !usable(absent));
    std::puts("PASS: two-hand support across a fast reach, inactive squeeze, missing poses, deliberate releases and separate native owners");
}
