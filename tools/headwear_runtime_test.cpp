#include "../mod/src/headwear_runtime.h"
#include <cstdlib>
static void check(bool yes,const char *why){if(!yes){std::fprintf(stderr,"FAIL: %s\n",why);std::exit(1);}}
int main(){
    using namespace headwear_runtime;
    check(!historyRequired(true,true,0,false,0),"native current-only renderer does not need history");
    check(!historyRequired(false,false,0,false,0),"nonmoving native draw does not use history");
    check(!historyRequired(true,true,0x40,true,0),"empty native previous CPU palette disables history");
    check(historyRequired(true,true,0x40,true,42),"motion renderer retains real previous history");
    check(historyRequired(true,false,0,true,42)&&historyRequired(true,true,0x40,false,0),"unknown native state preserves paired requirement");
    Scope s{0x10000,0x20000,31,32};
    check(s.select(0x10000,0xaad536)==31,"current palette at current callsite");
    check(s.select(0x20000,0xaad57c)==32,"previous palette at motion callsite");
    check(s.select(0x10000,0xaad57c)==31,"native previous-to-current fallback preserved");
    check(s.select(0x20000,0xaad536)==-1,"swapped current refused");
    check(s.select(0x30000,0xaad57c)==-1,"other mesh buffer untouched");
    check(s.select(0x10000,0x12345)==-1,"unrelated nested descriptor untouched");
    check(Scope{}.select(0x10000,0xaad536)==-1,"scope exit has no override");
    Palette a,b;a.ready=b.ready=true;a.owner=b.owner=20;a.epoch=b.epoch=4;
    a.renderEpoch=b.renderEpoch=5;a.count=b.count=634;a.units=b.units=100;
    a.frame=40;b.frame=39;a.native=1;a.source=3;
    check(compatible(a,b),"matching current and previous");
    check(a.matches(20,4,5,1,3,634,0,100),"full native palette identity");
    check(!a.matches(20,4,5,1,4,634,0,100),"recycled palette CPU allocation refused");
    b.frame=35;check(!compatible(a,b),"stale history refused");
    b.frame=41;check(!compatible(a,b),"future history refused");
    b.frame=39;b.owner++;check(!compatible(a,b),"other hero refused");b.owner--;
    b.epoch++;check(!compatible(a,b),"child/adult or rig epoch refused");b.epoch--;
    b.renderEpoch++;check(!compatible(a,b),"recenter/load history refused");b.renderEpoch--;
    b.offset=1;check(!compatible(a,b),"setting change cannot mix history");b.offset=0;
    b.count=655;check(!compatible(a,b),"adult palette cannot serve young Jin");
    check(fresh(0,0xffffffffu),"frame rollover handled");
    std::puts("headwear runtime: descriptor isolation, native fallback, temporal identity PASS");
}
