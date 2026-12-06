#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif
#include "../mod/src/contact_blade_anchor.h"
#include <cassert>
#include <cstdio>
using contact_constraints::V;
using namespace contact_constraints;
namespace bound=contact_blade_anchor;
static V spot(const contact_runtime::Hand &old,const contact_runtime::Hand &now,
              const bound::MaterialPose &pose,const bound::Station &s){
    return pose.at(bound::point(old.weapon[s.piece],s.along,s.rail),
                   bound::point(now.weapon[s.piece],s.along,s.rail),s.arc);
}
int main(){
    unsigned cases=0;float worst=0,capError=0;
    for(float angle:{0.f,.17f,1.1f,2.65f})for(float fraction:{0.f,.24f,.68f,1.f}){
        contact_runtime::Hand a,b;a.valid=true;a.item=44;a.weapons=1;
        a.wrist={.1f,.12f,.02f};
        a.weapon[0]={{.17f,.15f,.02f},{.94f,.18f,.06f},.0025f,.80f,false,{.002f,-.001f,.016f}};
        const V axis{0,0,1},move{.065f,-.10f,.024f};const auto r=fbik::axisAngle(&axis.x,angle);
        const auto rv=[&](V v){return contact_runtime::BladeTurn::rotate(r,v);};
        const auto at=[&](V p){return add(add(a.wrist,move),rv(sub(p,a.wrist)));};
        b=a;b.wrist=add(a.wrist,move);auto &piece=b.weapon[0];piece.a=at(piece.a);piece.b=at(piece.b);piece.halfWidth=rv(piece.halfWidth);
        const contact_runtime::BladeTurn motion(a,b);const bound::MaterialPose pose(motion,a.wrist,b.wrist,fraction);
        for(bool arc:{false,true}){
            if(arc&&motion.slices<=1)continue;
            for(float along:{0.f,.17f,.48f,.87f,1.f})for(float rail:{-1.f,-.76f,-.49f,-.21f,0.f,.24f,.50f,.73f,1.f}){
                const bound::Station wanted{0,along,rail,arc};
                Hit h;h.touching=true;h.fraction=fraction;h.point=spot(a,b,pose,wanted);
                bound::Station s;assert(bound::nearest(a,b,h,s));
                worst=std::max(worst,length(sub(h.point,spot(a,b,pose,s))));++cases;
            }
        }
    }
    // The centreline is outside the finite rectangle. The nearest point along
    // the end cap can still be halfway across its width.
    contact_runtime::Hand hand;hand.valid=true;hand.item=1;hand.weapons=1;
    hand.weapon[0]={{0,0,0},{0,.75f,0},.004f,.75f,false,{.016f,0,0}};
    for(float end:{-.02f,.79f})for(float x:{-.007f,.004f,.012f}){
        Hit hit;hit.touching=true;hit.point={x,end,.003f};bound::Station s;
        assert(bound::nearest(hand,hand,hit,s));assert(s.along==(end<0?0.f:1.f));
        capError=std::max(capError,std::fabs(bound::point(hand.weapon[0],s.along,s.rail).x-x));
    }
    // A twist about the shaft leaves its centreline still. An interior point
    // on the blade flat has its own impact speed and bound wrist offset.
    contact_runtime::Frame old,now;old.epoch=4;old.time=1000000000;old.holder=1;old.hand[1]=hand;
    now=old;now.time+=11000000;
    const V axis{0,1,0};auto &end=now.hand[1].weapon[0];const auto spin=fbik::axisAngle(&axis.x,1.05f);
    end.halfWidth=contact_runtime::BladeTurn::rotate(spin,end.halfWidth);
    Hit hit;hit.touching=hit.motionKnown=true;hit.fraction=0;hit.surface=2;hit.normal={0,0,-1};
    hit.point=bound::point(hand.weapon[0],.63f,.49f);
    V wrist{};fbik::Rot identity{{1,0,0,0,1,0,0,0,1}};
    assert(bound::wrist(hand,now.hand[1],hit,identity,false,wrist));
    const V step=sub(bound::point(end,.63f,.49f),hit.point);
    const float wristError=length(add(wrist,step));
    const auto feedback=bound::feedback(old,old,now,now,hit);
    assert(feedback.motionKnown);
    const float speedError=length(sub(feedback.velocity,mul(step,1/.011f)));
    std::printf("%u rigid sweep stations, worst material error %.5f mm, cap %.5f mm, bound wrist %.5f mm, feedback %.5f m/s\n",
                cases,worst*1000,capError*1000,wristError*1000,speedError);
    std::fflush(stdout);assert(worst<.00001f&&capError<.00001f&&wristError<.00001f&&speedError<.0001f);
}
