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
    // A moving/turning animated neck must not move a headset-owned hat. Test
    // translation and all rotation axes, mixed weights and a real inverse bind.
    for(unsigned j=0;j<3;++j){identity(pose+j*16);pose[j*16+14]=100+j*20;
        bind[j*12+3]=bind[j*12+7]=0;bind[j*12+11]=-float(100+j*20);}
    check(saved.capture(100,3,pose,3,0,head,2,false,1),"headset capture with rig head identity");
    identity(world);float hmd[16];identity(hmd);hmd[12]=7;hmd[13]=9;hmd[14]=170;
    const float zero[3]{},eyeOffset[3]={3,-2,0};float aligned[36],again[36];
    check(saved.build(100,3,pose,3,bind,world,zero,0,100,aligned,hmd,eyeOffset),"headset attachment");
    check(near(aligned[15],4)&&near(aligned[19],11)&&near(aligned[23]+120,170),"authored head sits at headset eye reference");
    pose[0]=0;pose[1]=1;pose[4]=-1;pose[5]=0;pose[12]=40;pose[13]=50;pose[14]=70;
    check(saved.build(100,3,pose,3,bind,world,zero,0,100,again,hmd,eyeOffset),"animated neck with fixed headset");
    for(unsigned j=12;j<36;++j)check(near(aligned[j],again[j]),"head joints independent of body animation");
    // Real hat assets need not be weighted solely to the head. Running can
    // change their accessory/cloth and neck influences relative to the head.
    // Recapture the native animated pose, as production does each simulation.
    float animated[48];std::memcpy(animated,pose,sizeof animated);
    animated[44]+=19;animated[45]-=7;animated[46]+=11;
    animated[16]*=.94f;animated[21]*=1.06f;animated[26]*=.97f;
    check(saved.capture(100,3,animated,3,0,head,2,false,1),"recapture running accessory pose");
    check(saved.build(100,3,animated,3,bind,world,zero,0,100,again,hmd,eyeOffset),"rigid hat during running");
    for(unsigned j=0;j<36;++j)check(near(aligned[j],again[j]),"all hat weights stay fixed to the headset during animation");
    std::memset(animated,0,12*sizeof(float));
    check(saved.build(100,3,animated,3,bind,world,zero,0,100,again,hmd,eyeOffset),"collapsed animated neck cannot revoke rigid hat placement");
    for(unsigned j=0;j<36;++j)check(near(aligned[j],again[j]),"headset hat is independent of collapsed body neck");
    check(!saved.build(100,3,animated,3,bind,world,zero,0,100,again,hmd,eyeOffset,true),"shadow head still requires a valid native neck transform");
    // The actual job receives the native pose BEFORE hiding the face.
    // A neck can already be collapsed at that point on a transition.
    check(saved.capture(100,3,animated,3,0,head,2,false,1),"capture rigid head while native neck is collapsed");
    check(saved.build(100,3,animated,3,bind,world,zero,0,100,again,hmd,eyeOffset),"render rigid hat on collapsed input tick");
    for(unsigned j=0;j<36;++j)check(near(aligned[j],again[j]),"same head and known structural neck keep the hat rigid");
    check(!saved.build(100,3,pose,3,bind,world,zero,0,100,again,hmd,eyeOffset,true),"missing captured neck cannot restore a face shadow using stale transforms");
    check(saved.capture(100,3,pose,3,0,head,2,false,1),"restore captured pose for shadow checks");
    float hidden[48];std::memcpy(hidden,pose,sizeof hidden);std::memset(hidden+32,0,48);
    check(saved.capture(100,3,hidden,3,0,head,2,false,1),"native hidden accessory captured");
    check(saved.build(100,3,hidden,3,bind,world,zero,0,100,again,hmd,eyeOffset),"hidden influence retained in rigid hat");
    for(unsigned r=0;r<3;++r)for(unsigned c=0;c<3;++c)check(again[24+r*4+c]==0,"do not resurrect natively hidden gear");
    check(saved.capture(100,3,pose,3,0,head,2,false,1),"restore visibility for remaining checks");
    for(unsigned axis=0;axis<3;++axis){
        identity(hmd);const unsigned a=(axis+1)%3,b=(axis+2)%3;
        hmd[a*4+a]=hmd[b*4+b]=0;hmd[a*4+b]=1;hmd[b*4+a]=-1;hmd[14]=170;
        check(saved.build(100,3,pose,3,bind,world,zero,.08f,100,again,hmd,eyeOffset),"headset yaw/pitch/roll plus local up offset");
        for(unsigned r=0;r<3;++r){
            // Transform the head joint's authored bind position (0,0,120).
            const float position=again[12+r*4+2]*120+again[12+r*4+3];
            const float expected=hmd[12+r]-hmd[r]*3+hmd[4+r]*2+hmd[8+r]*8;
            check(near(position,expected),"head pivot and offset rotate about headset, not neck");
        }
    }
    check(!saved.build(100,3,pose,3,bind,world,zero,0,100,again,hmd,nullptr),"incomplete head placement refused");
    check(saved.build(100,3,pose,3,bind,world,zero,0,100,again,hmd,eyeOffset,true),"shadow-only restored head");
    float nativeRoot[12];check(skin_palette_math::build(pose,bind,world,zero,nativeRoot),"native shadow root");
    for(unsigned j=0;j<12;++j)check(near(again[j],nativeRoot[j]),"shadow body joints remain native");
    // A head-mounted point must triangulate to one world position through
    // both eye views. Same-frame shares the LEFT gather origin; AER has a
    // separate origin per render. Test nonzero IPD, translation and all axes,
    // rather than merely accepting the same descriptor in both eyes.
    for(unsigned axis=0;axis<3;++axis){
        identity(hmd);const unsigned a=(axis+1)%3,b=(axis+2)%3;
        const float c=std::cos(.47f),s=std::sin(.47f);
        hmd[a*4+a]=hmd[b*4+b]=c;hmd[a*4+b]=s;hmd[b*4+a]=-s;
        hmd[12]=31;hmd[13]=-47;hmd[14]=173;
        float eyes[2][3];for(unsigned e=0;e<2;++e)for(unsigned r=0;r<3;++r)
            eyes[e][r]=hmd[12+r]+hmd[4+r]*(e?3.2f:-3.2f);
        const float vertex[3]={25,0,128}; // eight cm above the authored head pivot
        for(unsigned sharedOrigin=0;sharedOrigin<2;++sharedOrigin){
            float screen[2][2];
            for(unsigned e=0;e<2;++e){
                const float *gather=eyes[sharedOrigin?0:e];
                identity(world);world[12]=-gather[0];world[13]=-gather[1];world[14]=-gather[2];
                float localHead[16];std::memcpy(localHead,hmd,64);
                for(unsigned r=0;r<3;++r)localHead[12+r]-=gather[r];
                check(saved.build(100,3,pose,3,bind,world,zero,.05f,100,again,localHead,zero),"per-eye camera-relative hat palette");
                float relative[3];
                for(unsigned r=0;r<3;++r){
                    const float rendered=again[12+r*4]*vertex[0]+again[13+r*4]*vertex[1]+
                        again[14+r*4]*vertex[2]+again[15+r*4];
                    const float expected=hmd[12+r]+hmd[r]*25+hmd[8+r]*13;
                    check(near(rendered+gather[r],expected),"both eyes reconstruct the same headset-attached vertex");
                    relative[r]=rendered-(eyes[e][r]-gather[r]);
                }
                float camera[3]{};for(unsigned k=0;k<3;++k)for(unsigned r=0;r<3;++r)camera[k]+=hmd[k*4+r]*relative[r];
                screen[e][0]=camera[1]/camera[0];screen[e][1]=camera[2]/camera[0];
            }
            check(near(screen[0][1],screen[1][1]),"no vertical stereo mismatch in headwear");
            check(near(screen[0][0]-screen[1][0],6.4f/25.f),"hat keeps the correct IPD disparity instead of two eye-centered copies");
        }
    }
    std::puts("headwear: private palette, relative neck, unchanged CPU pose, vertical offset, epochs PASS");
}
