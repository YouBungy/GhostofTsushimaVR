#include "../mod/src/afw_layer_view.h"
#include <cstdio>
struct Pose{float q[4]{0,0,0,1},p[3]{};};
int main(){using namespace afw_layer_view;Pose l,a,p,d;float sf[4]={-.7f,1.0f,.8f,-.9f},df[4]={-.9f,.9f,.9f,-.9f};Mapping m;int errors=0;auto test=[&](const char*n,bool b){printf("%s: %s\n",n,b?"PASS":"FAIL");errors+=!b;};float x,y,z;
 test("identity setup",build(l,a,p,d,sf,sf,m));test("identity pixel",uv(m,.2f,.6f,x,y,z)&&fabsf(x-.2f)<1e-6f&&fabsf(y-.6f)<1e-6f);
 test("asymmetric FOV setup",build(l,a,p,d,sf,df,m));test("asymmetric FOV is not same-pixel copy",uv(m,.5f,.5f,x,y,z)&&fabsf(x-.5f)>.05f);
 p.p[0]=d.p[0]=4;test("common anchor rebase is not physical translation",build(l,a,p,d,sf,df,m));
 d.p[0]+=.01f;test("translation refuses invented particle depth",!build(l,a,p,d,sf,df,m));d.p[0]=4;
 d.q[1]=sinf(.15f);d.q[3]=cosf(.15f);test("head rotation maps layer rays",build(l,a,p,d,sf,df,m)&&uv(m,.5f,.5f,x,y,z)&&fabsf(z-cosf(.3f))<1e-5f);
 test("unseen source coverage is not edge-clamped",!uv(m,0,.5f,x,y,z));
 d.q[0]=NAN;test("invalid camera refuses layer",!build(l,a,p,d,sf,df,m));return errors?1:0;
}
