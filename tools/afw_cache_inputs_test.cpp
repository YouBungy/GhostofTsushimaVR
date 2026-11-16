#include "../mod/src/afw_cache_inputs.h"
#include <cstdio>
struct Pose { float q[4]{0,0,0,1},p[3]{}; };
struct Cam { Pose pose; float fov[4]{-1,1,1,-1},nearM=.1f; unsigned dW=1024,dH=1024; bool moveBit=false,heroBit=false; };
static afw_cache::Inputs key(const Cam &c,int resolve=3,int grid=2,float grip=0) {
    afw_cache::Inputs k; unsigned long long fence=77; k.add(fence);k.camera(c);k.add(resolve);k.add(grid);k.add(grip);return k;
}
int main() {
    Cam c; auto a=key(c); int failures=0;
    auto test=[&](const char *name,bool ok){printf("%s: %s\n",name,ok?"PASS":"FAIL");failures+=!ok;};
    test("identical source can reuse",a.same(key(c)));
    c.fov[0]-=.1f;test("same fence changed projection invalidates",!a.same(key(c)));c=Cam{};
    c.pose.p[0]=.05f;test("same fence rebased camera invalidates",!a.same(key(c)));c=Cam{};
    c.heroBit=true;test("mask availability invalidates",!a.same(key(c)));c=Cam{};
    test("resolve change invalidates",!a.same(key(c,1)));
    test("grid change invalidates",!a.same(key(c,3,4)));
    test("grip change invalidates",!a.same(key(c,3,2,.1f)));
    afw_cache::Inputs full; char tooBig[2049]{};full.add(tooBig);
    test("overflow cannot reuse",!full.same(full));
    return failures?1:0;
}
