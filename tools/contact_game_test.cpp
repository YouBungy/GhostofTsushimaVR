#include <atomic>
#include <cassert>
#include <cstdio>
#include "../mod/src/contact_avatar.h"
#include "../mod/src/contact_control.h"
#include "../mod/src/contact_items.h"
#include "../mod/src/avatar_rig.h"
using u8=uint8_t;using u32=uint32_t;using u64=uint64_t;
static bool g_playFlat=false;static float g_armBodyA=0;
static struct {float unitsPerM=100;}g_cfg;
static u64 clockMs=1000;static u64 GetTickCount64(){return clockMs;}
static u64 fineNs=0;static u32 frameOffset=0;
static u64 sampleNs(){return clockMs*1000000+fineNs;}
static u32 frameCtr(){return u32(clockMs)+frameOffset;}
namespace sword {enum {S_SHEATHED,S_DRAWN};}
namespace bow {enum {A_NONE,A_HAND,A_NOCKED};}
namespace vrin {
static std::atomic<int> bowHeld{0},bowArrowSt{bow::A_NONE},thrHeld[2]{};
struct Feedback{bool enabled=false,valid=false;unsigned count=0;u64 epoch=0;};
static Feedback feedback[2];static unsigned calls=0;
static void contactFeedbackFrame(int side,u64,u64 epoch,bool enabled,bool valid,const contact_feedback::Contact*,unsigned count){
    feedback[side]={enabled,valid,count,epoch};++calls;
}
}
namespace fp {
static constexpr int count=21;
alignas(16) static u8 node[0x200]{};
static float pose[count*16]{};
static int16_t parents[count]{-1,0,1,2,3,0,5,6,7,0,9,10,0,12,13,4,15,8,17,0,0};
static fbik::Arm armsD[2];static fbik::Leg legsD[2];static fing::Hand fingD[2];
static std::atomic<int> armsReady{1},legsReady{1},parState{1},fingState{1};
static std::atomic<float> gateW{0},armW[2]{{1.f},{1.f}};
static bool armSolvedJob[2]{true,true};static bool activity=false;static u64 rigEpoch=1;
static bool activityBody(){return activity;}static u8 *heroPtr(){return node;}
static avatar_rig::Owner rigOwner(const u8 *p,int n){return {(uintptr_t)p,rigEpoch,n};}
struct SwordPub {avatar_rig::Owner owner;int state=0;float holdW[2]{},twoW=0;};
static SwordPub published;
static contact_items::Publication contactItems;
namespace bstr {static unsigned calls=0;static float point[3]{};
static void publish(const u8*,const float *p){++calls;memcpy(point,p,12);}}
static int swordSnapshot(SwordPub &out){out=published;return 0;}
#include "../mod/src/contact_game.inc"
static bool applyContact(u8 *nd,float *pose,int count,u32 epoch,bool transition){
    return contacts::applyAt(nd,pose,count,epoch,transition,sampleNs());
}
static void initialize(){
    const contact_constraints::V at[count]={{0,0,100},{0,20,150},{0,30,150},{35,30,130},{65,30,120},
        {0,-20,150},{0,-30,150},{35,-30,130},{65,-30,120},
        {0,15,95},{10,15,50},{0,15,5},{0,-15,95},{10,-15,50},{0,-15,5},
        {70,30,120},{73,30,120},{70,-30,120},{73,-30,120},{0,0,175},{500,0,200}};
    for(int j=0;j<count;++j){for(int k=0;k<4;++k)pose[j*16+k*5]=1;memcpy(pose+j*16+12,&at[j].x,12);}
    auto N=(float*)(node+0x150);for(int k=0;k<4;++k)N[k*5]=1;
    armsD[0].clav=1;armsD[0].sh=2;armsD[0].el=3;armsD[0].hand=4;
    armsD[1].clav=5;armsD[1].sh=6;armsD[1].el=7;armsD[1].hand=8;
    legsD[0].hip=9;legsD[0].knee=10;legsD[0].foot=11;legsD[1].hip=12;legsD[1].knee=13;legsD[1].foot=14;
    for(unsigned h=0;h<2;++h){
        auto &a=armsD[h];const int roots[4]{a.clav,a.sh,a.el,a.hand};
        for(int k=0;k<4;++k)a.nSub[k]=fbik::subtree(parents,count,roots[k],a.sub[k],fbik::MAXSUB);
        auto &f=fingD[h];f.ok=true;f.hand=a.hand;f.nq=3;f.nf=1;
        f.q[0]=a.hand;f.q[1]=h?17:15;f.q[2]=h?18:16;f.isF[1]=f.isF[2]=true;
        f.rel[1].t[0]=5;f.rel[2].t[0]=8;f.f[0].n=2;f.f[0].first=0;
        f.f[0].j[0]=f.q[1];f.f[0].j[1]=f.q[2];
    }
    published.owner=rigOwner(node,count);
}
}
static void provideWorld(){
    auto &service=contact_control::service;contact_service::Request request;
    assert(service.begin(sampleNs(),request));
    auto batch=std::make_shared<contact_capture::Batch>();
    batch->complete=true;batch->status=contact_capture::Status::Ok;batch->units=request.units;
    batch->originNative=request.origin;batch->minimumNative=request.minimum;batch->maximumNative=request.maximum;
    contact_capture::Shape wall;wall.id=1;wall.type=3;wall.kind=contact_constraints::Kind::World;
    const float x=.86f-request.origin.x/request.units;
    wall.terrain={{{x,-3,0},{x,3,0},{x,3,3}},{{x,-3,0},{x,3,3},{x,-3,3}}};
    batch->shapes.push_back(std::move(wall));
    assert(service.finish(request,sampleNs(),batch)&&service.prepare());
}
int main(){
    fp::initialize();const auto before=std::vector<float>(fp::pose,fp::pose+fp::count*16);
    assert(!fp::applyContact(nullptr,nullptr,0,0,false)&&vrin::calls==0); // production/off path
    contact_control::hands=true;contact_control::enabled=true;
    {
        // Actual pre-hide publication: copied stereo data cannot recapture a
        // collapsed head or give a previous rig ownership of a new actor.
        fp::pose[19*16+12]=fp::pose[12];fp::pose[19*16+13]=fp::pose[13];fp::pose[19*16+14]=fp::pose[14]+25;
        fp::contacts::beforeHead(fp::node,fp::pose,fp::count,0,19,false,0);
        assert(fp::contacts::headOwner.matches(fp::rigOwner(fp::node,fp::count)));
        const auto head=fp::contacts::headVolume;fp::pose[19*16]=0;
        fp::contacts::beforeHead(fp::node,fp::pose,fp::count,0,19,true,0);
        assert(!memcmp(&head,&fp::contacts::headVolume,sizeof head));
        ++fp::rigEpoch;assert(!fp::contacts::headOwner.matches(fp::rigOwner(fp::node,fp::count)));--fp::rigEpoch;
        contact_control::enabled=false;fp::contacts::beforeHead(fp::node,fp::pose,fp::count,0,19,true,0);
        assert(!fp::contacts::headOwner.valid());contact_control::enabled=true;
        memcpy(fp::pose,before.data(),before.size()*sizeof(float));
    }
    assert(!fp::applyContact(fp::node,fp::pose,fp::count,1,false));
    assert(contact_control::requests==1&&contact_control::missing==1);
    assert(!memcmp(before.data(),fp::pose,before.size()*sizeof(float)));
    provideWorld();clockMs+=16;
    assert(!fp::applyContact(fp::node,fp::pose,fp::count,1,false));
    assert(contact_control::solved==1&&vrin::feedback[0].valid&&vrin::feedback[1].valid);
    const float radius=fp::contacts::volumes[0].radius;
    // Curl/rotate a finger within its bind volume: the collision radius and
    // sweep episode stay fixed rather than resetting on every tiny pose change.
    fp::pose[16*16+12]-=1;clockMs+=16;
    assert(!fp::applyContact(fp::node,fp::pose,fp::count,1,false));
    assert(fp::contacts::volumes[0].radius==radius&&vrin::feedback[0].valid);
    memcpy(fp::pose,before.data(),before.size()*sizeof(float));
    clockMs+=16;auto N=(float*)(fp::node+0x150);N[12]=15;float originalNode[16];memcpy(originalNode,N,64);
    assert(fp::applyContact(fp::node,fp::pose,fp::count,1,false));
    assert(contact_control::moved==1&&vrin::feedback[0].count&&vrin::feedback[1].count);
    assert(fp::pose[4*16+12]<before[4*16+12]&&fp::pose[8*16+12]<before[8*16+12]);
    assert(!memcmp(N,originalNode,64)); // camera/body anchor is not the constrained output
    const auto corrected=std::vector<float>(fp::pose,fp::pose+fp::count*16);const unsigned pulses=vrin::calls;
    assert(!fp::applyContact(fp::node,fp::pose,fp::count,1,false)); // same publication, no second pulse
    assert(vrin::calls==pulses&&!memcmp(corrected.data(),fp::pose,corrected.size()*sizeof(float)));
    // The same edited pose/frame must not be pushed again just because the
    // high-resolution clock advances between native job entries.
    fineNs+=1000000;
    assert(!fp::applyContact(fp::node,fp::pose,fp::count,1,false));
    assert(vrin::calls==pulses&&!memcmp(corrected.data(),fp::pose,corrected.size()*sizeof(float)));
    // A distinct 120Hz raw pose may share GetTickCount64's coarse bucket.
    // It must STILL stop at the wall, with an unchanged body/camera node.
    fineNs+=7333333;++frameOffset;
    memcpy(fp::pose,before.data(),before.size()*sizeof(float));
    assert(fp::applyContact(fp::node,fp::pose,fp::count,1,false));
    assert(contact_control::moved==2&&vrin::feedback[0].valid&&vrin::feedback[1].valid);
    assert(!memcmp(N,originalNode,64));
    // An unchanged frame cannot bypass world freshness indefinitely.
    fineNs+=101000000;
    assert(!fp::applyContact(fp::node,fp::pose,fp::count,1,false));
    assert(!vrin::feedback[0].valid&&!vrin::feedback[1].valid);
    fp::published.state=sword::S_DRAWN;clockMs+=16;
    assert(!fp::applyContact(fp::node,fp::pose,fp::count,1,false)&&!fp::contacts::active);
    assert(!vrin::feedback[0].enabled&&!vrin::feedback[1].enabled); // unadapted item does not detach from hand
    fp::published.state=sword::S_SHEATHED;memcpy(fp::pose,before.data(),before.size()*sizeof(float));N[12]=0;clockMs+=16;
    assert(!fp::applyContact(fp::node,fp::pose,fp::count,1,false));const auto epoch=fp::contacts::epoch;
    provideWorld();clockMs+=16;fp::armW[0]=0;
    assert(!fp::applyContact(fp::node,fp::pose,fp::count,1,false)&&!fp::contacts::active);
    assert(!contact_control::service.read(epoch,sampleNs()));
    fp::armW[0]=1;clockMs+=16;
    assert(!fp::applyContact(fp::node,fp::pose,fp::count,2,false)&&fp::contacts::epoch>epoch);
    assert(!contact_control::service.read(fp::contacts::epoch,sampleNs())); // old world cannot constrain new load
    contact_control::hands=false;clockMs+=16;
    assert(!fp::applyContact(fp::node,fp::pose,fp::count,2,false)&&!fp::contacts::active);
    // Actual game seam: a positively placed sword stays with the constrained
    // right palm, including its exact rotation. No native combat input changes.
    contact_control::hands=true;fp::published.state=sword::S_DRAWN;
    memcpy(fp::pose,before.data(),before.size()*sizeof(float));N[12]=0;
    memcpy(fp::pose+20*16,fp::pose+8*16,64);fp::pose[20*16+12]+=5;
    const auto heldPose=std::vector<float>(fp::pose,fp::pose+fp::count*16);
    const auto publishSword=[&](){fp::contactItems.begin(true,fp::rigOwner(fp::node,fp::count),frameCtr(),fp::pose,fp::parents);
        assert(fp::contactItems.subtree(1,contact_items::Sword,20));};
    clockMs+=16;publishSword();assert(!fp::applyContact(fp::node,fp::pose,fp::count,2,false));provideWorld();
    clockMs+=16;publishSword();assert(!fp::applyContact(fp::node,fp::pose,fp::count,2,false));
    clockMs+=16;N[12]=15;publishSword();assert(fp::applyContact(fp::node,fp::pose,fp::count,2,false));
    for(unsigned axis=0;axis<3;++axis)assert(fabsf((fp::pose[20*16+12+axis]-fp::pose[8*16+12+axis])-
        (heldPose[20*16+12+axis]-heldPose[8*16+12+axis]))<.0001f);
    assert(!memcmp(fp::pose+20*16,heldPose.data()+20*16,12*sizeof(float)));
    // A new frame without successful sword placement must not reuse that item.
    clockMs+=16;assert(!fp::applyContact(fp::node,fp::pose,fp::count,2,false)&&!fp::contacts::active);
    assert(!vrin::feedback[1].enabled);
    // The same binding path also owns the young native socket; no adult IDs.
    fp::contactItems.begin(true,fp::rigOwner(fp::node,fp::count),frameCtr(),fp::pose,fp::parents);
    const uint16_t socket=20;assert(fp::contactItems.record(1,contact_items::TrainingSword,&socket,1));
    assert(!fp::applyContact(fp::node,fp::pose,fp::count,2,false)&&fp::contacts::active);
    contact_control::hands=false;clockMs+=16;fp::applyContact(fp::node,fp::pose,fp::count,2,false);
    // The owner excludes bows and throwables entirely. Even valid item
    // publication and both options enabled must not move hands/items or rumble.
    contact_control::hands=true;contact_control::weapons=true;
    fp::published.state=sword::S_SHEATHED;
    memcpy(fp::pose,before.data(),before.size()*sizeof(float));N[12]=15;
    const auto excludedPose=std::vector<float>(fp::pose,fp::pose+fp::count*16);
    for(int mode=0;mode<4;++mode){
        vrin::bowHeld=(mode<2);vrin::bowArrowSt=mode==1?bow::A_NOCKED:bow::A_NONE;
        vrin::thrHeld[0]=mode==2;vrin::thrHeld[1]=mode==3;
        clockMs+=16;
        fp::contactItems.begin(true,fp::rigOwner(fp::node,fp::count),frameCtr(),fp::pose,fp::parents);
        assert(fp::contactItems.subtree(0,mode<2?contact_items::Bow:contact_items::Throwable,19));
        assert(fp::contactItems.subtree(1,mode<2?contact_items::Arrow:contact_items::Throwable,20));
        fp::contactItems.nock(fp::pose+20*16+12);
        assert(!fp::applyContact(fp::node,fp::pose,fp::count,2,false)&&!fp::contacts::active);
        assert(!memcmp(fp::pose,excludedPose.data(),excludedPose.size()*sizeof(float)));
        assert(!vrin::feedback[0].enabled&&!vrin::feedback[1].enabled&&fp::bstr::calls==0);
    }
    contact_control::hands=false;vrin::bowHeld=0;vrin::bowArrowSt=bow::A_NONE;
    vrin::thrHeld[0]=vrin::thrHeld[1]=0;
    // Weapon-only contact uses the final shown blade, independent of the hand
    // radius, and validates the resulting Jin arm before committing the pose.
    contact_control::weapons=true;fp::published.state=sword::S_DRAWN;
    memcpy(fp::pose,before.data(),before.size()*sizeof(float));N[12]=0;
    memcpy(fp::pose+20*16,fp::pose+8*16,64);fp::pose[20*16+12]+=10;
    const auto weaponPose=std::vector<float>(fp::pose,fp::pose+fp::count*16);
    const auto publishWeapon=[&](){publishSword();const auto root=fp::pose+20*16;
        assert(fp::contactItems.sword(1,20,{root[12],root[13],root[14]},{0,0,-1},{0,72,25,1},N,100));};
    clockMs+=16;publishWeapon();assert(!fp::applyContact(fp::node,fp::pose,fp::count,2,false));provideWorld();
    clockMs+=16;publishWeapon();assert(!fp::applyContact(fp::node,fp::pose,fp::count,2,false));
    assert(vrin::feedback[1].valid);
    clockMs+=16;N[12]=15;publishWeapon();assert(fp::applyContact(fp::node,fp::pose,fp::count,2,false));
    assert(vrin::feedback[1].valid&&vrin::feedback[1].count&&!vrin::feedback[0].count);
    assert(!memcmp(fp::pose+4*16,weaponPose.data()+4*16,64)); // independent left arm never moved
    assert(fabsf((fp::pose[20*16+12]-fp::pose[8*16+12])-10)<.0001f);
    contact_control::weapons=false;clockMs+=16;fp::applyContact(fp::node,fp::pose,fp::count,2,false);
    // An owned hand can put a blade into its own forearm. Deferring that arm
    // during the provisional solve is NOT permission to commit the overlap.
    contact_control::weapons=true;memcpy(fp::pose,weaponPose.data(),weaponPose.size()*sizeof(float));N[12]=0;
    fp::pose[20*16+12]=fp::pose[8*16+12]+3;
    const auto intersecting=std::vector<float>(fp::pose,fp::pose+fp::count*16);
    clockMs+=16;publishWeapon();assert(!fp::applyContact(fp::node,fp::pose,fp::count,2,false));provideWorld();
    const auto rejected=contact_control::refused.load();
    clockMs+=16;publishWeapon();assert(!fp::applyContact(fp::node,fp::pose,fp::count,2,false));
    assert(contact_control::refused>rejected&&!vrin::feedback[1].valid);
    assert(!memcmp(fp::pose,intersecting.data(),intersecting.size()*sizeof(float)));
    contact_control::weapons=false;clockMs+=16;fp::applyContact(fp::node,fp::pose,fp::count,2,false);
    // Zero or backwards producer time cannot reuse a previous world episode.
    contact_control::hands=true;fp::published.state=sword::S_SHEATHED;
    memcpy(fp::pose,before.data(),before.size()*sizeof(float));N[12]=0;clockMs+=16;
    assert(!fp::applyContact(fp::node,fp::pose,fp::count,3,false));provideWorld();
    clockMs+=16;assert(!fp::applyContact(fp::node,fp::pose,fp::count,3,false));
    const auto oldEpoch=fp::contacts::epoch;
    assert(!fp::contacts::applyAt(fp::node,fp::pose,fp::count,3,false,sampleNs()-20000000));
    assert(fp::contacts::epoch>oldEpoch&&!vrin::feedback[0].valid);
    assert(!fp::contacts::applyAt(fp::node,fp::pose,fp::count,3,false,0)&&!fp::contacts::active);
    puts("actual contact game adapter: request/copy/prepare/body solve, stable finger volume, wall correction, feedback, unchanged camera node, holding/tracking/epoch/disable gates PASS");
}
