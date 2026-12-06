// 29 Nov: the owner's ride of 19:17 ("A LITTLE ON JINS LEFT SHOULDER AND TOO FAR FORWARD"), on the real ride_upright code.
// His log: hips -> "neck" 9 / -21 / 63 cm (the neck was joint 552, on the right arm), the game's head joint 27 / 1 / 158 over a hip centre near -3 / -3 / 82,
// "lean 19 deg, the view moved 5 / 23 / -5". Axes: forward, left, up.
#include "../mod/src/ride_upright.h"
#include <cstdio>
#include <cmath>
#include <cstring>
static int fails = 0; static void check(bool ok, const char *what) { if (!ok) { fails++; std::printf("FAIL: %s\n", what); } }
static bool headMove(const float *line, float out[3], float *deg) {   // what the upright turn does to the head joint (as gotvr.cpp: fx = R * hv - hv)
    ride_upright::State ru; float R[9], fx[3]; bool any = false;
    for (int i = 0; i < 400; i++) any = ru.step(line, false, 0.011f, R, fx);   // 4.4 s into the ride: fully faded in, never "sitting" (as in his log)
    *deg = ru.lastDeg; if (!any) { out[0] = out[1] = out[2] = 0; return false; }
    const float hv[3] = {30.0f, 4.0f, 76.0f}; float ho[3]; ride_upright::mul(R, hv, ho); for (int k = 0; k < 3; k++) out[k] = ho[k] - hv[k]; return true; }
