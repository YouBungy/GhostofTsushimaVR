#include "../mod/src/vr_combat_difficulty.h"
#include "../mod/src/parry.h"
#include <cassert>
#include <cstdio>

int main() {
    using namespace vr_difficulty;
    assert(parse(nullptr)==Mode::Default && parse(L"default")==Mode::Default);
    assert(parse(L"medium")==Mode::Default && parse(L"")==Mode::Default);
    assert(parse(L"easy")==Mode::Easy && parse(L"hard")==Mode::Hard);
    assert(window(Mode::Default, 137)==137 && window(Mode::Default, .875f)==.875f);
    assert(window(Mode::Easy, 57)==71 && window(Mode::Hard, 57)==46);
    assert(window(Mode::Easy, 245)==306 && window(Mode::Hard, 245)==196);
    assert(window(Mode::Easy, 400)==500 && window(Mode::Hard, 400)==320);
    assert(window(Mode::Easy, 0)==0 && window(Mode::Hard, 0)==0);
    assert(crossing(Mode::Easy, 20)==15 && crossing(Mode::Default, 20)==20 && crossing(Mode::Hard, 20)==25);
    assert(crossing(Mode::Easy, 3)==0 && crossing(Mode::Hard, 89)==90);
    // One real blade contact, then a stationary guard. Only the history
    // window changes. Re-selecting Default remains independent of earlier choices.
    const auto a=melee::v3(0,0,1), b=melee::v3(0,4,1);
    parry::Hist h;
    h.push(melee::v3(-1,2,1),melee::v3(1,2,1),1000);
    const parry::Cfg baseline;
    for (const auto mode : {Mode::Default, Mode::Easy, Mode::Hard, Mode::Easy, Mode::Default}) {
        auto cfg=baseline;
        cfg.windowMult=window(mode,baseline.windowMult);
        cfg.perfectMult=window(mode,baseline.perfectMult);
        assert(parry::judge(h,1230,a,b,cfg).kind==parry::BLOCK);
        assert((parry::judge(h,1270,a,b,cfg).kind==parry::BLOCK)==(mode!=Mode::Hard));
        assert((parry::judge(h,1340,a,b,cfg).kind==parry::BLOCK)==(mode==Mode::Easy));
        assert(parry::judge(h,1400,a,b,cfg).kind==parry::NONE);
    }
    std::puts("VR combat difficulty: profile defaults, real block history, timing bounds and blade angles passed");
}
