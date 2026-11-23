#include "../mod/src/katana_gadget.h"
#include <cstdio>
#include <cstdlib>
#include <limits>
#include <vector>
// 22 Nov, third headset run: the search that gave up after 64 of Jin's child entities, and the rule for when the mod
// itself hangs the katana on the hand joint. Pure logic: no game memory.
static void check(bool ok,const char *what){if(!ok){std::printf("FAIL %s\n",what);std::exit(1);}}
static bool fault=false;
static bool rd(uintptr_t a,void *o,size_t n){if(fault||!a)return false;std::memcpy(o,(const void*)a,n);return true;}
struct Entity{alignas(16) unsigned char raw[0x140]{};};
struct Definition{alignas(16) unsigned char raw[0x340]{};};
static unsigned char image[0x1200000];
int main(){
    using namespace katana_gadget;
    const uintptr_t base=(uintptr_t)image;
    alignas(16) static unsigned char hero[0x400];
    std::vector<Entity> kids(700);std::vector<Definition> defs(700);
    auto build=[&](unsigned count,int katanaAt,int joint){
        std::memset(hero,0,sizeof hero);
        for(unsigned i=0;i<count;++i){auto &e=kids[i];std::memset(e.raw,0,sizeof e.raw);std::memset(defs[i].raw,0,sizeof defs[i].raw);
            uintptr_t vt=base+(i%3==0?gadgetVtableRva:0x1000),def=(uintptr_t)defs[i].raw,next=i+1<count?(uintptr_t)kids[i+1].raw:0,parent=(uintptr_t)hero;
            std::memcpy(e.raw,&vt,8);std::memcpy(e.raw+0x28,&def,8);std::memcpy(e.raw+0x38,&parent,8);std::memcpy(e.raw+0x40,&next,8);
            int slot=int(i)==katanaAt?7:41,j=int(i)==katanaAt?joint:592;std::memcpy(defs[i].raw+0x330,&slot,4);std::memcpy(e.raw+0xf0,&j,4);
            e.raw[0xf4]=1;e.raw[0xe2]=4;float local[8]={0,0,0,1,1,2,3,0};std::memcpy(e.raw+0x110,local,sizeof local);}
        uintptr_t first=count?(uintptr_t)kids[0].raw:0;std::memcpy(hero+0x2c8,&first,8);
    };
    // The katana far down a long child list is found (the 22 Nov search stopped at 64: his lesson never got its blade).
    build(300,297,637);Seen s=find(base,(uintptr_t)hero,rd);
    check(s.ok()&&s.entity==(uintptr_t)kids[297].raw&&s.joint==637&&s.children==300&&(s.flags&4)&&s.local[3]==1&&s.local[5]==2,"katana found past 64 children");
    build(300,297,592);s=find(base,(uintptr_t)hero,rd);check(s.ok()&&s.joint==592,"its joint is read, not assumed");
    build(3,-1,592);s=find(base,(uintptr_t)hero,rd);check(!s.ok()&&s.why==NoKatana&&s.children==3,"no katana: the scabbard (slot 41) is never taken for it");
    build(0,-1,592);s=find(base,(uintptr_t)hero,rd);check(!s.ok()&&s.why==NoKatana,"no children");
    build(700,699,637);s=find(base,(uintptr_t)hero,rd);check(!s.ok()&&s.why==TooMany&&s.children==512,"an endless list is bounded and said");
    build(6,0,637);{int seven=7;std::memcpy(defs[3].raw+0x330,&seven,4);}s=find(base,(uintptr_t)hero,rd);check(!s.ok()&&s.why==Duplicate,"two katanas are ambiguous");
    build(6,3,637);{uintptr_t other=(uintptr_t)hero+16;std::memcpy(kids[3].raw+0x38,&other,8);}s=find(base,(uintptr_t)hero,rd);check(!s.ok()&&s.why==NotJins,"another parent's gadget");
    build(6,3,637);kids[3].raw[0xf4]=0;s=find(base,(uintptr_t)hero,rd);check(!s.ok()&&s.why==NotOnJoint,"not attached to a joint");
    build(6,3,637);{uintptr_t odd=(uintptr_t)kids[2].raw+1;std::memcpy(kids[1].raw+0x40,&odd,8);}s=find(base,(uintptr_t)hero,rd);check(!s.ok()&&s.why==BadChild,"a misaligned child pointer ends the walk");
    build(6,3,637);{uintptr_t loop=(uintptr_t)kids[0].raw;std::memcpy(kids[5].raw+0x40,&loop,8);}s=find(base,(uintptr_t)hero,rd);check(!s.ok()&&(s.why==TooMany||s.why==Duplicate),"a cycle cannot hang the walk");
    build(6,3,637);fault=true;s=find(base,(uintptr_t)hero,rd);fault=false;check(!s.ok()&&s.why==NoChildList,"unreadable memory");
    check(!find(0,(uintptr_t)hero,rd).ok()&&!find(base,0,rd).ok(),"no game image or no hero");
    for(int w=Found;w<=NotOnJoint;++w)check(text(Why(w))[0]!='?',"every reason has its words");
    float good[8]={0,0,0,1,1,2,3,0},nan8[8]={0,0,0,1,std::numeric_limits<float>::quiet_NaN(),0,0,0},zero[8]={};
    check(finiteLocal(good)&&!finiteLocal(nan8)&&!finiteLocal(zero),"local place sanity");

    // The rule. Hip, blade out, placeable: one armed tick, then the hand joint. No wait (22 Nov, fourth run: "why is the wait
    // to draw the sword so long") - the blade leaves the scabbard with the hand.
    check(waitMs==0,"no wait for the game's own draw");
    Policy p;Policy::In in;in.found=true;in.joint=hipJoint;in.local=good;in.bladeOut=true;in.canPlace=true;in.nowMs=1000;in.tick=12;
    check(p.step(in)==Policy::Arm&&p.hipKnown&&p.armed()&&!p.forced,"armed at once: joint 637 is placed a tick ahead");
    check(p.step(in)==Policy::Arm,"the same tick asked twice stays armed");
    in.tick=13;check(p.step(in)==Policy::ToHand&&p.forced&&p.chordDead&&!p.armed(),"then hung on the hand joint");
    in.joint=handJoint;in.tick=14;check(p.step(in)==Policy::None&&p.forced&&!p.handKnown,"ours: kept, and not mistaken for the game's own place");
    in.bladeOut=false;in.gameOut=true;in.tick=15;check(p.step(in)==Policy::None&&p.forced,"the game's sword is out in its own pose: left to the game");
    in.gameOut=false;in.tick=16;check(p.step(in)==Policy::ToHip&&!p.forced,"blade home: back on the hip");
    in.joint=hipJoint;in.bladeOut=true;in.tick=17;in.nowMs=9000;check(p.step(in)==Policy::Arm,"after an unanswered draw the next ones do not wait");
    in.tick=18;check(p.step(in)==Policy::ToHand,"two ticks");
    // The game hangs it on the hand joint itself: its place there is learned and draws are answered again.
    Policy q;in=Policy::In{};in.found=true;in.joint=handJoint;in.local=good;in.tick=1;in.nowMs=100;
    check(q.step(in)==Policy::None&&q.handKnown&&!q.chordDead&&!q.forced,"the game's own attachment is only learned from");
    in.bladeOut=false;check(q.step(in)==Policy::None,"never hung back when the game put it there");
    q.chordDead=true;check(q.step(in)==Policy::None&&!q.chordDead,"the game drew by itself: draws wait their second again");
    // Never: not found, blade home, joint 637 not placeable, another joint.
    Policy r;in=Policy::In{};in.found=false;in.bladeOut=true;in.canPlace=true;in.nowMs=5000;in.tick=1;check(r.step(in)==Policy::None,"nothing found, nothing done");
    in.found=true;in.joint=hipJoint;in.bladeOut=false;for(int i=0;i<5;++i){in.nowMs+=1000;++in.tick;check(r.step(in)==Policy::None,"blade home");}
    in.bladeOut=true;in.canPlace=false;for(int i=0;i<5;++i){in.nowMs+=1000;++in.tick;check(r.step(in)==Policy::None,"joint 637 cannot be placed");}
    in.canPlace=true;in.joint=639;for(int i=0;i<5;++i){in.nowMs+=1000;++in.tick;check(r.step(in)==Policy::None,"another joint is the game's business");}
    // A draw given up on the armed tick is not hung; a lost gadget ends the claim.
    Policy t;in=Policy::In{};in.found=true;in.joint=hipJoint;in.bladeOut=true;in.canPlace=true;in.nowMs=1000;in.tick=1;check(t.step(in)==Policy::Arm,"armed");
    in.bladeOut=false;in.tick=2;check(t.step(in)==Policy::None&&!t.armed()&&!t.forced,"blade back home on the armed tick: nothing hung");
    in.bladeOut=true;in.tick=3;check(t.step(in)==Policy::Arm,"armed again");in.found=false;in.tick=4;check(t.step(in)==Policy::None&&!t.armed()&&!t.forced,"gadget gone: nothing armed");
    // The published state: fresh for 3 ticks, hand joint or armed.
    Shared sh;Seen seen;seen.entity=0x1000;seen.why=Found;seen.joint=hipJoint;
    check(!sh.handWanted(5)&&!sh.onHand(5),"nothing published");
    sh.publish(seen,hipJoint,false,false,5);check(!sh.handWanted(5),"on the hip");
    sh.publish(seen,hipJoint,true,false,6);check(sh.handWanted(6)&&!sh.onHand(6),"armed");
    sh.publish(seen,handJoint,false,true,7);check(sh.onHand(7)&&sh.handWanted(10)&&!sh.handWanted(11)&&!sh.onHand(6),"hand joint, fresh for 3 ticks only");
    Seen none;sh.publish(none,handJoint,true,true,8);check(!sh.handWanted(8)&&sh.entity.load()==0,"a failed search publishes nothing");
    std::puts("Katana gadget: search past 64 children, refusals, the hang-on-hand rule and its return PASS");
}
