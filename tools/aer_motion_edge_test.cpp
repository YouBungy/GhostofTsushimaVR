#include <cmath>
#include <cstdint>
#include <cstdio>
using u32=uint32_t; using u64=uint64_t;
#define GOTVR_MVFIX_MATH_ONLY
#include "../mod/src/mvfix.h"
// Simulated left motion is sampled by the frozen right. A subpixel shift puts
// the closest left pixel behind a moving silhouette. Another tap is on it.
int main(){
    float id[12]={1,0,0,0, 0,1,0,0, 0,0,0,1},ox=0,oy=0;
    auto silhouette=[](int x,int,float& mx,float& my,float& d){
        mx=x==40?.07f:.30f;my=0;d=x==40?.5f:.05f;
    };
    const int edge=mvfix::aerRight(id,id,id,128.f,128.f,41.15f/128.f,42.5f/128.f,.5f,silhouette,ox,oy);
    bool ok=edge==1 && std::fabs(ox-.07f)<1e-5f;std::printf("right eye silhouette %.4f expected 0.0700; ",ox);
    auto linear=[](int x,int,float& mx,float& my,float& d){
        mx=float(x)*.001f;my=0;d=.5f;
    };
    const int ramp=mvfix::aerRight(id,id,id,128.f,128.f,40.75f/128.f,42.5f/128.f,.5f,linear,ox,oy);
    ok&=ramp==1&&std::fabs(ox-.04025f)<1e-6f;std::printf("subpixel motion %.5f expected 0.04025\n",ox);
    auto hidden=[](int,int,float& mx,float& my,float& d){mx=.7f;my=0;d=.01f;};
    ok&=mvfix::aerRight(id,id,id,128.f,128.f,.4f,.4f,.5f,hidden,ox,oy)==0 && ox==0 && oy==0;
    return ok?0:1;
}

