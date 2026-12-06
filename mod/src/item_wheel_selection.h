#pragma once
#include <cmath>

namespace item_wheel_selection {
// The first item is at twelve o'clock. Returning the stick to the centre
// commits the current selection while the wheel button is held.
inline int highlighted(float x,float y,int count,int previous){
    if(count<1||count>8||std::hypot(x,y)<=.6f)return previous;
    const float angle=std::atan2(y,x)*57.2957795f;
    const float step=360.f/float(count);
    float bestDistance=999;int closest=0;
    for(int i=0;i<count;i++){
        const float distance=std::fabs(std::remainder(angle-(90.f-i*step),360.f));
        if(distance<bestDistance){bestDistance=distance;closest=i;}
    }
    return closest;
}
inline bool committed(float x,float y,int selected){return selected>=0&&std::hypot(x,y)<.3f;}
}
