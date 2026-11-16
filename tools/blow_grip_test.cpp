#include <cstdio>
#include <cmath>
#include <initializer_list>
#include "../mod/src/bowprop.h"
int main(){
    using namespace bowprop;static GripHold hold;
    int16_t parents[4]={-1,0,1,0};float pose[64]{};
    for(int j=0;j<4;++j)pose[j*16]=pose[j*16+5]=pose[j*16+10]=pose[j*16+15]=1;
    pose[28]=10;pose[44]=12;A identity=fromPose(pose);A out;int node=0;
    bool ok=!hold.stepStable(&node,3,4,false,parents,1,pose,identity);
    ok &= hold.stepStable(&node,3,4,true,parents,1,pose,identity);
    pose[28]=40;pose[44]=55;
    for(int t=0;t<300;++t){ok &= hold.stepStable(&node,3,4,t>150,parents,1,pose,identity);
        ok &= hold.use(1,identity,out)&&std::fabs(out.t[0]-10)<1e-5f;
        ok &= hold.use(2,identity,out)&&std::fabs(out.t[0]-12)<1e-5f;
    }
    hold.reset();ok &= !hold.stepStable(&node,3,4,false,parents,1,pose,identity);
    ok &= hold.stepStable(&node,3,4,true,parents,1,pose,identity)&&hold.use(1,identity,out)&&out.t[0]==40;
    ok &= gripHoldTest();
    // Recorded ammo-switch wrist displacement exceeded the old 60 cm guard.
    for(float displacement : {19.f,60.f,142.3f}){
        float wrist[3]={displacement,3,4},target[3]={0,3,4},delta[3],cm=0;
        ok &= wristDelta(wrist,target,1,delta,cm);
        for(int k=0;k<3;k++)ok &= std::fabs(wrist[k]+delta[k]-target[k])<.0001f;
        printf("Ammo-switch wrist displacement %.1f cm: correction %.1f cm\n",displacement,cm);
    }
    float bad[3]={NAN,0,0},target[3]{},delta[3],cm=0;ok &= !wristDelta(bad,target,1,delta,cm);
    printf("Blowgun hold across reload/ammo change and holster reset: %s\n",ok?"PASS":"FAIL");return ok?0:1;
}
