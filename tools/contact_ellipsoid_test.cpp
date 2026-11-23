#include "../mod/src/contact_ellipsoid.h"
#include <cstdio>
#include <cstdlib>
using namespace contact_ellipsoid;
static void check(bool yes,const char *why){if(!yes){std::fprintf(stderr,"FAIL: %s\n",why);std::exit(1);}}
static float random(){static uint32_t state=85371;state=state*1664525+1013904223;return float(state>>8)/16777216.f;}
int main(){
    Ellipsoid e;const V axes[]={{2,0,0},{0,1,0},{0,0,.5}};
    check(e.prepare({},axes),"prepare");V p,n;double d;
    check(e.closest({3,0,0},p,n,d)&&length(sub(p,{2,0,0}))<1e-5&&std::fabs(d-1)<1e-5,"axis exterior");
    check(e.closest({},p,n,d)&&std::fabs(d+.5)<1e-5&&std::fabs(p.z-.5)<1e-5,"center nearest short axis");
    check(e.closest({.1f,0,0},p,n,d)&&d<0&&p.z>.49f,"inside off-center pole solution");
    check(e.closest({1.9f,0,0},p,n,d)&&std::fabs(p.x-2)<1e-5&&std::fabs(d+.1)<1e-5,"inside major-axis endpoint");
    const V skew[]={{2,.2f,.3f},{.4f,1,.1f},{.1f,.3f,.6f}};
    check(e.prepare({},skew),"skew affine volume");
    // Check support-plane optimality against independent sampled surface points.
    for(unsigned run=0;run<120;++run){const V test{random()*8-4,random()*8-4,random()*8-4};
        check(e.closest(test,p,n,d),"closest converges");
        for(unsigned s=0;s<200;++s){V u{random()*2-1,random()*2-1,random()*2-1};if(!normal(u,u))continue;
            const V surface=add(add(mul(skew[0],u.x),mul(skew[1],u.y)),mul(skew[2],u.z));
            check(dot(sub(surface,p),n)<2e-5,"reported plane supports full transformed ellipsoid");
            check(length(sub(surface,test))+2e-5>=std::fabs(d),"nearest is no worse than independently sampled surface");
        }
    }
    const V round[]={{1,0,0},{0,1,0},{0,0,1}};check(e.prepare({},round),"sphere equivalence setup");
    for(unsigned i=0;i<3000;++i){const V a{random()*6-3,random()*6-3,random()*6-3},b{random()*6-3,random()*6-3,random()*6-3};
        Touch actual,control;const auto x=e.sweep(a,b,.05f,actual),y=sphere(a,b,.05f,{},1,control);
        check(x==y,"sphere analytic hit/miss equivalence");
        if(x==Status::Hit)check(std::fabs(actual.fraction-control.fraction)<.0002f,"sphere analytic entry time");
    }
    Touch hit;check(e.sweep({-100,0,0},{100,0,0},.01f,hit)==Status::Hit&&std::fabs(hit.fraction-.49495f)<1e-5,"fast thin-volume path cannot tunnel");
    check(e.sweep({-3,1.051f,0},{3,1.051f,0},.05f,hit)==Status::Miss,"near-tangent separated path stays clear");
    const V invalid[]={{1,0,0},{0,0,0},{0,0,1}};check(!e.prepare({},invalid),"singular transform refused");
    std::puts("ellipsoid contact: affine support planes, interior, 3000 analytic sweep controls and grazing PASS");
}
