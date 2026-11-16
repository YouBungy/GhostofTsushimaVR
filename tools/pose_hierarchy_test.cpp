#include "../mod/src/pose_blend.h"
#include <cstdio>
#include <chrono>
static void matrix(float* m,float a,float x,float y){
 std::memset(m,0,64);m[0]=m[5]=std::cos(a);m[1]=std::sin(a);m[4]=-m[1];m[10]=m[15]=1;m[12]=x;m[13]=y;
}
static float length(const float* p,int a,int b){float x=p[16*a+12]-p[16*b+12],y=p[16*a+13]-p[16*b+13];return std::hypot(x,y);}
int main(){int fails=0;pose_blend::Scratch<8> w{};const int16_t parent[4]={-1,0,1,2};
 for(float angle:{.1f,1.57079633f,3.14159265f,-2.1f})for(float t:{0.f,.1f,.5f,.9f,1.f}){
  float a[64],b[64],old[64];for(int j=0;j<4;j++){matrix(a+16*j,0,j*30.f,0);matrix(b+16*j,angle,10+j*30*std::cos(angle),20+j*30*std::sin(angle));pose_blend::mix(a+16*j,b+16*j,t,old+16*j);}
  pose_blend::mixPose(a,b,t,parent,4,nullptr,w);
  for(int j=1;j<4;j++)if(std::fabs(length(a,j,j-1)-30)>.0001f)fails++;
  if(angle>1.5f&&angle<1.6f&&t==.5f)printf("90-degree rigid stance: old bone %.6f cm, hierarchical %.6f cm (authored30)\n",length(old,1,0),length(a,1,0));
 }
 // Non-topological parent order and non-unit authored scales.
 {float a[48],b[48];int16_t par[3]={2,-1,1};for(int j=0;j<3;j++){float x=j==1?0:j==2?30:60;matrix(a+16*j,0,x,0);matrix(b+16*j,1.57079633f,0,x);for(int k:{0,1,4,5,10}){a[16*j+k]*=2;b[16*j+k]*=2;}}
 pose_blend::mixPose(a,b,.5f,par,3,nullptr,w);if(std::fabs(length(a,0,2)-30)>.001f||std::fabs(length(a,2,1)-30)>.001f)fails++;}
 // Excluded roots/props remain byte-identical; boundaries retain old behavior.
 {float a[48],b[48],before[48],old[48];uint8_t chosen[3]={0,1,0};for(int j=0;j<3;j++){matrix(a+16*j,0,j*30,0);matrix(b+16*j,1.57f,0,j*30);pose_blend::mix(a+16*j,b+16*j,.5f,old+16*j);}std::memcpy(before,a,sizeof a);
 pose_blend::mixPose(a,b,.5f,parent,3,chosen,w);if(std::memcmp(a,before,64)||std::memcmp(a+32,before+32,64)||std::memcmp(a+16,old+16,64))fails++;}
 // Cycles cannot hang or alter the established fallback.
 {float a[32],b[32],old[32];int16_t par[2]={1,0};for(int j=0;j<2;j++){matrix(a+16*j,0,j*30,0);matrix(b+16*j,1.57f,0,j*30);pose_blend::mix(a+16*j,b+16*j,.5f,old+16*j);}pose_blend::mixPose(a,b,.5f,par,2,nullptr,w);if(std::memcmp(a,old,sizeof a))fails++;}
 // Cost of an active transition on a larger-than-Jin 1024-joint pose. This is
 // CPU-only throughput, not a frame-rate claim; full held poses bypass it.
 {static pose_blend::Scratch<1024> scratch;static float a[16384],b[16384],out[16384];static int16_t par[1024];
 for(int j=0;j<1024;j++){matrix(a+16*j,.1f,j%32,j/32);matrix(b+16*j,.4f,j%32+.3f,j/32+.2f);par[j]=j?j-1:-1;}
 for(int mode=0;mode<2;mode++){auto start=std::chrono::steady_clock::now();
 for(int i=0;i<200;i++){std::memcpy(out,a,sizeof a);if(mode)pose_blend::mixPose(out,b,.5f,par,1024,nullptr,scratch);else for(int j=0;j<1024;j++)pose_blend::mix(out+16*j,b+16*j,.5f,out+16*j);}
 double ms=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-start).count()/200;printf("1024-joint transition %s %.4f ms/pass (last %.3f)\n",mode?"hierarchical":"previous",ms,out[16380]);}}
 printf("Hierarchical stance lengths, endpoints, scale, order, exclusions, cycle safety: %d failures\n",fails);return fails?1:0;
}
