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
    check(!s.casing,"multiple slot 41 instances leave sheath ownership unclaimed");
    build(6,3,637);s=find(base,(uintptr_t)hero,rd);
    check(s.ok()&&s.casing==(uintptr_t)kids[0].raw&&s.entity==(uintptr_t)kids[3].raw,"adult sheath is found independently from the drawn sword");
    kids[0].raw[0xf4]=0;s=find(base,(uintptr_t)hero,rd);check(s.ok()&&s.casing&&!s.caseMount.attached,"detached adult case identified independently for a verified mount");
    build(6,3,637);{int elsewhere=637;std::memcpy(kids[0].raw+0xf0,&elsewhere,4);}
    s=find(base,(uintptr_t)hero,rd);check(s.ok()&&!s.casing,"only the native case socket is accepted");
    build(6,3,637);{uintptr_t other=(uintptr_t)hero+16;std::memcpy(kids[0].raw+0x38,&other,8);}
    s=find(base,(uintptr_t)hero,rd);check(s.ok()&&!s.casing,"another actor's sheath is untouched");
    build(300,297,592);s=find(base,(uintptr_t)hero,rd);check(s.ok()&&s.joint==592,"its joint is read, not assumed");
    build(3,-1,592);s=find(base,(uintptr_t)hero,rd);check(!s.ok()&&s.why==NoKatana&&s.children==3,"no katana: the scabbard (slot 41) is never taken for it");
    check(s.casing==(uintptr_t)kids[0].raw,"case remains found across blade replacement");
    {
        // Real run: 592 -> 639 -> 592 -> 639 -> 592 -> 639. Its last 639 never
        // returned in the captured session. Vary attachment and slot-7 availability separately.
        CasePolicy policy;build(6,3,637);
        CaseMount hip=find(base,(uintptr_t)hero,rd).caseMount;
        CaseMount prop=hip;prop.joint=casePropJoint;prop.local[4]=21;prop.local[5]=-19;
        const auto setMount=[&](const CaseMount &m){std::memcpy(kids[0].raw+0xf0,&m.joint,4);kids[0].raw[0xf4]=m.attached;std::memcpy(kids[0].raw+0x110,m.local,sizeof m.local);};
        int writes=0;
        const auto step=[&](bool vr,bool demand){
            Seen now=find(base,(uintptr_t)hero,rd);
            return policy.step(now,vr,demand,[&](const CaseMount &from,const CaseMount &to){
                check(sameMount(from,now.caseMount),"only the actual current mount is updated");
                setMount(to);++writes;return true;
            });
        };
        check(!step(true,false)&&!writes,"unheld hip mount learned without a write");
        check(step(true,true)&&!writes,"pickup leaves an already correct mount alone");
        for(int joint:{639,592,639,592,639}){
            setMount(joint==639?prop:hip);
            check(step(true,false),"held and released first-person case survives all recorded sheathe transitions");
            check(sameMount(find(base,(uintptr_t)hero,rd).caseMount,hip),"original case offset preserved, including at final 639");
        }
        check(writes==3,"only the three wrong prop sockets were changed");
        for(int i=0;i<900;++i)check(step(true,false),"terminal prop state remains visible through the hidden native animation and afterwards");
        check(writes==3,"no repeated writes for a stable sleeve");
        {
            const Seen current=find(base,(uintptr_t)hero,rd);
            BeltHandoff resume; resume.arm(policy,100);
            check(!resume.check(Seen{},100,false)&&resume.pending(),"missing children on entry permit a later belt refresh");
            CasePolicy missing=policy;missing.overridden=true;
            check(!missing.step(Seen{},false,false,[](auto&,auto&){return true;})&&
                  !missing.presentation&&!missing.overridden,"a missing case releases presentation once on entry");
            for(unsigned tick=101;tick<106;++tick)
                check(resume.check(current,tick,false),"same belt eligible through both delayed palettes");
            check(!resume.check(current,106,false)&&!resume.pending(),"no refresh beyond the six producer ticks");
            for(int i=0;i<5;++i){
                Seen replacement=current;
                if(i==0)++replacement.casing;
                if(i==1)++replacement.caseDefinition;
                if(i==2)replacement.caseMount=prop;
                if(i==3)replacement.caseMount.attached=0;
                if(i==4)replacement.caseMount.local[4]+=1;
                resume.arm(policy,120);
                check(!resume.check(replacement,121,false)&&!resume.pending()&&!resume.check(current,122,false),
                      "different instance or native mount permanently cancels the old refresh");
            }
            resume.arm(policy,150);
            check(!resume.check(current,151,true)&&!resume.pending(),"picking up the sheath cancels the old handoff");
            resume.arm(policy,160);
            check(!resume.check(current,159,false)&&!resume.pending(),"tick reset rejects stale handoff");
        }
        check(!step(false,false)&&writes==3&&sameMount(find(base,(uintptr_t)hero,rd).caseMount,hip),"cinematic entry never replays a 900-tick-old prop socket");
        setMount(prop);
        check(!step(false,false)&&writes==3&&sameMount(find(base,(uintptr_t)hero,rd).caseMount,prop),"new cinematic animation owns its own real prop socket");
        CaseMount detached=prop;detached.attached=0;detached.local[4]=127;
        setMount(detached);
        { int spare=2;std::memcpy(defs[3].raw+0x330,&spare,4); }
        check(!step(true,false)&&writes==3,"detached case outside physical ownership left alone");
        check(step(true,true)&&writes==4&&sameMount(find(base,(uintptr_t)hero,rd).caseMount,hip),"native detach while holding the casing, even if blade gadget is absent");
        check(!step(false,false)&&writes==4&&sameMount(find(base,(uintptr_t)hero,rd).caseMount,hip),"hidden transient detach cannot make the case vanish at cinematic entry");
        setMount(detached);
        policy=CasePolicy{};check(!step(true,true)&&writes==4,"unseen hip mount for a new owner never guessed");
        setMount(hip);step(true,true);setMount(prop);
        {int other=42;std::memcpy(defs[0].raw+0x330,&other,4);}
        check(!step(true,true)&&writes==4,"removed casing never accessed by cached pointer");
        {int slot=caseSlot;std::memcpy(defs[0].raw+0x330,&slot,4);}
        check(step(true,true)&&writes==5,"same actor-owned case is reacquired after a missing sample");
        CasePolicy fresh;Seen now=find(base,(uintptr_t)hero,rd);fresh.step(now,true,true,[](const CaseMount&,const CaseMount&){return false;});
        setMount(prop);now=find(base,(uintptr_t)hero,rd);check(!fresh.step(now,true,true,[](const CaseMount&,const CaseMount&){return false;})&&!fresh.overridden,"failed revalidation never claims an attachment");
    }
    build(0,-1,592);s=find(base,(uintptr_t)hero,rd);check(!s.ok()&&s.why==NoKatana,"no children");
    build(700,699,637);s=find(base,(uintptr_t)hero,rd);check(!s.ok()&&s.why==TooMany&&s.children==512,"an endless list is bounded and said");
    {   // 30 Nov 13:57 (the owner's run: 112 s with no katana found): a small child of another class whose bytes past 0x48 cannot be read
        // (it ends at the edge of readable memory) is walked over; a gadget that cannot be read whole still ends the search, and says so
        build(40,30,592);const uintptr_t small=(uintptr_t)kids[7].raw,cut=(uintptr_t)kids[9].raw;   // 7: not a gadget (7 % 3 = 1); 9: a gadget
        auto rdSmall=[&](uintptr_t a,void *o,size_t n){if(!a||(a==small&&n>0x48))return false;std::memcpy(o,(const void*)a,n);return true;};
        s=find(base,(uintptr_t)hero,rdSmall);check(s.ok()&&s.entity==(uintptr_t)kids[30].raw&&s.children==40,"a small child that cannot be read past 0x48 bytes does not end the search");
        auto rdCut=[&](uintptr_t a,void *o,size_t n){if(!a||(a==cut&&n>0x48))return false;std::memcpy(o,(const void*)a,n);return true;};
        s=find(base,(uintptr_t)hero,rdCut);check(!s.ok()&&s.why==BadChild&&s.children==9,"a gadget that cannot be read whole: refused, with the reason");
        auto rdNone=[&](uintptr_t a,void *o,size_t n){if(!a||a==small)return false;std::memcpy(o,(const void*)a,n);return true;};
        s=find(base,(uintptr_t)hero,rdNone);check(!s.ok()&&s.why==BadChild&&s.children==7,"a child whose first bytes cannot be read: refused, with the reason"); }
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
