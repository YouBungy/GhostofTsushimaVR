#include "../mod/src/prologue_target_reach.h"
#include <cstdio>
#include <cstdlib>
#include <limits>
static void check(bool ok,const char *what){if(!ok){std::printf("FAIL %s\n",what);std::exit(1);}}
int main(){
    using namespace prologue_target_reach;
    float g[]={10,20,30},t[]={10,120,30},o[3];
    check(!extend(0,true,1,g,t,o)&&o[1]==120,"ordinary combat unchanged");
    check(!extend(1,false,1,g,t,o)&&o[1]==120,"stationary or unrecognized gesture unchanged");
    check(extend(1,true,1,g,t,o)&&o[0]==10&&o[1]==820&&o[2]==30,"extra reach follows actual blade direction (800 cm, 22 Nov)");
    check(extend(1,true,2,g,t,o)&&o[1]==1620,"unit conversion");
    float diagonal[]={40,60,30};
    check(extend(1,true,1,g,diagonal,o)&&std::abs(o[0]-490)<.001&&std::abs(o[1]-660)<.001,"no target magnetism or radius change");
    float longer[]={10,920,30};check(!extend(1,true,1,g,longer,o)&&o[1]==920,"never shrink existing longer geometry");
    // 22 Nov: the enemies offered to the blade reach as far as the lesson blade - and only in the lesson.
    check(candidateRange(0,450)==450&&candidateRange(0,100)==100,"ordinary combat keeps its own candidate range");
    check(candidateRange(1,450)==maxLengthCm+150&&candidateRange(7,2000)==2000,"lesson candidates reach the long blade, never less than ordinary");
    check(!extend(1,true,1,g,g,o),"degenerate blade refused");
    check(!extend(1,true,0,g,t,o),"invalid scale refused");
    float invalid[]={10,std::numeric_limits<float>::quiet_NaN(),30};
    check(!extend(1,true,1,g,invalid,o),"invalid pose refused");
    Boundary b;check(!b.changed(0)&&b.changed(1)&&!b.changed(1)&&b.changed(2)&&b.changed(0),"entry exit and replaced token reset sweep history");
    std::puts("Prologue reach: direction, physical-stroke requirement, ordinary geometry, units and ownership boundaries PASS");
}
