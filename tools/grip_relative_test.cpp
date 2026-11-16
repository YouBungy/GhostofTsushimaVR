#include <cstdio>
#include <cstring>
#include "../mod/src/grip_relative.h"
#include "../mod/src/fbik.h"
struct Pose { float p[3]{},q[4]{0,0,0,1}; };
struct Hand { Pose grip,aim; };
using namespace grip_relative;
// Independent implementation of the original wrist construction: rotate the
// three world-space wrist axes around the original controller axes in order.
static void wrist(const Pose &p,const Trim &t,int hand,float *pos,float *f) {
    Q q{p.q[0],p.q[1],p.q[2],p.q[3]};
    float axes[3][3],local[3][3]={{0,0,-1},{-1,0,0},{0,1,0}};
    for(int i=0;i<3;++i)rotate(q,local[i],axes[i]);
    float thumb[3],back[3];
    for(int k=0;k<3;++k){f[k]=axes[0][k];thumb[k]=-axes[2][k];back[k]=axes[1][k]*(hand?-1:1);}
    float deg[3]={t.pitch,t.yaw*(hand?-1:1),t.roll*(hand?-1:1)};int ax[3]={1,2,0};
    for(int i=0;i<3;++i){auto r=fbik::axisAngle(axes[ax[i]],deg[i]/57.2957795f);fbik::rotv(r,f,f);fbik::rotv(r,thumb,thumb);fbik::rotv(r,back,back);}
    for(int k=0;k<3;++k)pos[k]=p.p[k]+(-f[k]*t.back+back[k]*t.up+thumb[k]*t.side)*.01f;
}
static bool close(const float *a,const float *b,int n) {for(int i=0;i<n;++i)if(std::fabs(a[i]-b[i])>2e-5f)return false;return true;}
int main(){
    int failures=0;Trim base{20,10,-10,6,5,-1};
    for(int side=0;side<2;++side)for(int variant=0;variant<8;++variant){
        Hand raw;Q r=mul(axis(0,1,0,73),axis(1,0,0,-31));
        raw.grip={{.31f,1.2f,-.6f},{r.x,r.y,r.z,r.w}};
        raw.aim={{.32f,1.21f,-.64f},{r.x,r.y,r.z,r.w}};
        Hand same=raw;adjust(same,side,base,base);if(std::memcmp(&same,&raw,sizeof raw))++failures;
        Trim current=base;
        if(variant==0)current.pitch+=15;if(variant==1)current.yaw+=15;if(variant==2)current.roll+=15;
        if(variant==3)current.back+=3;if(variant==4)current.up-=3;if(variant==5)current.side+=2;
        if(variant==6)current={-27,45,35,9,2,-4};
        Hand changed=raw;adjust(changed,side,base,current);
        float oldP[3],oldF[3],newP[3],newF[3];wrist(raw.grip,current,side,oldP,oldF);wrist(changed.grip,base,side,newP,newF);
        if(!close(oldP,newP,3)||!close(oldF,newF,3)){printf("wrist mismatch side %d variant %d\n",side,variant);++failures;}
        // Aim and arbitrary item calibration remain rigid relative to the grip.
        Q a{changed.grip.q[0],changed.grip.q[1],changed.grip.q[2],changed.grip.q[3]};
        float before[3],after[3],localBefore[3],localAfter[3];for(int k=0;k<3;++k){before[k]=raw.aim.p[k]-raw.grip.p[k];after[k]=changed.aim.p[k]-changed.grip.p[k];}
        rotate(inv(r),before,localBefore);rotate(inv(a),after,localAfter);if(!close(localBefore,localAfter,3))++failures;
    }
    printf("Relative grip: identity migration, both hands, rotations/translations, aim rigidity: %s\n",failures?"FAIL":"PASS");return failures?1:0;
}
