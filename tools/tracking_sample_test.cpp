#include <cstdio>
#include "../mod/src/stab.h"
int main(){
    stab::Sampled sampled;stab::Filt reference;stab::Cfg cfg;int failures=0,resets=0;
    for(int64_t n=1;n<=180;++n){
        float raw[3]={.001f*std::sin((float)n*1.7f)+.0002f*(float)n,1,-.4f};
        float q[4]={0,0,0,1},p[3];memcpy(p,raw,12);
        stab::step(reference,q,p,true,1.f/90,cfg);
        for(int pass=0;pass<10;++pass){float qp[4]={0,0,0,1},pp[3];memcpy(pp,raw,12);
            int reason=stab::sample(sampled,n,n*11111111,qp,pp,cfg);if(n>1&&reason!=stab::R_NONE)++resets;
            for(int k=0;k<3;++k)if(std::fabs(pp[k]-p[k])>1e-6f)++failures;
        }
    }
    float q[4]={0,0,0,1},p[3]={2,3,4};
    if(stab::sample(sampled,180,180*11111111LL,q,p,cfg,stab::R_RECENTER)!=stab::R_RECENTER||p[0]!=2)++failures;
    sampled.filter.init=false;p[0]=4;
    if(stab::sample(sampled,181,181*11111111LL,q,p,cfg)!=stab::R_FIRST||p[0]!=4)++failures;
    // A short catch-up sample must not discard accumulated smoothing lag.
    // The next ordinary sample must integrate from the last accepted time.
    stab::Sampled burst;
    for(int64_t n=1;n<=180;++n){float bq[4]={0,0,0,1},bp[3]={float(n)*.025f/90,0,0};
        stab::sample(burst,n,n*11111111,bq,bp,cfg);}
    const auto before=burst;
    float bq[4]={0,0,0,1},bp[3]={float(180)*.025f/90+.0000086f,0,0};
    if(stab::sample(burst,181,before.timeNs+344400,bq,bp,cfg)!=stab::R_NONE ||
       bp[0]!=before.filter.hp[0] || burst.timeNs!=before.timeNs)++failures;
    auto expected=before;
    float eq[4]={0,0,0,1},ep[3]={float(181)*.025f/90,0,0};
    memcpy(bp,ep,12);
    stab::sample(expected,182,before.timeNs+11111111,eq,ep,cfg);
    stab::sample(burst,182,before.timeNs+11111111,bq,bp,cfg);
    if(std::fabs(bp[0]-ep[0])>1e-7f)++failures;
    bp[0]=2;
    if(stab::sample(burst,183,burst.timeNs+100,bq,bp,cfg,stab::R_RECENTER)!=stab::R_RECENTER || bp[0]!=2)++failures;
    bp[0]=3;
    if(stab::sample(burst,184,burst.timeNs-1,bq,bp,cfg)!=stab::R_DT || bp[0]!=3)++failures;
    printf("Tracking snapshot reuse: %d failures, %d unwanted resets\n",failures,resets);return failures||resets?1:0;
}