int main() {
    float mv[3], deg = 0;
    // the fault: the arm joint as the neck
    const float arm[3] = {9.0f, -21.0f, 63.0f}; check(headMove(arm, mv, &deg), "the arm-joint line is turned");
    check(std::fabs(deg - 19.9f) < 1.5f, "... by the 19 - 21 deg his log shows as the 'lean'");
    check(mv[1] > 20.0f && mv[1] < 27.0f, "... and it takes the head 23 cm to the LEFT (his log: the view moved 23) - 'on Jin's left shoulder'");
    // the arm follows the player's hand: the same rider, the hand drawn back (his log: forward part -15)
    const float armBack[3] = {-15.0f, -20.0f, 61.0f}; float mb[3]; check(headMove(armBack, mb, &deg), "hand back: turned again");
    check(mb[0] - mv[0] > 20.0f, "... the head 20 cm or more further FORWARD than with the hand ahead: the view rode the hand - 'too far forward'");
    // the fix: the spine's own neck. A rider leaning 13 deg forward over the hips, 3 cm to a side.
    const float spine[3] = {15.0f, 3.0f, 65.0f}; float ms[3]; check(headMove(spine, ms, &deg), "the spine's line is turned");
    check(std::fabs(ms[1]) < 5.0f, "... sideways under 5 cm: the view stays over the body");
    check(ms[0] < -10.0f, "... and BACK, over the hips: the forward lean is what is taken out");
    const float spine2[3] = {15.0f, 3.0f, 65.0f}; float m2[3]; headMove(spine2, m2, &deg); check(std::fabs(m2[0] - ms[0]) < 0.01f && std::fabs(m2[1] - ms[1]) < 0.01f, "... the same whatever the hands do (the line does not hold an arm)");
    // an upright rider is left alone
    const float up[3] = {1.0f, 0.5f, 70.0f}; float mu[3]; headMove(up, mu, &deg); check(std::fabs(mu[0]) < 2.0f && std::fabs(mu[1]) < 2.0f, "sitting upright: nothing to take out");
    {   // 29 Nov night: the torso turned to the headset's direction (owner: "ROTATE THE TORSO TO MATCH THE HEADSET DIRECTION ON HORSEBACK")
        using namespace ride_upright; const float PI = 3.14159265f, D = 57.2957795f, mx = 120.0f / D;
        Twist t; float y = 0; for (int i = 0; i < 200; i++) y = t.step(60.0f / D, 0.011f, mx); check(std::fabs(y * D - 60.0f) < 0.5f, "head 60 deg left of the horse: the torso goes to 60");
        for (int i = 0; i < 200; i++) y = t.step(170.0f / D, 0.011f, mx); check(std::fabs(y * D - 120.0f) < 0.5f, "head 170 deg left: the torso stops at the limit, 120");
        for (int i = 0; i < 200; i++) y = t.step(-175.0f / D, 0.011f, mx); check(std::fabs(y * D - 120.0f) < 0.5f, "head on past straight back (-175): the torso stays on the side it is on - no swing through the back");
        for (int i = 0; i < 200; i++) y = t.step(-100.0f / D, 0.011f, mx); check(std::fabs(y * D + 100.0f) < 0.5f, "head back inside the limit on the other side: followed there");
        Twist q; y = q.step(90.0f / D, 0.011f, mx); check(y * D > 3.0f && y * D < 12.0f, "one tick: eased in (0.15 s), not snapped");
        {   // 29 Nov 22:18 (owner: "Make it so the body always rotates on horse, even beyond the 120 degree threshold"): no limit
            const float all = 360.0f / D; Twist u; float v = 0;
            for (int i = 0; i < 200; i++) v = u.step(60.0f / D, 0.011f, all); check(std::fabs(v * D - 60.0f) < 0.5f, "no limit: 60 is 60, as before");
            for (int i = 0; i < 200; i++) v = u.step(150.0f / D, 0.011f, all); check(std::fabs(v * D - 150.0f) < 0.5f, "no limit: past the old 120 - the torso goes to 150 (his 22:13 run stopped at 120 three times)");
            for (int i = 0; i < 200; i++) v = u.step(179.0f / D, 0.011f, all); check(std::fabs(v * D - 179.0f) < 0.5f, "straight back: 179");
            float prev = v, worst = 0; for (int i = 0; i < 300; i++) { v = u.step(-160.0f / D, 0.011f, all); worst = std::fmax(worst, std::fabs(v - prev)); prev = v; }
            check(std::fabs(v * D - 200.0f) < 0.5f, "on round through the back (the headset reads -160): the torso is at 200 - the same way round, no swing through the front");
            check(worst * D < 3.0f, "and it got there in small steps (under 3 deg a tick)");
            for (int i = 0; i < 300; i++) v = u.step(-100.0f / D, 0.011f, all); check(std::fabs(v * D - 260.0f) < 0.5f, "260 the same way");
            for (int i = 0; i < 300; i++) v = u.step(-80.0f / D, 0.011f, all); check(std::fabs(v * D + 80.0f) < 0.5f, "past three quarters of a turn (280): taken the short way, -80 - the same direction");
            for (int i = 0; i < 300; i++) v = u.step(0.0f, 0.011f, all); check(std::fabs(v * D) < 0.5f, "facing forward again: 0");
            Twist w; for (int i = 0; i < 300; i++) v = w.step(-170.0f / D, 0.011f, all); check(std::fabs(v * D + 170.0f) < 0.5f, "from rest a head at -170 is reached the short way (right), not through 190 left");
            Twist n; check(n.step(NAN, 0.011f, all) == 0.0f && std::isfinite(n.step(1.0f, NAN, all)), "bad numbers: nothing");
            // how far the pose job turns the pose
            check(std::fabs(twistDelta(60.0f / D, 0.0f) * D - 60.0f) < 1e-3f, "a fresh pose (shoulders at 0), wanted 60: turned 60");
            check(std::fabs(twistDelta(200.0f / D, 0.0f) * D - 200.0f) < 1e-3f, "wanted 200: turned 200 the same way round, not -160");
            check(std::fabs(twistDelta(200.0f / D, 12.0f / D) * D - 188.0f) < 1e-3f && std::fabs(twistDelta(170.0f / D, -20.0f / D) * D - 190.0f) < 1e-3f, "the animation's own twist of the shoulders is taken off, still the same way round");
            check(std::fabs(twistDelta(200.0f / D, -160.0f / D)) < 1e-3f, "a pose that already carries the 200 (its shoulders read -160): not turned a whole turn again");
            check(std::fabs(twistDelta(200.0f / D, -155.0f / D) * D + 5.0f) < 1e-3f, "... only by what is left");
            check(std::fabs(twistDelta(-250.0f / D, 0.0f) * D + 250.0f) < 1e-3f && std::fabs(twistDelta(-100.0f / D, 5.0f / D) * D + 105.0f) < 1e-3f, "the other side the same");
            check(twistDelta(NAN, 0.0f) == 0.0f && twistDelta(1.0f, NAN) == 0.0f, "bad numbers: nothing");
        }
        check(std::fabs(twistShare(0, 4) + twistShare(1, 4) + twistShare(2, 4) + twistShare(3, 4) - 1.0f) < 1e-6f && twistShare(3, 4) > twistShare(0, 4) * 3.9f, "the spine joints share the whole turn, the chest most");
        // a toy rider: pelvis 0, spine joints 1..4 one above the other (4 = chest), shoulders 5 / 6 on the chest, neck 7 on the chest. x forward, y left, z up.
        const int16_t par[8] = {-1, 0, 1, 2, 3, 4, 4, 4}; float pose[8 * 16]; auto put = [&](int j, float x, float yy, float z) { float *M = pose + j * 16; std::memset(M, 0, 64); M[0] = M[5] = M[10] = 1; M[12] = x; M[13] = yy; M[14] = z; M[15] = 1; };
        put(0, 0, 0, 80); put(1, 2, 0, 95); put(2, 4, 0, 110); put(3, 6, 0, 125); put(4, 8, 0, 140); put(5, 8, 18, 145); put(6, 8, -18, 145); put(7, 10, 0, 150);
        const float up[3] = {0, 0, 1}; float yaw = 9; check(shoulderYaw(pose + 5 * 16 + 12, pose + 6 * 16 + 12, up, &yaw) && std::fabs(yaw) < 1e-4f, "square shoulders face the model's forward: yaw 0");
        const float neck0[3] = {pose[7 * 16 + 12], pose[7 * 16 + 13], pose[7 * 16 + 14]}, pelv0[3] = {pose[12], pose[13], pose[14]}; uint8_t sc[8];
        const float want = 90.0f / D; const int chain[4] = {1, 2, 3, 4};
        for (int k = 0; k < 4; k++) { float R[9]; aboutAxis(up, want * twistShare(k, 4), R); rotate(pose, par, 8, chain[k], neck0, R, sc); }
        check(shoulderYaw(pose + 5 * 16 + 12, pose + 6 * 16 + 12, up, &yaw) && std::fabs(yaw * D - 90.0f) < 0.01f, "after the shared turn the shoulders face 90 deg left - the headset's direction");
        check(std::fabs(pose[7 * 16 + 12] - neck0[0]) < 1e-3f && std::fabs(pose[7 * 16 + 13] - neck0[1]) < 1e-3f && std::fabs(pose[7 * 16 + 14] - neck0[2]) < 1e-3f, "the neck has not moved: the view is not moved");
        check(pose[12] == pelv0[0] && pose[13] == pelv0[1] && pose[14] == pelv0[2] && pose[0] == 1.0f, "the pelvis (and the legs under it) is untouched");
        check(pose[5 * 16 + 13] - pose[6 * 16 + 13] < 1.0f && pose[5 * 16 + 12] < pose[6 * 16 + 12], "the left shoulder is now behind the right one along the horse (turned left)");
        const float lowMove = std::hypot(pose[1 * 16 + 12] - 2.0f, pose[1 * 16 + 13]); check(lowMove < 2.0f, "the lowest spine joint moves under 2 cm: the waist is not torn off the pelvis");
        // a pose already turned (copied from the last job) is measured, not turned again
        float y2 = 0; shoulderYaw(pose + 5 * 16 + 12, pose + 6 * 16 + 12, up, &y2); check(std::fabs(want - y2) < 0.003f, "a pose that already carries the turn asks for no more");
        // the horse on a slope: the turn is about the world's up, and the measured yaw is about it too
        const float tilt[3] = {0.25f, 0.0f, 0.968f}; float yt = 0; put(5, 8, 18, 145); put(6, 8, -18, 145); check(shoulderYaw(pose + 5 * 16 + 12, pose + 6 * 16 + 12, tilt, &yt) && std::fabs(yt) < 0.01f, "on a slope square shoulders are still yaw 0"); }
    {   // 30 Nov (owner: "KEEP JIN'S BODY CENTERED UNDER THE HMD ... MOVE THE HMD BACK ... NO MATTER THE PLAYER'S TURNING DIRECTION"): the view sits over the
        // neck and the torso turns about the neck, so the neck - and the shoulders' middle on it - stay under the view at every heading.
        using namespace ride_upright; const float D = 57.2957795f; const int16_t par[8] = {-1, 0, 1, 2, 3, 4, 4, 4}; float pose[8 * 16]; uint8_t sc[8]; const float up[3] = {0, 0, 1}; const int chain[4] = {1, 2, 3, 4};
        auto put = [&](int j, float x, float yy, float z) { float *M = pose + j * 16; std::memset(M, 0, 64); M[0] = M[5] = M[10] = 1; M[12] = x; M[13] = yy; M[14] = z; M[15] = 1; };
        auto seat = [&]() { put(0, -3, 0, 81); put(1, -2, 0, 95); put(2, 0, 0, 110); put(3, 1, 0, 125); put(4, 2, 0, 138); put(5, 3, 18, 144); put(6, 3, -18, 144); put(7, 3, 0, 144); };
        const float head[3] = {23, 0, 158}, nk0[3] = {3, 0, 144};                 // his ride: the game's head 23 cm ahead of the root, the neck 3
        // 30 Nov 13:00 ("WHEN I GALLOP, THE HEADSET SORT OF JARRINGLY MOVES RATHER THAN JUST STAYING LOCKED ON TOP OF THE BODY"): the view is placed from
        // the upright neck alone (ViewLock), not from the game's head + fixes
        ViewLock vl; vl.step(nk0, 0.03f, 1000, 0.10f); const float view[2] = {viewMix(head[0], vl.p[0], 1.0f), viewMix(head[1], vl.p[1], 1.0f)};
        check(vl.ok && std::fabs(view[0] - 3.0f) < 1e-4f && std::fabs(view[1]) < 1e-4f, "the view is on the neck from the first pose (20 cm back from the game's head)");
        check(viewMix(head[0], vl.p[0], 0.0f) == head[0] && std::fabs(viewMix(head[0], vl.p[0], 0.5f) - 13.0f) < 1e-4f && viewMix(head[0], NAN, 1.0f) == head[0], "while mounting (weight 0) the view is where it was; it comes over with the upright turn; no number, no move");
        {   // a gallop: the game's head swings 12 - 68 cm forward (his log) - the view does not see it; the upright neck moves 10 cm in 0.3 s with the horse - the view is with it
            ViewLock g; uint64_t t = 5000; float nk[3] = {3, 0, 144}; g.step(nk, 0.03f, t, 0.10f); float worst = 0.0f;
            for (int i = 1; i <= 10; i++) { t += 30; nk[0] = 3.0f + (float)i; g.step(nk, 0.03f, t, 0.10f); const float lag = nk[0] - g.p[0]; if (lag > worst) worst = lag; }
            check(worst < 3.5f, "the neck moving 33 cm/s: the view is never more than 3.5 cm behind it (it was a second behind)");
            for (int i = 0; i < 10; i++) { t += 30; g.step(nk, 0.03f, t, 0.10f); } check(std::fabs(g.p[0] - nk[0]) < 0.3f, "... and on it again 0.3 s after it stops");
            nk[0] = 40.0f; t += 30; g.step(nk, 0.03f, t, 0.10f); check(g.p[0] < 24.0f, "a single pose 27 cm off does not throw the view there in one step");
            t += 1000; g.step(nk, 0.03f, t, 0.10f); check(g.p[0] == 40.0f, "after a gap (0.3 s without a riding pose) the place is taken at once");
            const float bad[3] = {NAN, 0, 0}; g.step(bad, 0.03f, t + 30, 0.10f); check(g.p[0] == 40.0f, "a pose with no number in it is ignored");
            ViewLock z; z.step(nk, 0.03f, 100, 0.0f); nk[0] = 10.0f; z.step(nk, 0.03f, 130, 0.0f); check(z.p[0] == 10.0f, "ride_view_lock_ms 0: rigid"); }
        const float angs[6] = {0.0f, 30.0f, 90.0f, 157.0f, 180.0f, -120.0f}; for (float a : angs) { seat(); for (int k = 0; k < 4; k++) { float R[9]; aboutAxis(up, a / D * twistShare(k, 4), R); rotate(pose, par, 8, chain[k], nk0, R, sc); }
            const float mx = 0.5f * (pose[5 * 16 + 12] + pose[6 * 16 + 12]), my = 0.5f * (pose[5 * 16 + 13] + pose[6 * 16 + 13]);
            check(std::fabs(pose[7 * 16 + 12] - view[0]) < 1e-3f && std::fabs(pose[7 * 16 + 13] - view[1]) < 1e-3f, "the neck is under the view at every heading");
            check(std::fabs(mx - view[0]) < 1e-3f && std::fabs(my - view[1]) < 1e-3f, "... and the middle of the shoulders with it");
            check(pose[12] == -3.0f && pose[13] == 0.0f, "... the pelvis stays on the saddle"); } }
    std::printf("ride_neck_joint_test: %d failure(s)\n", fails); return fails ? 1 : 0;
}
