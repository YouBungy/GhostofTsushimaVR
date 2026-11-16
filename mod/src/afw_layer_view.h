#pragma once
#include <cmath>
// A depthless layer supports rotational reprojection, not invented translation.
namespace afw_layer_view {
struct Mapping { float rotation[12]{}, sourceTan[4]{}, targetTan[4]{}; };
template<class Pose> bool rotation(const Pose& p,float r[3][3]) {
 double n=0;for(float v:p.q){if(!std::isfinite(v))return false;n+=double(v)*v;}
 if(!(n>1e-12))return false;float q[4];for(int i=0;i<4;i++)q[i]=float(p.q[i]/sqrt(n));
 const float x=q[0],y=q[1],z=q[2],w=q[3];
 r[0][0]=1-2*(y*y+z*z);r[0][1]=2*(x*y-z*w);r[0][2]=2*(x*z+y*w);
 r[1][0]=2*(x*y+z*w);r[1][1]=1-2*(x*x+z*z);r[1][2]=2*(y*z-x*w);
 r[2][0]=2*(x*z-y*w);r[2][1]=2*(y*z+x*w);r[2][2]=1-2*(x*x+y*y);return true;
}
template<class Pose> bool build(const Pose& layer,const Pose& raw,const Pose& published,const Pose& dst,const float* sf,const float* df,Mapping& out) {
 float l[3][3],r[3][3],p[3][3],d[3][3],change[3][3]{},ls[3][3]{};
 if(!rotation(layer,l)||!rotation(raw,r)||!rotation(published,p)||!rotation(dst,d))return false;
 for(int i=0;i<3;i++)for(int j=0;j<3;j++)for(int k=0;k<3;k++)change[i][j]+=p[i][k]*r[j][k];
 float distance2=0;
 for(int i=0;i<3;i++) {float x=published.p[i]-dst.p[i];for(int k=0;k<3;k++)x+=change[i][k]*(layer.p[k]-raw.p[k]);if(!std::isfinite(x))return false;distance2+=x*x;}
 if(distance2>1e-6f)return false; // >1 mm translation has no defensible depthless correction
 for(int i=0;i<3;i++)for(int j=0;j<3;j++)for(int k=0;k<3;k++)ls[i][j]+=change[i][k]*l[k][j];
 out=Mapping{};
 for(int i=0;i<3;i++)for(int j=0;j<3;j++)for(int k=0;k<3;k++)out.rotation[4*i+j]+=ls[k][i]*d[k][j];
 for(int i=0;i<4;i++){if(!std::isfinite(sf[i])||!std::isfinite(df[i])||fabsf(sf[i])>=1.5707f||fabsf(df[i])>=1.5707f)return false;out.sourceTan[i]=tanf(sf[i]);out.targetTan[i]=tanf(df[i]);}
 return out.sourceTan[1]>out.sourceTan[0] && out.sourceTan[2]>out.sourceTan[3] && out.targetTan[1]>out.targetTan[0] && out.targetTan[2]>out.targetTan[3];
}
inline bool uv(const Mapping& m,float u,float v,float& x,float& y,float& depthScale) {
 const float ray[3]={m.targetTan[0]+u*(m.targetTan[1]-m.targetTan[0]),m.targetTan[2]-v*(m.targetTan[2]-m.targetTan[3]),-1};float s[3]{};
 for(int i=0;i<3;i++)for(int j=0;j<3;j++)s[i]+=m.rotation[4*i+j]*ray[j];
 depthScale=-s[2];if(!(depthScale>1e-5f))return false;
 x=(s[0]/depthScale-m.sourceTan[0])/(m.sourceTan[1]-m.sourceTan[0]);y=(m.sourceTan[2]-s[1]/depthScale)/(m.sourceTan[2]-m.sourceTan[3]);
 return x>=0 && x<1 && y>=0 && y<1;
}
}
