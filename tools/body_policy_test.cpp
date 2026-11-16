#include "../mod/src/body_policy.h"
#include <cstdio>
int main() {
    int bad = 0;
    auto check = [&](bool pass, const char *label) { if (!pass) { ++bad; std::printf("FAIL %s\n",label); } };
    body_policy::DeltaClock clock;
    check(clock.step(0,90000)==0,"clock initializes at zero");
    float sum=0;
    for(int i=1;i<=90;i++) {
        const float dt=clock.step(i*1000,90000); sum+=dt;
        check(std::abs(dt-1.0f/90)<1e-7f,"every 90 Hz pose gets its own elapsed time");
        check(clock.step(i*1000,90000)==0,"duplicate time does not integrate twice");
    }
    check(std::abs(sum-1)<1e-5f,"clock preserves elapsed second");
    check(clock.step(89999,90000)==0 && clock.step(91000,90000)>0,"backwards observation cannot rewind history");
    check(clock.step(900000,90000)==.1f,"resume interval stays bounded");
    check(clock.step(910000,0)==0,"invalid clock does not advance");
    body_policy::UnderFollow f;
    f.step(12, 5, false, true, .03f, 0);
    // Keep a constant headset residual through travel-direction changes. Test
    // both fresh and reused animation poses, and world/model round trips.
    for (int yaw = -180; yaw <= 180; yaw += 5) {
        const float a = yaw * .01745329252f, c = std::cos(a), s = std::sin(a);
        float n[16]{c,s,0,0,-s,c,0,0,0,0,1,0,1000,2000,0,1}, o[2];
        f.step(12,5,false,true,.016f,.5f); f.model(n,60,o);
        check(std::hypot(o[0]*c-o[1]*s-12,o[0]*s+o[1]*c-5)<.0001f,"world offset survives node rotation");
        f.step(200,200,true,false,.016f,.04f); f.model(n,60,o);
        check(std::hypot(o[0]*c-o[1]*s-12,o[0]*s+o[1]*c-5)<.0001f,"held/reused pose preserves offset");
    }
    for (int i=0;i<200;++i) { f.step(12,5,false,true,.01f,i%2?.04f:.5f); check(std::hypot(f.filtered[0]-12,f.filtered[1]-5)<.0001f,"start/stop smoothing cannot move a constant target"); }
    f.step(20,5,false,true,0,.15f); check(f.filtered[0]==12,"zero elapsed time does not advance filter");
    check(body_policy::blend(0,.15f)==0 && body_policy::blend(-1,.15f)==0,"duplicate or invalid time cannot snap torso weight");
    float weight=0; for(int i=0;i<15;++i) weight+=(1-weight)*body_policy::blend(.01f,.15f);
    check(weight>.63f && weight<.64f,"frame-rate independent torso transition");
    std::printf("body policy: %d failures\n",bad); return bad?1:0;
}
