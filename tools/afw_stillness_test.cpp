#include "../mod/src/afw_stillness.h"
#include <cstdio>
struct Pose{float q[4]{0,0,0,1},p[3]{};};
int main(){afw_stillness::History<Pose> h;Pose g[2];int fail=0;auto test=[&](const char*n,bool v){printf("%s: %s\n",n,v?"PASS":"FAIL");fail+=!v;};
 for(int i=0;i<20;i++)h.update(1000000000,g,3,1);test("duplicate samples cannot warm stillness",!h.still);
 for(int i=1;i<=5;i++)h.update(1000000000+i*10000000,g,3,1);test("50 ms stationary history",h.still);
 h.reset();for(int i=0;i<=6;i++){g[0].p[0]=i*.0003f;h.update(2000000000+i*10000000,g,3,1);}test("3 cm/s qualifies",h.still);
 h.reset();for(int i=0;i<=6;i++){g[0].p[0]=i*.001f;h.update(3000000000LL+i*10000000,g,3,1);}test("10 cm/s rejects held shine",!h.still);
 h.reset();for(int i=0;i<=6;i++){float a=i*.2f*.0174532925f*.5f;g[1].q[1]=sinf(a);g[1].q[3]=cosf(a);h.update(4000000000LL+i*10000000,g,3,1);}test("20 deg/s rejects held shine",!h.still);
 test("recenter clears old reference",!h.update(4070000000LL,g,3,2));test("tracking loss clears history",!h.update(4080000000LL,g,1,2));
 for(int i=0;i<=6;i++)h.update(5000000000LL+i*10000000,g,3,2);test("tracking reacquires after new window",h.still);
 test("pause gap cannot count as still",!h.update(6000000000LL,g,3,2));return fail?1:0;}
