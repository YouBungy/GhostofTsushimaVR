// The torso's bend at the hips from the headset (spine_follow.h).
#include "../mod/src/spine_follow.h"
#include "../mod/src/headwear_pose.h"
#include <cstdio>
#include <initializer_list>
#include <cstring>
static int fails = 0;
static void chk(bool v, const char *w) { if (!v) { std::printf("FAIL: %s\n", w); fails++; } }
// a small skeleton, model space, +X forward, +Y left, +Z up (cm): 0 root, 1 pelvis, 2 spine1, 3 spine2, 4 chest, 5 neck, 6 head,
// 7/8 clavicles, 9/10 shoulders, 11/12 thighs, 13/14 knees, 15/16 feet
static const int16_t par[17] = {-1, 0, 1, 2, 3, 4, 5, 4, 4, 7, 8, 1, 1, 11, 12, 13, 14};
static const float pos0[17][3] = {{0, 0, 0}, {0, 0, 100}, {0, 0, 110}, {0, 0, 125}, {0, 0, 140}, {0, 0, 155}, {0, 0, 165}, {0, 6, 150}, {0, -6, 150}, {0, 18, 150}, {0, -18, 150},
                                  {0, 10, 95}, {0, -10, 95}, {0, 10, 50}, {0, -10, 50}, {0, 10, 5}, {0, -10, 5}};
