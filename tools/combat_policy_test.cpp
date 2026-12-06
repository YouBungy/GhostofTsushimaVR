#include "../mod/src/combat_policy.h"
#include "../mod/src/guard.h"
#include "../mod/src/input_context.h"
#include "../mod/src/attack.h"
#include <cstdio>
#include <initializer_list>
static int failures;
static void check(bool ok, const char *what) { if (!ok) { std::printf("FAIL: %s\n", what); ++failures; } }
int main() {
    using combat_policy::defendedTouch;
    check(defendedTouch(1030,1000,1000,10,900,1025,300,40),"ordinary parry: late recognition cannot damage at 30ms");
    check(defendedTouch(1125,1000,1100,11,900,1120,300,40),"perfect parry: late recognition of intercept is not a counter");
    check(defendedTouch(1320,1000,1310,10,900,1320,300,40),"ordinary parry: repeated contacts protect delivery");
    check(defendedTouch(1400,1000,1000,10,900,1350,300,40),"ordinary parry: same stroke remains defensive after short timer");
    check(!defendedTouch(1400,1000,1000,10,1350,1390,300,40),"ordinary parry: fresh follow-up still lands");
    check(!defendedTouch(1125,1000,1100,11,1050,1100,300,40),"perfect parry: deliberate fresh counter uses separate timing");
    check(!defendedTouch(2000,1000,1000,10,900,950,300,40),"expired defense does not indefinitely suppress damage");
    check(combat_policy::adultDroppedTouch(195473781,195473656,195473765,9,195473742,195473781,300,40,500,true,195473742,0,true),"pending perfect remains inside the native incoming wind-up, 219 ms before committed plain parry");
    check(!combat_policy::adultDroppedTouch(195475062,195473656,195474109,10,195474850,195475031,300,40,500,false,195474850,195474000,false),"a fresh ordinary counter remains available after the confirmed plain parry");
    using combat_policy::adultDefendedTouch;
    // Captured ordinary-enemy timeline: parry at 125, same stroke recognized
    // at -188, queued contact at 296, delivery at 328 killed a 70-health enemy.
    check(adultDefendedTouch(1328,1125,1312,10,800,812,300,40,2500,true,800),
          "early-windup exception cannot turn the parrying stroke into damage at 203ms");
    check(adultDefendedTouch(1900,1125,1890,10,800,812,300,40,2500,false,800),
          "stumbling enemy cannot take damage from the original stroke beyond 600ms");
    check(!adultDefendedTouch(1500,1125,1490,10,1400,1480,300,40,2500,false,1400),
          "fresh follow-up after 300ms lands despite repeating parry queries");
    check(!adultDefendedTouch(1500,1000,1490,9,1400,1480,300,40,2500,true,1400),
          "new offensive swing in verified early wind-up remains possible");
    check(adultDefendedTouch(1500,1000,1490,9,900,1480,300,40,2500,true,900),
          "late recognition of the block stroke cannot use the wind-up exception");
    check(adultDefendedTouch(1328,1125,1312,10,1300,1320,300,40,2500,false,1300),
          "actual strike or recovery always retains the first 300ms");
    check(!adultDefendedTouch(4000,1125,1500,10,800,812,300,40,2500,false,800),
          "stumble protection expires without permanent invulnerability");
    check(!adultDefendedTouch(1125,1000,1100,11,1050,1100,300,40,2500,false,1050),
          "adult perfect counter retains its shorter independent window");
    // 27 Nov (tester log 23:40, owner: "dont get rid of the freshness check - make it only 1 second, and fix the clock issue").
    // The tracker's clock (5th argument) is 7000 ms ahead of the tick clock here, as on a PC where the two differ.
    check(!adultDefendedTouch(2125,1000,1700,10,2040+7000,2063,300,40,1000,false,2040),
          "captured: a stroke begun 1040 ms after the parry and recognised 62 ms before the touch is fresh - it lands at 1125 ms");
    check(adultDefendedTouch(1800,1000,1700,10,900+7000,1750,300,40,1000,false,900),
          "a stroke begun before the parry is still not fresh inside the 1 s window");
    check(!adultDefendedTouch(2001,1000,1700,10,900+7000,1750,300,40,1000,false,900),
          "after the 1 s window the same stroke is no longer held back");
    check(adultDefendedTouch(1200,1000,1190,10,1150+7000,1190,300,40,1000,false,1150),
          "the first 300 ms after a parry stay closed even to a fresh stroke");
    check(adultDefendedTouch(1900,1000,1700,10,1300+7000,1350,300,40,1000,false,1300),
          "a stroke recognised more than 500 ms before the touch is not fresh");
    check(combat_policy::freshStroke(2105,1000,2040,2063) && !combat_policy::freshStroke(2105,1000,2040+7000,2063),
          "negative control: on the tracker's clock the same fresh stroke fails the test (the fault of the 23:40 log)");
    check(!adultDefendedTouch(1125,1000,1100,11,1050,1100,300,40,1000,false,9999999),
          "a perfect parry's counter: a stroke begun after the contact on the defence's own clock lands");
    // 29 Nov evening (owner's run 18:26, enemy ...1bc000): the perfect parry's real blow at 313984, the parrying stroke (begun before it; the tracker's
    // clock 24.9 s ahead) touched him 31 ms later and was delivered 78 ms later - it killed him as a x2.5 counter.
    check(adultDefendedTouch(314015,313984,313984,11,313700+24887,314015,300,40,500,false,313700),
          "the stroke that perfect-parried cannot cut him 31 ms after the blow (the tracker's clock no longer decides)");
    check(adultDefendedTouch(314062,313984,313984,11,313700+24887,314015,300,40,500,false,313700),
          "... nor 78 ms after it, at the delivery");
    check(!adultDefendedTouch(314400,313984,313984,11,314200+24887,314380,300,40,500,false,314200),
          "a new stroke begun after the perfect parry is the counter and lands");
    check(combat_policy::adultDroppedTouch(314015,313656,313953,11,313700+24887,314015,300,40,500,false,313700,313984,true),
          "the game's reaction (the real blow) is the perfect parry's contact: a stroke begun after the first ASK but before the blow is still the parrying stroke");
    check(!combat_policy::adultDroppedTouch(314400,313656,313953,11,314200+24887,314380,300,40,500,false,314200,313984,false),
          "... and the counter begun after the real blow lands");
    // the plain parry on the spearman ...1c6000: touched 812 ms after the real blow by the stroke that parried (one continuous movement)
    check(!combat_policy::adultDroppedTouch(337515,336600,336703,10,336500+24887,336625,300,40,500,false,336507,336703,false),
          "0.5 s fresh-stroke window: 812 ms after the parry the same stroke lands");
    check(combat_policy::adultDroppedTouch(337103,336600,336703,10,336500+24887,336625,300,40,500,false,336507,336703,false),
          "... while 400 ms after it the parrying stroke still cannot cut him");
    check(combat_policy::adultDroppedTouch(337515,336600,336703,10,336500+24887,336625,300,40,1000,false,336507,336703,false),
          "negative control: with the old 1 s window that touch was dropped (the owner's report)");
    // 29 Nov (tester's run of 28 Nov 04:01, enemy ...460000; owner: "dropped hits long after parrying, which shouldn't be dropped").
    // Times are the log's ticks less 67538000. The game first asked about his attack at 562; the mod answered "parry" from 671;
    // the game's own reaction (the real blow on the blade) came at 1812. D = that attack's wind-up (900 before any was learned).
    using combat_policy::adultDroppedTouch; using combat_policy::blowDue;
    check(!blowDue(781,562,900,300) && !adultDroppedTouch(781,671,781,10,739+7000,703,300,40,1000,blowDue(781,562,900,300),629,0,true),
          "captured 6.75 s: a cut 219 ms after the first ask, no blow on the blade yet (it came 1.05 s later) - lands");
    check(adultDroppedTouch(1953,1828,1937,10,1851+7000,1906,300,40,1000,false,1851,1812,true),
          "captured 8.0 s: a cut 141 ms after the real blow - the 0.3 s rule, even for a fresh stroke");
    check(!blowDue(3656,3265,1250,300) && !adultDroppedTouch(3671,3546,3671,10,3469+7000,3546,300,40,1000,blowDue(3671,3265,1250,300),3469,0,true),
          "captured 9.75 s: a cut 406 ms into his next attack (wind-up 1250 ms), no blow on the blade - lands");
    check(blowDue(4109,3265,1250,300) && adultDroppedTouch(4109,3546,4093,10,3469+7000,3546,300,40,1000,true,3469,0,true),
          "captured 10.25 s: 844 ms into a 1250 ms wind-up is its last third - held back while the game still asks");
    check(!adultDroppedTouch(4109,3546,3900,10,3469+7000,3546,300,40,1000,true,3469,0,false),
          "the same touch once the game has stopped asking about that attack - nothing was defended, it lands");
    check(!blowDue(4921,3265,1250,300) && !adultDroppedTouch(4921,3546,4905,10,4828+7000,4828,300,40,1000,blowDue(4921,3265,1250,300),4828,0,true),
          "captured 10.9 s (the kill): 1656 ms into a 1250 ms wind-up with no blow - overdue, it lands as it did");
    check(blowDue(834+1,0+1,1250,300) && blowDue(1550+1,0+1,1250,300) && !blowDue(1551+1,0+1,1250,300) && !blowDue(833+1,0+1,1250,300),
          "the blow is due from two thirds of the wind-up until 300 ms after it should have landed");
    check(blowDue(1+0,1,250,300) && blowDue(1+200,1,250,300) && blowDue(1+151,1,450,300) && !blowDue(1+149,1,450,300) && blowDue(1+600,1,900,300) && !blowDue(1+599,1,900,300),
          "a quick blow: the last 300 ms before it lands are always held, so the stroke that meets it cannot cut the body first");
    check(adultDroppedTouch(2500,1000,2450,10,900+7000,1750,300,40,1000,false,900,2000,false),
          "after a real blow the fresh-stroke window still holds a stale stroke back (500 ms after the blow)");
    check(!adultDroppedTouch(2500,1000,2450,10,2350+7000,2400,300,40,1000,false,2350,2000,false),
          "after a real blow a fresh stroke past 0.3 s lands");
    check(adultDroppedTouch(2100,1000,2050,10,2060+7000,2080,300,40,1000,false,2060,2000,true),
          "the 0.3 s after a real blow count from the blow, not from the first ask a second earlier");
    check(!adultDroppedTouch(3001,1000,2450,10,900+7000,1750,300,40,1000,false,900,2000,false),
          "one second after the real blow nothing is held back");
    check(adultDroppedTouch(1100,1000,1090,11,900,1050,300,40,1000,false,900,0,true) == adultDefendedTouch(1100,1000,1090,11,900,1050,300,40,1000,false,900),
          "a perfect parry keeps its own rule, with or without a seen reaction");
    {
        gdg::ProtIn p; p.imminentOnly=true; p.melee=true; p.combo=true;
        p.phase=1; p.reachMs=900; p.wuMs=779;
        check(gdg::protect(p)==gdg::P_NONE,"Khotun early combo wind-up stays open");
        p.wuMs=780; check(gdg::protect(p)==gdg::P_LANDING,"Khotun final 120ms protected");
        p.wuMs=1020; check(gdg::protect(p)==gdg::P_NONE,"stale learned wind-up cannot protect forever");
        p.phase=2; p.strikeAgeMs=0; check(gdg::protect(p)==gdg::P_STRIKE,"strike transition keeps immediate block approach protected");
        p.strikeAgeMs=120; check(gdg::protect(p)==gdg::P_NONE,"Khotun later combo strike open");
        p.phase=0; check(gdg::protect(p)==gdg::P_NONE,"Khotun combo recovery open");
        p.phase=2; p.strikeAgeMs=0; p.parriedOpen=true;
        check(gdg::protect(p)==gdg::P_NONE,"already-parried attack keeps its follow-up opening");
        p.parriedOpen=false; p.melee=false;
        check(gdg::protect(p)==gdg::P_NONE,"ranged attacks cannot receive melee impact protection");
    }
    {
        atk::Intent intent; atk::Cfg cfg; atk::V3 hands[2]{};
        intent.step(900,{0,0,0},hands,false,0,cfg);
        intent.step(950,{5,0,0},hands,false,0,cfg);
        const auto ev=intent.step(1000,{40,0,0},hands,false,0,cfg);
        check((ev & atk::E_SWING) && intent.swingBeganAt==900,"swing onset precedes delayed recognition across parry");
        check(atk::selfTest(),"existing attack gesture suite unchanged");
    }
    // GV button layout: five action bits, then grip and capacitive finger bits.
    constexpr uint32_t idleActions=0x1f;
    check(!input_context::idleActivity(0x120,idleActions,0,0,0,.2f),"resting trigger finger and sword grip do not defeat idle hold");
    check(!input_context::idleActivity(0x1e0,idleActions,0,.1f,.1f,.2f),"all finger contacts plus sub-deadzone stick are idle");
    check(input_context::idleActivity(0x120,idleActions|0x20,0,0,0,.2f),"explicit grip action binding still releases idle hold");
    for(unsigned b=0;b<5;b++)check(input_context::idleActivity(1u<<b,idleActions,0,0,0,.2f),"each native action button releases idle hold");
    check(input_context::idleActivity(0x120,idleActions,.3f,0,0,.2f),"deliberate trigger still releases idle hold");
    check(input_context::idleActivity(0x120,idleActions,0,.16f,.16f,.2f),"diagonal stick uses radial activity threshold");
    check(input_context::ironWill(true,0.f,false),"current downed hero can revive");
    check(!input_context::ironWill(true,100.f,false),"respawned hero cannot heal from dodge");
    check(!input_context::ironWill(true,1.f,false),"living low-health hero cannot heal from dodge");
    check(!input_context::ironWill(false,0.f,false),"missing hero cannot revive");
    check(!input_context::ironWill(true,0.f,true),"loading/menu cannot send revive");
    check(!input_context::ironWill(true,NAN,false),"invalid health cannot revive");
    {
        input_context::MenuRelease g;
        const unsigned actions=15,back=2,grip=32,touch=128;
        check(g.filter(1,back|grip|touch,true,false,actions)==(back|grip|touch),"menu receives its own back press");
        check(g.filter(1,back|grip|touch,false,true,actions)==(grip|touch),"menu back cannot become a dodge on exit");
        for(int i=0;i<20;++i)check(g.filter(1,back|grip,false,false,actions)==grip,"held menu press stays quarantined");
        check(g.filter(0,1,false,false,actions)==1,"other hand's new press remains available");
        check(g.filter(1,grip,false,false,actions)==grip,"release preserves held item grip");
        check(g.filter(1,back|grip,false,false,actions)==(back|grip),"new intentional dodge works after release");
        check(g.filter(1,back,true,false,actions)==back,"reopened menu receives buttons normally");
    }
    using namespace combat_policy;
    check(blockFallback(1,0,0), "normal contact allows block request");
    check(blockFallback(2,0,0), "normal attack without a parry candidate allows block fallback");
    check(!blockFallback(2,1,0), "valid parry is not replaced by block");
    for(int kind : {-1,1,2}) {
        check(!blockFallback(1,0,kind), "unknown/blue/red contact rejects held block");
        check(!blockFallback(2,0,kind), "failed parry cannot block unknown/blue/red contact");
    }
    check(!blockFallback(0,0,0), "no defensive request cannot inject a block");
    check(otherThreat(true,true,true,1,300,0), "second enemy wind-up suppresses turn");
    check(otherThreat(true,true,true,2,300,0), "second enemy strike suppresses turn");
    check(!otherThreat(false,true,true,1,300,0), "parried target is not a second threat");
    check(!otherThreat(true,false,true,1,300,0), "ally does not suppress turn");
    check(!otherThreat(true,true,false,1,300,0), "dead enemy does not suppress turn");
    check(!otherThreat(true,true,true,0,300,0), "idle enemy does not suppress turn");
    check(!otherThreat(true,true,true,1,500,0), "far enemy does not suppress turn");
    check(!otherThreat(true,true,true,1,300,300), "different floor excluded");
    check(idleForHiddenSword(0,0), "idle permits hidden put-away");
    check(!idleForHiddenSword(0,1), "blocked movement input still prevents put-away");
    check(!idleForHiddenSword(2,0), "moving without stick prevents put-away");
    check(movingPhysicalDraw(1200,1050,1200,1199,.438f), "fresh physical draw while walking");
    check(!movingPhysicalDraw(1200,0,1200,1199,.438f), "native draw without a physical request");
    check(!movingPhysicalDraw(1200,1190,1180,1199,.438f), "launch precedes physical request");
    check(!movingPhysicalDraw(1200,800,1200,1199,.438f), "physical request expired");
    check(!movingPhysicalDraw(1200,1050,1100,1199,.438f), "unrelated old draw action");
    check(!movingPhysicalDraw(1200,1050,1200,1050,.438f), "stale moving input");
    check(!movingPhysicalDraw(1200,1050,1200,1199,0), "standing draw is not a moving draw");
    check(physicalDraw(1200,1050,1200), "physical draw retains input ownership before movement begins");
    check(physicalSheath(1200,1050,1200,true,true), "physical adult sheath retains later mutable movement");
    check(!physicalSheath(1200,1050,1200,false,true) && !physicalSheath(1200,1050,1200,true,false)
          && !physicalSheath(1200,0,1200,true,true) && !physicalSheath(1500,1050,1500,true,true),
          "child, scene, native-only and expired sheaths keep native movement ownership");
    check(!physicalDraw(1200,0,1200) && !physicalDraw(1200,1190,1180)
          && !physicalDraw(1200,800,1200) && !physicalDraw(1200,1050,1100),
          "nonphysical, misordered, expired requests and old launches cannot retain movement");
    check(walkingMotionState(1) && walkingMotionState(2) && walkingMotionState(6) && walkingMotionState(7), "observed idle and walking states");
    check(!walkingMotionState(-1) && !walkingMotionState(0) && !walkingMotionState(3), "unverified states stay native");
    check(std::fabs(retainedDrawSpeedScale(139.61f, 184.19f) * 139.61f - 184.19f) < .001f,
          "draw horizontal speed follows the retained walking calculation");
    check(retainedDrawSpeedScale(100.f, 210.f) == 1.35f, "draw speed scale is bounded");
    check(retainedDrawSpeedScale(0.f, 184.f) == 1.f && retainedDrawSpeedScale(184.f, 0.f) == 1.f,
          "idle and release stay native");
    check(retainedDrawSpeedScale(184.f, 425.f) == 1.f && retainedDrawSpeedScale(184.f, NAN) == 1.f,
          "fast gait and invalid speed stay native");
    {   // Native live draw input: the acceptance window and the single-owner write plan.
        const uintptr_t hero = 0x1000, other = 0x2000;
        const MoveRequest r = moveRequest(hero, 500, 10000, .3f, .4f);
        check(std::fabs(r.magnitude - .5f) < 1e-6f && std::fabs(r.heading - std::atan2(.4f, .3f)) < 1e-6f, "request keeps the engine's constrained magnitude and heading");
        check(moveRequestLive(r, hero, 500, 10000 + 5) && moveRequestLive(r, hero, 501, 10016), "same tick and the normal one-tick handoff are live");
        check(!moveRequestLive(r, hero, 502, 10033), "two ticks old is stale");
        check(!moveRequestLive(r, hero, 499, 10001), "a sample from the future frame is not accepted");
        check(!moveRequestLive(r, hero, 501, 10100), "100 ms old is stale even on a matching frame (hitch)");
        check(!moveRequestLive(r, other, 501, 10016) && !moveRequestLive(r, 0, 501, 10016), "another or no hero rejected");
        check(!moveRequestLive(MoveRequest{}, hero, 0, 50) && !moveRequestLive(MoveRequest{}, 0, 0, 50), "an empty sample is never live, also at frame 0");
        check(moveRequestLive(moveRequest(hero, 0xFFFFFFFFu, 10000, 1, 0), hero, 0, 10010), "frame counter wrap keeps the handoff");
        check(!moveRequest(hero, 1, 10, NAN, 0).hero && !moveRequest(hero, 1, 10, 0, INFINITY).hero && !moveRequest(hero, 1, 10, 1.2f, 0).hero
              && !moveRequest(hero, 1, 0, .5f, 0).hero && !moveRequest(0, 1, 10, .5f, 0).hero, "invalid vectors, no time or no hero produce no sample");
        check(moveRequest(hero, 1, 10, 0, 0).hero == hero && moveRequest(hero, 1, 10, 0, 0).magnitude == 0, "zero intent is a valid sample");
        MoveRequest bad = r; bad.magnitude = NAN; check(!moveRequestLive(bad, hero, 500, 10001), "a corrupted sample is rejected at the consumer too");

        DrawInput d = drawInput(.575f, 1.f, 1.f, true, r, true, 30.f, true, true);
        check(d.native && !d.steered && d.magnitude == r.magnitude && d.heading == r.heading && d.fallback == r.heading, "live request owns magnitude and heading; VR steer / release / curve are bypassed");
        check(d.restoreMagnitude && d.restoreHeading, "descriptor restored after a live consume");
        const MoveRequest stop = moveRequest(hero, 500, 10000, 0, 0);
        d = drawInput(.575f, 1.f, 1.25f, true, stop, false, 0, false, false);
        check(d.magnitude == 0 && d.heading == 1.f && d.fallback == 1.25f, "zero intent decelerates and keeps the previous heading");
        d = drawInput(.575f, 1.f, 1.f, false, r, false, 0, false, false);
        check(!d.native && d.magnitude == .575f && d.heading == 1.f && !d.restoreMagnitude && !d.restoreHeading, "no live sample and no substitution: the descriptor is untouched");
        d = drawInput(.575f, 3.1f, 3.1f, false, r, true, 10.f, true, false);
        check(d.steered && d.magnitude == 0 && std::fabs(d.heading - std::remainder(3.1f + 10.f * 0.01745329252f, 6.28318530718f)) < 1e-6f
              && d.heading == d.fallback && d.restoreMagnitude && d.restoreHeading, "old path: steer wraps, release wins over curve");
        d = drawInput(.8f, 0, 0, false, r, false, 0, false, true);
        check(d.magnitude == 1.f && d.restoreMagnitude && !d.restoreHeading, "old path: curve");
        check(drawRootBoostAllowed(true, false, 1, 2000, 1000) && !drawRootBoostAllowed(true, true, 1, 2000, 1000), "root-speed boost never stacks on the live request");
        check(!drawRootBoostAllowed(false, false, 1, 2000, 1000) && !drawRootBoostAllowed(true, false, 0, 2000, 1000)
              && !drawRootBoostAllowed(true, false, 500, 1400, 1000) && !drawRootBoostAllowed(true, false, 1, 900, 1000), "boost needs eligibility, a delay and a sane clock");
        // A stop / resume sequence as logged (katana-native-analog-timing-on-5): .575 -> 0 -> .243, one stale sample in the middle.
        float consumed[5]; const float req[5] = {.575f, 0.f, 0.f, .243f, .243f}; const uint32_t age[5] = {1, 1, 4, 1, 0};
        for (int i = 0; i < 5; i++) { const MoveRequest q = moveRequest(hero, 100 + i - age[i], 10000 + 16 * i - 16 * age[i], req[i], 0);
            const bool live = moveRequestLive(q, hero, 100 + i, 10000 + 16 * i); consumed[i] = drawInput(.575f, 0, 0, live, q, false, 0, false, false).magnitude; }
        check(consumed[0] == .575f && consumed[1] == 0 && consumed[2] == .575f && consumed[3] == .243f && consumed[4] == .243f,
              "live samples drive the speed; the stale one falls back to the descriptor for that tick only");
    }
    // 29 Nov 22:40 (owner: "End combo protection when the blow lands or is blocked"): comboLive(combo, phase, now, phaseAt, landedAt, attackStart)
    check(comboLive(true,1,1300,1000,0,1000), "a combo's next blow winding up: protected");
    check(comboLive(true,2,1500,1400,0,1000), "... and while it strikes");
    check(comboLive(true,2,1500,1400,900,1000), "a blow of his that landed BEFORE this one began (the one before) does not open this one");
    check(!comboLive(true,2,1500,1400,1450,1000), "the blow has reached Jin or his blade (hit, blocked or parried): open at once, still in its strike state");
    check(!comboLive(true,3,1500,1450,0,1000) && !comboLive(true,4,1500,1450,0,1000), "the attack's end: open (was protected up to 3 s)");
    check(!comboLive(true,5,1349,1000,0,1000) && !comboLive(true,-1,1100,1000,0,0), "its recovery and after it: open (was 350 ms more)");
    check(!comboLive(true,2,4500,1400,0,1000), "stale strike expires");
    check(!comboLive(false,2,1200,1000,0,1000), "first attack remains open");
    check(!comboLive(true,0,900,1000,0,1000), "not attacking: open");
    check(comboLive(true,1,1300,1000,2000,1000), "a landing time from the future (clock rollback) opens nothing");
    // his run: blocked at 8254375 (the attack began 8252907), the cut 500 ms later; hit at 8309437, the cut 31 ms later; a cut 31 ms into the NEXT wind-up
    check(!comboLive(true,2,8254875,8254203,8254375,8252907), "his 8254.9: half a second after the block - it lands now");
    check(!comboLive(true,2,8309468,8309300,8309437,8308078), "his 8309.5: 31 ms after the blow hit him - it lands now");
    check(comboLive(true,1,8308109,8308078,8307906,8308078), "his 8308.1: 31 ms into the next blow's wind-up - still protected");
    // 29 Nov 23:51 (owner: "FOR A PERFECT PARRY ONLY, DROP THE NEW STROKE RULE AFTER .2 SECONDS POST PERFECT PARRY"); 30 Nov: counted from the game's own reaction
    {   using combat_policy::adultDefendedTouch; using combat_policy::adultDroppedTouch;
        // his 10794.9: the perfect parry's contacts from 10794125, the game's reaction (Jin's mode 16) at 10794234, the game still asking after; the same
        // stroke (begun 100 ms before the first contact, recognised 781 ms before the touch); the touch at 10794890
        check(!adultDroppedTouch(10794890,10794125,10794796,11,0,10794109,300,40,500,false,10794025,10794234,true), "his 10794.9: 656 ms after the game took the perfect parry the same stroke's touch lands now (it was refused with the block's clang)");
        check(adultDroppedTouch(10794234+31,10794125,10794250,11,0,10794109,300,40,500,false,10794025,10794234,true) && adultDroppedTouch(10794234+199,10794125,10794420,11,0,10794109,300,40,500,false,10794025,10794234,true), "inside 0.2 s of the game's reaction the parrying stroke still cannot cut him");
        check(!adultDroppedTouch(10794234+200,10794125,10794420,11,0,10794109,300,40,500,false,10794025,10794234,true), "from 0.2 s after it, it can");
        check(!adultDroppedTouch(10794234+120,10794125,10794300,11,0,10794330,300,40,500,false,10794300,10794234,true), "a NEW stroke inside 0.2 s lands as before (the counter)");
        // his 10810.7: the mod's first perfect contact 10810703, the game's reaction not until 10811218 - the blow is still coming
        check(adultDroppedTouch(10810703+250,10810703,10810940,11,0,10810800,300,40,500,false,10810700,0,true) && adultDroppedTouch(10810703+500,10810703,10811190,11,0,10810800,300,40,500,false,10810700,0,true), "before the game has reacted there is no free time: the parrying stroke cannot cut him while his blow is still coming");
        check(adultDroppedTouch(10811218+100,10810703,10811312,11,0,10810800,300,40,500,false,10810700,10811218,true) && !adultDroppedTouch(10811218+200,10810703,10811312,11,0,10810800,300,40,500,false,10810700,10811218,true), "... and 0.2 s after the game's reaction it can");
        // a plain parry keeps its rule, and the rule every other caller uses has no free time
        check(adultDroppedTouch(10794890,10794125,10794796,10,0,10794109,300,40,1000,false,10794025,10794234,true), "a plain parry is not changed: the same stroke is refused while he stumbles");
        check(adultDefendedTouch(10794890,10794125,10794796,11,0,10794109,300,40,500,false,10794025), "adultDefendedTouch itself is as before");
        const auto keep = combat_policy::perfectStrokeFreeMs; combat_policy::perfectStrokeFreeMs = 0;
        check(adultDroppedTouch(10794890,10794125,10794796,11,0,10794109,300,40,500,false,10794025,10794234,true), "0 = as before"); combat_policy::perfectStrokeFreeMs = keep; }
    // 30 Nov (owner: "IF IT COUNTS IN MOD AS A PERFECT PARRY BUT THE GAME IS JUST A PARRY, TURN ME")
    {   using combat_policy::turnForNativeParry;
        check(turnForNativeParry(10,false,true), "game took an ordinary incoming parry");
        check(!turnForNativeParry(-1,false,true) && !turnForNativeParry(9,false,true), "uncommitted suggestion and real block cannot turn");
        check(!turnForNativeParry(11,false,true), "game took a perfect parry");
        check(turnForNativeParry(10,true,true) && !turnForNativeParry(10,true,false), "mod estimated perfect but game took plain"); }
    // 29 Nov 23:49 (owner: "DONT MAKE IT A SIXTH OF THE WINDUP MAKE IT 1/4th and .2 seconds"; the combo's wind-up is NOT changed: "I NEVER ASKED YOU TO CHANGE THE COMBO WIND UP")
    check(comboLive(true,1,1001,1000,0,1000) && comboLive(true,1,1300,1000,0,1000) && comboLive(true,1,1899,1000,0,1000), "a combo blow's whole wind-up is protected, from its first moment, as before");
    {   using combat_policy::windupOpenLast; using combat_policy::blowDue;
        check(windupOpenLast(1599,1000,900,3) && !windupOpenLast(1600,1000,900,3), "div 3 is the last third, as before (open to 599 of 900)");
        check(windupOpenLast(1674,1000,900,4) && !windupOpenLast(1675,1000,900,4), "div 4 is the last quarter (open to 674 of 900)");
        check(!windupOpenLast(1100,0,900,4) && !windupOpenLast(900,1000,900,4) && !windupOpenLast(1100,1000,0,4) && windupOpenLast(1449,1000,900,0) && !windupOpenLast(1450,1000,900,1), "no ask / a clock ahead / no length: not open; a div under 2 counts as 2");
        check(!blowDue(1+600,1,900,200,4) && !blowDue(1+674,1,900,200,4) && blowDue(1+675,1,900,200,4) && blowDue(1+1100,1,900,200,4) && !blowDue(1+1101,1,900,200,4), "a quarter and 0.2 s: held back from 675 ms of a 900 ms wind-up until 200 ms after it was due (was 600 .. 1200)");
        check(!blowDue(1+80,1,281,200,4) && blowDue(1+81,1,281,200,4), "a quick blow (281 ms) is held back from its last 200 ms (was from the first ask)");
        check(blowDue(1+600,1,900,300) && !blowDue(1+599,1,900,300), "the old numbers still give the old answer"); }
    check(gdg::selfTest174(), "existing combo and perfect-parry exemptions");
    int enemy = 0; gdg::ParOpen opening;
    gdg::parNote(opening, &enemy, 77, 1000, 1);
    check(gdg::parHit(opening, &enemy, 101), "first accepted hit counted");
    check(!gdg::parHit(opening, &enemy, 101) && opening.hits == 1, "same swing not counted twice");
    gdg::parNote(opening, &enemy, 77, 1100, 1);
    check(opening.at == 1000 && opening.hits == 1, "duplicate contact preserves event and hit count");
    gdg::parNote(opening, &enemy, 77, 1200, 2);
    check(opening.at == 1200 && opening.hits == 0, "new occurrence of same attack opens a new parry");
    for (uint64_t at = 1300; at < 6000; at += 100) gdg::parNote(opening, &enemy, 77, at, 2);
    check(opening.at == 1200 && !gdg::parOpen(opening, &enemy, 6000, 4000, 2), "continuous duplicate contacts cannot extend opening forever");
    check(gdg::selfTestGate() && gdg::selfTestTelegraph() && gdg::selfTestVerdict(), "existing guard policies");
    // 23 Nov: the after-defence rule in an enemy's wind-up - only its last third
    check(combat_policy::windupOpen(1000,1000,900) && combat_policy::windupOpen(1599,1000,900), "wind-up: the first two thirds are open (0 .. 599 ms of 900)");
    check(!combat_policy::windupOpen(1600,1000,900) && !combat_policy::windupOpen(1899,1000,900), "wind-up: the last third counts as defended (600 ms on)");
    check(!combat_policy::windupOpen(1100,0,900) && !combat_policy::windupOpen(900,1000,900) && !combat_policy::windupOpen(1100,1000,0), "wind-up: no ask / a clock ahead / no length - not open");
    check(combat_policy::windupOpen(1180,1000,281) && !combat_policy::windupOpen(1190,1000,281), "wind-up: a short attack (281 ms) is open for its first 187 ms only");
    // 30 Nov 13:57: a taken parry answer is for one attack; the game's reaction belongs to one enemy; "striking" protects 0.2 s
    check(combat_policy::latchSameAttack(7,7) && !combat_policy::latchSameAttack(7,8), "latch: the same attack keeps its answer, the enemy's next attack does not get it");
    check(combat_policy::latchSameAttack(0,8) && combat_policy::latchSameAttack(7,0), "latch: an attack count not known on either side - as before");
    { const bool st[3]={false,true,false}; const float cm[3]={90,210,120}; check(combat_policy::impactOwner(3,st,cm)==1, "reaction: of three enemies asked about, the one striking");
      const bool s2[3]={true,true,false}; check(combat_policy::impactOwner(3,s2,cm)==0, "reaction: two striking - the nearer");
      const bool s3[2]={false,false}; const float c3[2]={-1,300}; check(combat_policy::impactOwner(2,s3,c3)==1 && combat_policy::impactOwner(0,s3,c3)==-1 && combat_policy::impactOwner(1,s3,c3)==0, "reaction: a distance not known loses; none asked - none; one - that one"); }
    { combat_policy::GripTrend g; unsigned long long t = 1000; for (int i = 0; i < 10; i++) { g.note(t, 1.0f); t += 28; }
      check(!g.opening(t, 1.0f, 150, 0.15f), "a held hilt: not opening");
      g.note(t, 0.8f); check(g.opening(t, 0.8f, 150, 0.15f), "the grip fell from 1.00 to 0.80 inside 150 ms: the hand is opening");
      check(!g.opening(t, 0.9f, 150, 0.15f), "a 0.10 wobble of the squeeze in a cut: not opening");
      for (int i = 0; i < 12; i++) { t += 28; g.note(t, 0.6f); } check(!g.opening(t, 0.6f, 150, 0.15f), "a light but steady grip: not opening");
      check(!g.opening(t, 0.2f, 150, 0.0f), "the rule off");
      check(combat_policy::stepStopsAtSheath(64622109, 64622015, 400) && !combat_policy::stepStopsAtSheath(64623015, 64622015, 400) && !combat_policy::stepStopsAtSheath(5000, 0, 400), "his log: the step began 94 ms before the katana went back - stopped; one a second old or none - not"); }
    std::printf("combat policy: %d failures\n", failures);
    return failures ? 1 : 0;
}
