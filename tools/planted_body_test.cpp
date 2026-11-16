
#include <cstdio>
#include "../mod/src/fbik.h"
#include <cstdlib>
#include <initializer_list>
void check(bool b,const char*m){if(!b){printf("FAIL %s\n",m);exit(1);}}
int main(){for(float scale:{.5f,1.f,2.f})for(float delta:{-200.f,-70.f,-45.f,-20.f,-1.f,0.f,1.f,5.f,50.f}){
 float p[7*16]{};fbik::Leg legs[2]{};
 for(int j=0;j<7;j++)p[j*16]=p[j*16+5]=p[j*16+10]=p[j*16+15]=1;
 for(int h=0;h<2;h++){auto &l=legs[h];int a=1+h*3;l.hip=a;l.knee=a+1;l.foot=a+2;
 for(int k=0;k<3;k++){p[(a+k)*16+13]=(h?-10.f:10.f)*scale;p[(a+k)*16+12]=(k==1?10.f:0.f)*scale;p[(a+k)*16+14]=(k==0?85.f:k==1?45.f:0.f)*scale;for(int j=k;j<3;j++)l.sub[k][l.nSub[k]++]=a+j;}
 l.thigh=sqrtf(1700.f)*scale;l.shin=sqrtf(2125.f)*scale;}
 float before[7*16];memcpy(before,p,sizeof p);
 float got=fbik::offsetBodyPlanted(p,7,legs,delta*scale,0);
 check(std::isfinite(got),"finite shift");
 for(int h=0;h<2;h++){auto &l=legs[h];for(int k=0;k<3;k++)check(fabsf(p[l.foot*16+12+k]-before[l.foot*16+12+k])<.002f*scale,"feet stay planted");
 for(int k=0;k<12;k++)check(fabsf(p[l.foot*16+k]-before[l.foot*16+k])<.0001f,"foot basis unchanged");
 for(int bone=0;bone<2;bone++){const float *a=fbik::P(p,bone?l.knee:l.hip),*b=fbik::P(p,bone?l.foot:l.knee);float d[3]={a[0]-b[0],a[1]-b[1],a[2]-b[2]};check(fabsf(fbik::len3f(d)-(bone?l.shin:l.thigh))<.002f*scale,"leg lengths unchanged");}}
 }
 puts("PASS planted body offset: feet, orientation, bone lengths, reach limits, three scales");}
