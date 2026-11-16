// The displaced second hand outline: the held image (this eye's last picture) calls a rim of its old hand WORLD
// (its drawn mask missed those texels). The hand has since moved 3 cm away from the eye. The fresh eye draws the hand
// where the old rim's points now project, so the stale test - "the fresh eye sees past it" - never fires (guide 9.8:
// a fresh foreground sample does not make the world stale) and the ladder paints the OLD rim beside the new hand as
// untinted class 1. afw_r3_fresh_hand_owns rejects a held world sample that lies ON the fresh image's drawn hand.
#include "../mod/src/afwseed.h"
#include <cstdio>
using namespace afwref;
int main(){
 const int W=512,H=64;float k[88]{};
 for(int c=0;c<3;c++){float*p=k+20*c;p[3]=.1f;p[4]=p[9]=p[14]=1;p[16]=-1;p[17]=1;p[18]=.125f;p[19]=-.125f;}
 k[0]=.064f;                                   // the fresh eye A sits 64 mm to the side; B (held) and the target share the other eye
 k[60]=k[64]=k[66]=W;k[61]=k[65]=k[67]=H;
 auto dep=[](float z,bool hand){return (asU(.1f/z)&~63u)|(hand?32u:0u);};
 std::vector<float> ca(W*H*3,0),cb(W*H*3,0);std::vector<u32> za(W*H,dep(6,false)),zb(W*H,dep(6,false));
 for(int i=0;i<W*H;i++){ca[3*i+2]=1;cb[3*i]=1;}                                   // fresh world blue, held world red
 const int rim0=299,rim1=300;                                                      // the old hand's unmasked rim in the held image: green, 0.40 m
 for(int y=0;y<H;y++)for(int x=rim0;x<=rim1;x++){zb[y*W+x]=dep(.40f,false);cb[3*(y*W+x)]=0;cb[3*(y*W+x)+1]=1;}
 // where the fresh eye sees a point of the target's column x at distance z: brute force through the mirror's own projection
 const K kk{k};
 auto toA=[&](int x,float z){const f2 uv{(x+.5f)/W,.5f};const f3 w=rotR(kk,CB_,ray(kk,CB_,uv));const f3 P=pos(kk,CB_)+w*z;const f3 q=rotT(kk,CA_,P-pos(kk,CA_));return proj(kk,CA_,q).x*W;};
 const int a1=(int)floorf(toA(rim1,.40f))+1,a0=a1-60;                              // the fresh hand: yellow, drawn-mask bit, 0.43 m (moved 3 cm away), covering the rim's projection
 for(int y=0;y<H;y++)for(int x=a0;x<=a1;x++)if(x>=0&&x<W){za[y*W+x]=dep(.43f,true);ca[3*(y*W+x)]=1;ca[3*(y*W+x)+1]=1;ca[3*(y*W+x)+2]=0;}
 Src a{{W,H,ca.data()},{W,H,za.data()}},b{{W,H,cb.data()},{W,H,zb.data()}};Out o;int errors=0;
 auto test=[&](const char*n,bool ok){printf("%s: %s\n",n,ok?"PASS":"FAIL");errors+=!ok;};
 auto count=[&](afwseed::SCfg cfg,int&ghost,int&heldWorld,int&hand){afwseed::SStats st;afwseed::warpS(k,a,b,true,true,cfg,o,st);ghost=heldWorld=hand=0;
  for(int y=8;y<H-8;y++)for(int x=0;x<W;x++){const float*c=&o.c[3*(y*W+x)];
   if(c[1]>.6f&&c[0]<.4f)ghost++; else if(c[0]>.6f&&c[1]<.4f)heldWorld++; else if(c[0]>.6f&&c[1]>.6f)hand++;}};
 afwseed::SCfg on,off;off.disabled|=afw_live::FreshHandOwns;int g0,w0,h0,g1,w1,h1;
 count(off,g0,w0,h0);count(on,g1,w1,h1);
 printf("old-rim pixels shown: key off %d, key on %d | held world pixels %d -> %d | fresh hand pixels %d -> %d\n",g0,g1,w0,w1,h0,h1);
 test("negative control: without the rule the old rim is painted beside the moved hand",g0>=(H-16));
 test("the old hand rim is no longer painted",g1==0);
 test("the fresh hand is unchanged",h1==h0&&h0>0);
 test("held world, including what the fresh hand hides, is still taken from the held image",w1>=w0);
 // a real world surface far behind the fresh hand must stay: same fixture, the 'rim' moved back to 2 m
 for(int y=0;y<H;y++)for(int x=rim0;x<=rim1;x++)zb[y*W+x]=dep(2.f,false);
 for(int y=0;y<H;y++)for(int x=0;x<W;x++){const int f0=(int)floorf(toA(rim0,2.f));const bool h=x>=f0-20&&x<=f0+40;   /* hides the strip from the fresh eye; its own picture lands beside the strip */za[y*W+x]=dep(h?.43f:6.f,h);float*c=&ca[3*(y*W+x)];c[0]=h;c[1]=h;c[2]=!h;}
 count(off,g0,w0,h0);count(on,g1,w1,h1);
 printf("world strip 2 m behind the hand: shown %d -> %d\n",g0,g1);
 test("world behind the fresh hand is not rejected (guide 9.8 rule 3 kept)",g1==g0&&g0>0);
 // without the drawn mask on both images the rule must not act (a distance band is not a hand)
 { afwseed::SStats st;afwseed::SCfg cfg;for(int y=0;y<H;y++)for(int x=rim0;x<=rim1;x++)zb[y*W+x]=dep(.40f,false);
   for(int y=0;y<H;y++)for(int x=0;x<W;x++){const bool h=x>=a0&&x<=a1;za[y*W+x]=dep(h?.43f:6.f,h);float*c=&ca[3*(y*W+x)];c[0]=h;c[1]=h;c[2]=!h;}
   afwseed::warpS(k,a,b,false,false,cfg,o,st);Out p=o;cfg.disabled|=afw_live::FreshHandOwns;afwseed::warpS(k,a,b,false,false,cfg,o,st);
   test("no drawn mask: the key changes nothing",p.c==o.c); }
 return errors?1:0;
}
