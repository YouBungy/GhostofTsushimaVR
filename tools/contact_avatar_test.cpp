#include <cassert>
#include <cstdio>
#include "../mod/src/contact_avatar.h"
using namespace contact_avatar;
struct Fixture {
    static constexpr int n=19;
    float pose[n*16]{},node[16]{};int16_t parents[n]{-1,0,1,2,3,0,5,6,7,0,9,10,0,12,13,4,8,0,0};
    fbik::Arm arms[2];fbik::Leg legs[2];
    Fixture(){
        const V positions[n]={{0,0,100},{0,20,150},{0,30,150},{35,30,130},{65,30,120},
            {0,-20,150},{0,-30,150},{35,-30,130},{65,-30,120},
            {0,15,95},{10,15,50},{0,15,5},{0,-15,95},{10,-15,50},{0,-15,5},
            {200,30,120},{200,-30,120},{0,0,180},{800,0,200}};
        for(int j=0;j<n;++j){for(int k=0;k<4;++k)pose[j*16+k*5]=1;memcpy(pose+j*16+12,&positions[j].x,12);}
        for(int k=0;k<4;++k)node[k*5]=1;
        arms[0].clav=1;arms[0].sh=2;arms[0].el=3;arms[0].hand=4;
        arms[1].clav=5;arms[1].sh=6;arms[1].el=7;arms[1].hand=8;
        legs[0].hip=9;legs[0].knee=10;legs[0].foot=11;legs[1].hip=12;legs[1].knee=13;legs[1].foot=14;
    }
    Rig rig(Kind kind=Kind::Player){return {0x10000,1,1000000000,pose,node,parents,n,arms,legs,100,{},kind};}
};
static Scene scene(uint64_t time=1000000000){Scene s;s.epoch=1;s.time=time;s.complete=true;s.minimum={-10,-10,-10};s.maximum={10,10,10};return s;}
static Hit queryHit(Scene &s,contact_constraints::Part part,V from,V to){
    QueryContext q{&s,s.epoch,s.time,true,true};Sweep sweep{from,to,.03f,part};Hit hit;
    assert(query(&q,&sweep,1,&hit));return hit;
}
int main(){
    Fixture f;const auto before=f;auto r=f.rig();Geometry g;
    assert(geometry(r,g)&&g.count==9); // far attached props are not body extents
    {
        Fixture native;native.pose[14]=150;native.pose[17*16+14]=175;
        Head head;assert(head.capture(native.pose,Fixture::n,native.parents,0,17,native.node,100));
        Head unrelated;assert(unrelated.capture(native.pose,Fixture::n,native.parents,18,17,native.node,100));
        assert(unrelated.neck==0); // unrelated collapse target never anchors the collision head
        const auto pristine=native;auto headed=native.rig();headed.head=&head;
        Geometry full;assert(geometry(headed,full)&&full.count==10);
        const auto headPart=full.part[9];
        // Production hides the head before the contact pass. Its collision
        // volume survives without touching that deliberately collapsed matrix.
        memset(native.pose+17*16,0,16*sizeof(float));native.pose[17*16+15]=1;
        assert(geometry(headed,full)&&!memcmp(&headPart,&full.part[9],sizeof headPart));
        Builder headBuilder;auto withHead=scene();assert(headBuilder.append(headed,withHead));
        assert(queryHit(withHead,contact_constraints::Part::Weapon,{-.4f,0,1.7f},{.4f,0,1.7f}).touching);
        assert(native.pose[17*16]==0); // no global head restoration
        native.pose[12]+=10;Geometry moved;assert(geometry(headed,moved));
        assert(fabsf(moved.part[9].a.x-full.part[9].a.x-.1f)<.00001f);
        Head bad;assert(!bad.capture(native.pose,Fixture::n,native.parents,0,17,native.node,100)); // cannot learn a hidden head
        assert(!bad.capture(pristine.pose,Fixture::n,pristine.parents,17,0,pristine.node,100)); // no ancestor for root
        auto wrong=headed;wrong.count--;assert(!geometry(wrong,moved)); // no cross-rig reuse
    }
    for(const auto &p:g.part)assert(p.a.x<1&&p.b.x<1&&p.radius<.3f);
    {
        Fixture hiddenNeck;hiddenNeck.pose[14]=150;
        hiddenNeck.parents[18]=17;hiddenNeck.pose[17*16+14]=175;
        hiddenNeck.pose[18*16+12]=0;hiddenNeck.pose[18*16+14]=190;
        Head h;assert(h.capture(hiddenNeck.pose,Fixture::n,hiddenNeck.parents,17,18,hiddenNeck.node,100,0));
        auto rr=hiddenNeck.rig();rr.head=&h;Geometry a,b;assert(geometry(rr,a));
        for(int j:{17,18}){memset(hiddenNeck.pose+j*16,0,16*sizeof(float));hiddenNeck.pose[j*16+15]=1;}
        assert(geometry(rr,b)&&!memcmp(&a.part[9],&b.part[9],sizeof a.part[9]));
        assert(fabsf(b.part[9].radius-.06f)<.00001f); // native 15cm head; not the 40cm anchor distance
        hiddenNeck.pose[12]+=10;assert(geometry(rr,b)&&fabsf(b.part[9].a.x-a.part[9].a.x-.1f)<.00001f);
        assert(hiddenNeck.pose[17*16]==0&&hiddenNeck.pose[18*16]==0);
    }
    Builder build;auto s=scene();assert(build.append(r,s)&&s.surfaces.size()==9&&s.motion.size()==9);
    assert(!memcmp(f.pose,before.pose,sizeof f.pose));
    const auto hands=contact_constraints::Part::Hand,weapons=contact_constraints::Part::Weapon;
    assert(queryHit(s,hands,{-.5f,0,1.25f},{.5f,0,1.25f}).touching);
    assert(queryHit(s,weapons,{-.5f,0,1.25f},{.5f,0,1.25f}).touching);
    assert(!queryHit(s,hands,{.5f,.1f,1.25f},{.5f,.5f,1.25f}).touching); // never block hand on its own IK arm
    const auto ownArm=queryHit(s,weapons,{.5f,.1f,1.25f},{.5f,.5f,1.25f});assert(ownArm.touching&&!ownArm.motionKnown);
    const auto old=s; // immutable previous reader remains unaffected by next sample
    for(int j=0;j<Fixture::n;++j)f.pose[j*16+12]+=2;
    r.time+=20000000;s=scene(r.time);assert(build.append(r,s));
    const auto moving=queryHit(s,weapons,{.52f,.1f,1.25f},{.52f,.5f,1.25f});
    assert(moving.touching&&moving.motionKnown&&fabsf(moving.surfaceVelocity.x-1.f)<.0001f);
    assert(old.surfaces[0]->a.x==0&&s.surfaces[0]->a.x==.02f);
    r.time+=20000000;s=scene(r.time);assert(build.append(r,s));
    const auto stopped=queryHit(s,weapons,{.52f,.1f,1.25f},{.52f,.5f,1.25f});
    assert(stopped.touching&&stopped.motionKnown&&length(stopped.surfaceVelocity)<.0001f);
    r.kind=Kind::Living;r.owner=0x20000;r.time+=20000000;s=scene(r.time);assert(build.append(r,s));
    assert(!queryHit(s,weapons,{-.5f,0,1.25f},{.5f,0,1.25f}).touching);
    assert(queryHit(s,hands,{.52f,.1f,1.25f},{.52f,.5f,1.25f}).touching);
    assert(!queryHit(s,hands,{2,.1f,1.2f},{2,.5f,1.2f}).touching); // attached sword/far helper omitted
    r.kind=Kind::Other;r.time+=20000000;s=scene(r.time);assert(build.append(r,s));
    assert(queryHit(s,weapons,{-.5f,0,1.25f},{.5f,0,1.25f}).touching); // corpse body, no weapon
    for(unsigned error=0;error<5;++error){
        Fixture broken;auto bad=broken.rig();auto target=scene();
        if(error==0)broken.arms[0].el=18; // prop cannot replace elbow without a body chain
        if(error==1)broken.legs[0].foot=15;
        if(error==2)broken.arms[1]=broken.arms[0];
        if(error==3)broken.parents[3]=3;
        if(error==4)bad.originNative={1,0,0}; // mixed coordinate origins
        assert(!build.append(bad,target)&&target.surfaces.empty()&&target.motion.empty());
    }
    for(float scale:{.6f,1.f,1.5f}){
        Fixture scaled;auto rr=scaled.rig();scaled.node[0]=scaled.node[5]=scaled.node[10]=scale;
        Geometry gg;assert(geometry(rr,gg));
        assert(fabsf(gg.part[0].radius-g.part[0].radius*scale)<.0001f);
    }
    // Shared walking must not sweep the old weapon through the new torso.
    Fixture walking;Builder walkingBuilder;auto walked=walking.rig();auto now=scene(walked.time);
    assert(walkingBuilder.append(walked,now));const auto previousTime=walked.time;
    walked.time+=20000000;walking.node[12]=30;now=scene(walked.time);assert(walkingBuilder.append(walked,now));
    QueryContext q{&now,1,walked.time,true,true};Hit result;
    Sweep together{{.4f,0,1.25f},{.7f,0,1.25f},.03f,weapons,previousTime,walked.time};
    assert(query(&q,&together,1,&result)&&!result.touching);
    auto staticWrong=together;staticWrong.fromTime=staticWrong.toTime=0;
    assert(query(&q,&staticWrong,1,&result)&&result.touching); // reproduces the old false hit
    together.to.x=.3f;assert(query(&q,&together,1,&result)&&result.touching); // actual relative motion still blocks
    together.fromTime-=1;assert(!query(&q,&together,1,&result)); // never guess an old body transform
    // Exact end-pose validation must not mistake the deliberately expanded
    // continuous-sweep samples for the actual hilt volume near a wrist.
    Fixture grip;auto gripRig=grip.rig();Geometry gripBody;assert(geometry(gripRig,gripBody));
    const auto &forearm=gripBody.part[2];const V line=sub(forearm.b,forearm.a);
    contact_runtime::Frame held;held.weapons=true;held.hand[0].valid=held.hand[1].valid=true;
    auto &item=held.hand[1];item.item=1;item.weapons=1;
    const V gap{0,forearm.radius+.018f+.001f,0};
    item.weapon[0]={add(add(forearm.a,mul(line,.55f)),gap),add(forearm.b,gap),.018f,length(line)*.45f+.001f};
    contact_runtime::Output solved;solved.valid[1]=true;
    assert(clearFinal(gripRig,held,solved));
    contact_runtime::Group expanded;assert(expanded.capsule(item.weapon[0]));bool falseOverlap=false;
    for(unsigned i=0;i<expanded.count;++i){const auto &p=expanded.points[i];Touch hit;
        falseOverlap|=capsule(p.position,p.position,p.radius,forearm.a,forearm.b,forearm.radius,hit)==Status::Hit;}
    assert(falseOverlap); // the previous sampled validator rejects this clear native-sized grip
    item.weapon[0].a.y-=.003f;item.weapon[0].b.y-=.003f;
    assert(!clearFinal(gripRig,held,solved)); // actual forearm penetration is still refused
    puts("avatar contacts: body-only chains, no attached weapons, own-hand/arm exclusion, weapon/Jin contact, living pass-through, relative motion and scaled rig PASS");
}
