// g++ -std=c++17 -I mod/src tools/sheath_own_hip_test.cpp && ./a.out
#include "sheath_own_hip.h"
#include <cstdio>
#include <initializer_list>
static int fails = 0;
static void c(bool ok, const char *what) { if (!ok) { fails++; printf("FAIL %s\n", what); } }
static bool near3(const float *a, const float *b, float e) { return fabsf(a[0] - b[0]) < e && fabsf(a[1] - b[1]) < e && fabsf(a[2] - b[2]) < e; }
int main() {
    const float D = 3.14159265f / 180.0f; using namespace sheath_own_hip;
    // The neutral stand: heading +x, left +y. Head at (0, 0, 170). Hips' middle 8 cm behind the head at 95 cm, the line straight left.
    // The scabbard's mouth 14 cm left / 6 cm forward of the hips' middle, 3 cm up; it points forward and 25 deg up.
    const float head[3] = {0, 0, 170}, F[3] = {1, 0, 0}; const float hm0[3] = {-8, 0, 95}, hl0[3] = {0, 30, 0};
    const float m0[3] = {-8 + 6, 14, 98}, a0[3] = {cosf(25 * D), 0, sinf(25 * D)};
    { Out o = place(head, F, hm0, hl0, 8.0f, m0, a0, 1.0f); c(o.ok && near3(o.mouth, m0, 0.01f) && near3(o.axis, a0, 0.001f) && fabsf(o.turnDeg) < 0.01f && o.movedCm < 0.01f, "Jin square under the head: the own-hip place IS Jin's scabbard"); }
    // The owner's fight: hips' middle 30 cm behind and 15 cm left of the view, turned 40 deg (left hip forward). The scabbard goes with the hips.
    for (int tdeg : {40, -40, 27, 51}) { const float th = tdeg * D, cs = cosf(th), sn = sinf(th); const float hm[3] = {-30, 15, 95};
        // the hips' line: left turned toward forward by th -> L*cos + F*sin = (sin, cos); a turn of -th about up (clockwise seen from above)
        const float hl[3] = {30 * sn, 30 * cs, 0}; auto rotm = [&](const float *v, float *r) { r[0] = v[0] * cs + v[1] * sn; r[1] = -v[0] * sn + v[1] * cs; r[2] = v[2]; };
        const float d0[3] = {m0[0] - hm0[0], m0[1] - hm0[1], m0[2] - hm0[2]}; float d[3], ax[3]; rotm(d0, d); rotm(a0, ax); const float m[3] = {hm[0] + d[0], hm[1] + d[1], hm[2] + d[2]};
        Out o = place(head, F, hm, hl, 8.0f, m, ax, 1.0f);
        c(o.ok && near3(o.mouth, m0, 0.02f) && near3(o.axis, a0, 0.002f), "hips behind, to the left and turned: the own-hip place is where the scabbard hangs on a square body under the head");
        c(fabsf(o.turnDeg - tdeg) < 0.05f && o.movedCm > 10.0f, "the turn and the move are reported"); }
    {   // the heading turned 90 deg (facing +y): the same answer in that frame, and the head's own position moves the place with it
        const float F2[3] = {0, 2, 0}, head2[3] = {100, 50, 170}; const float hm[3] = {100, 50 - 8, 95}, hl[3] = {-30, 0, 0};   // left of +y is -x
        const float m[3] = {100 - 14, 50 - 8 + 6, 98}, ax[3] = {0, cosf(25 * D), sinf(25 * D)};
        Out o = place(head2, F2, hm, hl, 8.0f, m, ax, 1.0f); c(o.ok && near3(o.mouth, m, 0.02f) && near3(o.axis, ax, 0.002f), "another heading, another place in the world: still Jin's scabbard when he is square under the head"); }
    {   // units: 2 world units per cm
        const float head2[3] = {0, 0, 340}, hm[3] = {-60, 30, 190}, hl[3] = {0, 60, 0}, m[3] = {-48, 58, 196}; Out o = place(head2, F, hm, hl, 16.0f, m, a0, 2.0f);
        const float want[3] = {-4, 28, 196}; c(o.ok && near3(o.mouth, want, 0.02f) && fabsf(o.movedCm - sqrtf(22.0f * 22.0f + 15.0f * 15.0f)) < 0.05f, "world units other than cm"); }
    { const float z[3] = {0, 0, 0}; Out o = place(head, z, hm0, hl0, 8.0f, m0, a0, 1.0f); c(!o.ok, "no heading: not used"); Out p = place(head, F, hm0, z, 8.0f, m0, a0, 1.0f); c(!p.ok, "no hips' line: not used");
      const float far[3] = {-400, 0, 95}; Out q = place(head, F, far, hl0, 8.0f, m0, a0, 1.0f); const float mfar[3] = {-394, 14, 98}; Out q2 = place(head, F, far, hl0, 8.0f, mfar, a0, 1.0f); c(!q2.ok, "the body 4 m from the head (a scene, not play): not used"); (void)q; }
    printf(fails ? "sheath_own_hip_test: %d FAILED\n" : "sheath_own_hip_test: all passed\n", fails); return fails ? 1 : 0;
}
