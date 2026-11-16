#include "../mod/src/movement_policy.h"
#include <cstdio>
#include <initializer_list>
using namespace movement_policy;
static int failures;
static void check(bool b, const char *s) { if (!b) { ++failures; printf("FAIL %s\n",s); } }
static bool close(float a,float b) { return std::fabs(wrap(a-b)) < .002f; }
int main() {
    for (float yaw : {-179.f,-90.f,0.f,37.f,179.f}) {
        Heading h;
        for (float pitch : {-70.f,-45.f,0.f,45.f,70.f}) {
            float y=yaw/degrees,p=pitch/degrees;
            check(h.update(std::cos(y)*std::cos(p),std::sin(y)*std::cos(p),std::sin(p),0,0), "valid projected forward");
            check(close(h.yaw,yaw), "pitch does not change ground heading");
            for (int i=0;i<8;++i) {
                float a=i*45.f/degrees,x=std::sin(a)*.73f,sy=std::cos(a)*.73f;
                float expected=intendedYaw(h.yaw,x,sy);
                rotate(x,sy,h.yaw-23.f);
                check(close(intendedYaw(23.f,x,sy),expected), "all eight directions map to correct world yaw");
                check(std::fabs(std::sqrt(x*x+sy*sy)-.73f)<.00001f,"rotation preserves analogue speed");
            }
        }
    }
    // Roll changes the up vector, never projected forward. Old fwd +/- up
    // incorrectly steered level-headed movement by atan(sin(roll)).
    Heading h; h.update(1,0,0,0,0);
    float oldYaw=std::atan2(-std::sin(20.f/degrees),1.f)*degrees;
    check(std::fabs(oldYaw)>18 && close(h.yaw,0),"20 degree roll regression");
    float x=0,y=-1; rotate(x,y,h.yaw);
    check(std::fabs(x)<.00001f && y==-1,"straight back stays straight with tilted head");
    h.update(0,0,-1,0,0); check(h.held && close(h.yaw,0),"looking straight down retains heading");
    h.update(0,0,-1,30,0); check(close(h.yaw,30),"snap turn while looking down applies once");
    h.update(0,0,-1,30,0); check(close(h.yaw,30),"second eye cannot double turn");
    h.update(.1f,.1f,-.99f,45,0); check(close(h.yaw,45),"smooth turn retained at singularity");
    h.update(.5f,.5f,-.7071f,45,0); check(!h.held && close(h.yaw,45),"normal downward look resumes live heading");
    h.update(0,0,1,45,0); check(h.held && close(h.yaw,45),"looking straight up also stable");
    check(!h.update(NAN,0,0,45,0) && close(h.yaw,45),"invalid tracking cannot poison heading");
    h.reset();h.update(0,0,-1,100,80);check(close(h.yaw,80),"load while looking down uses current world fallback");
    float bx=std::cos(h.yaw/degrees),by=std::sin(h.yaw/degrees);
    check(close(std::atan2(by,bx)*degrees,h.yaw),"body and locomotion share heading");
    printf("movement policy: %d failures\n",failures);return failures?1:0;
}
