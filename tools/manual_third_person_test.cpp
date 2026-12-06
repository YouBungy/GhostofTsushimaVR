#include "../mod/src/manual_third_person.h"
#include <cassert>
#include <initializer_list>
#include <cstdio>
using manual_third_person::Hold;
int main(){
    for(unsigned rate:{60u,72u,90u,120u}){
        Hold hold;unsigned pulses=0,toggles=0;
        for(unsigned i=0;i<=rate*5;++i){
            auto r=hold.step(500+i*1000/rate,true,true,true,1,1);
            assert(r.consume);
            if(r.pulse){++pulses;assert(i==pulses*rate);}
            if(r.toggle){++toggles;assert(i==rate*3);}
        }
        assert(pulses==3&&toggles==1);
        assert(hold.step(5600,true,true,false,0,1).consume);
        assert(!hold.step(5610,true,true,false,0,0).consume);
    }
    Hold h;
    assert(!h.step(0,true,true,false,1,0).consume);
    assert(!h.step(5,true,true,true,1,0).consume); // native aim with one trigger, even with both hands near the face
    for(unsigned t=10;t<850;t+=10)h.step(t,true,true,true,1,1);
    assert(!h.step(860,true,true,false,1,1).toggle);
    assert(!h.step(4000,true,true,true,1,1).toggle);
    h.step(4010,true,true,false,0,0);
    h.step(4020,true,true,true,1,1);
    assert(!h.step(7020,false,true,true,1,1).toggle);
    assert(!h.step(7030,true,true,true,1,1).toggle);
    h.step(7040,true,false,false,0,0);
    for(unsigned t=7100;t<=8100;t+=10){
        auto r=h.step(t,true,true,true,1,1);assert(r.pulse==(t==8100));
    }
    manual_third_person::MenuChord menu;
    float x=0,y=0;
    assert(menu.step(true,false,x,y,0)==0);
    assert(menu.step(false,false,x,y,10)==16);
    x=-1;y=1;
    assert(menu.step(true,false,x,y,200)==5&&x==0&&y==0);
    assert(menu.step(false,false,x,y,210)==0);
    assert(menu.step(true,true,x,y,220)==32&&menu.muteX);
    assert(menu.step(false,true,x,y,230)==0&&menu.muteX);
    assert(menu.step(false,false,x,y,240)==0&&!menu.muteX);
    std::puts("PASS: third-person toggle at 3 seconds, bilateral pulse cadence, release and focus gates, gamepad D-pad/View/Start");
}
