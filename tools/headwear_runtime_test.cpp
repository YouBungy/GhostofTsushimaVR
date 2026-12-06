#include "../mod/src/headwear_runtime.h"
#include <cstdlib>
static void check(bool yes,const char *why){if(!yes){std::fprintf(stderr,"FAIL: %s\n",why);std::exit(1);}}
int main(){
    using namespace headwear_runtime;
    check(sampleFrame(40,0)==40&&sampleFrame(41,1)==40,"both native eyes share one pose sample");
    check(sampleFrame(41,-1)==41,"alternate-eye simulation keeps its own sample");
    check(!historyRequired(true,true,0,false,0),"native current-only renderer does not need history");
    check(!historyRequired(false,false,0,false,0),"nonmoving native draw does not use history");
    check(!historyRequired(true,true,0x40,true,0),"empty native previous CPU palette disables history");
    check(historyRequired(true,true,0x40,true,42),"motion renderer retains real previous history");
    check(historyRequired(true,false,0,true,42)&&historyRequired(true,true,0x40,false,0),"unknown native state preserves paired requirement");
    check(!previousPaletteRequired(true,true,0,0x10),"explicit native current-palette motion does not need old rows");
    check(previousPaletteRequired(true,true,0x14,0x10),"native pass 0x14 still needs old rows");
    check(previousPaletteRequired(true,false,0,0x10)&&previousPaletteRequired(true,true,0,0),"unknown native selection stays conservative");
    Scope s{0x10000,0x20000,31,32};
    check(s.select(0x10000,0xaad536)==31,"current palette at current callsite");
    check(s.select(0x20000,0xaad57c)==32,"previous palette at motion callsite");
    check(s.select(0x10000,0xaad57c)==31,"native previous-to-current fallback preserved");
    check(s.select(0x20000,0xaad536)==-1,"swapped current refused");
    check(s.select(0x30000,0xaad57c)==-1,"other mesh buffer untouched");
    check(s.select(0x10000,0x12345)==-1,"unrelated nested descriptor untouched");
    check(Scope{}.select(0x10000,0xaad536)==-1,"scope exit has no override");
    s.headsetHistory=true;
    check(s.select(0x10000,0xaad57c)==32&&s.previousRead==2,"headset movement overrides native current-palette fallback");
    check(s.select(0x20000,0xaad57c)==32&&s.previousRead==2,"native previous read also uses rendered headset history");
    s.previousDescriptor=-1;
    check(s.select(0x10000,0xaad57c)==31&&s.previousRead==1,"first visible hat has explicit current fallback");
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
    a.eye=0;b.eye=1;check(!compatible(a,b),"right origin cannot supply left private motion history");a.eye=b.eye=-1;
    b.count=655;check(!compatible(a,b),"adult palette cannot serve young Jin");
    b.count=634;b.eye=1;b.frame=38;b.consumed=true;
    check(hatPrevious(b,20,4,5,40,1,634,0,100),"alternate-eye hat uses own-eye sample two renders ago");
    check(!hatPrevious(b,20,4,5,40,0,634,0,100),"intervening other eye cannot supply headwear history");
    check(!hatPrevious(b,20,4,6,40,1,634,0,100),"no hat history across recenter");
    check(!hatPrevious(b,20,4,5,38,1,634,0,100),"a repeated current pass is not previous geometry");
    b.consumed=false;check(!hatPrevious(b,20,4,5,40,1,634,0,100),"an allocated but unconsumed palette is not rendered history");
    check(fresh(0,0xffffffffu),"frame rollover handled");
    {
        float pose[12*16]{},bind[12*12]{},world[16]{};
        world[0]=world[5]=world[10]=world[15]=1;
        uint16_t selected[11];
        for(unsigned j=0;j<12;++j){
            pose[j*16]=pose[j*16+5]=pose[j*16+10]=pose[j*16+15]=1;
            bind[j*12]=bind[j*12+5]=bind[j*12+10]=1;
            // Head at +3 cm; neutral face centre about zero.
            pose[j*16+13]=j==1?3.f:0.f;bind[j*12+7]=-pose[j*16+13];
            if(j)selected[j-1]=uint16_t(j);
        }
        headwear_pose::Saved saved;BindMount mount;float first=0,again=0;
        check(saved.capture(1,1,pose,12,0,selected,11,false,1),"bind mount capture");
        check(mount.left(saved,bind,world,100,first)&&std::fabs(first+3)<.0001f,"authored off-centre face joint maps to anatomical centreline");
        for(unsigned j=1;j<12;++j){pose[j*16+13]+=float(j)*4;pose[j*16+14]+=12;}
        check(saved.capture(1,1,pose,12,0,selected,11,false,1),"animated face recapture");
        check(mount.left(saved,bind,world,100,again)&&first==again,"animation cannot slide headset mount");
        world[5]=.8f;check(mount.left(saved,bind,world,100,again)&&std::fabs(again-first*.8f)<.0001f,"authored trim follows actual rig scale");
        bind[19]=-6;check(saved.capture(2,2,pose,12,0,selected,11,false,1),"new actor mount capture");
        check(mount.left(saved,bind,world,100,again)&&again<first,"new rig recomputes trim");
    }
    std::puts("headwear runtime: descriptor isolation, native fallback, temporal identity PASS");
}
