#include "../mod/src/ladder_policy.h"
#include "../mod/src/traversal.h"
#include <cassert>
#include <cstdio>
int main(){
    ladder_policy::Actions actions;
    actions.launch(1,101,304);assert(actions.active(1)&&!actions.active(2));
    actions.launch(1,102,304);actions.stop(101);assert(actions.active(1));
    actions.stop(102);assert(!actions.active(1));
    actions.launch(1,103,304);actions.launch(1,103,303);assert(!actions.active(1));
    actions.launch(2,104,304);assert(!actions.active(1));actions.reset();assert(!actions.active(2));
    for(uintptr_t i=0;i<9;++i)actions.launch(1,200+i,304);
    assert(!actions.active(1)); // overflow refuses incomplete lifetime tracking
    assert(!ladder_policy::blockMovement(true,true));
    assert(ladder_policy::blockMovement(true,false));
    assert(!ladder_policy::blockMovement(false,false));
    const float headings[]={-130.f,130.f};
    for(float initial:headings) {
        traversal::State turn;float sum=0;unsigned completedAt=0;
        for(unsigned i=0;i<350;++i){const float d=turn.step(1000+i*10,traversal::Ladder,15,true,initial,.01f,20);
            assert(std::isfinite(d)&&std::fabs(d)<=11.0f);sum+=d;   // 23 Nov (owner: "Turning for ladders still takes too long"): 0.25 s per 180 deg - at most 11 deg in a 10 ms tick (was 3.61: 0.6 s for 145 deg)
            if(!completedAt&&turn.turns&&!turn.turning)completedAt=i*10;}
        assert(completedAt>0&&completedAt<=400);   // 23 Nov: settled and turned inside 0.4 s (was 0.9)
        assert(std::fabs(sum-traversal::wrap180(15-initial))<.01f&&turn.turns==1);
        for(unsigned i=0;i<100;++i)assert(turn.step(4500+i*10,traversal::Ladder,15,true,-45,.01f,20)==0);
        assert(turn.step(5600,traversal::None,15,true,-45,.01f,20)==0&&!turn.turning);
    }
    assert(traversal::selfTest());
    std::puts("ladder: native occurrence lifetime, child/reuse/overflow guards, ascent/descent input and single eased facing PASS");
}
