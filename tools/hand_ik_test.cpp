#include <cstdio>
#include <cmath>
#include <initializer_list>
#include <cstring>
#include "../mod/src/fbik.h"
int main() {
    int failures=0;
    for (float variation : {-0.8f,0.0f,0.8f}) {
        float pose[5*16]{};
        for(int j=0;j<5;++j) { pose[j*16]=pose[j*16+5]=pose[j*16+10]=pose[j*16+15]=1; }
        pose[1*16+12]=5;
        pose[2*16+12]=35+variation;
        pose[3*16+12]=62+variation*0.5f;
        pose[4*16+12]=64+variation*0.5f;
        fbik::Arm arm{}; arm.clav=0;arm.sh=1;arm.el=2;arm.hand=3;arm.upper=30;arm.lower=27;
        for(int s=0;s<4;++s) for(int j=s+1;j<5;++j) arm.sub[s][arm.nSub[s]++]=j;
        // Shoulder/elbow/hand subtrees correspond to sub[1]/[2]/[3].
        arm.nSub[0]=4; arm.nSub[1]=4; arm.nSub[2]=3; arm.nSub[3]=2;
        for(int j=0;j<4;++j) arm.sub[0][j]=arm.sub[1][j]=j+1;
        for(int j=0;j<3;++j) arm.sub[2][j]=j+2;
        arm.sub[3][0]=3;arm.sub[3][1]=4;
        fbik::Target target{};target.pos[0]=25;target.pos[1]=20;target.pos[2]=-15;
        fbik::Params params;params.clavMaxDeg=0;params.twist=0;
        fbik::solveArm(pose,arm,0,target,1,params);
        float error[3];for(int k=0;k<3;++k)error[k]=fbik::P(pose,3)[k]-target.pos[k];
        float e=fbik::len3f(error);printf("animated length variation %.2f: wrist error %.6f\n",variation,e);
        if(e>.01f)++failures;
        // Owner's unarmed reach request: a far target should become reachable.
        float oldPose[5*16], newPose[5*16];
        std::memcpy(oldPose,pose,sizeof pose);std::memcpy(newPose,pose,sizeof pose);
        target.pos[0]=85;target.pos[1]=target.pos[2]=0;
        params.stretch=.20f;fbik::solveArm(oldPose,arm,0,target,1,params);
        params.stretch=.50f;fbik::solveArm(newPose,arm,0,target,1,params);
        float oldError[3],newError[3];
        for(int k=0;k<3;++k){oldError[k]=fbik::P(oldPose,3)[k]-target.pos[k];newError[k]=fbik::P(newPose,3)[k]-target.pos[k];}
        const float before=fbik::len3f(oldError),after=fbik::len3f(newError);
        printf("unarmed far reach: old error %.3f cm; new error %.3f cm\n",before,after);
        // The solver keeps a small bend at full extension (under 0.5 mm).
        if(before<5 || after>.05f)++failures;
    }
    return failures?1:0;
}
