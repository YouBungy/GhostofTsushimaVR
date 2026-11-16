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
// 0.22.241 (owner, 16 Nov, the first session with 0.22.239: "the reins are mostly good, but ... when I first get on a horse and get off, the reins are in
// the right hand until they switch to the left ... the reins get twisted when I rotate my right hand even though they are in the left ... they are a
// little bit to the left and down from where my left hand actually is"). That session's log names the rein: a model of its OWN with 13 joints, ends 3
// and 9 (6 - 7 cm from the wrist); the 122-joint horse gave two false ends (neck joints that bob 10 cm in the rider's space).
//   - a joint the caller already knows as a rein end (knownMask) is believed the moment it is at a hand: no wait for the hand to move;
//   - an end is no longer put at "the left wrist plus its offset from the right wrist": that offset turned with the right hand and was on the wrong side
//     of the left one. Each hand gets a frame of its own anatomy (out of the palm, index -> little finger, along the fingers); the end's place and its
//     own axes are read in the right hand's frame and written in the left hand's - the mirror image, the same spot in the palm - and that reading is
//     smoothed, so a turn of the right hand that the copy of the pose is one frame behind does not show.
namespace rein_follow {
enum { MaxEnt = 32, MaxNear = 24 };
// a hand's own frame in the rider's model space: o the wrist, n out of the palm, s across the palm (index -> little finger), f along the fingers
struct Frame { float o[3], n[3], s[3], f[3]; bool ok = false; };
inline bool unit3(float *v) { const float l = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); if (!(l > 1e-6f) || !std::isfinite(l)) return false; v[0] /= l; v[1] /= l; v[2] /= l; return true; }
inline float dot3(const float *a, const float *b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
inline bool makeFrame(const float *wrist, const float *n, const float *s, const float *f, Frame &F) {
    F.ok = false; for (int k = 0; k < 3; k++) { F.o[k] = wrist[k]; F.n[k] = n[k]; F.s[k] = s[k]; F.f[k] = f[k]; }
    if (!unit3(F.n)) return false; float d = dot3(F.s, F.n); for (int k = 0; k < 3; k++) F.s[k] -= d * F.n[k]; if (!unit3(F.s)) return false;
    d = dot3(F.f, F.n); const float e = dot3(F.f, F.s); for (int k = 0; k < 3; k++) F.f[k] -= d * F.n[k] + e * F.s[k]; if (!unit3(F.f)) return false;
    F.ok = std::isfinite(F.o[0] + F.o[1] + F.o[2]); return F.ok; }
// how an end is held: its place and its three axes, in the holding hand's frame (n, s, f components)
struct Hold { float pos[3] = {0, 0, 0}, rows[9] = {0, 0, 0, 0, 0, 0, 0, 0, 0}; int n = 0;
    // jointPos / jointRows: the end as the game placed it (rider's model space; rows = its three axes, any length). a: how fast a new reading counts.
    void learn(const Frame &H, const float *jointPos, const float *jointRows, float aFirst = 1.0f, float aLater = 0.08f) {
        float pc[3], rc[9]; const float d[3] = {jointPos[0] - H.o[0], jointPos[1] - H.o[1], jointPos[2] - H.o[2]}; pc[0] = dot3(d, H.n); pc[1] = dot3(d, H.s); pc[2] = dot3(d, H.f);
        for (int r = 0; r < 3; r++) { rc[r * 3] = dot3(jointRows + r * 3, H.n); rc[r * 3 + 1] = dot3(jointRows + r * 3, H.s); rc[r * 3 + 2] = dot3(jointRows + r * 3, H.f); }
        float chk = 0; for (int k = 0; k < 3; k++) chk += pc[k]; for (int k = 0; k < 9; k++) chk += rc[k]; if (!std::isfinite(chk)) return;
        const float a = n ? aLater : aFirst; for (int k = 0; k < 3; k++) pos[k] += (pc[k] - pos[k]) * a; for (int k = 0; k < 9; k++) rows[k] += (rc[k] - rows[k]) * a; if (n < 1000000) n++; }
    // the same hold in the other hand: the mirror image. outRows keeps each axis's length; the second axis is turned over so that the three stay a
    // rotation (a mirror image of one is not).
    bool place(const Frame &L, float *outPos, float *outRows) const {
        if (!n || !L.ok) return false; for (int k = 0; k < 3; k++) outPos[k] = L.o[k] + pos[0] * L.n[k] + pos[1] * L.s[k] + pos[2] * L.f[k];
        float len[3], v[3][3]; for (int r = 0; r < 3; r++) { for (int k = 0; k < 3; k++) v[r][k] = rows[r * 3] * L.n[k] + rows[r * 3 + 1] * L.s[k] + rows[r * 3 + 2] * L.f[k]; len[r] = std::sqrt(dot3(v[r], v[r])); if (!unit3(v[r])) return false; }
        // the smoothed axes back at right angles, and a rotation again: the first axis kept, the second cleared of it and turned over, the third
        // first x second - which is the mirrored third axis (first x second of a mirror image is minus its third)
        const float d = dot3(v[1], v[0]); for (int k = 0; k < 3; k++) v[1][k] = -(v[1][k] - d * v[0][k]); if (!unit3(v[1])) return false;
        v[2][0] = v[0][1] * v[1][2] - v[0][2] * v[1][1]; v[2][1] = v[0][2] * v[1][0] - v[0][0] * v[1][2]; v[2][2] = v[0][0] * v[1][1] - v[0][1] * v[1][0];
        for (int r = 0; r < 3; r++) for (int k = 0; k < 3; k++) outRows[r * 3 + k] = v[r][k] * len[r];
        float chk = 0; for (int k = 0; k < 3; k++) chk += outPos[k]; for (int k = 0; k < 9; k++) chk += outRows[k]; return std::isfinite(chk); }
};
struct Ent { uint16_t joint; uint8_t side, ok; float hand0[3], joint0[3]; uint64_t last; Hold hold; };
struct Track {
    const void *node = nullptr; Ent e[MaxEnt]; int n = 0; uint64_t used = 0; uint32_t confirmedEver = 0, crowded = 0, knownHits = 0;
    Ent *find(int joint) { for (int i = 0; i < n; i++) if (e[i].joint == (uint16_t)joint) return &e[i]; return nullptr; }
    static float dist(const float *a, const float *b) { const float x = a[0] - b[0], y = a[1] - b[1], z = a[2] - b[2]; return std::sqrt(x * x + y * y + z * z); }
    // pj: every joint of the other model, in the rider's model space (cnt x 3). hm: the rider's hands there (0 left, 1 right). u: model units per cm.
    // out: the confirmed joints and their sides. newly: how many became confirmed in this call (for one log line each).
    int see(const float *pj, int cnt, const float hm[2][3], uint64_t now, float u, uint16_t *outJ, uint8_t *outSide, int cap, int *newly = nullptr, float nearCm = 13.0f, float keepCm = 20.0f, float moveCm = 15.0f, float followCm = 10.0f, uint64_t knownMask = 0) {
        if (newly) *newly = 0; used = now; if (!pj || cnt <= 0 || !(u > 0.0f)) { n = 0; return 0; }
        uint8_t hit[MaxEnt]; std::memset(hit, 0, sizeof hit); int nearNow = 0;
        // 1 the entries already followed: still at their hand?
        for (int i = 0; i < n; i++) { const Ent &x = e[i]; if (x.joint >= cnt) continue; const float d = dist(pj + (size_t)x.joint * 3, hm[x.side]) / u; if (std::isfinite(d) && d <= keepCm) hit[i] = 1; }
        { int w = 0; for (int i = 0; i < n; i++) if (hit[i]) { if (w != i) e[w] = e[i]; w++; } n = w; }
        // 2 new joints at a hand (each to the nearer hand)
        for (int j = 0; j < cnt; j++) { const float *p = pj + (size_t)j * 3; if (!std::isfinite(p[0] + p[1] + p[2])) continue; const float dl = dist(p, hm[0]) / u, dr = dist(p, hm[1]) / u; const int side = dr < dl ? 1 : 0; const float d = side ? dr : dl; if (!(d <= nearCm)) continue;
            nearNow++; bool have = false; for (int i = 0; i < n && !have; i++) have = e[i].joint == (uint16_t)j; if (have || n >= MaxEnt) continue;
            Ent &x = e[n++]; x.joint = (uint16_t)j; x.side = (uint8_t)side; x.ok = (j < 64 && ((knownMask >> j) & 1)) ? 1 : 0; x.hold = Hold(); x.last = now; if (x.ok) knownHits++; for (int k = 0; k < 3; k++) { x.hand0[k] = hm[side][k]; x.joint0[k] = p[k]; } }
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
    {   // 0.22.241 a known rein end is believed at once, and only at a hand; an unknown one beside it still has to come along
        Track t; float pj[4][3] = {{48, -20, 100}, {300, 0, 0}, {46, 20, 100}, {41, -20, 100}}; float hm[2][3] = {{40, 20, 100}, {40, -20, 100}}; uint16_t oj[8]; uint8_t os[8]; int nw = 0;
        const int n = t.see(pj[0], 4, hm, 1, u, oj, os, 8, &nw, 13.0f, 20.0f, 15.0f, 10.0f, (1ull << 0) | (1ull << 1));
        ok &= n == 1 && oj[0] == 0 && os[0] == 1 && t.knownHits == 1 && t.n == 3 && t.find(0) && !t.find(1); }
    {   // 0.22.241 the mirrored hold. Two hands, palms facing each other across the saddle: the right at y = -20 (palm normal +y), the left at y = +20
        // (palm normal -y); both point their fingers along +x. Across the palm (index -> little finger) is down for both (-z).
        Frame R, L; const float wr[3] = {40, -20, 100}, wl[3] = {40, 20, 100}, nR[3] = {0, 1, 0}, nL[3] = {0, -1, 0}, sd[3] = {0, 0, -1}, ff[3] = {1, 0, 0};
        ok &= makeFrame(wr, nR, sd, ff, R) && makeFrame(wl, nL, sd, ff, L);
        // the end sits 3 cm out of the right palm (toward the middle), 2 cm down, 6 cm along the fingers; its first axis runs along the fingers
        const float jp[3] = {46, -17, 98}, jr[9] = {2, 0, 0, 0, 2, 0, 0, 0, 2}; Hold h; h.learn(R, jp, jr); float op[3], orow[9]; ok &= h.place(L, op, orow);
        ok &= std::fabs(op[0] - 46) < 1e-3f && std::fabs(op[1] - 17) < 1e-3f && std::fabs(op[2] - 98) < 1e-3f;   // the mirror image: 3 cm out of the LEFT palm, toward the middle
        ok &= std::fabs(orow[0] - 2) < 1e-3f && std::fabs(orow[1]) < 1e-3f && std::fabs(orow[2]) < 1e-3f;   // the first axis still along the fingers, its length kept
        { const float *a = orow, *b = orow + 3, *c = orow + 6; const float cx[3] = {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
          ok &= std::fabs(dot3(cx, c) - 8.0f) < 1e-2f && std::fabs(dot3(a, b)) < 1e-3f && std::fabs(dot3(b, c)) < 1e-3f; }   // a rotation (times the lengths), not a mirror image
        // the right hand rolls 90 deg about its fingers and the game's end goes round with it: the reading in the hand's frame is the same, so the
        // end in the left hand does not move or twist (with the old "same offset" rule it swung 4 cm and turned 90 deg)
        Frame R2; const float nR2[3] = {0, 0, 1}, sd2[3] = {0, 1, 0}; ok &= makeFrame(wr, nR2, sd2, ff, R2);
        const float jp2[3] = {46, -18, 103}, jr2[9] = {2, 0, 0, 0, 0, 2, 0, -2, 0}; Hold h2 = h; for (int i = 0; i < 50; i++) h2.learn(R2, jp2, jr2); float op2[3], orow2[9]; ok &= h2.place(L, op2, orow2);
        float dmax = 0; for (int k = 0; k < 3; k++) dmax = std::fmax(dmax, std::fabs(op2[k] - op[k])); for (int k = 0; k < 9; k++) dmax = std::fmax(dmax, std::fabs(orow2[k] - orow[k])); ok &= dmax < 1e-3f;
        // one bad reading (the hand's copy a frame behind a fast turn) moves it by a twelfth only
        Hold h3 = h; const float jbad[3] = {46, -17, 110}; h3.learn(R, jbad, jr); float op3[3], orow3[9]; ok &= h3.place(L, op3, orow3) && std::fabs(op3[2] - 98) < 1.01f && std::fabs(op3[2] - 98) > 0.5f;
        // no reading yet, a frame that cannot be made, bad numbers: nothing
        Hold e; ok &= !e.place(L, op, orow); Frame B; const float z3[3] = {0, 0, 0}; ok &= !makeFrame(wl, z3, sd, ff, B) && !makeFrame(wl, nL, nL, ff, B) && !B.ok;
        Hold nn; const float jnan[3] = {NAN, 0, 0}; nn.learn(R, jnan, jr); ok &= nn.n == 0; }
    return ok; }
}
