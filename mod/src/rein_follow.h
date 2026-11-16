#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
// 0.22.239 (owner, 15 Nov, after builds 237 and 238: "fix the reins" - "the left hand holds the rein, and never the right"; "get rid of the reins in both
// hands when holding the bow"). Two builds looked for the rein on JIN's skeleton (the hand's sockets) and found nothing: the 0.22.238 census shows no joint
// of his at the hands but his own wrist, fingers and prop joints, and moving those did not move the rein. The rein belongs to the HORSE (the exe names its
// ends LRein / RRein): the horse's own pose brings each rein end to one of Jin's hands - which is why it follows the VR hands.
// So the rein ends are found where they are - in the pose of whatever model is beside the rider - and by what they do: a joint of another model that stays
// at one of the rider's hands WHILE THAT HAND MOVES is a rein end; a mane or neck joint the hand merely passes is not (it does not come along).
//   seen:      the joint is within nearCm of a hand (keepCm once it is being followed);
//   confirmed: since it was first seen there the hand has moved moveCm (in the rider's own space) and the joint has moved followCm with it, and it has never
//              left the hand in between.
// Only confirmed joints are handed to the caller, which puts them where the plan says: the right hand's onto the left hand (the same offset from it), or
// both hands' onto the rest point over the saddle (the bow up, the left hand busy). Everything here is in the RIDER's model space, so the horse's speed
// and a pose that is one frame older do not matter.
namespace rein_follow {
enum { MaxEnt = 32, MaxNear = 24 };
struct Ent { uint16_t joint; uint8_t side, ok; float hand0[3], joint0[3]; uint64_t last; };
struct Track {
    const void *node = nullptr; Ent e[MaxEnt]; int n = 0; uint64_t used = 0; uint32_t confirmedEver = 0, crowded = 0;
    static float dist(const float *a, const float *b) { const float x = a[0] - b[0], y = a[1] - b[1], z = a[2] - b[2]; return std::sqrt(x * x + y * y + z * z); }
    // pj: every joint of the other model, in the rider's model space (cnt x 3). hm: the rider's hands there (0 left, 1 right). u: model units per cm.
    // out: the confirmed joints and their sides. newly: how many became confirmed in this call (for one log line each).
    int see(const float *pj, int cnt, const float hm[2][3], uint64_t now, float u, uint16_t *outJ, uint8_t *outSide, int cap, int *newly = nullptr, float nearCm = 13.0f, float keepCm = 20.0f, float moveCm = 15.0f, float followCm = 10.0f) {
        if (newly) *newly = 0; used = now; if (!pj || cnt <= 0 || !(u > 0.0f)) { n = 0; return 0; }
        uint8_t hit[MaxEnt]; std::memset(hit, 0, sizeof hit); int nearNow = 0;
        // 1 the entries already followed: still at their hand?
        for (int i = 0; i < n; i++) { const Ent &x = e[i]; if (x.joint >= cnt) continue; const float d = dist(pj + (size_t)x.joint * 3, hm[x.side]) / u; if (std::isfinite(d) && d <= keepCm) hit[i] = 1; }
        { int w = 0; for (int i = 0; i < n; i++) if (hit[i]) { if (w != i) e[w] = e[i]; w++; } n = w; }
        // 2 new joints at a hand (each to the nearer hand)
        for (int j = 0; j < cnt; j++) { const float *p = pj + (size_t)j * 3; if (!std::isfinite(p[0] + p[1] + p[2])) continue; const float dl = dist(p, hm[0]) / u, dr = dist(p, hm[1]) / u; const int side = dr < dl ? 1 : 0; const float d = side ? dr : dl; if (!(d <= nearCm)) continue;
            nearNow++; bool have = false; for (int i = 0; i < n && !have; i++) have = e[i].joint == (uint16_t)j; if (have || n >= MaxEnt) continue;
            Ent &x = e[n++]; x.joint = (uint16_t)j; x.side = (uint8_t)side; x.ok = 0; x.last = now; for (int k = 0; k < 3; k++) { x.hand0[k] = hm[side][k]; x.joint0[k] = p[k]; } }
        if (nearNow > MaxNear) { crowded++; n = 0; return 0; }   // a whole body at the hand (another rider, a corpse over the saddle): not reins
        // 3 confirm what has come along with its hand
        int no = 0;
        for (int i = 0; i < n; i++) { Ent &x = e[i]; x.last = now; const float *p = pj + (size_t)x.joint * 3;
            if (!x.ok && dist(hm[x.side], x.hand0) / u >= moveCm && dist(p, x.joint0) / u >= followCm) { x.ok = 1; confirmedEver++; if (newly) (*newly)++; }
            if (x.ok && no < cap) { outJ[no] = x.joint; outSide[no] = x.side; no++; } }
        return no; }
};
// where a confirmed rein end goes (rider's model space). toRest: both hands' ends over the saddle; else the right hand's end to the left hand, the left's stays.
// Returns false when the joint is to be left where the game put it.
inline bool target(int side, bool toRest, const float *joint, const float hm[2][3], const float rest[3], float out[3]) {
    if (!toRest && side == 0) return false;
    const float *from = hm[side], *to = toRest ? rest : hm[0];
    for (int k = 0; k < 3; k++) out[k] = to[k] + (joint[k] - from[k]);   // the same place relative to where it is held
    return true; }
inline bool selfTest() {
    bool ok = true; const float u = 1.0f;
    {   // a horse: joint 5 the right rein end (8 cm from the right hand, follows it), joint 6 the left one, joints 0-4 the neck / mane (fixed), joint 7 far off
        Track t; float pj[8][3]; float hm[2][3] = {{40, 20, 100}, {40, -20, 100}}; uint16_t oj[8]; uint8_t os[8]; int nw = 0; uint64_t now = 1000;
        auto place = [&]() { for (int j = 0; j < 5; j++) { pj[j][0] = 60.0f + j * 10.0f; pj[j][1] = 0; pj[j][2] = 95.0f; } pj[5][0] = hm[1][0] + 8; pj[5][1] = hm[1][1]; pj[5][2] = hm[1][2]; pj[6][0] = hm[0][0] + 8; pj[6][1] = hm[0][1]; pj[6][2] = hm[0][2]; pj[7][0] = 300; pj[7][1] = 0; pj[7][2] = 0; };
        place(); ok &= t.see(pj[0], 8, hm, now, u, oj, os, 8, &nw) == 0 && t.n == 2 && nw == 0;   // seen at the hands, not yet believed
        for (int i = 0; i < 20; i++) { hm[1][2] += 1.0f; hm[0][0] -= 1.0f; place(); now += 11; t.see(pj[0], 8, hm, now, u, oj, os, 8, &nw); }   // both hands move 20 cm, the rein ends with them
        int n = t.see(pj[0], 8, hm, now += 11, u, oj, os, 8, &nw); ok &= n == 2 && t.confirmedEver == 2;
        bool r = false, l = false; for (int i = 0; i < n; i++) { if (oj[i] == 5 && os[i] == 1) r = true; if (oj[i] == 6 && os[i] == 0) l = true; } ok &= r && l;
        // the right hand goes to the mane (joint 2 within 13 cm) and rests there, then wanders on: the mane joint is seen but never believed
        hm[1][0] = 80.0f; hm[1][1] = 4.0f; hm[1][2] = 100.0f; place(); for (int i = 0; i < 30; i++) { hm[1][1] += 0.5f; place(); n = t.see(pj[0], 8, hm, now += 11, u, oj, os, 8, &nw); }
        bool mane = false; for (int i = 0; i < n; i++) if (oj[i] < 5) mane = true; ok &= !mane && n == 2;
        // where they go: unarmed - the right end to the left hand at the same offset, the left end stays; the bow - both to the rest point
        float out[3]; const float rest[3] = {75, 0, 105}; ok &= target(1, false, pj[5], hm, rest, out) && std::fabs(out[0] - (hm[0][0] + 8)) < 1e-4f && std::fabs(out[1] - hm[0][1]) < 1e-4f && std::fabs(out[2] - hm[0][2]) < 1e-4f;
        ok &= !target(0, false, pj[6], hm, rest, out);
        ok &= target(0, true, pj[6], hm, rest, out) && std::fabs(out[0] - 83.0f) < 1e-4f && target(1, true, pj[5], hm, rest, out) && std::fabs(out[0] - 83.0f) < 1e-4f && std::fabs(out[2] - 105.0f) < 1e-4f;
        // the game lets go of the right rein (one-handed riding: its end goes to the left hand by itself): the entry is dropped, nothing of it is moved any more
        pj[5][0] = hm[0][0] + 6; pj[5][1] = hm[0][1]; pj[5][2] = hm[0][2]; n = t.see(pj[0], 8, hm, now += 11, u, oj, os, 8, &nw); bool still5right = false; for (int i = 0; i < n; i++) if (oj[i] == 5 && os[i] == 1) still5right = true; ok &= !still5right; }
    {   // a still hand: nothing is believed (it cannot be told from a joint that happens to be there); a hand that moves away from a joint: dropped
        Track t; float pj[2][3] = {{10, 0, 0}, {200, 0, 0}}; float hm[2][3] = {{0, 50, 0}, {5, 0, 0}}; uint16_t oj[4]; uint8_t os[4]; uint64_t now = 0;
        for (int i = 0; i < 200; i++) ok &= t.see(pj[0], 2, hm, now += 11, u, oj, os, 4) == 0; ok &= t.n == 1;
        hm[1][0] = 60.0f; ok &= t.see(pj[0], 2, hm, now += 11, u, oj, os, 4) == 0 && t.n == 0; }
    {   // a whole body at the hand: not reins; bad numbers and no joints: nothing
        Track t; float pj[40][3]; for (int j = 0; j < 40; j++) { pj[j][0] = (float)(j % 5); pj[j][1] = (float)(j / 5); pj[j][2] = 0; } float hm[2][3] = {{0, 0, 0}, {100, 0, 0}}; uint16_t oj[40]; uint8_t os[40];
        ok &= t.see(pj[0], 40, hm, 1, u, oj, os, 40) == 0 && t.crowded == 1 && t.n == 0;
        Track z; ok &= z.see(nullptr, 0, hm, 1, u, oj, os, 40) == 0; float nanj[1][3] = {{NAN, 0, 0}}; ok &= z.see(nanj[0], 1, hm, 2, u, oj, os, 40) == 0 && z.n == 0; }
    return ok; }
}