static void make(float *pose) { for (int j = 0; j < 17; j++) { float *m = pose + j * 16; std::memset(m, 0, 64); m[0] = m[5] = m[10] = m[15] = 1; m[12] = pos0[j][0]; m[13] = pos0[j][1]; m[14] = pos0[j][2]; } }
static float dist(const float *pose, int a, int b) { const float *p = pose + a * 16 + 12, *q = pose + b * 16 + 12; return std::sqrt((p[0] - q[0]) * (p[0] - q[0]) + (p[1] - q[1]) * (p[1] - q[1]) + (p[2] - q[2]) * (p[2] - q[2])); }
int main() {
    using namespace spine_follow; const float D = 0.01745329252f;
    {
        // A collapse point can be chosen on the right arm (552 on the owner's
        // adult rig). Keeping that point steady shifts the real neck sideways.
        const uint16_t hidden[]={6};
        const int neck=headwear_pose::anchor(par,17,6,hidden,1);
        chk(neck==5,"spine anchor is a head ancestor, not the collapse shoulder");
        Chain c;chk(findChain(par,17,4,11,12,c),"anchor regression chain");
        const float pivot[3]={0,0,95};uint8_t scratch[17];
        unsigned oldFailures=0;
        for(float yaw:{0.f,1.5707963f,-1.5707963f})for(float reach:{0.f,20.f,-10.f}){
            float correct[17*16],old[17*16];make(correct);
            correct[10*16+12]+=reach;correct[10*16+13]-=reach;
            std::memcpy(old,correct,sizeof old);
            chk(apply(correct,par,17,c,pivot,25*D,yaw,neck,scratch),"anatomical bend applied");
            chk(apply(old,par,17,c,pivot,25*D,yaw,10,scratch),"old shoulder-anchor negative control applied");
            const float error=std::hypot(old[5*16+12],old[5*16+13]);oldFailures+=error>.1f;
            chk(std::hypot(correct[5*16+12],correct[5*16+13])<.001f,"neck remains centred independently of right-arm placement");
            for(int j=0;j<17;++j){
                chk(correct[j*16+14]==old[j*16+14],"anchor correction preserves the bend's vertical motion");
                for(int k=0;k<12;++k)chk(correct[j*16+k]==old[j*16+k],"anchor correction preserves rotations and scales");
            }
        }
        chk(oldFailures>=6,"former arm anchor reproduces lateral/forward neck displacement");
    }
    {   // the chain: spine1, spine2, chest - never the pelvis
        Chain c; chk(findChain(par, 17, 4, 11, 12, c) && c.n == 3 && c.joint[0] == 2 && c.joint[1] == 3 && c.joint[2] == 4, "chain = spine1, spine2, chest");
        Chain bad; chk(!findChain(par, 17, 1, 11, 12, bad) && !findChain(par, 17, -1, 11, 12, bad) && !findChain(par, 17, 4, 99, 12, bad), "the pelvis as 'chest', or a missing joint: no chain");
    }
    {   // a 30 degree bow forward: the legs keep their shape, bones keep their lengths, the neck stays under the headset, the hips end up behind it
        float pose[17 * 16], ref[17 * 16]; make(pose); make(ref); Chain c; findChain(par, 17, 4, 11, 12, c); uint8_t sc[17];
        const float pivot[3] = {0, 0, 95};
        chk(apply(pose, par, 17, c, pivot, 30 * D, 0.0f, 5, sc), "applied");
        chk(std::fabs(pose[5 * 16 + 12] - ref[5 * 16 + 12]) < 1e-3f && std::fabs(pose[5 * 16 + 13] - ref[5 * 16 + 13]) < 1e-3f, "the neck is horizontally where it was (under the headset)");
        chk(pose[5 * 16 + 14] < ref[5 * 16 + 14] - 4.0f, "the neck came down");
        chk(pose[1 * 16 + 12] < -20.0f && pose[11 * 16 + 12] < -20.0f && std::fabs(pose[1 * 16 + 12] - pose[15 * 16 + 12]) < 1e-3f, "the pelvis and the legs are behind the head now, moved as one piece");
        bool legs = true; for (int j : {1, 11, 12, 13, 14, 15, 16}) { legs &= std::fabs(pose[j * 16 + 14] - ref[j * 16 + 14]) < 1e-3f && std::fabs(pose[j * 16] - 1.0f) < 1e-5f; } chk(legs, "the pelvis and legs are not turned or lifted");
        bool len = true; for (int j = 1; j < 17; j++) len &= std::fabs(dist(pose, j, par[j]) - dist(ref, j, par[j])) < 0.6f; chk(len, "every bone keeps its length (the lowest spine joint turns about the hip centre: within 0.6 cm)");
        const float *up = pose + 4 * 16 + 8; chk(std::fabs(std::atan2(up[0], up[2]) - 30 * D) < 1e-3f, "the chest's up axis is tipped the full 30 degrees forward");
        const float *u1 = pose + 2 * 16 + 8; chk(std::fabs(std::atan2(u1[0], u1[2]) - 15 * D) < 1e-3f, "half of it at the lowest spine joint - centred at the hips");
        const float *sl = pose + 9 * 16 + 12, *sr = pose + 10 * 16 + 12; chk(std::fabs(sl[0] - sr[0]) < 1e-3f && std::fabs(sl[2] - sr[2]) < 1e-3f && sl[0] > pose[2 * 16 + 12], "the shoulders went forward and down together");
        bool ortho = true; for (int j = 0; j < 17; j++) { const float *m = pose + j * 16; for (int r = 0; r < 3; r++) ortho &= std::fabs(m[4 * r] * m[4 * r] + m[4 * r + 1] * m[4 * r + 1] + m[4 * r + 2] * m[4 * r + 2] - 1.0f) < 1e-4f; } chk(ortho, "every joint's axes stay unit length");
    }
    {   // toward where the head faces: 90 degrees left = a side bend to the left
        float pose[17 * 16]; make(pose); Chain c; findChain(par, 17, 4, 11, 12, c); uint8_t sc[17]; const float pivot[3] = {0, 0, 95};
        apply(pose, par, 17, c, pivot, 20 * D, 90 * D, 5, sc); chk(pose[1 * 16 + 13] < -10.0f && std::fabs(pose[1 * 16 + 12]) < 1e-3f, "a bow to the left: the hips go right");
        float same[17 * 16], ref[17 * 16]; make(same); make(ref); chk(!apply(same, par, 17, c, pivot, 0.0f, 0.0f, 5, sc) && !std::memcmp(same, ref, sizeof ref), "no angle: the pose is untouched");
        Chain none; chk(!apply(same, par, 17, none, pivot, 0.5f, 0.0f, 5, sc) && !apply(same, par, 17, c, pivot, NAN, 0.0f, 5, sc) && !std::memcmp(same, ref, sizeof ref), "no chain / a bad angle: untouched");
    }
    // ---- the estimate. A head: eyes at (x, up, z) m, pitched down by pitchDeg, facing yawDeg to the left of -z (OpenXR) ----
    auto head = [](float eyeX, float eyeUp, float eyeZ, float pitchDeg, float yawDeg) { Head h; const float D2 = 0.01745329252f * 0.5f;
        const float cy = std::cos(yawDeg * D2), sy = std::sin(yawDeg * D2), cp = std::cos(-pitchDeg * D2), sp = std::sin(-pitchDeg * D2);   // q = yaw(y) * pitch(x)
        h.q[0] = cy * sp; h.q[1] = sy * cp; h.q[2] = -sy * sp; h.q[3] = cy * cp; h.p[0] = eyeX; h.p[1] = eyeUp; h.p[2] = eyeZ; return h; };
    // a person: hips at (hx, 1.00 m, hz), spine 62 cm to the neck pivot, bent by `bend` toward the heading yawDeg, head pitched pitchDeg, eyes 13 up / 8 fwd of the neck
    auto person = [&](float hipFwdCm, float hipsUpCm, float bendDeg, float pitchDeg, float yawDeg) { const float D1 = 0.01745329252f, L = 62.0f;
        const float fx = -std::sin(yawDeg * D1), fz = -std::cos(yawDeg * D1);   // the heading in (x, z)
        const float along = hipFwdCm + L * std::sin(bendDeg * D1), up = hipsUpCm + L * std::cos(bendDeg * D1);
        const float nk[3] = {fx * along, up, fz * along};
        Head h = head(0, 0, 0, pitchDeg, yawDeg); const float off[3] = {0.0f, 13.0f, -8.0f}; float o[3]; rotate(h.q, off, o);
        h.p[0] = (nk[0] + o[0]) * 0.01f; h.p[1] = (nk[1] + o[1]) * 0.01f; h.p[2] = (nk[2] + o[2]) * 0.01f; return h; };
    auto run = [&](State &s, const Head &h, int frames, float rel = 0.0f, bool allowed = true) { float a = 0; for (int i = 0; i < frames; i++) a = step(s, h, rel, 62.0f, allowed, 0.0125f); return a; };
    auto ramp = [&](State &s, float bend0, float bend1, float pitch0, float pitch1, float hipBack, int frames, float yawDeg = 0.0f, float rel = 0.0f) { float a = 0;
        for (int i = 1; i <= frames; i++) { const float t = (float)i / frames; a = step(s, person(-hipBack * t, 100.0f, bend0 + (bend1 - bend0) * t, pitch0 + (pitch1 - pitch0) * t, yawDeg), rel, 62.0f, true, 0.0125f); } return a; };
    {   // a real neck is not one pivot: with the eyes turning about a point 16 cm under them (or only 9), looking 50 degrees down still bends (almost) nothing
        for (float down : {16.0f, 9.0f}) { State s; auto eyes = [&](float pitch) { Head h = head(0, 0, 0, pitch, 0); const float off[3] = {0.0f, down, -8.0f}; float o[3]; rotate(h.q, off, o); h.p[0] = o[0] * 0.01f; h.p[1] = (162.0f + o[1]) * 0.01f; h.p[2] = o[2] * 0.01f; return h; };
            run(s, eyes(0), 80); float worst = 0; for (int i = 1; i <= 40; i++) worst = std::fmax(worst, step(s, eyes(50.0f * i / 40), 0, 62.0f, true, 0.0125f)); worst = std::fmax(worst, run(s, eyes(50), 160));
            for (int i = 1; i <= 40; i++) worst = std::fmax(worst, step(s, eyes(50.0f - 50.0f * i / 40), 0, 62.0f, true, 0.0125f)); worst = std::fmax(worst, run(s, eyes(0), 80));
            chk(worst / D < 2.0f, down > 10 ? "looking down with a low neck pivot (16 cm): under 2 degrees" : "looking down with a high neck pivot (9 cm): under 2 degrees"); }
    }
    {   // the head helper itself: forward is -z, pitch 30 down looks down, yaw 90 faces -x (left)
        const float f0[3] = {0, 0, -1}; float f[3]; rotate(head(0, 0, 0, 30, 0).q, f0, f); chk(std::fabs(f[1] + 0.5f) < 1e-4f && f[2] < -0.8f, "test head: pitched 30 down");
        rotate(head(0, 0, 0, 0, 90).q, f0, f); chk(std::fabs(f[0] + 1.0f) < 1e-4f, "test head: yaw 90 faces left (-x)");
    }
    {   // standing upright, then NODDING and looking at your feet: the neck pivot does not move -> nothing bends (the playbook's warning)
        State s; chk(run(s, person(0, 100, 0, 0, 0), 80) == 0.0f, "standing upright: no bend");
        chk(run(s, person(0, 100, 0, 45, 0), 160) == 0.0f, "looking 45 degrees down without bending: no bend (the eyes came down 7 cm, the neck did not)");
        chk(run(s, person(0, 100, 0, 80, 0), 160) == 0.0f && run(s, person(0, 100, 0, -40, 0), 80) == 0.0f, "looking at your feet / at the sky: no bend");
    }
    {   // a 30 degree bow in 0.6 s looking where you bow (hips go 12 cm back): read as 30 within 3 degrees, held while you hold it, gone when you rise
        State s; run(s, person(0, 100, 0, 0, 0), 80); ramp(s, 0, 30, 0, 35, 12, 48); float a = run(s, person(-12, 100, 30, 35, 0), 40);
        chk(std::fabs(a / D - 30.0f) < 3.0f && s.bend[0] > 0 && std::fabs(s.bend[1]) < 0.02f, "a 30 degree bow is read as about 30 degrees, forward");
        a = run(s, person(-12, 100, 30, 35, 0), 80 * 20); chk(std::fabs(a / D - 30.0f) < 3.0f, "held for 20 s: still 30 (the head's pitch holds it)");
        chk(std::fabs(s.standCm - 162.0f) < 0.5f, "the standing height is not relearned while bent");
        ramp(s, 30, 0, 35, 0, -12, 48); a = run(s, person(0, 100, 0, 0, 0), 60); chk(a == 0.0f, "upright again: no bend left");
    }
    {   // a bow while watching the opponent (head level): the neck's forward travel is the evidence - most of the angle, never more than the drop allows
        State s; run(s, person(0, 100, 0, 0, 0), 80); const float a = ramp(s, 0, 30, 0, 0, 10, 40);
        chk(a / D > 15.0f && a / D < 31.0f, "a level-headed 30 degree bow: 15 to 30 degrees");
    }
    {   // a lean to the left (a dodge): 20 degrees sideways, head level -> a bend to the LEFT; and with the body turned 90 degrees from the head, in the body's frame
        State s; run(s, person(0, 100, 0, 0, 0), 80); float a = 0; for (int i = 1; i <= 32; i++) { const float t = i / 32.0f; Head h = person(0, 100, 0, 0, 0); const float L = 62.0f, b = 30.0f * D * t;
            h.p[0] += -L * std::sin(b) * 0.01f; h.p[1] += (L * std::cos(b) - L) * 0.01f; for (int k = 0; k < (i == 32 ? 40 : 1); k++) a = step(s, h, 0.0f, 62.0f, true, 0.0125f); }
        chk(a / D > 20.0f && s.bend[1] > 0.35f && std::fabs(s.bend[0]) < 0.05f, "a lean to the left bends the torso to the left");
        {   // found in the game (simulator, 2026-11-13): a held lean must stay, and looking down while leaning must not turn it into a forward bow
            Head h = person(0, 100, 0, 0, 0); const float L = 62.0f, b = 30.0f * D; h.p[0] += -L * std::sin(b) * 0.01f; h.p[1] += (L * std::cos(b) - L) * 0.01f;
            const float a0 = a; float a4 = 0; for (int k = 0; k < 80 * 4; k++) a4 = step(s, h, 0.0f, 62.0f, true, 0.0125f); chk(a4 > 0.8f * a0, "a lean held for 4 s keeps at least 80 % of its angle");
            Head hd = person(0, 100, 0, 45, 0); hd.p[0] += -L * std::sin(b) * 0.01f; hd.p[1] += (L * std::cos(b) - L) * 0.01f; for (int k = 0; k < 80; k++) step(s, hd, 0.0f, 62.0f, true, 0.0125f);
            chk(s.bend[1] > 0.3f && std::fabs(s.bend[0]) < 0.2f, "leaning left and looking 45 degrees down: still a lean to the left, not a forward bow"); }
        State t; run(t, person(0, 100, 0, 0, 0), 80, 90 * D); ramp(t, 0, 30, 0, 35, 12, 48, 0.0f, 90 * D); run(t, person(-12, 100, 30, 35, 0), 40, 90 * D); chk(t.bend[1] > 0.3f && std::fabs(t.bend[0]) < 0.05f, "head facing 90 degrees left of the body: the bow goes to the body's left");
        State u; run(u, person(0, 100, 0, 0, 70), 80); ramp(u, 0, 30, 0, 35, 12, 48, 70.0f); run(u, person(-12, 100, 30, 35, 70), 40); chk(u.bend[0] / D > 25.0f && std::fabs(u.bend[1]) < 0.03f, "the room heading does not matter (a bow facing 70 degrees in the room is still forward)");
    }
    {   // not a bend: a crouch straight down with a level head; the limits
        State s; run(s, person(0, 100, 0, 0, 0), 80); float a = 0; for (int i = 1; i <= 40; i++) a = step(s, person(0, 100 - 40.0f * i / 40, 0, 0, 0), 0.0f, 62.0f, true, 0.0125f);
        chk(a == 0.0f, "a crouch straight down with a level head bends nothing");
        a = run(s, person(0, 60, 0, 25, 0), 40); chk(a / D > 5.0f && a / D < 25.5f, "crouched and looking 25 degrees down: at most the head's own pitch");
        State v; run(v, person(0, 100, 0, 0, 0), 80); ramp(v, 0, 85, 0, 85, 10, 80); chk(run(v, person(-10, 100, 85, 85, 0), 40) / D <= 60.01f, "never past 60 degrees forward");
        State w; run(w, person(0, 100, 0, 0, 0), 80); ramp(w, 0, -40, 0, 0, -10, 60); run(w, person(10, 100, -40, 0, 0), 40); chk(w.bend[0] / D >= -10.01f && w.bend[0] / D < -5.0f, "leaning back with a level head: a backward bend, at most 10 degrees");
        // found in the owner's headset log (2026-11-13): looking UP fast moved his neck 6 cm back and 2.6 cm down and the torso bent 5-7 degrees backwards
        State up; run(up, person(0, 100, 0, 0, 0), 80); float worstBack = 0; for (int i = 1; i <= 24; i++) { Head h = person(-6.0f * i / 24, 100 - 2.6f * i / 24, 0, -35.0f * i / 24, 0); step(up, h, 0.0f, 62.0f, true, 0.0125f); worstBack = std::fmin(worstBack, up.bend[0]); }
        for (int i = 0; i < 80; i++) { step(up, person(-6, 97.4f, 0, -35, 0), 0.0f, 62.0f, true, 0.0125f); worstBack = std::fmin(worstBack, up.bend[0]); }
        chk(worstBack / D > -1.5f, "looking up 35 degrees with the neck going 6 cm back and 2.6 cm down: no backward bend (under 1.5 degrees)");
    }
    {   // sitting down is learned (nothing bent), standing up is followed at once; the game owns the body: nothing; smooth; bad numbers
        State s; run(s, person(0, 100, 0, 0, 0), 80); run(s, person(0, 55, 0, 0, 0), 80 * 15); chk(std::fabs(s.standCm - 117.0f) < 0.5f, "15 s seated with a level head: the seated height is the standing height now");
        chk(run(s, person(0, 55, 0, 40, 0), 80) == 0.0f, "seated and looking down: no bend");
        {   // sitting down moves the head forward too (20 cm here): no lasting bend, and the seated height is learned all the same
            State z; run(z, person(0, 100, 0, 0, 0), 80); for (int i = 1; i <= 80; i++) step(z, person(20.0f * i / 80, 100 - 45.0f * i / 80, 0, 0, 0), 0.0f, 62.0f, true, 0.0125f);
            const float a = run(z, person(20, 55, 0, 0, 0), 80 * 20); chk(a == 0.0f && std::fabs(z.standCm - 117.0f) < 0.5f, "sat down 20 cm further forward: 20 s later no bend, seated height learned"); }
        {   // a step is not a lean: 30 cm forward ending 2 cm lower (a relaxed stance) - whatever lean that reads as is gone 8 s later
            State z; run(z, person(0, 100, 0, 0, 0), 80); for (int i = 1; i <= 40; i++) step(z, person(30.0f * i / 40, 100 - 2.0f * i / 40, 0, 0, 0), 0.0f, 62.0f, true, 0.0125f);
            const float a1 = run(z, person(30, 98, 0, 0, 0), 80), a8 = run(z, person(30, 98, 0, 0, 0), 80 * 7); chk(a1 / D < 13.0f && a8 / D < 1.0f, "a 30 cm step ending 2 cm lower: under 13 degrees for a moment, gone after 8 s"); }
        {   // a duck under a blow: 30 cm down and 25 cm to the side stays a lean (not taken for sitting down)
            State z; run(z, person(0, 100, 0, 0, 0), 80); Head h = person(0, 70, 0, 0, 0); h.p[0] -= 0.25f; for (int i = 0; i < 80; i++) step(z, h, 0.0f, 62.0f, true, 0.0125f);
            chk(z.bend[1] > 0.5f, "ducking 30 cm down and 25 cm to the left: a lean to the left"); }
        run(s, person(0, 100, 0, 0, 0), 80 * 2); chk(s.standCm > 160.0f, "standing up: followed within 2 s");
        State r; run(r, person(0, 100, 0, 0, 0), 80, 0, false); float a = 0; for (int i = 1; i <= 48; i++) { const float t = i / 48.0f; a = step(r, person(-12 * t, 100, 30 * t, 35 * t, 0), 0.0f, 62.0f, false, 0.0125f); } chk(a == 0.0f, "the game owns the body: no bend");
        State q; run(q, person(0, 100, 0, 0, 0), 80); float last = 0, worst = 0; for (int i = 0; i < 60; i++) { const float b = step(q, person(-12, 100, 30, 35, 0), 0.0f, 62.0f, true, 0.0125f); worst = std::fmax(worst, std::fabs(b - last)); last = b; } chk(worst < 5.0f * D, "a bend that appears at once still comes in smoothly (under 5 degrees a frame)");
        State bad; Head hb = person(0, 100, 0, 0, 0); hb.p[1] = NAN; chk(step(bad, hb, 0, 62, true, 0.0125f) == 0.0f && !bad.have, "a bad position changes nothing");
        hb = person(0, 100, 0, 0, 0); hb.q[0] = hb.q[1] = hb.q[2] = hb.q[3] = 0; chk(step(bad, hb, 0, 62, true, 0.0125f) == 0.0f && !bad.have, "a zero quaternion changes nothing");
        State st; run(st, person(0, 100, 0, 0, 0), 80); run(st, person(-12, 100, 30, 88, 0), 40); const float yawKept = st.yaw; run(st, person(-12, 100, 30, 89.5f, 140), 4); chk(std::fabs(st.yaw - yawKept) < 0.02f, "looking straight down: the last heading is kept");
    }
    std::printf("spine_follow_test: %s\n", fails ? "FAIL" : "PASS"); return fails ? 1 : 0;
}
