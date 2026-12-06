#pragma once
#include "../mod/src/aer_pair_reprojection.h"

namespace pair_case {
struct Pose { float p[3]{}, q[4]{0,0,0,1}; };
struct Eye { Pose source{}, destination{}; };
inline Eye make(int side, double centerZmm, double yawDegrees) {
    const double yaw=yawDegrees*0.017453292519943295;
    const double x=side?.032:-.032;
    Eye e;
    e.source.p[0]=float(x);
    e.destination.p[0]=float(x*std::cos(yaw));
    e.destination.p[2]=float(centerZmm*.001-x*std::sin(yaw));
    e.destination.q[1]=float(std::sin(.5*yaw));
    e.destination.q[3]=float(std::cos(.5*yaw));
    return e;
}
inline bool choose(double mm,double yaw,bool repeat,bool matching,bool rightDepth,
                   aer_pair_reprojection::Motion (&m)[2], bool (&old)[2]) {
    for(int i=0;i<2;i++) {
        const Eye e=make(i,mm,yaw);
        m[i]=aer_pair_reprojection::measure(e.source,e.destination,repeat);
        m[i].available=i==0||rightDepth;
        const double oldDeg=2*std::acos(double(e.destination.q[3]))*57.29578;
        old[i]=m[i].available && (m[i].mm>(repeat?.05:2.) || oldDeg>(repeat?.005:.2));
    }
    aer_pair_reprojection::select(m,true,matching,2.,.2);
    return m[0].warp==m[1].warp;
}
}
