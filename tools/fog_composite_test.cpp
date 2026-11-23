#include "../mod/src/fog_composite.h"
#include <cstdio>
#include <cstring>
#include <limits>
int main() {
    int errors=0;
    auto check=[&](bool ok,const char* name){if(!ok){++errors;std::printf("FAIL %s\n",name);}};
    float inv[16]={1,0,0,0, 0,1,0,0, 0,0,0,1, 0,0,1,0};
    float rays[9]={1,0,0, 0,-2,0, -1,1,1};
    check(fog_composite::repair(rays,inv),"recognized native tuple");
    for(int y=0;y<=10;++y)for(int x=0;x<=10;++x) {
        float u=x*.1f,v=y*.1f;
        check(std::fabs(u*rays[0]+v*rays[3]+rays[6]-(2*u-1))<1e-6f,"horizontal coverage");
        check(std::fabs(u*rays[1]+v*rays[4]+rays[7]-(1-2*v))<1e-6f,"vertical coverage");
        check(u*rays[2]+v*rays[5]+rays[8]==1,"depth scale");
    }
    float saved[9];std::memcpy(saved,rays,sizeof rays);
    check(!fog_composite::repair(rays,inv),"no double correction");
    check(!std::memcmp(saved,rays,sizeof rays),"repeat leaves tuple intact");
    rays[0]=1;rays[6]=99;std::memcpy(saved,rays,sizeof rays);
    check(!fog_composite::repair(rays,inv),"unknown tuple rejected");
    check(!std::memcmp(saved,rays,sizeof rays),"rejection is transactional");
    rays[6]=-1;inv[0]=std::numeric_limits<float>::quiet_NaN();
    check(!fog_composite::repair(rays,inv),"invalid projection rejected");
    std::printf("fog composite checks: %s\n",errors?"FAIL":"PASS");return errors?1:0;
}
