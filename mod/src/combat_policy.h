// GPTHANDOFF: policies independent of game memory, exercised by combat_policy_test.cpp.
#pragma once
#include <cmath>
#include <cstdint>
namespace combat_policy {
// 23 Nov (owner: "Dont totally get rid of it but shorten it by 2/3rds of that windup time"): the game asks about an enemy's attack from the start of
// its wind-up; until its blow really reaches the blade nothing has been defended. firstAsk = the game's first ask about this attack, windupMs = how long
// that attack takes from the first ask to the blow (learned; a default until then). true = still in the first two thirds: a touch is NOT dropped for
// "having defended". The last third, and everything from the blow on, is the after-defence rule's as before.
inline bool windupOpen(unsigned long long now, unsigned long long firstAsk, unsigned windupMs) {
    return firstAsk && now >= firstAsk && windupMs && (now - firstAsk) * 3 < (unsigned long long)windupMs * 2; }
using Time = uint64_t;
// A failed parry may degrade to a block only for this contact's verified
// normal attack. A cached classification from an earlier attack is insufficient.
inline bool blockFallback(int requested, int parryCandidates, int contactKind) {
    return (requested==1 || (requested==2 && parryCandidates==0)) && contactKind==0;
}
inline bool recent(Time now, Time at, Time limit) { return at && now >= at && now - at < limit; }
// Checked at delivery as well as contact. A later queued hit cannot escape
// defense protection, and another enemy's defense cannot replace this record.
inline bool defendedTouch(Time now, Time first, Time last, int outcome,
                          Time swingBegan, Time swingRecognized, Time ordinaryMs, Time perfectMs) {
    if (!first || !last || now < first || now < last) return false;
    if (outcome == 11) {
        if (now - first < perfectMs) return true;
        return recent(now, last, 600) && !(swingBegan > first && swingRecognized > first + 20 && recent(now, swingRecognized, 500));
    }
    // A parried attack keeps touching the blade while the enemy stumbles (over a second): a parry counts from its first
    // contact, a block from its last (the blocked attack is still coming).
    if (outcome == 10) return now - first < ordinaryMs || (recent(now, first, 600) && swingBegan <= first);
    return outcome == 9 &&
        (now - first < ordinaryMs || now - last < ordinaryMs ||
         (recent(now, last, 600) && swingBegan <= first));
}
// Ordinary enemies: a wind-up estimate may open a NEW offensive stroke, never
// the stroke already used to defend. Native outcome queries can precede impact;
// require the actual wind-up phase at the caller, not an elapsed-time guess.
// A parry's trailing queries cannot extend the short unconditional window, but
// a stumbling enemy still cannot take damage from the original defensive stroke.
// Perfect parries and the child's physical-defense clock keep their own rules.
inline bool adultDefendedTouch(Time now, Time first, Time last, int outcome,
                              Time swingBegan, Time swingRecognized, Time ordinaryMs,
                              Time perfectMs, Time stumbleMs, bool earlyWindup) {
    if (!first || !last || now < first || now < last) return false;
    if (outcome == 11)
        return defendedTouch(now,first,last,outcome,swingBegan,swingRecognized,ordinaryMs,perfectMs);
    const bool fresh = swingBegan > first && swingRecognized >= swingBegan &&
                       recent(now,swingRecognized,500);
    if (earlyWindup && fresh) return false;
    if (outcome == 10)
        return now-first < ordinaryMs || (recent(now,first,stumbleMs) && !fresh);
    return defendedTouch(now,first,last,outcome,swingBegan,swingRecognized,ordinaryMs,perfectMs);
}
inline bool otherThreat(bool other, bool hostile, bool alive, int phase, float distanceCm, float heightCm) {
    // Until an attack-target field is proven, conservatively treat a nearby hostile wind-up as a threat.
    return other && hostile && alive && (phase == 1 || phase == 2) &&
        std::isfinite(distanceCm) && distanceCm >= 0 && distanceCm <= 400 &&
        std::isfinite(heightCm) && std::fabs(heightCm) <= 200;
}
inline bool idleForHiddenSword(float speed, float stick) {
    return std::isfinite(speed) && std::isfinite(stick) && speed < 0.15f && std::fabs(stick) < 0.1f;
}
inline bool movingPhysicalDraw(Time now, Time request, Time launch, Time stickAt, float stick) {
    return recent(now, request, 400) && launch >= request && recent(now, launch, 100)
        && recent(now, stickAt, 150) && std::isfinite(stick) && stick >= 0.25f;
}
// Ownership is decided when the physical draw starts, before the user may
// press the stick. Requiring movement here permanently loses the consumer
// for a draw that begins at rest. The consumer still validates each input.
inline bool physicalDraw(Time now, Time request, Time launch) {
    return recent(now,request,400) && launch>=request && recent(now,launch,100);
}
inline bool physicalSheath(Time now, Time request, Time launch, bool adult, bool gameplay) {
    // Only the owner's physical put-away may retain movement. Native scene,
    // traversal and training actions must retain their normal ownership.
    return adult && gameplay && physicalDraw(now,request,launch);
}
inline bool walkingMotionState(int state) {
    // Native idle (1) owns the same movement controller before a stationary draw.
    // Retain it too so later stick input can transition to walking.
    return state == 1 || state == 2 || state == 6 || state == 7;
}
inline float retainedDrawSpeedScale(float cachedSpeed, float walkingSpeed) {
    if (!(cachedSpeed >= 100.f && walkingSpeed > cachedSpeed && walkingSpeed <= 210.f)) return 1.f;
    return std::fmin(walkingSpeed / cachedSpeed, 1.35f);
}
// The controller's current planar movement request (after the engine's own constraints),
// handed to the retained walking consumer during a physical draw. The consumer runs before
// the producer in a tick, so a sample one frame old is the normal handoff; anything older,
// from another hero, or not finite is dropped and the caller keeps its previous behaviour.
struct MoveRequest { uintptr_t hero = 0; uint32_t frame = 0; Time ms = 0; float magnitude = 0, heading = 0; };
inline MoveRequest moveRequest(uintptr_t hero, uint32_t frame, Time ms, float x, float y) {
    const float magnitude = std::hypot(x, y), heading = std::atan2(y, x);
    if (!hero || !ms || !std::isfinite(magnitude) || magnitude > 1.001f || !std::isfinite(heading)) return {};
    return {hero, frame, ms, magnitude, heading};
}
inline bool moveRequestLive(const MoveRequest& r, uintptr_t hero, uint32_t frame, Time now) {
    return hero && r.hero == hero && uint32_t(frame - r.frame) <= 1u && recent(now, r.ms, 100)
        && std::isfinite(r.magnitude) && r.magnitude >= 0.f && r.magnitude <= 1.001f && std::isfinite(r.heading);
}
// What the walking descriptor is given for one consume. Exactly one owner writes each field:
// a live native request owns magnitude and heading; otherwise the older VR substitutions apply.
struct DrawInput { float magnitude, heading, fallback; bool native, steered, restoreMagnitude, restoreHeading; };
inline DrawInput drawInput(float nativeMagnitude, float nativeHeading, float nativeFallback, bool live, const MoveRequest& r,
                           bool steer, float turnDeg, bool release, bool curve) {
    DrawInput d{nativeMagnitude, nativeHeading, nativeFallback, false, false, false, false};
    if (live) {
        d.native = true; d.magnitude = r.magnitude;
        // No intent has no direction: keep the heading the descriptor already has.
        if (r.magnitude > 0.0001f) d.heading = d.fallback = r.heading;
    } else {
        if (steer) { d.steered = true; d.heading = d.fallback = std::remainder(nativeHeading + turnDeg * 0.01745329252f, 6.28318530718f); }
        if (release) d.magnitude = 0.f; else if (curve) d.magnitude = 1.f;
    }
    d.restoreMagnitude = live || release || curve; d.restoreHeading = live || steer;
    return d;
}
// The action-root speed boost belongs to the old frozen-magnitude path only; with the live
// request in charge the engine's own acceleration already carries the speed.
inline bool drawRootBoostAllowed(bool eligible, bool nativeInputEnabled, int afterMs, Time now, Time retained) {
    return eligible && !nativeInputEnabled && afterMs > 0 && now >= retained && now - retained >= Time(afterMs);
}
// Owner 2026-11-12 17:36: "Shorten the after-blow protection by half" - 700 -> 350 ms after a combo blow is over.
constexpr Time comboAfterBlowMs = 350;
// 0.22.234 (owner 2026-11-15: "yes for lunging during an enemy's first wind up, but we want it to be an intentional swing, not just going for a parry").
// What an enemy near you does to the swing's step: 0 = nothing (not attacking), 1 = it is in the FIRST wind-up of a new attack - the step is allowed for an
// intentional cut only, 2 = no step (its blow is striking, a combo's blow, or the allowance is off).
inline int lungeGate(int phase, bool combo, bool windupAllowed) {
    if (phase == 0) return 0;
    return (windupAllowed && phase == 1 && !combo) ? 1 : 2; }
// An intentional cut for that case: the blade not raised (a parry / block raise) past the stricter wind-up limit and not pulled back from the enemy.
inline bool lungeIntentCut(float riseCm, float towardCm, float maxRiseCm, float minTowardCm) { return riseCm <= maxRiseCm && towardCm >= minTowardCm; }
inline bool comboLive(bool combo, int phase, Time now, Time phaseAt, Time recoveryAt) {
    if (!combo) return false;
    if (phase >= 1 && phase <= 4) return recent(now, phaseAt, 3000);
    // A recovery notification is not three seconds of invulnerability.
    return recent(now, recoveryAt, comboAfterBlowMs);
}
}
