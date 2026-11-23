#include "../mod/src/attack.h"
#include <cassert>
#include <cstdio>
int main(){
    atk::Cfg cfg;atk::Intent intent;atk::ChargeHaptics rumble;
    int ready=0,full=0;uint32_t events=0;float q[4]={0,0,0,1};
    for(int i=0;i<200;i++){
        // Walk physically as well as in game. Hand and head have the same LOCAL
        // translation; simulated world movement is intentionally not an input.
        float head[3]={i*.07f,1.7f,-i*.1f};
        float hand[3]={head[0]+.2f,head[1]-.3f,head[2]-.4f};
        atk::V3 hands[2]={atk::relativeGrip(hand,head),atk::relativeGrip(hand,head)};
        const auto e=intent.step(1000+i*20,atk::relativeTip(hand,q,head,85),hands,false,1,cfg);
        events|=e;ready+=(e&atk::E_CHARGED)!=0;
        auto pulse=rumble.step(1000+i*20,e,intent.charge,intent.chargeAt,cfg.chargeMs,.7f);
        full+=pulse.ms==90;
        if(i>24)assert(pulse.mask==0); // No periodic reminder while charged.
    }
    assert(ready==1&&full==1&&intent.charge==2&&intent.restarts==0&&!(events&atk::E_SWING));
    // A rejected draw/snap-turn stroke must not spend a charge even if it crosses
    // both swing thresholds. Resume on a fresh motion segment.
    atk::V3 hands[2]={atk::v3(0,0,0),atk::v3(0,0,0)};
    for(int i=0;i<20;i++)assert(!(intent.step(5000+i*20,atk::v3(i*20.f,0,0),hands,false,1,cfg,false)&atk::E_SWING));
    assert(intent.charge==2&&intent.heavies==0);
    intent.step(5400,atk::v3(380,0,0),hands,false,1,cfg);
    events=0;for(int i=1;i<9;i++)events|=intent.step(5400+i*20,atk::v3(380+i*8.f,0,0),hands,false,1,cfg);
    assert((events&atk::E_SWING)&&intent.heavies==1&&intent.heavyReady());
    // Modest hand drift is allowed; a deliberate 45 cm relocation restarts.
    atk::Intent drift;drift.step(100,{},hands,false,1,cfg);
    hands[1].x=30;drift.step(400,{},hands,false,1,cfg);assert(drift.restarts==0);
    hands[1].x=45;drift.step(420,{},hands,false,1,cfg);assert(drift.restarts==1&&drift.charge==1);
    drift.step(870,{},hands,false,1,cfg);assert(drift.charge==2);
    drift.step(890,{},hands,false,0,cfg);drift.step(1150,{},hands,false,0,cfg);assert(!drift.heavyReady());
    std::puts("heavy charge: moving-player invariance, suppression before spend, tolerant stillness, ramp/one thump/silence PASS");
}
