#pragma once
#include <cmath>
#include <cstring>
#include <cstdint>
namespace pose_blend {
// Model-space row matrices. Interpolate rotation on the unit sphere, never
// matrix coefficients: coefficient lerp shrinks limbs during stance fades.
inline bool decompose(const float* m,float* scale,float* q){
 float r[9];for(int i=0;i<3;i++){double n=0;for(int j=0;j<3;j++)n+=double(m[i*4+j])*m[i*4+j];scale[i]=float(std::sqrt(n));if(!std::isfinite(scale[i])||scale[i]<1e-6f)return false;for(int j=0;j<3;j++)r[i*3+j]=m[i*4+j]/scale[i];}
 for(int i=0;i<3;i++)for(int j=i+1;j<3;j++){float d=0;for(int k=0;k<3;k++)d+=r[i*3+k]*r[j*3+k];if(std::fabs(d)>.01f)return false;}
 float det=r[0]*(r[4]*r[8]-r[5]*r[7])-r[1]*(r[3]*r[8]-r[5]*r[6])+r[2]*(r[3]*r[7]-r[4]*r[6]);if(det<.99f)return false;
 float tr=r[0]+r[4]+r[8];
 if(tr>0){float s=2*std::sqrt(tr+1);q[3]=s/4;q[0]=(r[7]-r[5])/s;q[1]=(r[2]-r[6])/s;q[2]=(r[3]-r[1])/s;}
 else{int i=r[4]>r[0]?1:0;if(r[8]>r[4*i])i=2;int j=(i+1)%3,k=(i+2)%3;float s=2*std::sqrt(1+r[4*i]-r[4*j]-r[4*k]);q[i]=s/4;q[j]=(r[3*i+j]+r[3*j+i])/s;q[k]=(r[3*i+k]+r[3*k+i])/s;q[3]=(r[3*k+j]-r[3*j+k])/s;}
 return true;
}
inline void mix(const float* a,const float* b,float t,float* out){
 if(t<=0){std::memmove(out,a,64);return;}if(t>=1){std::memmove(out,b,64);return;}
 float sa[3],sb[3],qa[4],qb[4],o[16];
 if(!decompose(a,sa,qa)||!decompose(b,sb,qb)){
  // Hidden/degenerate authored joints are not valid rotations. Preserve one
// intact endpoint rather than invent a singular intermediate transform.
  std::memmove(out,t<.5f?a:b,64);return;
 }
 float dot=0;for(int i=0;i<4;i++)dot+=qa[i]*qb[i];if(dot<0){dot=-dot;for(float& x:qb)x=-x;}dot=dot>1?1:dot;
 float wa=1-t,wb=t;if(dot<.9995f){float angle=std::acos(dot),s=std::sin(angle);wa=std::sin((1-t)*angle)/s;wb=std::sin(t*angle)/s;}
 float q[4],norm=0;for(int i=0;i<4;i++){q[i]=wa*qa[i]+wb*qb[i];norm+=q[i]*q[i];}norm=std::sqrt(norm);for(float& v:q)v/=norm;
 float x=q[0],y=q[1],z=q[2],w=q[3];float r[9]={1-2*(y*y+z*z),2*(x*y-z*w),2*(x*z+y*w),2*(x*y+z*w),1-2*(x*x+z*z),2*(y*z-x*w),2*(x*z-y*w),2*(y*z+x*w),1-2*(x*x+y*y)};
 for(int i=0;i<3;i++){float s=sa[i]+t*(sb[i]-sa[i]);for(int j=0;j<3;j++)o[4*i+j]=r[3*i+j]*s;o[4*i+3]=a[4*i+3];}for(int j=0;j<3;j++)o[12+j]=a[12+j]+t*(b[12+j]-a[12+j]);o[15]=a[15];std::memcpy(out,o,64);
}
// Scratch is retained by the caller: no allocations on animation jobs. Parent
// indices need not precede children; invalid/cyclic chains keep the old blend.
template<int Capacity> struct Scratch {
 float before[Capacity*16]; uint8_t state[Capacity]; int chain[Capacity];
};
template<int Capacity> inline void mixPose(float* pose,const float* ref,float t,
 const int16_t* parent,int count,const uint8_t* selected,Scratch<Capacity>& work){
 if(count<=0 || count>Capacity)return;
 if(t<=0)return;
 if(t>=1){for(int j=0;j<count;j++)if(!selected || selected[j])std::memmove(pose+16*j,ref+16*j,64);return;}
 std::memcpy(work.before,pose,size_t(count)*64);
 for(int j=0;j<count;j++) {
  work.state[j]=0;
  if(!selected || selected[j])mix(work.before+16*j,ref+16*j,t,pose+16*j);
 }
 if(!parent)return;
 auto active=[&](int j){return !selected || selected[j];};
 auto apply=[&](int j)->bool {
  const int p=parent[j];
  if(!active(j) || p<0 || p>=count || !active(p))return true;
  if(work.state[p]!=2)return false;
  const float *a=work.before+16*p,*b=ref+16*p,*c=pose+16*p;
  float sc[3],q[4];
  if(!decompose(a,sc,q)||!decompose(b,sc,q)||!decompose(c,sc,q))return false;
  if(!decompose(work.before+16*j,sc,q)||!decompose(ref+16*j,sc,q))return false;
  // The endpoints already contain authored bone length/scale. Interpolate
  // their offsets in the parent's frame, then place them through its blended
  // frame. Model-space position lerp cuts across a rotating bone's arc.
  float v[3]{};
  for(int r=0;r<3;r++) {
   float da=0,db=0,aa=0,bb=0;
   for(int k=0;k<3;k++) {
    da+=(work.before[16*j+12+k]-a[12+k])*a[4*r+k];
    db+=(ref[16*j+12+k]-b[12+k])*b[4*r+k];
    aa+=a[4*r+k]*a[4*r+k];bb+=b[4*r+k]*b[4*r+k];
   }
   v[r]=(1-t)*da/aa+t*db/bb;
   if(!std::isfinite(v[r]))return false;
  }
  float out[3];for(int k=0;k<3;k++) {
   out[k]=c[12+k];for(int r=0;r<3;r++)out[k]+=v[r]*c[4*r+k];
   if(!std::isfinite(out[k]))return false;
  }
  std::memcpy(pose+16*j+12,out,sizeof out);return true;
 };
 for(int j=0;j<count;j++) {
  if(work.state[j])continue;
  int n=0,p=j;
  while(p>=0 && p<count && work.state[p]==0) {
   work.state[p]=1;work.chain[n++]=p;
   const int next=parent[p];
   if(!active(p) || next<0 || next>=count || !active(next)){p=-1;break;}
   p=next;
  }
  const bool cycle=p>=0 && p<count && work.state[p]==1;
  while(n){const int q=work.chain[--n];work.state[q]=!cycle && apply(q)?2:3;}
 }
}
}
