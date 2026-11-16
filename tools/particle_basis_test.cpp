// Camera-facing particles turning with the head: the particle system's camera space (native 0x74F1F0 copies
// camera+0x850) must keep the view's forward and position and lose only the roll.
#include "../mod/src/particle_basis.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
using namespace particle_basis;
static int failures;
static void check(bool ok, const char *what) { if (!ok) { std::printf("FAIL: %s\n", what); ++failures; } }
// the game's rows for a head at yaw / pitch / roll (degrees): forward, left, up; Z up
static void pose(float yaw, float pitch, float roll, float scale, float *m) {
    const float d = 0.01745329252f, cy = std::cos(yaw * d), sy = std::sin(yaw * d), cp = std::cos(pitch * d), sp = std::sin(pitch * d), cr = std::cos(roll * d), sr = std::sin(roll * d);
    const float F[3] = {cy * cp, sy * cp, sp}, L0[3] = {-sy, cy, 0}, U0[3] = {-cy * sp, -sy * sp, cp};
    for (int i = 0; i < 3; i++) { m[i] = F[i] * scale; m[4 + i] = (L0[i] * cr + U0[i] * sr) * scale; m[8 + i] = (U0[i] * cr - L0[i] * sr) * scale; }
    m[3] = m[7] = m[11] = 0; m[12] = 1234.5f; m[13] = -678.25f; m[14] = 91.0f; m[15] = 1;
}
int main() {
    {
        Heading heading;
        float reference[16]; pose(35, 0, 0, 100, reference);
        for (float pitch = -80; pitch <= 80; pitch += 5) for (float roll : {-60.f, 0.f, 60.f}) {
            float in[16], out[16]; pose(35, pitch, roll, 100, in);
            check(axial(in, out, heading), "axial rejected valid pose");
            for (int i = 0; i < 16; ++i) check(std::fabs(out[i] - reference[i]) < 0.001f, "axial basis follows pitch/roll");
            Swap swap; float saved[16]; std::memcpy(saved, in, 64);
            if (begin(in, swap, nullptr, &heading)) check(end(in, swap) && !std::memcmp(in, saved, 64), "axial swap must restore all rotation rows");
        }
        for (float pitch : {-90.f, 90.f}) {
            float in[16], out[16]; pose(100, pitch, 80, 100, in);
            check(axial(in, out, heading), "axial lost heading at pole");
            for (int i = 0; i < 12; ++i) check(std::fabs(out[i] - reference[i]) < 0.001f, "axial pole changed heading");
        }
        float in[16], out[16]; pose(35, 90, 20, 1, in); Heading fresh;
        check(!axial(in, out, fresh) && !std::memcmp(in, out, 64), "uninitialized polar heading must pass through");
        pose(35, 30, 0, 1, in); in[4] = NAN;
        check(!axial(in, out, heading), "axial accepted invalid basis");
    }
    float worstUp = 0, worstLen = 0, worstOrtho = 0; int n = 0;
    for (float yaw = -180; yaw < 180; yaw += 37) for (float pitch = -70; pitch <= 70; pitch += 17.5f) for (float roll = -85; roll <= 85; roll += 8.5f) for (float scale : {1.0f, 100.0f}) {
        float in[16], out[16], ref[16], deg = 0; pose(yaw, pitch, roll, scale, in); pose(yaw, pitch, 0, scale, ref);
        check(upright(in, out, &deg), "a valid camera was refused");
        for (int i = 0; i < 4; i++) check(out[i] == in[i] && out[12 + i] == in[12 + i], "forward or position changed");
        check(out[3] == in[3] && out[7] == in[7] && out[11] == in[11], "a w column changed");
        for (int i = 0; i < 3; i++) { worstUp = std::fmax(worstUp, std::fabs(out[4 + i] - ref[4 + i]) / scale); worstUp = std::fmax(worstUp, std::fabs(out[8 + i] - ref[8 + i]) / scale); }
        worstLen = std::fmax(worstLen, std::fabs(len3(out + 4) / scale - 1)); worstLen = std::fmax(worstLen, std::fabs(len3(out + 8) / scale - 1));
        worstOrtho = std::fmax(worstOrtho, std::fabs(dot3(out, out + 4)) / (scale * scale)); worstOrtho = std::fmax(worstOrtho, std::fabs(dot3(out + 4, out + 8)) / (scale * scale));
        check(std::fabs(deg - roll) < 0.05f, "the measured roll is not the head's roll");
        check(out[6] == 0 || std::fabs(out[6]) < 1e-4f * scale, "left is not level"); ++n;
    }
    check(worstUp < 2e-5f && worstLen < 2e-5f && worstOrtho < 2e-5f, "the upright basis is not the same view with zero roll");
    std::printf("upright basis: %d poses, worst difference from the roll-free view %.2g, length %.2g, orthogonality %.2g\n", n, worstUp, worstLen, worstOrtho);
    {   // negative control: the camera as the mod writes it today - the basis handed to the particles turns with the head
        float a[16], b[16]; pose(30, -10, 0, 1, a); pose(30, -10, 25, 1, b);
        check(std::fabs(a[4] - b[4]) + std::fabs(a[6] - b[6]) > 0.3f, "negative control: a rolled head should change the particles' right vector");
        float ua[16], ub[16]; upright(a, ua); upright(b, ub); float d = 0; for (int i = 0; i < 16; i++) d = std::fmax(d, std::fabs(ua[i] - ub[i]));
        check(d < 2e-6f, "with the repair the particles' basis still depends on the head's roll");
    }
    {   // looking straight up / down: as rendered there, a smooth blend in between, never a snap
        float in[16], out[16]; pose(10, 88, 40, 1, in); check(upright(in, out) && !std::memcmp(in, out, 64), "near vertical the basis must stay as rendered");
        float prev[16]; bool first = true; float step = 0;
        for (float pitch = 60; pitch <= 89.5f; pitch += 0.25f) { pose(10, pitch, 40, 1, in); upright(in, out);
            if (!first) for (int i = 4; i < 11; i++) step = std::fmax(step, std::fabs(out[i] - prev[i])); std::memcpy(prev, out, 64); first = false; }
        check(step < 0.05f, "the basis snapped while pitching toward vertical");
        pose(0, 20, 150, 1, in); check(upright(in, out) && std::fabs(out[6]) < 1e-5f && out[10] > 0, "an upside-down head must give the level basis, up pointing up");
    }
    {   // Both polar transition boundaries must remain continuous for large rolls too.
        float worst = 0;
        for (float roll : {-179.0f, -150.0f, -95.0f, 95.0f, 150.0f, 179.0f})
            for (float sign : {-1.0f, 1.0f}) {
                float prev[16]; bool first = true;
                for (float pitch = 74; pitch <= 89; pitch += 0.025f) {
                    float in[16], out[16]; pose(10, sign * pitch, roll, 1, in); upright(in, out);
                    if (!first) for (int i = 4; i < 11; ++i) worst = std::fmax(worst, std::fabs(out[i] - prev[i]));
                    std::memcpy(prev, out, sizeof(prev)); first = false;
                }
            }
        std::printf("large-roll polar transition max step %.6f\n", worst);
        check(worst < 0.025f, "large-roll basis snapped at the vertical-look transition");
    }
    {   // invalid input is passed through
        float in[16]{}, out[16]; check(!upright(in, out) && !std::memcmp(in, out, 64), "a zero matrix was accepted");
        pose(0, 0, 10, 1, in); in[5] = NAN; check(!upright(in, out), "a NaN basis was accepted");
    }
    {   // the substitution around the native call: restored exactly; a newer camera written meanwhile is kept
        float cam[16], orig[16]; pose(45, 5, 20, 100, cam); std::memcpy(orig, cam, 64); Swap s; float deg = 0;
        check(begin(cam, s, &deg) && std::fabs(deg - 20) < 0.05f && std::fabs(cam[6]) < 1e-3f && !std::memcmp(cam + 12, orig + 12, 16), "begin did not write the upright rows");
        check(end(cam, s) && !std::memcmp(cam, orig, 64), "end did not restore the camera bit for bit");
        check(!end(cam, s), "a second end touched the camera");
        begin(cam, s); float newer[16]; pose(50, 0, -15, 100, newer); std::memcpy(cam, newer, 64);
        check(!end(cam, s) && !std::memcmp(cam, newer, 64), "a camera written during the call was overwritten by the stale rows");
        pose(45, 5, 0, 100, cam); std::memcpy(orig, cam, 64);
        check(!begin(cam, s) && !s.active && !std::memcmp(cam, orig, 64), "a level camera must not be touched at all");
    }
    std::printf("particle basis: %d failures\n", failures); return failures ? 1 : 0;
}
