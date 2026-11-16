#include "../mod/src/celestial_projection.h"
#include <cstdio>
#include <limits>

int main() {
    int failures=0, behind=0;
    auto check=[&](bool b){if(!b)++failures;};
    // Row-vector projection, including asymmetric frustum and temporal jitter.
    const float p[16]={.8f,0,0,0, 0,1.1f,0,0, .17f,-.09f,1,1, 0,0,-.1f,0};
    for(int degrees=-175;degrees<=175;degrees+=5) {
        const float a=degrees*.01745329252f,c=std::cos(a),s=std::sin(a);
        const float rotation[16]={c,0,-s,0, 0,1,0,0, s,0,c,0, 0,0,0,1};
        float pure[16]{};
        for(int i=0;i<4;i++)for(int j=0;j<4;j++)for(int k=0;k<4;k++)pure[4*i+j]+=rotation[4*i+k]*p[4*k+j];
        for(int offset=-10;offset<=10;offset++) {
            float shifted[16],fixed[16];std::memcpy(shifted,pure,sizeof shifted);
            // Finite-world eye origin displacement, in game centimetres.
            for(int j=0;j<4;j++)shifted[12+j]-=float(offset)*pure[8+j];
            check(celestial_projection::angular(fixed,shifted,p));
            // Direction straight ahead of this rotated camera. Analytical
            // screen position must be frustum offset, independent of IPD.
            const float ray[4]={-s,0,c,1};float clip[4]{},old[4]{};
            for(int j=0;j<4;j++)for(int k=0;k<4;k++){clip[j]+=ray[k]*fixed[k*4+j];old[j]+=ray[k]*shifted[k*4+j];}
            check(clip[3]>.999f && std::fabs(clip[0]/clip[3]-.17f)<1e-5f && std::fabs(clip[1]/clip[3]+.09f)<1e-5f);
            check(std::memcmp(fixed,shifted,12*sizeof(float))==0);
            if(old[3]<=0)++behind;
        }
    }
    check(behind>0); // Negative control reproduces vanishing reference queries.
    float bad[16],out[16]{},before[16]{};std::memcpy(bad,p,sizeof bad);
    bad[3]=std::numeric_limits<float>::quiet_NaN();
    check(!celestial_projection::angular(out,bad,p));check(std::memcmp(out,before,sizeof out)==0);
    std::printf("celestial projection: 1491 translated views, %d old queries behind eye, %d failures\n",behind,failures);
    return failures?1:0;
}
