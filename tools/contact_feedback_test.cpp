#include "../mod/src/contact_feedback.h"
#include <cassert>
#include <cstdio>
#include <limits>
using namespace contact_feedback;
static void checkDenseContactAndDeferredSource(){
    using Kind=contact_material::Kind;
    Contact points[BatchGate::capacity]{};
    for(unsigned i=0;i<BatchGate::capacity;++i){
        auto &point=points[i];
        point.surface=i+1;point.normal={1,0,0};point.velocity={-2,0,0};
        point.sound=Kind::Wood;point.position={0,float(i),0};point.shownSlide=0;
    }
    BatchGate gate;ImpactSound sound;
    gate.step(1000,11,true,true,points,BatchGate::capacity);
    const auto first=points[0];
    points[0].surface=99;points[0].sound=Kind::Stone;points[0].position={1,4,0};
    gate.stepAt(1017000000,11,true,true,points,BatchGate::capacity,1,&sound);
    assert(gate.have&&sound.surface==99&&sound.material==Kind::Stone);
    points[0]=first;
    gate.stepAt(1034000000,11,true,true,points,BatchGate::capacity,1,&sound);
    assert(gate.have&&!sound.surface);
    for(unsigned variant=0;variant<5;++variant){
        BatchGate delayed;auto c=first;c.sound=Kind::Metal;c.motionKnown=false;c.awaitingSecondSample=true;
        c.handImpact=c.supportPalmImpact=variant==2;
        delayed.step(2000,1,true,true,nullptr,0);
        delayed.step(2010,1,true,true,&c,1);
        c.motionKnown=true;c.awaitingSecondSample=false;c.velocity={};
        const auto steel=c;
        if(variant==1||variant==4)c.handImpact=true;
        if(variant==2)c.supportPalmImpact=false;
        if(variant==3)c.sound=Kind::Wood;
        Contact confirming[]={c,steel};
        const auto haptic=delayed.stepAt(2020000000,1,true,true,confirming,variant==4?2:1,1,&sound);
        const bool accepted=variant==0||variant==4;
        assert(bool(haptic.milliseconds)==accepted&&bool(sound.surface)==accepted);
    }
}
static void maskedCorrections(){
    Contact c{91,{-3,2,0},{},{1,0,0}};
    c.sound=contact_material::Kind::Metal;
    Contact dst[2]{};
    for(bool support:{false,true}){
        c.impactMasked=c.dragMasked=c.soundMasked=true;
        assert(!gripMotorContacts(&c,1,support,dst));
        c.dragMasked=false;
        assert(gripMotorContacts(&c,1,support,dst)==1);
        assert(dst[0].impactMasked&&dst[0].soundMasked&&!dst[0].dragMasked);
    }
    for(int i=0;i<4;++i){
        BatchGate gate;ImpactSound sound;
        gate.step(1000,1,true,true,nullptr,0);
        c.awaitingSecondSample=true;c.motionKnown=false;c.impactMasked=i==1;c.soundMasked=false;
        gate.step(1010,1,true,true,&c,1);
        c.awaitingSecondSample=false;c.motionKnown=true;c.impactMasked=i==2;c.soundMasked=i==3;
        const auto out=gate.stepAt(1020000000,1,true,true,&c,1,1.f,&sound);
        assert(bool(out.milliseconds)==(i==0||i==3));
        assert(bool(sound.surface)==(i==0));
    }
}
int main() {
    maskedCorrections();
    checkDenseContactAndDeferredSource();
    for(float speed:{.35f,1.f,3.f}){
        BatchGate hand,blade;
        Contact skin{55,{-speed,speed,0},{},{1,0,0}},steel=skin;
        skin.handImpact=skin.handDrag=true;
        hand.step(100,1,true,true,nullptr,0);blade.step(100,1,true,true,nullptr,0);
        const auto tap=hand.step(110,1,true,true,&skin,1),strike=blade.step(110,1,true,true,&steel,1);
        assert(tap.milliseconds&&strike.milliseconds&&std::fabs(tap.amplitude/strike.amplitude-.5f)<.0001f);
        hand.step(120,1,true,true,&skin,1);blade.step(120,1,true,true,&steel,1);
        assert(blade.scrape>0&&hand.scrape<blade.scrape);
        // Upstream's deadband may silence the first light palm sample. Once
        // both are audible, preserve the configured hand/item weight exactly.
        for(uint64_t t=130;t<=300;t+=10){hand.step(t,1,true,true,&skin,1);blade.step(t,1,true,true,&steel,1);}
        assert(hand.scrape>0&&std::fabs(hand.scrape/blade.scrape-.35f)<.0001f);
    }
    assert(approachSpeed({-2,0,0},{0,0,0},{1,0,0})==2);
    assert(approachSpeed({0,3,0},{0,0,0},{1,0,0})==0); // scrape
    assert(approachSpeed({2,0,0},{0,0,0},{1,0,0})==0); // leaving surface
    assert(approachSpeed({2,0,0},{4,0,0},{2,0,0})==2); // moving surface
    assert(approachSpeed({9,0,0},{9,0,0},{1,0,0})==0); // shared motion
    const auto soft=impact(.2f), hard=impact(2.f), fast=impact(50.f);
    assert(soft.amplitude>0 && hard.amplitude>soft.amplitude);
    assert(hard.milliseconds>soft.milliseconds && fast.amplitude==.42f && fast.milliseconds==32);
    assert(!impact(.17f).milliseconds && !scrapeLevel(.10f));
    assert(scrapeLevel(.25f)<.02f && scrapeLevel(5.f)<=.16f);
    assert(!motorScrape(0) && !motorScrape(.004f));
    for(float speed:{.3f,.5f,1.f,2.f}){
        const auto hand=motorScrape(scrapeLevel(speed)*.35f),tool=motorScrape(scrapeLevel(speed));
        assert(hand>.02f && hand<tool && tool<=.111f);
    }
    assert(impact(.2f).milliseconds>=20);
    assert(!impact(.05f).milliseconds && !impact(5,0).milliseconds);
    assert(!impact(std::numeric_limits<float>::quiet_NaN()).milliseconds);
    Gate g;
    assert(!g.step(100,true,true,false,0,0).milliseconds);
    assert(g.step(120,true,true,true,1,2).milliseconds);
    assert(!g.step(120,true,true,true,1,3).milliseconds);
    for (uint64_t t=140;t<1000;t+=20) assert(!g.step(t,true,true,true,1,5).milliseconds);
    assert(!g.step(1000,true,true,false,0,0).milliseconds);
    assert(!g.step(1020,true,true,true,1,3).milliseconds); // brief query gap
    g.step(1040,true,true,false,0,0);g.step(1080,true,true,false,0,0);
    assert(g.step(1100,true,true,true,1,1).milliseconds); // separate new strike
    assert(!g.step(1120,true,true,true,2,3).milliseconds); // corner cooldown
    assert(g.step(1220,true,true,true,3,3).milliseconds); // distinct new surface
    assert(!g.step(1240,false,true,true,3,3).milliseconds);
    assert(!g.step(1260,true,true,true,3,3).milliseconds); // enabling inside contact
    assert(!g.step(1280,true,false,true,3,3).milliseconds);
    assert(!g.step(1300,true,true,true,3,3).milliseconds); // tracking recovery
    assert(!g.step(1700,true,true,true,4,3).milliseconds); // long pause
    assert(!g.step(500,true,true,true,5,3).milliseconds); // clock reset
    assert(!g.step(520,true,true,false,0,8).milliseconds); // motion without contact
    const auto tip=pointVelocity({0,0,0},{0,0,3},{1,0,0});
    assert(approachSpeed(tip,{},{0,-1,0})==3); // wrist still, rotating tip hits
    const auto movingWall=pointVelocity({0,0,0},{0,0,3},{1,0,0});
    assert(approachSpeed(tip,movingWall,{0,-1,0})==0);

    BatchGate batch;
    Contact corner[2]={{11,{-1,0,0},{},{1,0,0}},{12,{0,-3,0},{},{0,1,0}}};
    assert(!batch.step(100,1,true,true,nullptr,0).milliseconds);
    assert(batch.step(115,1,true,true,corner,2).amplitude==fast.amplitude);
    for(uint64_t t=150;t<1000;t+=40) {
        std::swap(corner[0],corner[1]); // 25 fps held corner, alternating order
        assert(!batch.step(t,1,true,true,corner,2).milliseconds);
    }
    assert(!batch.step(1000,1,true,true,nullptr,0).milliseconds);
    assert(!batch.step(1010,1,true,true,corner,2).milliseconds); // query gap
    batch.step(1050,1,true,true,nullptr,0);
    assert(!batch.step(1090,1,true,true,corner,2).milliseconds); // only 40 ms clear
    batch.step(1100,1,true,true,nullptr,0);
    assert(batch.step(1180,1,true,true,corner,2).milliseconds);
    assert(!batch.step(1180,1,true,true,corner,2).milliseconds); // second eye
    assert(!batch.step(1220,2,true,true,corner,2).milliseconds); // recenter/item swap
    Contact dup[2]={{99,{-0.05f,0,0},{},{1,0,0}},{99,{-3,0,0},{},{1,0,0}}};
    assert(batch.step(1260,2,true,true,dup,2).amplitude==fast.amplitude); // strongest part of same new body
    assert(!batch.step(1300,2,false,true,dup,2).milliseconds);
    assert(!batch.step(1310,2,true,true,dup,2).milliseconds); // enabled in contact
    dup[0].normal={};
    assert(!batch.step(1330,2,true,true,dup,2).milliseconds && !batch.have);
    assert(!batch.step(1350,2,true,true,nullptr,1).milliseconds);
    assert(!batch.step(1370,2,true,true,nullptr,100).milliseconds);

    // A new collider has no measured velocity until the following snapshot.
    // Resolve the original impact once, including a moving-away negative control.
    for(int variant=0;variant<3;++variant){
        BatchGate delay;Contact hit{81,{-2,0,0},{},{1,0,0},false,true};
        delay.step(500,9,true,true,nullptr,0);
        assert(!delay.step(516,9,true,true,&hit,1).milliseconds);
        hit.motionKnown=true;hit.velocity={};
        if(variant==1)hit.surfaceVelocity={-3,0,0};
        const uint64_t t=variant==2?600:532;
        assert(bool(delay.step(t,9,true,true,&hit,1).milliseconds)==(variant==0));
        assert(!delay.step(t+16,9,true,true,&hit,1).milliseconds);
    }
    BatchGate drag;
    Contact slide{71,{-1,0,0},{},{1,0,0}};
    drag.step(2000,3,true,true,nullptr,0);
    assert(drag.step(2020,3,true,true,&slide,1).milliseconds && !drag.scrape);
    slide.velocity={-1,.25f,0};
    assert(!drag.step(2040,3,true,true,&slide,1).milliseconds && drag.scrape>0);
    const float slow=drag.scrape;
    slide.velocity.y=1;
    drag.step(2060,3,true,true,&slide,1);assert(drag.scrape>slow);
    slide.surfaceVelocity.y=1;
    drag.step(2080,3,true,true,&slide,1);assert(!drag.scrape);
    drag.step(2100,3,true,true,nullptr,0);assert(!drag.scrape);
    // Raw sideways motion against a pinned corner is silent. A short
    // missing sample during pressure cannot re-arm the impact.
    slide.shownSlide=0;slide.surfaceVelocity={};
    assert(!drag.step(2150,3,true,true,&slide,1).milliseconds && !drag.scrape);
    slide.shownSlide=.70f;
    drag.step(2166,3,true,true,&slide,1);
    assert(drag.scrape>0 && drag.scrape<scrapeLevel(.70f));
    // The pose worker can resolve entry and release within one uptime millisecond.
    // A repeated publication of the exact same pose keeps its existing state.
    BatchGate sampleGate;
    const uint64_t t=8000000000ull;
    Contact moving{71,{-1,.25f,0},{},{1,0,0}};
    sampleGate.stepAt(t,10,true,true,nullptr,0);
    const auto first=sampleGate.stepAt(t+200000,10,true,true,&moving,1);
    assert(first.milliseconds==impact(1).milliseconds && std::fabs(first.amplitude-impact(1).amplitude)<1e-6f);
    sampleGate.stepAt(t+400000,10,true,true,&moving,1);
    const float gentle=sampleGate.scrape;
    assert(gentle==0); // exact upstream .005 deadband; the tiny sample is inaudible
    moving.velocity.y=1;
    sampleGate.stepAt(t+600000,10,true,true,&moving,1);
    assert(sampleGate.scrape==gentle);
    sampleGate.stepAt(t+600000,10,true,true,nullptr,0);
    assert(sampleGate.scrape==gentle);
    sampleGate.stepAt(t+800000,10,true,true,nullptr,0);
    assert(sampleGate.scrape==0);
    assert(!sampleGate.stepAt(t+900000,11,true,true,&moving,1).milliseconds);
    // Execute the actual vendor class as oracle: duplicate pose timestamps do
    // not advance it, accepted nanosecond samples do, rest clears its tail.
    tsv::touchbuzz::Hand upstream;
    BatchGate port;
    moving.shownSlide=.7f;
    port.stepAt(t,12,true,true,&moving,1);
    uint64_t last=t;
    for(uint64_t offset:{200000ull,400000ull,1000000ull,5000000ull,20000000ull,40000000ull}){
        const auto now=t+offset;
        const float expected=.16f*upstream.Update(scrapeLevel(.7f)/.16f,float(now-last)*1e-9f);
        assert(!port.stepAt(now,12,true,true,&moving,1).milliseconds);
        assert(std::fabs(port.scrape-expected)<1e-7f);
        const auto level=port.scrape;port.stepAt(now,12,true,true,nullptr,0);assert(port.scrape==level);
        last=now;
    }
    assert(port.scrape>0);
    moving.shownSlide=0;
    port.stepAt(last+1000000,12,true,true,&moving,1);assert(port.scrape==0);
    moving.shownSlide=.7f;upstream={};
    port.stepAt(last+2000000,12,true,true,&moving,1);
    assert(std::fabs(port.scrape-.16f*upstream.Update(scrapeLevel(.7f)/.16f,.001f))<1e-7f);
    std::puts("Contact sample clock: fresh impact, two sliding speeds, exact duplicate and release PASS");
    Envelope queued;
    queued.add(4000,impact(.21f));
    assert(queued.takeImpact(4028).milliseconds==impact(.21f).milliseconds);
    assert(!queued.takeImpact(4030).milliseconds);
    queued.add(4050,impact(.21f));assert(!queued.takeImpact(4150).milliseconds);
    Envelope floor;
    floor.add(1000,{.8f,50}); floor.add(1020,{.2f,65});
    assert(floor.level(1030)==.8f && floor.level(1050)==0); // weak bump cannot prolong strong one
    floor.add(1060,{.4f,40});
    const auto remaining=floor.take(1070);
    assert(remaining.amplitude==.4f && remaining.milliseconds==30 && floor.level(1070)==0);
    floor.add(1100,{1,50});assert(!floor.take(1200).milliseconds); // stalled consumer
    floor.add(1300,{1,50});assert(!floor.take(1000).milliseconds); // clock reset
    std::puts("Contact feedback: rotational impacts, moving surfaces, strength, multi-surface contact, low-rate holds, recovery and pulse expiry PASS");
}
