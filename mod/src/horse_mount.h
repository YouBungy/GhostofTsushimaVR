#pragma once
#include <cstdint>
#include <cmath>
// 0.22.236 (owner, 15 Nov: "when the player gets on a horse, there is a very brief fade in and out of black where in the meantime the player's body
// recenters and they face the direction the horse faces ... ONLY WHEN GETTING ON THE HORSE").
// Getting on is read from Jin's controller mode, the game's own: its mode names in the exe are, in order, None Move Jump Land Parkour Fend Force
// TandemUsable Dead ForceAnimation Swim Polycut Revive RemoteSync Wounded Horse Ability NewStun Grapple Hwacha CliffSwitch MoveToPoint Scramble -
// 1 walking, 4 the climbs, 16 combat actions, 17 knock-backs, 18 the grapple, as the mod's logs have them; Horse is 15. A mount is the switch INTO 15
// from on foot: Jin walked (mode 1) within the last 2.5 s and has not been in mode 15 during the last second (a horse's jump, a brief interruption in the
// saddle and a load or a cutscene that ends on horseback are no mount).
// 0.22.237 (owner, 15 Nov, after the first ride: "getting on the horse did not cause me to face the proper direction the horse was facing"; his log: the
// black came 407 ms after the mode change - the old "seated" test fired with the leg still swinging over - the view was put onto Jin's facing of that
// moment, and the mount animation then turned Jin another 63 deg). Jin's facing IS the horse's only once the mount animation has finished turning him, so
// the wait is now for that: at least minMs in mode 15 and the facing still (within stillDeg of where it was) for stillMs - or maxMs at most. Then black
// is asked for, and on the tick the host has shown a black frame (or darkMs later) the caller turns the view onto Jin's facing - the horse's - and
// recentres the position; the request is released and the picture fades back in. Leaving mode 15 before that drops it - nothing is turned.
// 0.22.238 (owner, after build 237: "the delay between getting on the horse and the fade stuff is just too long" - the mount animation turns Jin for 2 s).
// The horse itself does not turn while Jin gets on: when the caller knows the horse's own facing (Jin's parent object / the horse the mount prompt named)
// it passes known = true and the black is asked for earlyMs (250) after the mode change; the caller then turns the view onto the horse's facing instead of
// Jin's. Without it the wait for Jin's facing to stand still remains.
namespace horse_mount {
enum { ModeMove = 1, ModeHorse = 15 };
inline float wrap180(float a) { if (!std::isfinite(a)) return 0.0f; a = std::fmod(a, 360.0f); if (a > 180.0f) a -= 360.0f; if (a < -180.0f) a += 360.0f; return a; }
struct State {
    enum Phase { Idle = 0, Seat = 1, Dark = 2 }; Phase phase = Idle; int mode = -1; uint64_t footAt = 0, horseLeftAt = 0, since = 0, stillSince = 0; uint32_t request = 0, released = 0, mounts = 0, applied = 0, dropped = 0, timeouts = 0, unsettled = 0; int seatedAfter = 0; float stillYaw = 0;
    // one game tick. jinYawDeg: Jin's facing. black: the host showed black for this request (or there is no host to wait for). Returns true on the one tick the view is to be recentred.
    bool early = false;   // the last black was asked for on the horse's own facing
    bool held = false;    // black is being asked for since the mode change (immediate), before the facing has settled
    // immediate (0.22.239): black is asked for on the tick the mode changes - the press of the mount button - and held while the mount animation turns Jin;
    // the recentre comes when his facing has settled (or maxMs), as before. known / earlyMs then no longer end the wait early: the black hides the animation.
    bool step(uint64_t now, int jinMode, float jinYawDeg, bool black, bool on, int maxMs = 2500, int darkMs = 700, int minMs = 700, int stillMs = 300, float stillDeg = 8.0f, bool known = false, int earlyMs = 250, bool immediate = false) {
        const int was = mode; mode = jinMode; if (jinMode == ModeMove) footAt = now; if (was == ModeHorse && jinMode != ModeHorse) horseLeftAt = now;
        if (!on) { if (phase == Dark || held) released = request; held = false; phase = Idle; return false; }
        if (phase == Idle) { if (jinMode == ModeHorse && was != ModeHorse && was != -1 && footAt && now - footAt <= 2500 && (!horseLeftAt || now - horseLeftAt >= 1000)) { phase = Seat; since = now; stillSince = now; stillYaw = jinYawDeg; mounts++;
                if (immediate) { held = true; askedAt = now; if (++request == 0) ++request; } } return false; }
        if (jinMode != ModeHorse) { if (phase == Dark || held) released = request; held = false; phase = Idle; dropped++; return false; }
        if (phase == Seat) {
            if (std::fabs(wrap180(jinYawDeg - stillYaw)) > stillDeg) { stillYaw = jinYawDeg; stillSince = now; }
            const bool settled = now - since >= (uint64_t)(minMs > 0 ? minMs : 0) && now - stillSince >= (uint64_t)(stillMs > 0 ? stillMs : 0), late = now - since >= (uint64_t)(maxMs > 0 ? maxMs : 0);
            const bool fast = !held && known && now - since >= (uint64_t)(earlyMs > 0 ? earlyMs : 0);
            if (settled || late || fast) { if (!settled && !fast) unsettled++; early = fast && !settled; seatedAfter = (int)(now - since); phase = Dark; since = now; if (!held) { askedAt = now; if (++request == 0) ++request; } }
            return false; }
        if (black || now - askedAt >= (uint64_t)(darkMs > 0 ? darkMs : 0)) { if (!black) timeouts++; phase = Idle; held = false; released = request; applied++; return true; }
        return false; }
    uint64_t askedAt = 0;
    bool wantsBlack() const { return phase == Dark || held; }
    bool busy() const { return phase != Idle; }
};
// 0.22.237 (owner: "when unarmed on horseback, could you make it so when the horse turns a certain amount away from the player's view, the player's view
// tweens to face it"). What is compared is the horse's facing with the facing the view was last aligned to (ref) - not with where your head happens to
// look, so looking round from the saddle turns nothing. ref is set by the mount's recentre (align), or - riding without one (a load on horseback, the fade
// off) - is your head's direction when riding is first seen. Armed (a drawn sword, the bow, something to throw): nothing turns - what the horse turned
// meanwhile is caught up once you are unarmed again.
// 0.22.238 made the turn a damped spring - undone in 0.22.239 (owner: "nauseating with the springiness ... keeps turning me past the horse's forward
// when my forward was different from the horse's forward when the horse turns").
// 0.22.239: a plain turn again - it speeds up for a fifth of a second (accel), runs at maxDps, slows over its last degrees and stops; no swing, no tail.
// It still does not stop and start in a long curve: once begun it goes on with the horse until the horse's own turning has died down (under 4 deg/s).
// And it never takes your HEAD past the horse's forward: the view owes what the horse has turned since it was last set (ref), but each tick it turns no
// further than the angle still between your head and the horse's facing, and not at all while your head is on the other side of it. Looking the way
// the horse turns therefore needs little or no turn; looking away from the turn gets the whole of it (your look stays where it was, relative to the horse).
// What is still owed is kept: when you look ahead again the view comes round (from resumeDeg on, no waiting for another 30 deg).
struct Follow {
    bool active = false, turning = false, began = false, haveLast = false, owing = false; float ref = 0, turned = 0, vel = 0, lastHorse = 0, horseRate = 0; uint32_t turns = 0;
    // 0.22.243 (owner, 16 Nov: "horses are much better, but I still sort of turn a bit too farPt beyond the horse's direction"; his log: at 4 of 6 follows his
    // head already looked down the horse's neck - he turns WITH the horse - so the view turned 1 - 7 deg and stopped at his head, still "owing" the horse
    // 40 - 60 deg. That debt was then paid out on his next glance to that side: the view went along with his head, and when he looked back the horse stood
    // off to the side). A view that has faced the horse's forward for settleSec with the horse steady is where you want it: the debt is dropped (the view
    // is taken as set to the horse there). A head that comes back within that time is followed as before.
    float faceT = 0; uint32_t settled = 0; bool settledNow = false;
    // 0.22.249 (owner, 16 Nov: "I'm STILL overshooting the horse often to the right by a bit"; his log: every follow of the ride went the same way round, and
    // after it the facing came a few degrees back - 75 -> 78). A follow keeps turning with the facing until the turning has died down, so it ends at the
    // far point of the swing; when the facing then comes back less than the start angle nothing brought the view back with it. Now, for tailSec after a
    // follow, once the facing has been steady 0.4 s, a difference of tailDeg .. tailMaxDeg is taken out by ONE slow turn (40 deg/s at most) - either way
    // round, by the same rule (never past your head facing the horse's forward). One per follow: no hunting.
    // "If I snap turn, don't automatically force me back to the direction the horse is facing - just have it trigger when the horse turns away from the
    // threshold where the horse was facing before the player did a snap turn": userTurned() - your own turn of the view makes the horse's facing of that
    // moment the reference; what the view still owed is dropped, a running follow and its tail end. The next follow needs the full start angle from there.
    float tailT = 0, steadyT = 0; bool tailTurn = false; uint32_t tails = 0, userTurns = 0;
    void userTurned(float horseYawDeg) { if (!active) return; ref = horseYawDeg; turning = false; owing = false; vel = 0; faceT = 0; tailT = 0; tailTurn = false; userTurns++; }
    void align(float horseYawDeg) { ref = horseYawDeg; active = true; turning = false; owing = false; vel = 0; faceT = 0; tailT = 0; tailTurn = false; }
    // returns the degrees to add to the view's turn this tick. began: true on the tick a follow starts (one log line / one turn notice)
    float step(bool riding, bool unarmed, float horseYawDeg, bool headOk, float headYawDeg, float dt, float startDeg = 30.0f, float maxDps = 120.0f, float accel = 600.0f, float stopDeg = 1.0f, float resumeDeg = 5.0f, float settleSec = 1.5f, float faceDeg = 10.0f, float tailSec = 4.0f, float tailDeg = 3.0f, float tailMaxDeg = 15.0f, bool keepLook = false) {
        began = false; settledNow = false;
        if (!riding) { active = false; turning = false; owing = false; vel = 0; haveLast = false; horseRate = 0; faceT = 0; tailT = 0; steadyT = 0; tailTurn = false; return 0.0f; }
        if (!(dt > 0.0f) || !std::isfinite(dt)) dt = 0.0f; if (dt > 0.05f) dt = 0.05f;
        if (haveLast && dt > 0.0f) { const float r = wrap180(horseYawDeg - lastHorse) / dt; horseRate += (r - horseRate) * (1.0f - std::exp(-dt / 0.3f)); } lastHorse = horseYawDeg; haveLast = true;
        if (!active) { if (!headOk) return 0.0f; ref = headYawDeg; active = true; vel = 0; }
        const float rem = wrap180(horseYawDeg - ref);   // what the view owes the horse
        steadyT = std::fabs(horseRate) < 4.0f ? steadyT + dt : 0.0f; if (tailT > 0.0f && !turning) tailT -= dt;
        if (!unarmed) { turning = false; vel = 0; tailTurn = false; return 0.0f; }
        float lim = rem;                                // what may be turned now: never past your head facing the horse's forward
        // 0.22.249 keepLook (owner, 16 Nov: "I would like to be able to look around in general if I'm riding in a straight line without my view being forced
        // forward. Moreover, say I'm thirty degrees to the right away from the horse's direction, when the horse turns to the left, I would like to follow but
        // 30 degrees off from its forward"): the view turns by exactly what the horse has turned since it was last set - wherever your head looks. Your look
        // keeps its angle to the horse; nothing is ever owed, so looking round later turns nothing. (Without it: the 0.22.239 rule below - never past your
        // head facing the horse's forward - with what is left paid out when you look back.)
        if (headOk && !keepLook) { const float e = wrap180(horseYawDeg - headYawDeg); if ((e > 0.0f) != (rem > 0.0f) || e == 0.0f) lim = 0.0f; else if (std::fabs(e) < std::fabs(rem)) lim = e; }
        if (std::fabs(rem) <= stopDeg) owing = false;
        // the debt dropped: you face the horse's forward, the horse is steady, the view is not being turned - for settleSec. Only a debt a follow left
        // behind (owing) or one past the start angle: a horse that has turned less than that is not followed at all, and stays so
        if (!keepLook && settleSec > 0.0f && headOk && (owing || std::fabs(rem) >= startDeg) && std::fabs(wrap180(horseYawDeg - headYawDeg)) <= faceDeg && std::fabs(horseRate) < 4.0f && std::fabs(lim) <= 2.0f) {
            faceT += dt; if (faceT >= settleSec) { ref = horseYawDeg; owing = false; turning = false; vel = 0; faceT = 0; tailT = 0; tailTurn = false; settled++; settledNow = true; return 0.0f; } }
        else faceT = 0;
        const bool tailGo = tailSec > 0.0f && tailT > 0.0f && steadyT >= 0.4f && std::fabs(rem) < startDeg && std::fabs(rem) <= tailMaxDeg && std::fabs(lim) >= tailDeg && !(owing && std::fabs(lim) >= resumeDeg);
        if (!turning) { if (std::fabs(rem) < startDeg && !(owing && std::fabs(lim) >= resumeDeg) && !tailGo) return 0.0f; if (std::fabs(lim) <= stopDeg) return 0.0f; turning = true; began = true; turns++; vel = 0; owing = true; tailTurn = tailGo; if (tailGo) { tails++; tailT = 0; } }
        if (std::fabs(lim) <= 0.02f) { if (std::fabs(horseRate) < 4.0f) { turning = false; vel = 0; tailTurn = false; } return 0.0f; }   // there (or your head is): wait while the horse still turns, end when it does not
        if (accel < 60.0f) accel = 60.0f; if (maxDps < 10.0f) maxDps = 10.0f;
        vel += accel * dt; if (vel > maxDps) vel = maxDps;
        float v = vel; { const float slow = std::fabs(lim) * 8.0f < 30.0f ? 30.0f : std::fabs(lim) * 8.0f; if (v > slow) v = slow; }   // the last ~15 deg: slower, down to 30 deg/s - and then it is there
        if (tailTurn && v > 40.0f) v = 40.0f;   // the tail: slow
        float d = v * dt; if (d > std::fabs(lim)) d = std::fabs(lim); if (lim < 0.0f) d = -d;
        ref = wrap180(ref + d); turned += d; if (!tailTurn) tailT = tailSec; return d; }
};
inline bool selfTest() {
    bool ok = true;
    {   // on foot, then mode 15: Jin still turning (the mount animation) - no black; once his facing has been still for 300 ms and 700 ms have passed: black asked, one recentre when it comes
        State s; uint64_t t = 1000; for (int i = 0; i < 50; i++) { t += 11; ok &= !s.step(t, 1, 10.0f, false, true); } ok &= s.phase == State::Idle && s.request == 0;
        t += 11; ok &= !s.step(t, 15, 10.0f, false, true) && s.phase == State::Seat && s.mounts == 1 && s.request == 0;
        float yaw = 10.0f; for (int i = 0; i < 110; i++) { t += 11; if (i >= 40 && i < 100) yaw += 1.05f;   /* 63 deg in 0.66 s, from 0.45 s to 1.1 s after the mode change - the owner's ride */ ok &= !s.step(t, 15, yaw, false, true); ok &= s.phase == State::Seat; }
        int n = 0; while (s.phase == State::Seat && n < 100) { t += 11; s.step(t, 15, yaw, false, true); n++; }
        ok &= s.phase == State::Dark && s.request == 1 && s.released == 0 && s.wantsBlack() && s.unsettled == 0 && s.seatedAfter >= 1300 && s.seatedAfter <= 1420;   // ~300 ms after the turning stopped (1.1 s), less the last few degrees that stay within the still band
        for (int i = 0; i < 10; i++) { t += 11; ok &= !s.step(t, 15, yaw, false, true); }
        t += 11; ok &= s.step(t, 15, yaw, true, true) && s.phase == State::Idle && s.released == 1 && s.applied == 1 && s.timeouts == 0;
        for (int i = 0; i < 400; i++) { t += 11; ok &= !s.step(t, 15, yaw + i * 0.5f, true, true); } ok &= s.request == 1; }   // riding on, the horse turning: nothing more
    {   // a facing that is still from the start: the minimum 700 ms; a facing that never stops turning: maxMs; no black from the host: darkMs later
        State a; uint64_t t = 0; a.step(t += 11, 1, 0.0f, false, true); a.step(t += 11, 15, 0.0f, false, true); int n = 0; while (a.phase == State::Seat && n < 400) { a.step(t += 11, 15, 0.0f, false, true); n++; } ok &= a.phase == State::Dark && a.seatedAfter >= 700 && a.seatedAfter < 740 && a.unsettled == 0;
        State s; t = 0; s.step(t += 11, 1, 0.0f, false, true); s.step(t += 11, 15, 0.0f, false, true); bool fired = false; uint64_t at = 0; float yaw = 0;
        for (int i = 0; i < 400 && !fired; i++) { yaw += 1.0f; fired = s.step(t += 11, 15, yaw, false, true); at = t; } ok &= fired && s.timeouts == 1 && s.unsettled == 1 && at >= 22 + 2500 + 700 && at < 22 + 2500 + 700 + 40; }
    {   // a load / a cutscene ending on horseback (no walking before), the first mode ever, a horse's jump (15 -> 2 -> 3 -> 15): no mount
        State a; uint64_t t = 0; a.step(t += 11, 0, 0.0f, false, true); a.step(t += 11, 15, 0.0f, false, true); ok &= a.phase == State::Idle && a.mounts == 0;
        State b; b.step(11, 15, 0.0f, false, true); ok &= b.mounts == 0;
        State c; t = 0; c.step(t += 11, 1, 0.0f, false, true); for (int i = 0; i < 500; i++) c.step(t += 11, 15, 0.0f, true, true); ok &= c.applied == 1;
        c.step(t += 11, 2, 0.0f, false, true); for (int i = 0; i < 40; i++) c.step(t += 11, 2, 0.0f, false, true); c.step(t += 11, 3, 0.0f, false, true); c.step(t += 11, 15, 0.0f, false, true); ok &= c.mounts == 1 && c.phase == State::Idle;
        State d; t = 0; d.step(t += 11, 11, 0.0f, false, true); for (int i = 0; i < 300; i++) d.step(t += 11, 11, 0.0f, false, true); d.step(t += 11, 15, 0.0f, false, true); ok &= d.mounts == 0; }
    {   // off the horse, a walk, on again: a second mount. Straight back on within a second: none. Thrown off while waiting for black: released, nothing turned
        State s; uint64_t t = 0; s.step(t += 11, 1, 0.0f, false, true); for (int i = 0; i < 300; i++) s.step(t += 11, 15, 0.0f, true, true); ok &= s.applied == 1;
        for (int i = 0; i < 200; i++) s.step(t += 11, 1, 0.0f, false, true); s.step(t += 11, 15, 0.0f, false, true); ok &= s.mounts == 2 && s.phase == State::Seat;
        State q; t = 0; q.step(t += 11, 1, 0.0f, false, true); for (int i = 0; i < 300; i++) q.step(t += 11, 15, 0.0f, true, true);
        q.step(t += 11, 1, 0.0f, false, true); q.step(t += 300, 15, 0.0f, false, true); ok &= q.mounts == 1;
        State d; t = 0; d.step(t += 11, 1, 0.0f, false, true); d.step(t += 11, 15, 0.0f, false, true); int n = 0; while (d.phase == State::Seat && n < 400) { d.step(t += 11, 15, 0.0f, false, true); n++; } ok &= d.phase == State::Dark && d.request == 1; ok &= !d.step(t += 11, 17, 0.0f, false, true) && d.phase == State::Idle && d.released == 1 && d.applied == 0 && d.dropped == 1;
        State o; t = 0; o.step(t += 11, 1, 0.0f, false, false); o.step(t += 11, 15, 0.0f, false, false); ok &= o.mounts == 0 && o.request == 0; }   // horse_mount_fade 0
    {   // the horse's own facing known: black 250 ms after the mode change, flagged early; unknown at first, known later: from then
        State s; uint64_t t = 0; s.step(t += 11, 1, 0.0f, false, true); s.step(t += 11, 15, 0.0f, false, true, 2500, 700, 700, 300, 8.0f, true); int n = 0; float yaw = 0;
        while (s.phase == State::Seat && n < 400) { yaw += 1.0f; s.step(t += 11, 15, yaw, false, true, 2500, 700, 700, 300, 8.0f, true); n++; } ok &= s.phase == State::Dark && s.early && s.seatedAfter >= 250 && s.seatedAfter < 280 && s.unsettled == 0;
        ok &= s.step(t += 11, 15, yaw, true, true, 2500, 700, 700, 300, 8.0f, true) && s.applied == 1;
        State u; t = 0; u.step(t += 11, 1, 0.0f, false, true); u.step(t += 11, 15, 0.0f, false, true); n = 0; yaw = 0; for (int i = 0; i < 50; i++) { yaw += 1.0f; u.step(t += 11, 15, yaw, false, true); } ok &= u.phase == State::Seat;
        u.step(t += 11, 15, yaw, false, true, 2500, 700, 700, 300, 8.0f, true); ok &= u.phase == State::Dark && u.early; }
    {   // black at once (0.22.239): asked on the tick of the mode change, held while Jin turns, one recentre once his facing has settled; never a second request
        State s; uint64_t t = 1000; for (int i = 0; i < 50; i++) { t += 11; ok &= !s.step(t, 1, 10.0f, false, true, 2500, 700, 700, 300, 8.0f, false, 250, true); } ok &= !s.wantsBlack() && s.request == 0;
        t += 11; ok &= !s.step(t, 15, 10.0f, false, true, 2500, 700, 700, 300, 8.0f, false, 250, true) && s.wantsBlack() && s.request == 1 && s.phase == State::Seat;
        float yaw = 10.0f; bool fired = false; int n = 0; uint64_t t0 = t;
        for (int i = 0; i < 400 && !fired; i++) { t += 11; if (i >= 40 && i < 100) yaw += 1.05f; fired = s.step(t, 15, yaw, i > 20 /* the host shows black 0.2 s in */, true, 2500, 700, 700, 300, 8.0f, false, 250, true); if (!fired) ok &= s.wantsBlack() && s.request == 1; n++; }
        ok &= fired && t - t0 >= 1300 && t - t0 <= 1450 && s.request == 1 && s.released == 1 && !s.wantsBlack() && s.applied == 1 && s.timeouts == 0;
        State k; t = 0; k.step(t += 11, 1, 0.0f, false, true, 2500, 700, 700, 300, 8.0f, true, 250, true); k.step(t += 11, 15, 0.0f, false, true, 2500, 700, 700, 300, 8.0f, true, 250, true); float y2 = 0; bool f2 = false;   // the horse known: still held until Jin has settled
        for (int i = 0; i < 60 && !f2; i++) { y2 += 1.0f; f2 = k.step(t += 11, 15, y2, true, true, 2500, 700, 700, 300, 8.0f, true, 250, true); } ok &= !f2 && k.wantsBlack();
        State d; t = 0; d.step(t += 11, 1, 0.0f, false, true, 2500, 700, 700, 300, 8.0f, false, 250, true); d.step(t += 11, 15, 0.0f, false, true, 2500, 700, 700, 300, 8.0f, false, 250, true); ok &= d.wantsBlack();   // off again before it settled: let go, nothing turned
        ok &= !d.step(t += 11, 2, 0.0f, true, true, 2500, 700, 700, 300, 8.0f, false, 250, true) && !d.wantsBlack() && d.released == d.request && d.applied == 0;
        State o; t = 0; o.step(t += 11, 1, 0.0f, false, true, 2500, 700, 700, 300, 8.0f, false, 250, true); o.step(t += 11, 15, 0.0f, false, true, 2500, 700, 700, 300, 8.0f, false, 250, true); ok &= !o.step(t += 11, 15, 0.0f, false, false, 2500, 700, 700, 300, 8.0f, false, 250, true) && !o.wantsBlack() && o.released == o.request;   // the feature switched off mid-way
        State h; t = 0; h.step(t += 11, 1, 0.0f, false, true, 2500, 700, 700, 300, 8.0f, false, 250, true); h.step(t += 11, 15, 0.0f, false, true, 2500, 700, 700, 300, 8.0f, false, 250, true); bool f3 = false; uint64_t t3 = t;   // no black from the host: the recentre still comes once settled
        for (int i = 0; i < 400 && !f3; i++) f3 = h.step(t += 11, 15, 0.0f, false, true, 2500, 700, 700, 300, 8.0f, false, 250, true); ok &= f3 && h.timeouts == 1 && t - t3 >= 700 && t - t3 < 760; }
    {   // the view follow, your head looking where the view was set: under 30 deg nothing; past it one turn - from rest, steady, slowing at the end, exactly onto the horse's facing
        Follow f; f.align(90.0f); float sum = 0, head = 90.0f; bool mono = true; float mx = 0, first = -1;
        for (int i = 0; i < 100; i++) sum += f.step(true, true, 110.0f, true, head, 0.011f); ok &= sum == 0.0f && f.turns == 0;
        int ticks = 0; for (int i = 0; i < 300; i++) { const float d = f.step(true, true, 150.0f, true, head, 0.011f); if (d < 0.0f) mono = false; if (d > 0.0f) { if (first < 0) first = d; ticks++; } if (d > mx) mx = d; sum += d; head += d; }
        ok &= mono && std::fabs(sum - 60.0f) < 0.01f && f.turns == 1 && !f.turning && !f.owing && first < 0.1f && std::fabs(mx / 0.011f - 120.0f) < 1.0f && ticks < 90;   // 60 deg in under a second; the first tick is slow, the top speed 120
        const float rest = sum; for (int i = 0; i < 200; i++) { const float d = f.step(true, true, 150.0f, true, head, 0.011f); sum += d; head += d; } ok &= sum == rest;   // there: nothing more, no swing back
        for (int i = 0; i < 100; i++) sum += f.step(true, true, 170.0f, true, head, 0.011f); ok &= sum == rest;   // 20 deg more: under the start angle
        for (int i = 0; i < 400; i++) { const float d = f.step(true, true, -170.0f, true, head, 0.011f); sum += d; head += d; } ok &= std::fabs(wrap180(f.ref + 170.0f)) < 0.01f && f.turns == 2 && std::fabs(sum - 100.0f) < 0.02f; }   // across +/-180 the short way
    {   // the owner's case: your head already looks 20 deg the way the horse turns; the horse turns 40 - the view turns 20, your head ends ON the horse's forward, not 20 past it
        Follow f; f.align(0.0f); float head = 20.0f, sum = 0, worst = 0;
        for (int i = 0; i < 100; i++) { const float d = f.step(true, true, 40.0f, true, head, 0.011f); sum += d; head += d; if (head - 40.0f > worst) worst = head - 40.0f; }
        ok &= std::fabs(sum - 20.0f) < 0.01f && std::fabs(head - 40.0f) < 0.01f && worst < 0.01f && !f.turning && f.owing;
        for (int i = 0; i < 30; i++) sum += f.step(true, true, 40.0f, true, head, 0.011f); ok &= std::fabs(sum - 20.0f) < 0.01f && f.settled == 0;   // looking along the horse (under settleSec in all): the 20 still owed are not turned
        head -= 20.0f; for (int i = 0; i < 300; i++) { const float d = f.step(true, true, 40.0f, true, head, 0.011f); sum += d; head += d; } ok &= std::fabs(sum - 40.0f) < 0.01f && std::fabs(head - 40.0f) < 0.01f && !f.owing && f.turns == 2;   // you look ahead again (20 back): the rest comes, and no further
        Follow g; g.align(0.0f); head = 60.0f; sum = 0; for (int i = 0; i < 300; i++) { const float d = g.step(true, true, 40.0f, true, head, 0.011f); sum += d; head += d; } ok &= sum == 0.0f && g.turns == 0;   // your head already past the horse's new forward: nothing
        Follow h; h.align(0.0f); head = -25.0f; sum = 0; for (int i = 0; i < 300; i++) { const float d = h.step(true, true, 40.0f, true, head, 0.011f); sum += d; head += d; } ok &= std::fabs(sum - 40.0f) < 0.01f && std::fabs(head - 15.0f) < 0.01f; }   // looking 25 deg the other way: the whole 40, your look kept 25 deg off the horse
    {   // a long curve (the horse turning 25 deg/s for 6 s): ONE follow that stays with the horse - no stop and start, never ahead of it
        Follow f; f.align(0.0f); float yaw = 0, sum = 0, head = 0; bool mono = true, ahead = false; int stops = 0; bool was = false;
        for (int i = 0; i < 545; i++) { yaw += 25.0f * 0.011f; const float d = f.step(true, true, wrap180(yaw), true, wrap180(head), 0.011f); if (d < 0.0f) mono = false; if (was && !f.turning) stops++; was = f.turning; sum += d; head += d; if (sum > yaw + 0.01f) ahead = true; }
        ok &= f.turns == 1 && stops == 0 && mono && !ahead && sum > yaw - 31.0f;
        for (int i = 0; i < 300; i++) { const float d = f.step(true, true, wrap180(yaw), true, wrap180(head), 0.011f); sum += d; head += d; } ok &= std::fabs(sum - yaw) < 0.05f && !f.turning; }
    {   // armed: nothing, and what the horse turned is caught up when unarmed again; riding without a mount recentre: your head's direction is the start; no head direction: the plain turn; off the horse: reset
        Follow f; f.align(0.0f); float sum = 0, head = 0; for (int i = 0; i < 200; i++) sum += f.step(true, false, 80.0f, true, head, 0.011f); ok &= sum == 0.0f && f.turns == 0;
        for (int i = 0; i < 400; i++) { const float d = f.step(true, true, 80.0f, true, head, 0.011f); sum += d; head += d; } ok &= std::fabs(sum - 80.0f) < 0.02f && f.turns == 1;
        Follow g; float s2 = 0; head = 5.0f; for (int i = 0; i < 400; i++) { const float d = g.step(true, true, 50.0f, true, head, 0.011f); s2 += d; head += d; } ok &= std::fabs(s2 - 45.0f) < 0.02f;
        Follow h; s2 = 0; for (int i = 0; i < 50; i++) s2 += h.step(true, true, 50.0f, false, 0.0f, 0.011f); ok &= s2 == 0.0f && !h.active;   // no head direction yet: waits
        Follow n; n.align(0.0f); s2 = 0; for (int i = 0; i < 400; i++) s2 += n.step(true, true, 50.0f, false, 0.0f, 0.011f); ok &= std::fabs(s2 - 50.0f) < 0.02f;   // aligned, the head direction lost: what the horse turned
        ok &= g.step(false, true, 50.0f, true, 5.0f, 0.011f) == 0.0f && !g.active; }
    {   // 0.22.243 the owner's ride: the horse turns 60 deg in 1.5 s and he turns with it (his head on the horse's forward all along). The view does not
        // turn; 1.5 s after the horse is steady the debt is dropped, and a glance of 35 deg back toward the old forward turns nothing
        Follow f; float horse = 0, sum = 0; const float dt = 1.0f / 90.0f; for (int i = 0; i < 90; i++) f.step(true, true, horse, true, horse, dt, 40.0f);
        for (int i = 0; i < 135; i++) { horse += 60.0f / 135.0f; sum += f.step(true, true, horse, true, horse, dt, 40.0f); }
        ok &= sum == 0.0f && std::fabs(wrap180(horse - f.ref)) > 55.0f;   // the view did not turn; the debt is there
        for (int i = 0; i < 80; i++) sum += f.step(true, true, horse, true, horse, dt, 40.0f); ok &= f.settled == 0;   // 0.9 s on: not yet (the horse only just steady)
        for (int i = 0; i < 200; i++) sum += f.step(true, true, horse, true, horse, dt, 40.0f); ok &= f.settled == 1 && std::fabs(wrap180(horse - f.ref)) < 0.01f && sum == 0.0f;
        float g = 0; for (int i = 0; i < 180; i++) g += f.step(true, true, horse, true, horse - 35.0f * (i < 45 ? i / 45.0f : 1.0f) + g, dt, 40.0f); ok &= g == 0.0f;   // the glance is yours
        // the same ride with only the neck turned, the head back within a second: followed home as before (nothing dropped on the way)
        Follow n; horse = 0; for (int i = 0; i < 90; i++) n.step(true, true, horse, true, horse, dt, 40.0f);
        for (int i = 0; i < 135; i++) { horse += 60.0f / 135.0f; n.step(true, true, horse, true, horse, dt, 40.0f); }
        for (int i = 0; i < 45; i++) n.step(true, true, horse, true, horse, dt, 40.0f);   // half a second looking down the path
        float v2 = 0; for (int i = 0; i < 360; i++) { const float back = 60.0f * (i < 60 ? i / 60.0f : 1.0f); v2 += n.step(true, true, horse, true, horse - back + v2, dt, 40.0f); }   // the view's turn turns the head with it
        ok &= n.settled == 0 && std::fabs(wrap180(horse - n.ref)) < 1.5f && std::fabs(v2 - 60.0f) < 1.5f;
        // a horse that turned 25 deg (under the start angle) with you looking along it: nothing is dropped, nothing turns
        Follow q; for (int i = 0; i < 90; i++) q.step(true, true, 0.0f, true, 0.0f, dt, 40.0f); float qs = 0; for (int i = 0; i < 400; i++) qs += q.step(true, true, 25.0f, true, 25.0f, dt, 40.0f); ok &= q.settled == 0 && qs == 0.0f && std::fabs(q.ref) < 0.01f;
        // settleSec 0: as before - the glance is followed
        Follow z; horse = 0; for (int i = 0; i < 90; i++) z.step(true, true, horse, true, horse, dt, 40.0f, 120.0f, 600.0f, 1.0f, 5.0f, 0.0f);
        for (int i = 0; i < 135; i++) { horse += 60.0f / 135.0f; z.step(true, true, horse, true, horse, dt, 40.0f, 120.0f, 600.0f, 1.0f, 5.0f, 0.0f); }
        for (int i = 0; i < 300; i++) z.step(true, true, horse, true, horse, dt, 40.0f, 120.0f, 600.0f, 1.0f, 5.0f, 0.0f);
        float zg = 0; for (int i = 0; i < 180; i++) zg += z.step(true, true, horse, true, horse - 35.0f + zg, dt, 40.0f, 120.0f, 600.0f, 1.0f, 5.0f, 0.0f); ok &= z.settled == 0 && zg > 30.0f; }
    {   // 0.22.249 the swing back: the facing turns 50 deg to the right, stands, then comes 6 deg back and stands; your head stays where your body points. The follow
        // ends at the far point; once the facing has stood 0.4 s ONE slow turn takes the 6 deg out - the view ends on the facing, and stays
        Follow f; f.align(0.0f); const float dt = 0.011f; float horse = 0.0f, head = 0.0f, sum = 0.0f, farPt = 0.0f, mxv = 0.0f;
        for (int i = 0; i < 60; i++) { horse -= 50.0f / 60.0f; const float d = f.step(true, true, horse, true, head, dt, 40.0f); head += d; sum += d; }
        for (int i = 0; i < 150; i++) { const float d = f.step(true, true, horse, true, head, dt, 40.0f); head += d; sum += d; } farPt = head; ok &= !f.turning;   // the follow has ended at the far point
        for (int i = 0; i < 100; i++) { horse += 6.0f / 100.0f; const float d = f.step(true, true, horse, true, head, dt, 40.0f); head += d; sum += d; }
        for (int i = 0; i < 300; i++) { const float d = f.step(true, true, horse, true, head, dt, 40.0f); head += d; sum += d; if (std::fabs(d) / dt > mxv && f.tailTurn) mxv = std::fabs(d) / dt; }
        ok &= std::fabs(farPt + 50.0f) < 0.6f && std::fabs(head - horse) < 0.05f && std::fabs(horse + 44.0f) < 0.01f && f.tails == 1 && !f.turning && mxv <= 40.5f;
        const float rest = sum; for (int i = 0; i < 400; i++) { const float d = f.step(true, true, horse + 2.5f * std::sin(i * 0.2f), true, head, dt, 40.0f); head += d; sum += d; } ok &= sum == rest && f.tails == 1;   // the saddle's sway afterwards: nothing
        // 20 deg more right after a follow is no tail (over tailMaxDeg): the start angle still rules
        Follow g; g.align(0.0f); float gh = 0.0f, gs = 0.0f; for (int i = 0; i < 200; i++) { const float d = g.step(true, true, 50.0f, true, gh, dt, 40.0f); gh += d; gs += d; }
        for (int i = 0; i < 400; i++) { const float d = g.step(true, true, 70.0f, true, gh, dt, 40.0f); gh += d; gs += d; } ok &= std::fabs(gs - 50.0f) < 0.01f && g.tails == 0; }
    {   // 0.22.249 your own snap turn in the saddle: nothing brings the view back; the horse's facing at the snap is the reference - under the start angle from
        // there nothing, past it one follow by what the horse turned (your look stays where you put it, relative to the horse)
        Follow f; f.align(0.0f); const float dt = 0.011f; float head = 0.0f, sum = 0.0f;
        head -= 30.0f; f.userTurned(0.0f);   // snapped 30 deg to the right
        for (int i = 0; i < 300; i++) { const float d = f.step(true, true, 0.0f, true, head, dt, 40.0f); head += d; sum += d; } ok &= sum == 0.0f && f.turns == 0;
        for (int i = 0; i < 300; i++) { const float d = f.step(true, true, 25.0f, true, head, dt, 40.0f); head += d; sum += d; } ok &= sum == 0.0f;
        for (int i = 0; i < 300; i++) { const float d = f.step(true, true, 45.0f, true, head, dt, 40.0f); head += d; sum += d; } ok &= std::fabs(sum - 45.0f) < 0.01f && std::fabs(head - 15.0f) < 0.01f && f.turns == 1;
        // a debt left by a follow (you looked the way the horse turned) is dropped by your own turn: looking back afterwards turns nothing
        Follow q; q.align(0.0f); float qh = 20.0f, qs = 0.0f; for (int i = 0; i < 100; i++) { const float d = q.step(true, true, 40.0f, true, qh, dt, 40.0f); qh += d; qs += d; } ok &= q.owing && std::fabs(qs - 20.0f) < 0.01f;
        qh += 30.0f; q.userTurned(40.0f); const float q0 = qs; for (int i = 0; i < 200; i++) { const float d = q.step(true, true, 40.0f, true, qh - 60.0f, dt, 40.0f); qs += d; } ok &= qs == q0 && !q.owing && q.userTurns == 1; }
    {   // 0.22.249 keepLook: looking 30 deg to the right of the horse, the horse turns 50 deg to the left - the view turns the 50, your look is still 30 deg to
        // the right of the horse; looking round on a straight afterwards turns nothing, and nothing is owed. Looking WITH a turn: the whole turn all the same
        Follow f; f.align(0.0f); const float dt = 0.011f; float view = 0.0f, sum = 0.0f; auto st = [&](float horse, float neck) { const float d = f.step(true, true, horse, true, view + neck, dt, 40.0f, 120.0f, 600.0f, 1.0f, 5.0f, 1.5f, 10.0f, 4.0f, 3.0f, 15.0f, true); view += d; sum += d; return d; };
        for (int i = 0; i < 300; i++) st(50.0f, -30.0f); ok &= std::fabs(sum - 50.0f) < 0.01f && std::fabs((view - 30.0f) - (50.0f - 30.0f)) < 0.01f && !f.owing && !f.turning && f.turns == 1;
        const float rest = sum; for (int i = 0; i < 600; i++) st(50.0f, 60.0f * std::sin(i * 0.02f)); ok &= sum == rest && f.settled == 0;   // looking all round on the straight: nothing
        for (int i = 0; i < 300; i++) st(95.0f, 45.0f); ok &= std::fabs(sum - 95.0f) < 0.01f && !f.owing;   // your head already on the new facing: the view still turns the 45
        for (int i = 0; i < 300; i++) st(95.0f + 30.0f, 0.0f); ok &= std::fabs(sum - 95.0f) < 0.01f; }   // 30 deg more: under the start angle, nothing
    return ok; }
}
