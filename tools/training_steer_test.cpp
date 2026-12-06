#include <cstdio>
#include "../mod/src/training_sword.h"
#include <cassert>
#include <limits>
static fing::Aff identity(){fing::Aff a{};a.R[0]=a.R[4]=a.R[8]=1;return a;}
static float difference(const fing::Aff&a,const fing::Aff&b){
    float trace=0;for(int k=0;k<9;++k)trace+=a.R[k]*b.R[k];
    return acosf(fmaxf(-1.f,fminf(1.f,(trace-1)*.5f)));
}
static fing::Aff original(const fing::Aff &right,const fing::Aff &grip,const fing::Aff &support,
                          const float *left,float weight,float strength){
    const auto expected=fing::mul(fing::mul(right,grip),support);
    float a[3],b[3];for(int k=0;k<3;++k){a[k]=expected.t[k]-right.t[k];b[k]=left[k]-right.t[k];}
    if(weight<=0 || strength<=0 || !fbik::norm3(a) || !fbik::norm3(b))return right;
    const float angle=acosf(fmaxf(-1.f,fminf(1.f,fbik::dot3(a,b))));
    const float limited=angle<=.96f?angle:.96f+(1.57f-.96f)*(1-expf(-(angle-.96f)/(1.57f-.96f)));
    const auto delta=fbik::scaled(fbik::arc(a,b),angle>1e-4f?limited/angle*fminf(1.f,weight)*fminf(1.f,strength):0);
    fing::Aff rotation{};memcpy(rotation.R,delta.m,sizeof rotation.R);
    auto out=fing::mul(rotation,right);memcpy(out.t,right.t,sizeof out.t);return out;
}
int main(){
    for(float u:{.5f,1.f,2.f}){
        float primary[3]{5*u,-12*u,8*u},socket[3]{5*u,10*u,8*u};
        float between[3]{10*u,-5*u,8*u},side[3]{18*u,-5*u,8*u},blade[3]{5*u,-25*u,8*u};
        assert(!training_sword::withinSupportGrip(between,socket,nullptr,u));
        assert(training_sword::withinSupportGrip(between,socket,primary,u));
        assert(training_sword::withinSupportGrip(socket,socket,nullptr,u));
        assert(!training_sword::withinSupportGrip(side,socket,primary,u));
        assert(!training_sword::withinSupportGrip(blade,socket,primary,u));
    }
    auto right=identity(),grip=identity(),support=identity();support.t[2]=-15;
    for(int axis=0;axis<3;++axis)for(float weight:{.1f,.5f,1.f})for(float strength:{.25f,.5f,1.f}){
        float a[3]={0,0,15},b[3]={0,0,15};a[axis]-=.01f;b[axis]+=.01f;
        const auto x=training_sword::steer(right,grip,support,a,weight,strength);
        const auto y=training_sword::steer(right,grip,support,b,weight,strength);
        assert(difference(x,y)<.01f); // no axis flip across antipodal support
    }
    for(float angle:{-1.5f,-.5f,0.f,.5f,1.5f})for(float weight:{0.f,.01f,.5f,1.f}){
        float left[3]={15*sinf(angle),0,-15*cosf(angle)};
        const auto old=original(right,grip,support,left,weight,.5f);
        const auto now=training_sword::steer(right,grip,support,left,weight,.5f);
        for(int k=0;k<9;++k)assert(fabsf(old.R[k]-now.R[k])<1e-6f);
        for(int k=0;k<3;++k)assert(now.t[k]==right.t[k]);
    }
    for(float d:{0.f,.00001f,.001f}){
        float left[3]={d,0,0};const auto now=training_sword::steer(right,grip,support,left,1,.5f);
        assert(native_hand_item::Sample::finite(now)&&difference(now,right)<.001f);
    }
    const float nan=std::numeric_limits<float>::quiet_NaN();
    float left[3]={nan,0,0};
    assert(difference(training_sword::steer(right,grip,support,left,1,.5f),right)==0);
    left[0]=5;assert(difference(training_sword::steer(right,grip,support,left,nan,.5f),right)==0);
    puts("PASS child support steering: antipodal/coincident continuity, ordinary hilt steering unchanged, primary pivot retained, invalid samples refused");
}
