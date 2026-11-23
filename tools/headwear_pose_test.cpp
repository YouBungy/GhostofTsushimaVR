#include "../mod/src/headwear_pose.h"
#include <cstdlib>
static void check(bool yes,const char *why){if(!yes){std::fprintf(stderr,"FAIL: %s\n",why);std::exit(1);}}
static void identity(float *p){std::memset(p,0,64);p[0]=p[5]=p[10]=p[15]=1;}
static bool near(float a,float b){return std::fabs(a-b)<.0001f;}
int main(){
    { const int16_t parents[]={-1,0,1,2,0,4};const uint16_t hidden[]={2,3};
      check(headwear_pose::anchor(parents,6,3,hidden,2)==1,"hat follows anatomical ancestor, not unrelated collapse arm5");
      const uint16_t hiddenNeck[]={1,2,3};
      check(headwear_pose::anchor(parents,6,3,hiddenNeck,3)==0,"skip collapsed anatomical ancestors");
      int16_t bad[]={-1,2,1,2,0,4};
      check(headwear_pose::anchor(bad,6,3,hidden,2)==-1,"cyclic parents refused");
      check(headwear_pose::anchor(parents,6,6,hidden,2)==-1,"foreign head refused"); }
    float pose[3*16],bind[3*12]{};for(int j=0;j<3;++j){identity(pose+j*16);bind[j*12]=bind[j*12+5]=bind[j*12+10]=1;}
    pose[14]=100;pose[30]=120;pose[28]=5;pose[46]=130;pose[44]=8;
    const uint16_t head[]={1,2};headwear_pose::Saved saved;
    check(saved.capture(100,1,pose,3,0,head,2,false),"fresh head relative to neck");
    for(int j=1;j<3;++j){for(int k=0;k<12;++k)pose[j*16+k]=0;pose[j*16+12]=pose[j*16+13]=0;pose[j*16+14]=100;}
    // Existing body code rotates/translates the neck while the head stays hidden.
    pose[0]=0;pose[1]=1;pose[4]=-1;pose[5]=0;pose[12]=10;pose[13]=20;pose[14]=110;
    float before[48];std::memcpy(before,pose,sizeof pose);
    float world[16];identity(world);world[12]=1000;world[13]=2000;world[14]=3000;
    const float origin[]={999,1998,2997};float palette[36];
    check(saved.build(100,1,pose,3,bind,world,origin,0,100,palette),"private palette build");
    check(!saved.build(100,1,pose,3,bind,world,origin,0,100,pose),"cannot alias the CPU pose");
    check(!std::memcmp(before,pose,sizeof pose),"CPU collapse and body matrices byte identical");
    check(near(palette[12+3],11)&&near(palette[12+7],27)&&near(palette[12+11],133),"head follows final rotated neck");
    const float headZ=palette[23],neckZ=palette[11];
    check(saved.build(100,1,pose,3,bind,world,origin,.15f,100,palette),"up offset");
    check(near(palette[23]-headZ,15)&&near(palette[11]-neckZ,15),"mixed head/neck weights shift rigidly, game Z up");
    check(saved.capture(100,1,pose,3,0,head,2,true),"copied collapsed pose retains native relative head");
    check(saved.build(100,1,pose,3,bind,world,origin,0,100,palette)&&near(palette[23],headZ),"copied pose does not accumulate offset");
    check(!saved.build(101,1,pose,3,bind,world,origin,0,100,palette),"foreign owner refused");
    check(!saved.build(100,2,pose,3,bind,world,origin,0,100,palette),"stale epoch refused");
    check(!saved.capture(100,2,pose,3,0,head,2,true)&&!saved.have,"load cannot reuse old head");
    check(!saved.capture(100,2,pose,3,0,head,4,false),"invalid selection refused");
    std::puts("headwear: private palette, relative neck, unchanged CPU pose, vertical offset, epochs PASS");
}
