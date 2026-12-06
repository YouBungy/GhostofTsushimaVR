#pragma once
#include <cmath>
#include <cstdint>

namespace manual_third_person {
struct HoldResult { bool consume=false, pulse=false, toggle=false; };

struct Hold {
    bool timing=false, release=false;
    unsigned seconds=0;
    uint64_t began=0, lastSample=0;

    void interrupt() {
        release=release||timing;
        timing=false;
        seconds=0;
    }
    HoldResult step(uint64_t now,bool fresh,bool allowed,bool bothNear,float left,float right) {
        if(!allowed){interrupt();if(fresh && left<.25f && right<.25f)*this={};return {release,false,false};}
        if(left<.25f && right<.25f){*this={};return {};}
        if(timing && (now<lastSample || now-lastSample>=250))interrupt();
        if(release)return {true,false,false};
        if(!bothNear || left<.6f || right<.6f){
            if(timing)interrupt();
            return {release,false,false};
        }
        if(!fresh)return {true,false,false};
        lastSample=now;
        if(!timing){timing=true;began=now;}
        const unsigned elapsed=static_cast<unsigned>((now-began)/1000);
        if(elapsed<=seconds)return {true,false,false};
        seconds=elapsed;
        if(elapsed>=3){release=true;timing=false;return {true,true,true};}
        return {true,true,false};
    }
};

// A button carried across the change of mappings must be released before
// its new meaning can fire. The sticks and any newly pressed buttons stay live.
struct CarriedHand {
    uint32_t buttons=0;
    bool squeeze=false;
    void capture(uint32_t pressed,float grip) {buttons=pressed;squeeze=grip>.25f;}
    void observe(uint32_t pressed,float grip) {
        buttons&=pressed;
        if(grip<=.25f)squeeze=false;
    }
};

// Touch-style controllers have no D-pad or View button. While Menu is
// held, the stick becomes the D-pad and X becomes View. A tap opens Start.
struct MenuChord {
    bool down=false, used=false, muteX=false;
    uint64_t startUntil=0;
    uint16_t step(bool menu,bool x,float &lx,float &ly,uint64_t now) {
        uint16_t buttons=0;
        if(!x)muteX=false;
        if(menu){
            if(!down){used=false;startUntil=0;}
            if(x){buttons|=0x20;used=true;muteX=true;}
            if(std::fabs(lx)>.5f){buttons|=lx<0?4:8;used=true;}
            if(std::fabs(ly)>.5f){buttons|=ly<0?2:1;used=true;}
            lx=ly=0;
        }else if(down && !used){startUntil=now+70;}
        if(now<startUntil)buttons|=0x10;
        down=menu;
        return buttons;
    }
};
}
