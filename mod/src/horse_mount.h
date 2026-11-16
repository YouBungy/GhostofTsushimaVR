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
    bool step(uint64_t now, int jinMode, float jinYawDeg, bool black, bool on, int maxMs = 2500, int darkMs = 700, int minMs = 700, int stillMs = 300, float stillDeg = 8.0f, bool known = false, int earlyMs = 250) {
        const int was = mode; mode = jinMode; if (jinMode == ModeMove) footAt = now; if (was == ModeHorse && jinMode != ModeHorse) horseLeftAt = now;
        if (!on) { if (phase == Dark) released = request; phase = Idle; return false; }
        if (phase == Idle) { if (jinMode == ModeHorse && was != ModeHorse && was != -1 && footAt && now - footAt <= 2500 && (!horseLeftAt || now - horseLeftAt >= 1000)) { phase = Seat; since = now; stillSince = now; stillYaw = jinYawDeg; mounts++; } return false; }
        if (jinMode != ModeHorse) { if (phase == Dark) released = request; phase = Idle; dropped++; return false; }
        if (phase == Seat) {
            if (std::fabs(wrap180(jinYawDeg - stillYaw)) > stillDeg) { stillYaw = jinYawDeg; stillSince = now; }
            const bool settled = now - since >= (uint64_t)(minMs > 0 ? minMs : 0) && now - stillSince >= (uint64_t)(stillMs > 0 ? stillMs : 0), late = now - since >= (uint64_t)(maxMs > 0 ? maxMs : 0);
            const bool fast = known && now - since >= (uint64_t)(earlyMs > 0 ? earlyMs : 0);
            if (settled || late || fast) { if (!settled && !fast) unsettled++; early = fast && !settled; seatedAfter = (int)(now - since); phase = Dark; since = now; if (++request == 0) ++request; }
            return false; }
        if (black || now - since >= (uint64_t)(darkMs > 0 ? darkMs : 0)) { if (!black) timeouts++; phase = Idle; released = request; applied++; return true; }
        return false; }
    bool wantsBlack() const { return phase == Dark; }
    bool busy() const { return phase != Idle; }
};
// 0.22.237 (owner: "when unarmed on horseback, could you make it so when the horse turns a certain amount away from the player's view, the player's view
// tweens to face it"). What is compared is the horse's facing with the facing the view was last aligned to (ref) - not with where your head happens to
// look, so looking round from the saddle turns nothing. ref is set by the mount's recentre (align), or - riding without one (a load on horseback, the fade
// off) - is your head's direction when riding is first seen. Armed (a drawn sword, the bow, something to throw): nothing turns - what the horse turned
// meanwhile is caught up once you are unarmed again.
// 0.22.238 (owner, after build 237: "make the tween to follow the horse smoother" - it started at full speed each time the horse was 30 deg off, slowed,
// stopped, and started again: 11 starts in a minute's ride). The turn is now a critically damped spring: it starts from rest, speeds up and slows down
// without a step in speed (omega 3 /s: a 30 deg turn takes about 1.5 s, at most ~33 deg/s on the way), never faster than maxDps. And it no longer stops
// while the horse is still turning: once begun it keeps following until the horse's own turning has died down (under 4 deg/s) and the view is within
// stopDeg - a long curve is one continuous follow.
struct Follow {
    bool active = false, turning = false, began = false, haveLast = false; float ref = 0, turned = 0, vel = 0, lastHorse = 0, horseRate = 0; uint32_t turns = 0;
    void align(float horseYawDeg) { ref = horseYawDeg; active = true; turning = false; vel = 0; }
    // returns the degrees to add to the view's turn this tick. began: true on the tick a follow starts (one log line / one turn notice)
    float step(bool riding, bool unarmed, float horseYawDeg, bool headOk, float headYawDeg, float dt, float startDeg = 30.0f, float maxDps = 120.0f, float omega = 3.0f, float stopDeg = 1.0f) {
        began = false;
        if (!riding) { active = false; turning = false; vel = 0; haveLast = false; horseRate = 0; return 0.0f; }
        if (!(dt > 0.0f) || !std::isfinite(dt)) dt = 0.0f; if (dt > 0.05f) dt = 0.05f;
        if (haveLast && dt > 0.0f) { const float r = wrap180(horseYawDeg - lastHorse) / dt; horseRate += (r - horseRate) * (1.0f - std::exp(-dt / 0.3f)); } lastHorse = horseYawDeg; haveLast = true;
        if (!active) { if (!headOk) return 0.0f; ref = headYawDeg; active = true; vel = 0; }
        const float err = wrap180(horseYawDeg - ref);
        if (!unarmed) { turning = false; vel = 0; return 0.0f; }
        if (!turning) { if (std::fabs(err) < startDeg) return 0.0f; turning = true; began = true; turns++; vel = 0; }
        if (std::fabs(err) <= stopDeg && std::fabs(vel) < 3.0f && std::fabs(horseRate) < 4.0f) { turning = false; vel = 0; return 0.0f; }
        if (omega < 0.5f) omega = 0.5f;
        vel += (omega * omega * err - 2.0f * omega * vel) * dt;   // critically damped toward the horse's facing
        if (vel > maxDps) vel = maxDps; if (vel < -maxDps) vel = -maxDps;
        float d = vel * dt; if ((err > 0.0f && d > err) || (err < 0.0f && d < err)) { d = err; }   // never past the horse's facing
        ref = wrap180(ref + d); turned += d; return d; }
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
    {   // the view follow: aligned at the mount; the horse turns 20 deg - nothing; past 30 - the view follows smoothly: from rest, no step in speed, onto the horse's facing, never past it
        Follow f; f.align(90.0f); float sum = 0; bool mono = true, smooth = true; float mx = 0, last = 0;
        for (int i = 0; i < 100; i++) sum += f.step(true, true, 110.0f, true, -40.0f, 0.011f); ok &= sum == 0.0f && f.turns == 0;   // your head looks 130 deg away: still nothing
        for (int i = 0; i < 500; i++) { const float d = f.step(true, true, 150.0f, true, 0.0f, 0.011f); if (d < -1e-5f) mono = false; if (std::fabs(d - last) > 0.08f) smooth = false;   /* per 11 ms tick: the speed changes by under 7.3 deg/s a tick */ if (d > mx) mx = d; last = d; sum += d; }
        ok &= mono && smooth && std::fabs(sum - 60.0f) <= 1.05f && f.turns == 1 && !f.turning && mx / 0.011f < 75.0f && mx / 0.011f > 40.0f;   // 60 deg: peaks near 0.37 x 3 x 60 = 66 deg/s
        const float rest = sum; for (int i = 0; i < 100; i++) sum += f.step(true, true, 170.0f, true, 0.0f, 0.011f); ok &= sum == rest;   // 21 deg more: under the start angle again
        for (int i = 0; i < 600; i++) sum += f.step(true, true, -170.0f, true, 0.0f, 0.011f); ok &= std::fabs(wrap180(f.ref + 170.0f)) <= 1.05f && f.turns == 2;   // across +/-180 the short way
        ok &= std::fabs(sum - 100.0f) <= 2.1f; }
    {   // a long curve (the horse turning 25 deg/s for 6 s): ONE follow, the view going round with it - no stop and start
        Follow f; f.align(0.0f); float yaw = 0, sum = 0; bool mono = true; int stops = 0; bool was = false;
        for (int i = 0; i < 545; i++) { yaw += 25.0f * 0.011f; const float d = f.step(true, true, wrap180(yaw), true, 0.0f, 0.011f); if (d < -1e-5f) mono = false; if (was && !f.turning) stops++; was = f.turning; sum += d; }
        ok &= f.turns == 1 && stops == 0 && mono && sum > 100.0f && sum < yaw;
        for (int i = 0; i < 400; i++) sum += f.step(true, true, wrap180(yaw), true, 0.0f, 0.011f); ok &= std::fabs(sum - yaw) <= 1.05f && !f.turning; }
    {   // armed: nothing, and what the horse turned is caught up when unarmed again; riding without a mount recentre: your head's direction is the start; off the horse: reset
        Follow f; f.align(0.0f); float sum = 0; for (int i = 0; i < 200; i++) sum += f.step(true, false, 80.0f, true, 0.0f, 0.011f); ok &= sum == 0.0f && f.turns == 0;
        for (int i = 0; i < 600; i++) sum += f.step(true, true, 80.0f, true, 0.0f, 0.011f); ok &= std::fabs(sum - 80.0f) <= 1.05f && f.turns == 1;
        Follow g; float s2 = 0; for (int i = 0; i < 600; i++) s2 += g.step(true, true, 50.0f, true, 5.0f, 0.011f); ok &= std::fabs(s2 - 45.0f) <= 1.05f;
        Follow h; s2 = 0; for (int i = 0; i < 50; i++) s2 += h.step(true, true, 50.0f, false, 0.0f, 0.011f); ok &= s2 == 0.0f && !h.active;   // no head direction yet: waits
        ok &= g.step(false, true, 50.0f, true, 5.0f, 0.011f) == 0.0f && !g.active; }
    return ok; }
}
