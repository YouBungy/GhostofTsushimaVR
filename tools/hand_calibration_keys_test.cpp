#include "../mod/src/hand_calibration_keys.h"
#include <cassert>
#include <cstdio>
int main() {
    using hand_calibration_keys::edit;
    for(int key=1;key<=6;++key) {
        const auto p=edit(key,false,false,false),n=edit(key,false,false,true);
        assert(p && n && p.axis==n.axis && p.step==-n.step);
        assert(p.axis==(key<=3?key+2:key-4));
        assert(p.step==(key<=3?1.f:5.f));
        assert(!edit(key,false,true,false));
        if(key<=3)assert(edit(key,true,false,false).axis==p.axis);
        else assert(!edit(key,true,false,false));
    }
    assert(!edit(0,false,false,false)&&!edit(7,false,false,false));
    std::puts("PASS hand calibration F1-F3 position, F4-F6 rotation, Shift reverse, legacy position aliases and modifier isolation");
}
