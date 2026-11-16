#include "../mod/src/pose_blend.h"
#include <cstdio>
#include <initializer_list>
int main(){int fail=0;for(float angle:{0.f,90.f,179.99f,180.f,-120.f})for(float t:{0.f,.25f,.5f,.75f,1.f}){
 float a[16]{},b[16]{},o[16]{};a[0]=a[5]=a[10]=a[15]=b[10]=b[15]=1;float c=std::cos(angle*.01745329252f),s=std::sin(angle*.01745329252f);b[0]=b[5]=c;b[1]=-s;b[4]=s;b[12]=10;
 pose_blend::mix(a,b,t,o);float sc[3],q[4];if(!pose_blend::decompose(o,sc,q))fail++;for(float v:sc)if(std::fabs(v-1)>.0001f)fail++;if(std::fabs(o[12]-10*t)>.0001f)fail++;
 pose_blend::mix(a,b,t,a);for(int i=0;i<16;i++)if(std::fabs(a[i]-o[i])>.0001f)fail++;
 }
 float a[16]{},b[16]{},o[16];a[0]=a[5]=a[10]=a[15]=b[10]=b[15]=1;b[1]=-1;b[4]=1;float old=.5f;float oldScale=std::sqrt(old*old+old*old);pose_blend::mix(a,b,.5f,o);
 printf("90-degree stance negative control: old scale %.6f, repaired %.6f\n",oldScale,std::sqrt(o[0]*o[0]+o[1]*o[1]));printf("Pose rotation/scale, half-turns, endpoints, aliasing: %d failures\n",fail);return fail?1:0;
}
