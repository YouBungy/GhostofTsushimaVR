#include "../mod/src/contact_feedback.h"
#include <cassert>
#include <cstdio>
#include <limits>
using namespace contact_feedback;
int main() {
    assert(approachSpeed({-2,0,0},{0,0,0},{1,0,0})==2);
    assert(approachSpeed({0,3,0},{0,0,0},{1,0,0})==0); // scrape
    assert(approachSpeed({2,0,0},{0,0,0},{1,0,0})==0); // leaving surface
    assert(approachSpeed({2,0,0},{4,0,0},{2,0,0})==2); // moving surface
    assert(approachSpeed({9,0,0},{9,0,0},{1,0,0})==0); // shared motion
    const auto soft=impact(.2f), hard=impact(2.f), fast=impact(50.f);
    assert(soft.amplitude>0 && hard.amplitude>soft.amplitude);
    assert(hard.milliseconds>soft.milliseconds && fast.amplitude==1 && fast.milliseconds==65);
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
    assert(batch.step(115,1,true,true,corner,2).amplitude==1);
    for(uint64_t t=150;t<1000;t+=40) {
        std::swap(corner[0],corner[1]); // 25 fps held corner, alternating order
        assert(!batch.step(t,1,true,true,corner,2).milliseconds);
    }
    assert(!batch.step(1000,1,true,true,nullptr,0).milliseconds);
    assert(!batch.step(1010,1,true,true,corner,2).milliseconds); // query gap
    batch.step(1050,1,true,true,nullptr,0);
    assert(batch.step(1090,1,true,true,corner,2).milliseconds);
    assert(!batch.step(1090,1,true,true,corner,2).milliseconds); // second eye
    assert(!batch.step(1120,2,true,true,corner,2).milliseconds); // recenter/item swap
    Contact dup[2]={{99,{-0.05f,0,0},{},{1,0,0}},{99,{-3,0,0},{},{1,0,0}}};
    assert(batch.step(1160,2,true,true,dup,2).amplitude==1); // strongest part of same new body
    assert(!batch.step(1200,2,false,true,dup,2).milliseconds);
    assert(!batch.step(1210,2,true,true,dup,2).milliseconds); // enabled in contact
    dup[0].normal={};
    assert(!batch.step(1230,2,true,true,dup,2).milliseconds && !batch.have);
    assert(!batch.step(1250,2,true,true,nullptr,1).milliseconds);
    assert(!batch.step(1270,2,true,true,nullptr,100).milliseconds);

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
