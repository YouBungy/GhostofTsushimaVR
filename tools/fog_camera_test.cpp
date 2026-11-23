#include "../mod/src/fog_camera.h"
#include <cstdio>
#include <limits>
#include <initializer_list>
static int errors=0;
static void check(bool b,const char *s){if(!b){std::printf("FAIL %s\n",s);++errors;}}
static bool inverse(const float *p,float *q){double a[4][8]{};for(int i=0;i<4;i++)for(int j=0;j<4;j++){a[i][j]=p[i*4+j];a[i][4+j]=i==j;}
for(int i=0;i<4;i++){int pivot=i;for(int j=i+1;j<4;j++)if(std::fabs(a[j][i])>std::fabs(a[pivot][i]))pivot=j; if(std::fabs(a[pivot][i])<1e-12)return false;
for(int j=0;j<8;j++){double t=a[i][j];a[i][j]=a[pivot][j];a[pivot][j]=t;}double d=a[i][i];for(double &v:a[i])v/=d;
for(int k=0;k<4;k++)if(k!=i){d=a[k][i];for(int j=0;j<8;j++)a[k][j]-=d*a[i][j];}}
for(int i=0;i<4;i++)for(int j=0;j<4;j++)q[i*4+j]=(float)a[i][4+j];return true;}
int main(){
for(float dx:{-6.4f,6.4f})for(float shift:{-0.3f,0.2f}){
float p[16]={1.2f,0,0,0, 0,1.1f,0,0, shift,0.11f,-0.00001f,1, -dx*1.2f,0,10,0};float q[16];check(inverse(p,q),"inverse fixture");float before[16];std::memcpy(before,p,64);float o[4]={100,200,300,1},oldO[4];std::memcpy(oldO,o,16);
check(fog_camera::rebase(p,q,o,25),"right eye rebase");check(o[3]==1,"homogeneous position retained");check(std::fabs(q[8])+std::fabs(q[9])+std::fabs(q[10])<1e-5f,"view-origin offset removed from inverse");
for(float z:{20.f,1000.f,100000.f})for(float x:{-100.f,0.f,100.f}){
float world[4]={x,20,z,1};for(int j=0;j<4;j++){double a=before[12+j],b=p[12+j];for(int k=0;k<3;k++){a+=(world[k]-oldO[k])*before[k*4+j];b+=(world[k]-o[k])*p[k*4+j];}check(std::fabs(a-b)<0.03,"absolute world projection unchanged");}}
for(int i=0;i<4;i++)for(int j=0;j<4;j++){double v=0;for(int k=0;k<4;k++)v+=double(p[4*i+k])*q[4*k+j];check(std::fabs(v-(i==j))<2e-5,"inverse remains inverse");}
check(!fog_camera::rebase(p,q,o,25),"already centered remains unchanged");
}
float id[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1},orig[3]={0,0,0};check(!fog_camera::rebase(id,id,orig,25),"orthographic rejected");
float bad[16]{};bad[11]=1;bad[8]=100;check(!fog_camera::rebase(id,bad,orig,25),"excessive offset rejected");bad[8]=std::numeric_limits<float>::quiet_NaN();check(!fog_camera::rebase(id,bad,orig,25),"NaN rejected");
std::printf("fog camera: %d failures\n",errors);return errors?1:0;}
