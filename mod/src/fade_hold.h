#pragma once
#include <cstdint>
// 0.22.237 (owner, 15 Nov: "could you make the screen fade in and out of black when going in and out of a crawlspace"). A crawlspace's way in and its way
// out are each a stretch of Jin's controller mode 7 (the game's "TandemUsable": 1.3 - 1.5 s with his facing fixed, crawling in mode 1 in between - the
// owner's flat capture of 15 Nov and his VR log). The picture goes black at its start, stays black while it runs and comes back when it is over, with the
// view put onto Jin's facing and the position recentred while it is black.
// Mode 7 is also every other "use this together with the world" animation - honouring a shrine ran 22 - 24 s in it, with the game's letterbox bars. Those
// are let go (cancel): the caller passes the bars / a cutscene, and the hold ends without a turn. maxMs bounds the black whatever happens.
// The black itself is the host's handshake (scene_transition.h): request = the number asked for, released = the last one let go.
namespace fade_hold {
struct State {
    enum Phase { Idle = 0, Dark = 1 }; Phase phase = Idle; uint64_t since = 0; uint32_t request = 0, released = 0, starts = 0, applied = 0, cancelled = 0, timeouts = 0; bool sawBlack = false; int heldMs = 0;
    void begin(uint64_t now) { if (phase == Dark) return; phase = Dark; since = now; sawBlack = false; starts++; if (++request == 0) ++request; }
    // one game tick. hold: the animation still runs. cancel: not a crawlspace after all (bars, a cutscene) or the feature is off. black: the host showed black
    // for this request. Returns 1 on the tick the hold ends and the view is to be turned (the picture is black, or blackWaitMs passed without the host),
    // 2 when it was cancelled (nothing to turn), 0 otherwise.
    int step(uint64_t now, bool hold, bool cancel, bool black, int maxMs = 2200, int blackWaitMs = 500) {
        if (phase != Dark) return 0;
        if (cancel) { phase = Idle; released = request; cancelled++; heldMs = (int)(now - since); return 2; }
        if (black) sawBlack = true;
        const uint64_t el = now - since; const bool dark = sawBlack || el >= (uint64_t)(blackWaitMs > 0 ? blackWaitMs : 0), late = el >= (uint64_t)(maxMs > 0 ? maxMs : 0);
        if (late || (!hold && dark)) { if (late && hold) timeouts++; phase = Idle; released = request; applied++; heldMs = (int)el; return 1; }
        return 0; }
    bool wantsBlack() const { return phase == Dark; }
    bool expired(uint64_t now,int maxMs) const {
        return wantsBlack() && (now<since || now-since>=uint64_t(maxMs>0?maxMs:0));
    }
};
inline bool selfTest() {
    bool ok = true;
    {   // a crawlspace: 1.3 s of the mode; black comes after 150 ms; the hold ends on the first tick after the mode, once
        State s; uint64_t t = 1000; ok &= s.step(t, true, false, false) == 0 && s.request == 0; s.begin(t); ok &= s.request == 1 && s.wantsBlack() && s.released == 0; int r = 0, n1 = 0;
        for (int i = 0; i < 118; i++) { t += 11; r = s.step(t, true, false, i >= 14); ok &= r == 0; }
        t += 11; r = s.step(t, false, false, true); ok &= r == 1 && s.released == 1 && s.applied == 1 && s.timeouts == 0 && s.heldMs >= 1290 && s.heldMs <= 1330 && !s.wantsBlack();
        for (int i = 0; i < 50; i++) { t += 11; n1 += s.step(t, false, false, true); } ok &= n1 == 0;
        s.begin(t); ok &= s.request == 2 && s.released == 1; s.begin(t + 5); ok &= s.request == 2 && s.starts == 2; }   // the way out: a second request; a second begin while dark asks nothing new
    {   // a shrine (bars after 375 ms): cancelled, nothing turned. An animation that never ends: maxMs. Over before black came: waits for black (or 500 ms without a host)
        State a; uint64_t t = 0; a.begin(t); int r = 0; for (int i = 0; i < 34 && !r; i++) { t += 11; r = a.step(t, true, false, i > 14); } ok &= r == 0; r = a.step(t += 11, true, true, true); ok &= r == 2 && a.cancelled == 1 && a.applied == 0 && a.released == 1;
        State b; t = 0; b.begin(t); r = 0; uint64_t at = 0; for (int i = 0; i < 400 && !r; i++) { t += 11; r = b.step(t, true, false, true); at = t; } ok &= r == 1 && b.timeouts == 1 && at >= 2200 && at < 2240;
        State c; t = 0; c.begin(t); r = 0; for (int i = 0; i < 5; i++) { t += 11; r |= c.step(t, false, false, false); } ok &= r == 0 && c.wantsBlack(); r = c.step(t += 11, false, false, true); ok &= r == 1;
        State d; t = 0; d.begin(t); r = 0; at = 0; for (int i = 0; i < 100 && !r; i++) { t += 11; r = d.step(t, false, false, false); at = t; } ok &= r == 1 && at >= 500 && at < 530 && d.timeouts == 0; }
    return ok; }
}
