#include "fast_draw.h"
#include "draw_visual.h"
#include <cstdio>
#include <cmath>
#include <initializer_list>
static int fails = 0; static void check(bool ok, const char *what) { if (!ok) { fails++; std::printf("FAIL: %s\n", what); } }
int main() {
    using namespace fast_draw; const Cfg c; const float freeCm = 43.2f, dt = 1.0f / 30.0f;
    for(int missing : {0,1,2,6}) {
        bool drawing=true; int handoffs=0;
        for(int pass=0;pass<missing+4;++pass) {
            const bool ready=pass>=missing;
            if(drawing && ready) ++handoffs;
            drawing=draw_visual::pendingRelease(drawing,true,ready);
            check(drawing==!ready,"ordinary release waits for its hand pose, including duplicate jobs");
        }
        check(handoffs==1,"fast and ordinary draws release once, at the first usable grip");
    }
    check(!draw_visual::pendingRelease(true,false,false),"aborted draw cancels the pending handoff");
    check(!draw_visual::pendingRelease(false,true,false),"tracking loss alone cannot start a new draw");
    {   // his slow draw (373.5 -> 374.4 s: 60 cm in 0.9 s): never fast, the weight stays 0 on every tick - an ordinary draw is not touched
        Sys s; float out = 0, wMax = 0; s.step(true, false, 0, freeCm, dt, c);
        for (int i = 0; i < 27; i++) { out += 66.0f * dt; wMax = fmaxf(wMax, s.step(true, true, out, freeCm, dt, c)); check(!s.fast, "a slow draw is never taken as fast"); }
        check(wMax == 0.0f, "a slow draw: no turn on the rail at all");
    }
    {   // his fast draws (the blade free 95 - 170 ms after it starts out): 0 -> 6 -> 25 -> 47 cm at 30 ticks a second
        Sys s; s.step(true, false, 0, freeCm, dt, c);
        const float w1 = s.step(true, true, 6, freeCm, dt, c); check(s.fast, "the first tick out already has a speed (the hilt was followed while it was in)");
        const float w2 = s.step(true, true, 25, freeCm, dt, c), w3 = s.step(true, true, 47, freeCm, dt, c);
        check(w1 > 0.0f && w1 < 0.1f, "barely out: barely turned"); check(w2 > w1 && w3 > w2, "it turns further as it comes out");
        check(w2 - w1 <= dt / c.turnS + 1e-4f && w3 - w2 <= dt / c.turnS + 1e-4f, "never faster than the limit (no step)");
        check(w3 > 0.9f, "past where it comes free: turned to the grip"); check(s.peakCmS > 500.0f, "the peak speed is kept for the log");
    }
    {   // recognised late (a slow start, then a snatch): the weight is led in, not stepped to the blade's place
        Sys s; float out = 0; s.step(true, false, 0, freeCm, dt, c); for (int i = 0; i < 10; i++) { out += 2.0f; s.step(true, true, out, freeCm, dt, c); }
        check(!s.fast && s.w == 0.0f, "60 cm/s: ordinary so far"); const float w = s.step(true, true, out + 15.0f, freeCm, dt, c);
        check(s.fast && w > 0.0f && w <= dt / c.turnS + 1e-4f, "the snatch is fast, and its first tick moves the weight by the limit at most");
    }
    {   // a fast pull that stops half way: after 0.15 s it is an ordinary draw again and the blade goes back onto the scabbard's line, led
        Sys s; s.step(true, false, 0, freeCm, dt, c); s.step(true, true, 8, freeCm, dt, c); s.step(true, true, 24, freeCm, dt, c); const float wUp = s.w; check(s.fast && wUp > 0.2f, "fast");
        float prev = wUp; bool mono = true; for (int i = 0; i < 12; i++) { const float w = s.step(true, true, 24, freeCm, dt, c); if (w > prev + 1e-5f && i > 5) mono = false; prev = w; }
        check(!s.fast, "held still 0.4 s: no longer fast"); check(s.w == 0.0f && mono, "the turn is taken back out, without a step");
    }
    {   // a blade pushed back in fast is not a fast draw; letting go of the hilt clears everything; the setting 0 turns it all off
        Sys s; s.step(true, false, 0, freeCm, dt, c); float out = 0; for (int i = 0; i < 10; i++) { out += 3.0f; s.step(true, true, out, freeCm, dt, c); }
        s.step(true, true, out - 20.0f, freeCm, dt, c); check(!s.fast && s.w == 0.0f, "pushed back in at 6 m/s: not a fast draw");
        Sys t; t.step(true, false, 0, freeCm, dt, c); t.step(true, true, 8, freeCm, dt, c); t.step(true, true, 30, freeCm, dt, c); check(t.w > 0.0f, "fast");
        t.step(false, false, 30, freeCm, dt, c); check(!t.fast && t.w == 0.0f && !t.prevOk, "the hilt let go: cleared");
        Cfg off = c; off.fastCmS = 0; Sys o; o.step(true, false, 0, freeCm, dt, off); o.step(true, true, 8, freeCm, dt, off); check(o.step(true, true, 40, freeCm, dt, off) == 0.0f && !o.fast, "sword_fast_draw_cm_s 0: as before");
        Sys n; n.step(true, false, 0, freeCm, dt, c); check(n.step(true, true, NAN, freeCm, dt, c) == 0.0f && n.step(true, true, 9, freeCm, 0.0f, c) == 0.0f, "no number / no time: nothing");
    }
    {   // the turn about the fist: the held point does not move, a full turn gives the grip's rotation, no turn changes nothing
        const float R[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1}, t[3] = {10, 0, 50}, P[3] = {10, 0, 20};
        const float a = 1.5707963f, Rz[9] = {cosf(a), -sinf(a), 0, sinf(a), cosf(a), 0, 0, 0, 1}, Rx[9] = {1, 0, 0, 0, cosf(a), -sinf(a), 0, sinf(a), cosf(a)}, I[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
        float Ro[9], to[3]; pivotTurn(R, t, I, P, Ro, to); bool same = true; for (int i = 0; i < 9; i++) same &= Ro[i] == R[i]; for (int i = 0; i < 3; i++) same &= to[i] == t[i]; check(same, "weight 0: the rail pose exactly");
        pivotTurn(R, t, Rx, P, Ro, to); check(fabsf(to[0] - 10) < 1e-4f && fabsf(to[1] + 30) < 1e-3f && fabsf(to[2] - 20) < 1e-3f, "the joint swings round the held point (30 cm above it -> 30 cm beside it)");
        bool rot = true; for (int i = 0; i < 9; i++) rot &= fabsf(Ro[i] - Rx[i]) < 1e-6f; check(rot, "the rotation is the turn times the rail's");
        const float tp[3] = {10, 0, 20}; pivotTurn(Rz, tp, Rx, P, Ro, to); check(fabsf(to[0] - 10) < 1e-5f && fabsf(to[1]) < 1e-5f && fabsf(to[2] - 20) < 1e-5f, "a joint AT the held point stays there");
    }
    {
        // Both 1:1 and half-rate updates. Repeated render jobs for one XR
        // pose must not tighten the spring or advance the release twice.
        atk::Cfg cfg{};cfg.weight=2;cfg.sagDeg=3;cfg.twoHandFactor=.5f;
        for(int hz:{30,36,45,60,72,90,120})for(float support:{0.f,.5f,1.f}){
            draw_visual::Follow follow;
            const int64_t start=1000000000,period=1000000000/hz;
            draw_visual::Sample sample{start,1,2,3,4,5,{.3f,.5f,.1f},0};
            const float id[9]={1,0,0,0,1,0,0,0,1},rail[9]={0,-1,0,1,0,0,0,0,1};
            draw_visual::Handoff ease;ease.begin(start,rail,id);
            float prior=1;
            const atk::V3 target{1,0,0};
            for(int i=0;i<=hz;++i){
                sample.ns=start+i*period;
                sample.local.x+=.01f;
                const float t=ease.remaining(sample.ns);
                check(t<=prior && t>=0,"release turns one way");
                prior=t;
                const auto dir=follow.step(sample,i?atk::V3{0,1,0}:target,support,cfg);
                check(fabsf(atk::len(dir)-1)<1e-5f,"the weighted axis stays normalized");
                for(int job=0;job<4;++job) {
                    check(ease.remaining(sample.ns)==t,"repeated jobs cannot advance the release");
                    const auto same=follow.step(sample,target,support,cfg);
                    check(atk::len(atk::sub(same,dir))<1e-6f,"one spring update per tracked sample");
                }
                float rot[9],pos[3],grip[3]={sample.local.x,.5f,.1f};
                pivotTurn(id,grip,ease.offset,grip,rot,pos);
                check(pos[0]==grip[0]&&pos[1]==grip[1]&&pos[2]==grip[2],"the release follows the moving fist");
            }
            check(prior==0 && follow.spring.dir.y>.99f,"follow settles at every supported rate");
            const auto old=follow.spring.dir;
            sample.yaw=1.57079633f;
            const auto turned=follow.step(sample,{-1,0,0},support,cfg);
            check(fabsf(turned.y-old.x)<1e-5f&&fabsf(turned.x+old.y)<1e-5f,"actual turn transports the held direction");
            for(int step=0;step<8;++step){
                auto broken=sample;
                if(!step)++broken.rig;
                if(step==1)++broken.scene;
                if(step==2)++broken.epoch;
                if(step==3)++broken.origin;
                if(step==4)++broken.center;
                if(step==5)broken.ns-=1;
                if(step==6)broken.ns+=100000001;
                if(step==7)broken.local.x+=1;
                check(!broken.follows(sample),"new rig, space, loss or teleport must re-seed");
            }
            follow.clear();
            check(!follow.spring.have,"release leaves no old inertia");
        }
        // Recreate the reported jump-reset window, using continuous tracking
        // and a fast turn. A 40 cm world guard change includes the offset to
        // the grip, and can occur without a tracking reset.
        for(int ms:{46,47,62,78}){
            draw_visual::Follow follow;
            draw_visual::Sample sample{1000000000,1,2,3,4,5,{0,0,0},0};
            follow.step(sample,{1,0,0},0,cfg);
            sample.ns+=ms*1000000;sample.local.x=.41f;
            auto result=follow.step(sample,{0,1,0},0,cfg);
            check(follow.spring.lastLagDeg>1 && result.x>.05f,"no artificial reset on a continuous fast draw");
        }
        check(atk::selfTest(),"original attack and weight policy");
    }
    std::printf("fast_draw_test: %d failure(s)\n", fails); return fails ? 1 : 0;
}
