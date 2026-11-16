#pragma once
#include <cstdint>
// 0.22.236 (owner, 15 Nov: "when the player gets on a horse, there is a very brief fade in and out of black where in the meantime the player's body
// recenters and they face the direction the horse faces ... ONLY WHEN GETTING ON THE HORSE").
// Getting on is read from Jin's controller mode, the game's own: its mode names in the exe are, in order, None Move Jump Land Parkour Fend Force
// TandemUsable Dead ForceAnimation Swim Polycut Revive RemoteSync Wounded Horse Ability NewStun Grapple Hwacha CliffSwitch MoveToPoint Scramble -
// 1 walking, 4 the climbs, 16 combat actions, 17 knock-backs, 18 the grapple, as the mod's logs have them; Horse is 15. A mount is the switch INTO 15
// from on foot: Jin walked (mode 1) within the last 2.5 s and has not been in mode 15 during the last second (a horse's jump, a brief interruption in the
// saddle and a load or a cutscene that ends on horseback are no mount). Then: wait until Jin sits (the riding test) or seatMs at most, ask for black, and
// on the tick the host has shown a black frame (or darkMs later) the caller turns the view onto the horse's facing and recentres the position; the
// request is then released and the picture fades back in. Leaving mode 15 before that drops it - nothing is turned.
namespace horse_mount {
enum { ModeMove = 1, ModeHorse = 15 };
struct State {
    enum Phase { Idle = 0, Seat = 1, Dark = 2 }; Phase phase = Idle; int mode = -1; uint64_t footAt = 0, horseLeftAt = 0, since = 0; uint32_t request = 0, released = 0, mounts = 0, applied = 0, dropped = 0, timeouts = 0; int seatedAfter = 0;
    // one game tick. black: the host showed black for this request (or there is no host to wait for). Returns true on the one tick the view is to be recentred.
    bool step(uint64_t now, int jinMode, bool seated, bool black, bool on, int seatMs = 1200, int darkMs = 700) {
        const int was = mode; mode = jinMode; if (jinMode == ModeMove) footAt = now; if (was == ModeHorse && jinMode != ModeHorse) horseLeftAt = now;
        if (!on) { if (phase == Dark) released = request; phase = Idle; return false; }
        if (phase == Idle) { if (jinMode == ModeHorse && was != ModeHorse && was != -1 && footAt && now - footAt <= 2500 && (!horseLeftAt || now - horseLeftAt >= 1000)) { phase = Seat; since = now; mounts++; } return false; }
        if (jinMode != ModeHorse) { if (phase == Dark) released = request; phase = Idle; dropped++; return false; }
        if (phase == Seat) { if (seated || now - since >= (uint64_t)(seatMs > 0 ? seatMs : 0)) { seatedAfter = (int)(now - since); phase = Dark; since = now; if (++request == 0) ++request; } return false; }
        if (black || now - since >= (uint64_t)(darkMs > 0 ? darkMs : 0)) { if (!black) timeouts++; phase = Idle; released = request; applied++; return true; }
        return false; }
    bool wantsBlack() const { return phase == Dark; }
};
inline bool selfTest() {
    bool ok = true;
    {   // on foot, then mode 15: waits for the seat, asks for black, recentres once when black comes, releases
        State s; uint64_t t = 1000; for (int i = 0; i < 50; i++) { t += 11; ok &= !s.step(t, 1, false, false, true); } ok &= s.phase == State::Idle && s.request == 0;
        t += 11; ok &= !s.step(t, 15, false, false, true) && s.phase == State::Seat && s.mounts == 1 && s.request == 0;
        for (int i = 0; i < 30; i++) { t += 11; ok &= !s.step(t, 15, false, false, true); } ok &= s.phase == State::Seat;
        t += 11; ok &= !s.step(t, 15, true, false, true) && s.phase == State::Dark && s.request == 1 && s.released == 0 && s.wantsBlack();
        for (int i = 0; i < 10; i++) { t += 11; ok &= !s.step(t, 15, true, false, true); }
        t += 11; ok &= s.step(t, 15, true, true, true) && s.phase == State::Idle && s.released == 1 && s.applied == 1 && s.timeouts == 0;
        for (int i = 0; i < 400; i++) { t += 11; ok &= !s.step(t, 15, true, true, true); } ok &= s.request == 1; }   // riding on: nothing more
    {   // never seated: after seatMs; no black from the host: after darkMs
        State s; uint64_t t = 0; s.step(t += 11, 1, false, false, true); s.step(t += 11, 15, false, false, true); bool fired = false; uint64_t at = 0;
        for (int i = 0; i < 300 && !fired; i++) { fired = s.step(t += 11, 15, false, false, true); at = t; } ok &= fired && s.timeouts == 1 && at >= 22 + 1200 + 700 && at < 22 + 1200 + 700 + 40; }
    {   // a load / a cutscene ending on horseback (no walking before), the first mode ever, a horse's jump (15 -> 2 -> 3 -> 15): no mount
        State a; uint64_t t = 0; a.step(t += 11, 0, false, false, true); a.step(t += 11, 15, true, false, true); ok &= a.phase == State::Idle && a.mounts == 0;
        State b; b.step(11, 15, true, false, true); ok &= b.mounts == 0;
        State c; t = 0; c.step(t += 11, 1, false, false, true); c.step(t += 11, 15, true, false, true); c.step(t += 11, 15, true, true, true); for (int i = 0; i < 500; i++) c.step(t += 11, 15, true, true, true); ok &= c.applied == 1;
        c.step(t += 11, 2, false, false, true); for (int i = 0; i < 40; i++) c.step(t += 11, 2, false, false, true); c.step(t += 11, 3, false, false, true); c.step(t += 11, 15, true, false, true); ok &= c.mounts == 1 && c.phase == State::Idle;
        State d; t = 0; d.step(t += 11, 11, false, false, true); for (int i = 0; i < 300; i++) d.step(t += 11, 11, false, false, true); d.step(t += 11, 15, true, false, true); ok &= d.mounts == 0; }
    {   // off the horse, a walk, on again: a second mount. Straight back on within a second: none. Thrown off while waiting for black: released, nothing turned
        State s; uint64_t t = 0; s.step(t += 11, 1, false, false, true); s.step(t += 11, 15, true, false, true); s.step(t += 11, 15, true, true, true); ok &= s.applied == 0 && s.phase == State::Dark; ok &= s.step(t += 11, 15, true, true, true) && s.applied == 1;
        for (int i = 0; i < 300; i++) s.step(t += 11, 15, true, true, true); for (int i = 0; i < 200; i++) s.step(t += 11, 1, false, false, true); s.step(t += 11, 15, false, false, true); ok &= s.mounts == 2 && s.phase == State::Seat;
        State q; t = 0; q.step(t += 11, 1, false, false, true); q.step(t += 11, 15, true, false, true); q.step(t += 11, 15, true, true, true); q.step(t += 11, 15, true, true, true); for (int i = 0; i < 300; i++) q.step(t += 11, 15, true, true, true);
        q.step(t += 11, 1, false, false, true); q.step(t += 300, 15, true, false, true); ok &= q.mounts == 1;
        State d; t = 0; d.step(t += 11, 1, false, false, true); d.step(t += 11, 15, true, false, true); d.step(t += 11, 15, true, false, true); ok &= d.phase == State::Dark && d.request == 1; ok &= !d.step(t += 11, 17, false, false, true) && d.phase == State::Idle && d.released == 1 && d.applied == 0 && d.dropped == 1;
        State o; t = 0; o.step(t += 11, 1, false, false, false); o.step(t += 11, 15, true, false, false); ok &= o.mounts == 0 && o.request == 0; }   // horse_mount_fade 0
    return ok; }
}
