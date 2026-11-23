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
    using combat_policy::adultDefendedTouch;
    // Captured ordinary-enemy timeline: parry at 125, same stroke recognized
    // at -188, queued contact at 296, delivery at 328 killed a 70-health enemy.
    check(adultDefendedTouch(1328,1125,1312,10,800,812,300,40,2500,true),
          "early-windup exception cannot turn the parrying stroke into damage at 203ms");
    check(adultDefendedTouch(1900,1125,1890,10,800,812,300,40,2500,false),
          "stumbling enemy cannot take damage from the original stroke beyond 600ms");
    check(!adultDefendedTouch(1500,1125,1490,10,1400,1480,300,40,2500,false),
          "fresh follow-up after 300ms lands despite repeating parry queries");
    check(!adultDefendedTouch(1500,1000,1490,9,1400,1480,300,40,2500,true),
          "new offensive swing in verified early wind-up remains possible");
    check(adultDefendedTouch(1500,1000,1490,9,900,1480,300,40,2500,true),
          "late recognition of the block stroke cannot use the wind-up exception");
    check(adultDefendedTouch(1328,1125,1312,10,1300,1320,300,40,2500,false),
          "actual strike or recovery always retains the first 300ms");
    check(!adultDefendedTouch(4000,1125,1500,10,800,812,300,40,2500,false),
          "stumble protection expires without permanent invulnerability");
    check(!adultDefendedTouch(1125,1000,1100,11,1050,1100,300,40,2500,false),
          "adult perfect counter retains its shorter independent window");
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
    check(comboLive(true,2,1500,1000,1000), "later combo strike protected");
    check(comboLive(true,5,1349,1000,1000), "combo recovery protected below 350 ms (owner 2026-11-12: half of 700)");
    check(!comboLive(true,5,1350,1000,1000), "recovery expires at 350 ms");
    check(!comboLive(true,2,4000,1000,1000), "stale strike expires");
    check(!comboLive(false,2,1200,1000,1000), "first attack remains open");
    check(!comboLive(true,0,900,1000,1000), "clock rollback is not fresh");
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
    std::printf("combat policy: %d failures\n", failures);
    return failures ? 1 : 0;
}
