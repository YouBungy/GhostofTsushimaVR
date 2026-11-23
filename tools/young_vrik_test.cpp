#include <cstdio>
#include "../mod/src/avatar_rig.h"
#include "../mod/src/fbik.h"
#include "../mod/src/fingers.h"
#include "../mod/src/spine_follow.h"
#include "../mod/src/native_hand_item.h"
#include "../mod/src/training_sword.h"
#include <cassert>
#include <vector>
#include <array>
#include <filesystem>
#include <fstream>
#include <limits>

namespace fs=std::filesystem;
static void supportFingerRelease(){
    std::vector<float> pose(634*16);
    for(int j=0;j<634;j++)for(int k=0;k<4;k++)pose[j*16+k*5]=1;
    native_hand_item::Sample sample;sample.owner={0x10000,1,634};sample.valid=true;sample.buffer=pose.data();sample.frame=7;
    auto &shape=sample.handShape[0];shape.count=2;shape.joint[0]=524;shape.joint[1]=525;shape.parent[0]=0;shape.parent[1]=1;
    const float z[3]={0,0,1};const auto turn=fbik::axisAngle(z,1.57079632679f);
    for(auto &joint:shape.relative)memcpy(joint.R,turn.m,sizeof joint.R);
    shape.relative[0].t[0]=1;shape.relative[1].t[0]=1;shape.relative[1].t[1]=1;
    for(float weight:{0.f,.01f,.25f,.5f,.75f,.99f,1.f}){
        for(int j:{524,525}){fing::Aff a{};a.R[0]=a.R[4]=a.R[8]=1;a.t[0]=j==524?1.f:2.f;fing::toPose(a,pose.data()+j*16);}
        const auto before=pose;
        assert(sample.applyFingers(sample.owner,7,pose.data(),0,weight));
        float d[3];for(int k=0;k<3;k++)d[k]=pose[525*16+12+k]-pose[524*16+12+k];
        assert(fabsf(fbik::len3f(d)-1.f)<.00001f);
        assert(fabsf(d[0]-cosf(weight*1.57079632679f))<.00001f);
        assert(fabsf(d[1]-sinf(weight*1.57079632679f))<.00001f);
        for(int j=0;j<634;j++)if(j!=524&&j!=525)for(int k=0;k<16;k++)assert(pose[j*16+k]==before[j*16+k]);
    }
    const auto before=pose;
    assert(!sample.applyFingers({sample.owner.model,1,655},7,pose.data(),0,.5f));
    assert(!sample.applyFingers(sample.owner,7,pose.data(),0,std::numeric_limits<float>::quiet_NaN()));
    assert(pose==before);
    puts("PASS child support release: continuous finger arc, preserved lengths, owning wrist/adult untouched");
}
static float distance(const float *p,int a,int b) {
    float d[3];for(int k=0;k<3;k++)d[k]=fbik::P(p,a)[k]-fbik::P(p,b)[k];
    return fbik::len3f(d);
}
static void planted(const std::vector<float> &source,const fbik::Leg legs[2],float delta) {
    auto pose=source;
    const float applied=fbik::offsetBodyPlanted(pose.data(),634,legs,delta,0);
    assert(std::isfinite(applied) && applied<=0);
    for(int s=0;s<2;s++) {
        const auto &l=legs[s];
        assert(fabsf(distance(pose.data(),l.hip,l.knee)-distance(source.data(),l.hip,l.knee))<.02f);
        assert(fabsf(distance(pose.data(),l.knee,l.foot)-distance(source.data(),l.knee,l.foot))<.02f);
        for(int k=0;k<16;k++)assert(fabsf(pose[l.foot*16+k]-source[l.foot*16+k])<.02f);
    }
}
template<class T> static std::vector<T> read(const fs::path &path,size_t count) {
    std::ifstream file(path,std::ios::binary);assert(file);
    std::vector<T> data(count);file.read(reinterpret_cast<char*>(data.data()),count*sizeof(T));
    assert(file.gcount()==static_cast<std::streamsize>(count*sizeof(T)));return data;
}
int main(int argc,char **argv) {
    supportFingerRelease();
    std::array<int16_t,634> par{};par[0]=-1;par[9]=8;par[15]=14;par[78]=15;
    par[582]=4;par[583]=582;par[616]=0;par[633]=632;
    for(int hip:{586,601}) {par[hip]=2;par[hip+1]=hip;par[hip+2]=hip+1;
        par[hip+3]=hip+2;par[hip+4]=hip+2;par[hip+5]=hip+4;}
    int ids[2][3]{};
    assert(avatar_rig::youngLegs(par.data(),634,ids));
    assert(!avatar_rig::youngLegs(par.data(),633,ids));
    assert(!avatar_rig::youngLegs(par.data(),634,nullptr));
    par[603]=601;assert(!avatar_rig::youngLegs(par.data(),634,ids));par[603]=602;
    std::vector<float> pose(634*16);
    for(int j=0;j<634;j++)for(int k=0;k<4;k++)pose[j*16+k*5]=1;
    for(int side=0;side<2;side++) {
        const int hip=side?601:586;
        for(int k=0;k<6;k++) {
            pose[(hip+k)*16+13]=side?-9:9;
            pose[(hip+k)*16+12]=k==1?5:k==3?9:k==5?50:0;
            pose[(hip+k)*16+14]=k==0?78:k==1?42:5;
        }
    }
    fbik::Leg legs[2];
    for(int s=0;s<2;s++) {
        assert(fbik::legFromChain(par.data(),634,pose.data(),ids[s],legs[s]));
        assert(legs[s].shin<38 && legs[s].shin>37);
        assert(legs[s].foot==(s?603:588));
    }
    planted(pose,legs,-5);planted(pose,legs,-15);
    fbik::Leg invalid=legs[0];int wrong[3]={601,605,606};
    assert(!fbik::legFromChain(par.data(),634,pose.data(),wrong,invalid) && invalid.hip==-1);
    wrong[0]=634;assert(!fbik::legFromChain(par.data(),634,pose.data(),wrong,invalid));
    pose[587*16+12]=std::numeric_limits<float>::quiet_NaN();
    assert(!fbik::legFromChain(par.data(),634,pose.data(),ids[0],invalid));
    pose[587*16+12]=5;par[100]=634;
    assert(!fbik::legFromChain(par.data(),634,pose.data(),ids[0],invalid));
    assert(!avatar_rig::youngLegs(par.data(),655,ids)); // never changes adult selection
    puts("PASS young VRIK topology: authored ankle vs foot helper, native lengths and planted feet, invalid rig refusal");
    par[100]=0;par[559]=553;
    native_hand_item::Sample held;const avatar_rig::Owner owner{0x20000,4,634};
    for(int k=0;k<3;k++){pose[559*16+12+k]=10.f*(k+1);pose[617*16+12+k]=float(k+1);pose[616*16+12+k]=11.f*(k+1);}
    assert(held.capture(owner,17,par.data(),pose.data(),100));
    fbik::Arm handFrame;handFrame.hand=559;handFrame.frame=true;
    handFrame.fl[0]=1;handFrame.tl[1]=1;
    training_sword::Guide guide;assert(guide.capture(held,handFrame,1000));
    fing::Aff item;const float position[3]={20,30,40},forward[3]={0,1,0},up[3]={-1,0,0};
    assert(guide.world(owner,1100,position,forward,up,item));
    assert(fabsf(item.t[0]-18)<.001f && fabsf(item.t[1]-31)<.001f && fabsf(item.t[2]-43)<.001f);
    assert(!guide.world(owner,1201,position,forward,up,item));
    assert(!guide.world(owner,999,position,forward,up,item));
    assert(!guide.world({owner.model,5,634},1100,position,forward,up,item));
    assert(!guide.world({owner.model,4,655},1100,position,forward,up,item));
    assert(!guide.world(owner,1100,position,up,up,item));
    assert(training_sword::held(634,4,4,true,true,false));
    assert(!training_sword::held(655,4,4,true,true,false));
    assert(!training_sword::held(0,4,4,true,true,false));
    assert(!training_sword::held(634,5,4,true,true,false));
    assert(!training_sword::held(634,4,0,true,true,false));
    assert(!training_sword::held(634,4,4,true,false,false));
    assert(!training_sword::held(634,4,4,true,true,true));
    {
        const float z[3]={0,0,1},y[3]={0,1,0};
        fing::Aff controller{};const auto c=fbik::axisAngle(z,.65f),saved=fbik::axisAngle(y,-.4f);
        const auto home=fbik::axisAngle(z,.21f);
        memcpy(controller.R,c.m,sizeof controller.R);fing::Aff hand;
        assert(training_sword::acceptedRotation(controller,saved.m,home.m,held.local,hand));
        const auto weapon=fing::mul(hand,held.local);
        for(int axis=0;axis<3;axis++) {
            float local[3]={home.m[axis],home.m[3+axis],home.m[6+axis]},intermediate[3],expected[3];
            fbik::rotv(saved,local,intermediate);fbik::rotv(c,intermediate,expected);
            for(int k=0;k<3;k++)assert(fabsf(weapon.R[k*3+axis]-expected[k])<.0001f);
        }
        const float palm[3]={1,4,-2},grip[3]={30,-40,130};
        assert(training_sword::anchorPalm(hand,palm,grip));
        for(int k=0;k<3;k++)assert(fabsf(hand.t[k]+hand.R[k*3]*palm[0]+hand.R[k*3+1]*palm[1]+hand.R[k*3+2]*palm[2]-grip[k])<.0001f);
        const float invalid[9]={};assert(!training_sword::acceptedRotation(controller,saved.m,invalid,held.local,hand));
    }
    // The owning right hand and weapon must survive an unavailable optional
    // support wrist. Never manufacture support from a hidden/NaN/singular pose.
    for(int failure=0;failure<3;++failure){
        auto oneHand=pose;
        if(failure==0)for(int k=0;k<12;++k)oneHand[523*16+k]=0;
        if(failure==1)oneHand[523*16+12]=std::numeric_limits<float>::quiet_NaN();
        if(failure==2)for(int r=0;r<3;++r)for(int c=0;c<3;++c)oneHand[523*16+r*4+c]=1;
        native_hand_item::Sample rightOnly;
        assert(rightOnly.capture(owner,17,par.data(),oneHand.data(),100));
        assert(rightOnly.valid&&!rightOnly.supportPoseValid&&!rightOnly.supportValid&&rightOnly.handShape[0].count==0);
        training_sword::GripFit cached;
        cached.owner=owner;cached.rightReady=cached.leftReady=true;
        cached.right=rightOnly.local;cached.shape[0].count=1;
        assert(cached.reuse(rightOnly));
        assert(!rightOnly.supportValid&&rightOnly.handShape[0].count==0);
        training_sword::Guide rightGuide;
        assert(rightGuide.capture(rightOnly,handFrame,1000));
        assert(rightGuide.world(owner,1100,position,forward,up,item));
        assert(!rightOnly.applyFingers(owner,17,oneHand.data(),0));
        const auto unchanged=oneHand;
        assert(rightOnly.apply(owner,17,oneHand.data(),true));
        for(int j=0;j<634;++j)if(j!=616)
            assert(!std::memcmp(oneHand.data()+j*16,unchanged.data()+j*16,64));
        // Required owning hand and authored grip remain strict.
        for(int j:{559,617}){
            auto broken=oneHand;for(int k=0;k<12;++k)broken[j*16+k]=0;
            assert(!rightOnly.capture(owner,17,par.data(),broken.data(),100));
        }
        assert(!rightOnly.capture({owner.model,4,655},17,par.data(),oneHand.data(),100));
    }
    puts("PASS optional support wrist: hidden/NaN/singular left preserves right sword, no false support or unrelated writes");
    pose[559*16+12]+=30;
    const auto before=pose;
    assert(!held.apply(owner,18,pose.data(),true));
    assert(!held.apply({owner.model,5,634},17,pose.data(),true));
    assert(!held.apply(owner,17,pose.data(),false));
    assert(pose==before);
    assert(held.apply(owner,17,pose.data(),true) && pose[616*16+12]==41);
    for(int j=0;j<634;j++)if(j!=616)for(int k=0;k<16;k++)assert(pose[j*16+k]==before[j*16+k]);
    assert(held.apply(owner,17,pose.data(),true) && pose[616*16+12]==41); // no accumulated shift
    { auto stowed=pose;for(int k=0;k<12;++k)stowed[616*16+k]=0;
      native_hand_item::Sample recovered;
      assert(recovered.capture(owner,17,par.data(),stowed.data(),100));
      assert(recovered.apply(owner,17,stowed.data(),true)&&stowed[616*16+12]==41);
      for(int k=0;k<12;++k)stowed[617*16+k]=0;
      assert(!recovered.capture(owner,17,par.data(),stowed.data(),100)); }
    pose[617*16+12]+=1;assert(!held.capture(owner,17,par.data(),pose.data(),100));
    assert(!held.apply(owner,17,pose.data(),true)); // rejected capture discards previous offset
    assert(!held.capture({owner.model,6,655},17,par.data(),pose.data(),100));
    puts("PASS child native item: authored grip, solved-hand attachment, frame/rig/buffer ownership, no unrelated joint writes");

    // Optional private native-pose replay. No proprietary captures are needed
    // by the public fixture or copied into the source tree.
    if(argc>=2) {
        const fs::path root=argv[1];size_t total=0,oldWrong=0;float palmShift[2]{};
        auto seed=read<float>(root/"native-idle"/"000.bin",634*16);
        auto seedParents=read<int16_t>(root/"native-idle"/"parents.bin",634);
        fbik::Arm arms[2];char why[400];
        assert(fbik::findArms(seedParents.data(),634,seed.data(),140,nullptr,arms,why,sizeof why)==2);
        assert(arms[0].clav==511 && arms[0].sh==512 && arms[0].el==517 && arms[0].hand==523);
        assert(arms[1].clav==547 && arms[1].sh==548 && arms[1].el==553 && arms[1].hand==559);
        int chest=-1;
        for(int a=arms[0].clav;a>=0 && chest<0;a=seedParents[a])
            for(int b=arms[1].clav;b>=0;b=seedParents[b])if(a==b){chest=a;break;}
        spine_follow::Chain spine;
        assert(spine_follow::findChain(seedParents.data(),634,chest,586,601,spine));
        assert(spine_follow::below(seedParents.data(),634,spine.joint[0],9));
        assert(!spine_follow::below(seedParents.data(),634,spine.joint[0],586));
        assert(!spine_follow::below(seedParents.data(),634,spine.joint[0],601));
        fing::Hand hands[2];std::vector<float> inverseBind;
        if(argc==3) {
            inverseBind=read<float>(argv[2],634*12);
            auto bind=[&](int j,fing::Aff &out){return j>=0 && j<634 && fing::inv(fing::fromRows34(inverseBind.data()+j*12),out);};
            for(int s=0;s<2;s++) {
                assert(fing::analyse(hands[s],seedParents.data(),634,seed.data(),arms[s],bind,why,sizeof why));
                assert(hands[s].nf==5 && hands[s].bad==0);
            }
        }
        if(argc==3){
            auto rightPose=seed;
            for(int k=0;k<12;++k)rightPose[523*16+k]=0;
            native_hand_item::Sample oneHand;
            assert(oneHand.capture(owner,42,seedParents.data(),rightPose.data(),100));
            training_sword::GripFit rightFit;
            assert(rightFit.apply(oneHand,hands,100));
            assert(rightFit.rightReady&&!rightFit.leftReady&&!oneHand.supportValid);
            const auto grip=oneHand.local;
            auto bothPose=seed;
            assert(oneHand.capture(owner,43,seedParents.data(),bothPose.data(),100));
            assert(rightFit.apply(oneHand,hands,100)&&rightFit.leftReady&&oneHand.supportValid);
            assert(!std::memcmp(&grip,&oneHand.local,sizeof grip));
            puts("PASS captured child grip: optional left absence preserves right fit, returning support learns independently");
        }
        training_sword::GripFit fittedGrip;
        for(const auto &capture:fs::directory_iterator(root)) {
            const auto folder=capture.path();
            if(!capture.is_directory() || folder.filename().string().rfind("native-",0)!=0)continue;
            auto parents=read<int16_t>(folder/"parents.bin",634);
            assert(fbik::parentsOk(parents.data(),634));
            assert(avatar_rig::youngLegs(parents.data(),634,ids));
            for(const auto &entry:fs::directory_iterator(folder)) {
                if(entry.path().extension()!=".bin" || entry.path().filename()=="parents.bin")continue;
                auto native=read<float>(entry.path(),634*16);
                {
                    // An authored grip is the weapon AND the matching fingers.
                    // Replacing those fingers with an adult cylinder curl was
                    // the clipping regression even though socket616 was correct.
                    auto posed=native;native_hand_item::Sample sample;
                    assert(sample.capture(owner,42,parents.data(),posed.data(),100));
                    if(argc==3)assert(fittedGrip.apply(sample,hands,100));
                    assert(sample.handShape[0].count>=15 && sample.handShape[1].count>=15);
                    if(sample.supportValid)for(float angle:{-.25f,0.f,.25f}) {
                        posed=native;assert(sample.capture(owner,42,parents.data(),posed.data(),100));
                        if(argc==3) {
                            assert(fittedGrip.apply(sample,hands,100));
                            for(int h=0;h<2;h++)palmShift[h]=fmaxf(palmShift[h],fittedGrip.shift[h]);
                            float centre[3];assert(training_sword::palmCentre(sample.handShape[1],hands[1],centre));
                            auto seated=sample.local;assert(training_sword::seatInPalm(seated,centre,100)<.001f);
                        }
                        const auto original=fing::fromPose(native.data()+559*16);
                        const float axis[3]={0,0,1};const auto turn=fbik::axisAngle(axis,angle);
                        fbik::Rot basis;memcpy(basis.m,original.R,sizeof basis.m);
                        float f[3],t[3],forward[3],thumb[3];fbik::rotv(basis,arms[1].fl,f);fbik::rotv(basis,arms[1].tl,t);
                        fbik::rotv(turn,f,forward);fbik::rotv(turn,t,thumb);
                        fbik::Target right;memcpy(right.pos,original.t,12);right.pos[2]+=2;
                        memcpy(right.fing,forward,12);memcpy(right.thumb,thumb,12);right.orient=true;
                        fbik::Params prm;prm.stretch=.6f;
                        fbik::solveArm(posed.data(),arms[1],1,right,1,prm);
                        assert(sample.applyFingers(owner,42,posed.data(),1));
                        assert(sample.apply(owner,42,posed.data(),true));
                        const auto held=fing::fromPose(posed.data()+616*16);
                        const auto support=fing::mul(held,sample.support);
                        fbik::Target left;memcpy(left.pos,support.t,12);memcpy(basis.m,support.R,sizeof basis.m);
                        fbik::rotv(basis,arms[0].fl,left.fing);fbik::rotv(basis,arms[0].tl,left.thumb);left.orient=true;
                        fbik::solveArm(posed.data(),arms[0],0,left,1,prm);
                        assert(sample.applyFingers(owner,42,posed.data(),0));
                        for(int k=0;k<3;k++)assert(fabsf(posed[523*16+12+k]-support.t[k])<.02f);
                        fing::Aff itemInverse,rightInverse;
                        assert(fing::inv(held,itemInverse));assert(fing::inv(sample.local,rightInverse));
                        for(int side=0;side<2;side++)for(int n=0;n<sample.handShape[side].count;n++) {
                            const int j=sample.handShape[side].joint[n];
                            const auto actual=fing::mul(itemInverse,fing::fromPose(posed.data()+j*16));
                            const auto expected=fing::mul(side?rightInverse:sample.support,sample.handShape[side].relative[n]);
                            for(int k=0;k<3;k++)assert(fabsf(actual.t[k]-expected.t[k])<.04f);
                            for(int k=0;k<9;k++)assert(fabsf(actual.R[k]-expected.R[k])<.004f);
                        }
                        // Support steering keeps the owning wrist fixed and
                        // moves the blade toward, never past, the support input.
                        const auto hand=fing::fromPose(posed.data()+559*16);
                        float target[3]={support.t[0]+10,support.t[1]+5,support.t[2]};
                        const auto steered=training_sword::steer(hand,sample.local,sample.support,target,1,.5f);
                        for(int k=0;k<3;k++)assert(steered.t[k]==hand.t[k]);
                        const auto moved=fing::mul(fing::mul(steered,sample.local),sample.support);
                        float a[3],b[3];for(int k=0;k<3;k++){a[k]=support.t[k]-target[k];b[k]=moved.t[k]-target[k];}
                        assert(fbik::len3f(b)<fbik::len3f(a));
                    }
                }
                for(int s=0;s<2;s++) {
                    assert(fbik::legFromChain(parents.data(),634,native.data(),ids[s],legs[s]));
                    assert(legs[s].thigh>36 && legs[s].thigh<38 && legs[s].shin>36 && legs[s].shin<38);
                }
                planted(native,legs,-5);planted(native,legs,-10);
                for(int s=0;s<2;s++)for(float angle:{-.8f,0.f,.8f}) {
                    const auto &arm=arms[s];auto solved=native;
                    native_hand_item::Sample item;
                    assert(item.capture(owner,31,parents.data(),solved.data(),100));
                    if(s==1) {
                        training_sword::Guide guide;assert(guide.capture(item,arm,1000));
                        const auto hand=fing::fromPose(native.data()+559*16);
                        fbik::Rot r;memcpy(r.m,hand.R,sizeof r.m);float f[3],t[3];
                        fbik::rotv(r,arm.fl,f);fbik::rotv(r,arm.tl,t);
                        fing::Aff actual;assert(guide.world(owner,1001,hand.t,f,t,actual));
                        const auto expected=fing::fromPose(native.data()+616*16);
                        for(int k=0;k<3;k++)assert(fabsf(actual.t[k]-expected.t[k])<.02f);
                        for(int k=0;k<9;k++)assert(fabsf(actual.R[k]-expected.R[k])<.002f);
                    }
                    const float upper=distance(native.data(),arm.sh,arm.el),lower=distance(native.data(),arm.el,arm.hand);
                    assert(upper>26 && upper<28 && lower>21 && lower<23);
                    const float reach=(upper+lower)*.7f;const float *shoulder=fbik::P(native.data(),arm.sh);
                    fbik::Target target{};target.pos[0]=shoulder[0]+reach*cosf(angle);
                    target.pos[1]=shoulder[1]+(s?-1:1)*reach*sinf(angle);target.pos[2]=shoulder[2]-reach*.2f;
                    fbik::solveArm(solved.data(),arm,s,target,1,fbik::Params{});
                    for(int k=0;k<3;k++)assert(fabsf(fbik::P(solved.data(),arm.hand)[k]-target.pos[k])<.02f);
                    assert(fabsf(distance(solved.data(),arm.sh,arm.el)-upper)<.02f);
                    assert(fabsf(distance(solved.data(),arm.el,arm.hand)-lower)<.02f);
                    if(argc==3) {
                        const auto &hand=hands[s];fing::Curl curl;curl.grip=curl.index=curl.thumb=(angle+.8f)/1.6f;
                        fing::apply(solved.data(),hand,curl,nullptr,1,fing::Tune{});
                        for(int f=0;f<hand.nf;f++)for(int k=0;k+1<hand.f[f].n;k++) {
                            const int a=hand.f[f].j[k],b=hand.f[f].j[k+1];fing::Aff ba,bb;
                            assert(fing::inv(fing::fromRows34(inverseBind.data()+a*12),ba));
                            assert(fing::inv(fing::fromRows34(inverseBind.data()+b*12),bb));
                            assert(fabsf(distance(solved.data(),a,b)-fing::dist(ba.t,bb.t))<.02f);
                        }
                    }
                    for(float value:solved)assert(std::isfinite(value));
                    if(s==1) {
                        assert(item.apply(owner,31,solved.data(),true));
                        fing::Aff inverse;assert(fing::inv(fing::fromPose(solved.data()+559*16),inverse));
                        const auto grip=fing::mul(inverse,fing::fromPose(solved.data()+616*16));
                        const auto expected=fing::fromPose(native.data()+617*16);
                        for(int k=0;k<9;k++)assert(fabsf(grip.R[k]-expected.R[k])<.002f);
                        for(int k=0;k<3;k++)assert(fabsf(grip.t[k]-expected.t[k])<.002f);
                    }
                }
                auto bent=native;uint8_t scratch[634];float pivot[3];
                for(int k=0;k<3;k++)pivot[k]=(fbik::P(native.data(),586)[k]+fbik::P(native.data(),601)[k])*.5f;
                assert(spine_follow::apply(bent.data(),parents.data(),634,spine,pivot,.25f,.2f,9,scratch));
                for(int k=0;k<2;k++)assert(fabsf(fbik::P(bent.data(),9)[k]-fbik::P(native.data(),9)[k])<.01f);
                for(int foot:{588,603})for(int k=0;k<12;k++)assert(bent[foot*16+k]==native[foot*16+k]);
                fbik::Leg old[2];fbik::findLegs(parents.data(),634,native.data(),140,nullptr,old,nullptr,0);
                if(old[0].foot!=588 || old[1].foot!=603)++oldWrong;
                ++total;
            }
        }
        assert(total>0); // New valid pose sets need not reproduce the old leg-helper bug.
        printf("PASS native child VRIK replay: %zu poses; old helper selection wrong on %zu; corrected feet/lengths, arms/reach/fingers and neck-anchored spine preserved\n",total,oldWrong);
        printf("PASS fitted palm and two-hand authored finger placement: correction left %.3f cm, right %.3f cm\n",palmShift[0],palmShift[1]);
    }
}
