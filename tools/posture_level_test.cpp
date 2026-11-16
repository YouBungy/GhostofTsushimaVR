// The view's height following a settled posture (posture_level.h).
#include "../mod/src/posture_level.h"
#include <cstdio>
static int fails = 0;
static void chk(bool v, const char *w) { if (!v) { std::printf("FAIL: %s\n", w); fails++; } }
using namespace posture_level;
struct Sim { State s; float ref = 0.0f; float t = 0;   // ref: the reference's height; the camera sits (head - ref) above Jin's eyes
    // head: eye height in metres above the height at the recentre (0 = as recentred), pitched down by pitchDeg
    float run(float eyeM, float pitchDeg, float seconds, bool allowed = true, float swayCmS = 0.0f) { const float D2 = 0.01745329252f * 0.5f; const int n = (int)(seconds * 80);
        for (int i = 0; i < n; i++) { t += 0.0125f; const float q[4] = {std::sin(-pitchDeg * D2), 0, 0, std::cos(-pitchDeg * D2)};
            // the eyes turn about the neck pivot (13 under, 8 behind): a pitched head's eyes come down and forward
            const float a = -pitchDeg * 2 * D2, ey = 0.13f * std::cos(a) + 0.08f * std::sin(a) - 0.13f, ez = 0.13f * std::sin(a) - 0.08f * std::cos(a) + 0.08f;
            const float p[3] = {swayCmS * 0.01f * t, eyeM + ey, ez}; ref += step(s, p, q, ref, allowed, 0.0125f); }
        return (eyeM - ref) * 100.0f; }   // the view's height against Jin's eye level, cm (without the pitch's own part)
};
int main() {
    {   // the owner's case: after bowing his neck stays 4.5 cm lower. Before: the view stayed 4.5 cm low until he recentred
        Sim m; chk(std::fabs(m.run(0, 0, 2)) < 0.01f, "standing as recentred: nothing changes");
        chk(m.run(-0.045f, 0, 0.5f) < -4.4f, "half a second lower: still the real height (not yet taken as posture)");
        const float a = m.run(-0.045f, 0, 3.5f); chk(std::fabs(a) < 0.1f, "4.5 cm lower, level and still for 4 s: the view is back at Jin's eye level");
        const float b = m.run(0, 0, 2); chk(std::fabs(b) < 0.3f, "standing tall again: followed up within 2 s (never left above his eyes)");
    }
    {   // a bow is not posture: head pitched 35 down, eyes 15 cm lower, held 5 s -> the reference does not move
        Sim m; m.run(0, 0, 2); const float r0 = m.ref; m.run(-0.09f, 35, 5); chk(m.ref == r0, "a bow held 5 s (head pitched): the reference is untouched");
        m.run(0, 0, 1); chk(std::fabs(m.ref - r0) < 1e-6f, "and up again: as before");
    }
    {   // looking down at your body without lowering the neck: nothing (the eyes come down 7 cm by the pitch alone)
        Sim m; m.run(0, 0, 2); const float r0 = m.ref; m.run(0, 45, 5); chk(m.ref == r0, "looking 45 down for 5 s: the reference is untouched");
        m.run(0, 20, 5); chk(std::fabs(m.ref - r0) < 0.002f, "looking 20 down (inside the level band): the neck did not move, so nothing to take out");
    }
    {   // a crouch / sitting down is outside the band and stays; moving does not count; not allowed (a scene, riding): nothing
        Sim m; m.run(0, 0, 2); const float r0 = m.ref; m.run(-0.40f, 0, 10); chk(m.ref == r0, "40 cm lower (a crouch / a seat): stays as it is");
        Sim w; w.run(0, 0, 2); const float r1 = w.ref; w.run(-0.05f, 0, 5, true, 12.0f); chk(w.ref == r1, "5 cm lower while walking 12 cm/s: not taken (not still)");
        Sim n; n.run(0, 0, 2); const float r2 = n.ref; n.run(-0.05f, 0, 5, false); chk(n.ref == r2, "not allowed: nothing");
        chk(std::fabs(m.run(-0.40f, 0, 1) + 40.0f) < 0.01f, "the crouch is still 40 cm");
    }
    {   // never faster than the rate; bad numbers
        Sim m; m.run(0, 0, 2); const float a0 = m.run(-0.10f, 0, 0.8f), a1 = m.run(-0.10f, 0, 1.0f); chk(a1 - a0 < 2.05f && a1 - a0 > 1.9f, "2 cm a second");
        State s; const float p[3] = {0, NAN, 0}, q[4] = {0, 0, 0, 1}, q0[4] = {0, 0, 0, 0}, p1[3] = {0, 0, 0}; chk(step(s, p, q, 0, true, 0.0125f) == 0.0f && step(s, p1, q0, 0, true, 0.0125f) == 0.0f && !s.have, "bad numbers change nothing");
    }
    std::printf("posture_level_test: %s\n", fails ? "FAIL" : "PASS"); return fails ? 1 : 0;
}
