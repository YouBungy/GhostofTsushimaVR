#pragma once
#include <cmath>

namespace vive_wand {
enum class Click { none, centre, outer, menu };
struct Press {
    Click held=Click::none;
    Click update(bool down,bool menuGrip,float x,float y) {
        if(!down)held=Click::none;
        else if(held==Click::none){
            if(menuGrip)held=Click::menu;
            else held=std::fabs(x)<.4f && std::fabs(y)<.4f ? Click::centre : Click::outer;
        }
        return held;
    }
};
}
