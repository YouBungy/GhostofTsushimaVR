#include "../mod/src/contact_motion.h"
#include <cassert>
#include <cstdio>
using namespace contact_motion;
static bool near(V a,V b){return length(sub(a,b))<.0001f;}
int main(){
    contact_motion::Frame a,b;a.origin=b.origin={100,200,300};
    b.origin.x+=.125f;auto moving=between(a,b,50000000);V velocity;
    assert(moving.velocity({101,205,309},velocity)&&near(velocity,{2.5f,0,0}));
    // Ninety-degree rotation about Z over 100ms: follow the material point
    // which moved from (1,0,0) to (0,1,0), not just the transform's centre.
    a={};b={};b.axis[0]={0,1,0};b.axis[1]={-1,0,0};
    auto rotating=between(a,b,100000000);
    assert(rotating.velocity({0,1,0},velocity)&&near(velocity,{-10,10,0}));
    assert(rotating.velocity({0,0,0},velocity)&&near(velocity,{}));
    assert(!rotating.velocity({0,10,0},velocity)); // discontinuous contact speed is unknown
    b.axis[0]={0,2,0};assert(!between(a,b,100000000).known);
    b={};b.origin={10,0,0};assert(!between(a,b,10000000).known);
    b={};b.axis[0]={-1,0,0};assert(!between(a,b,10000000).known);
    b={};assert(!between(a,b,0).known&&!between(a,b,100000001).known);
    Sample unknown;assert(!unknown.velocity({},velocity));
    assert(Sample::stationary().velocity({50,60,70},velocity)&&near(velocity,{}));
    V transported;
    assert(capsulePoint({0,0,0},{0,0,1},{.3f,0,0},{.3f,0,1},{.2f,0,.5f},transported));
    assert(near(transported,{.5f,0,.5f}));
    assert(capsulePoint({0,0,0},{0,0,1},{1,0,0},{2,0,0},{.2f,0,.5f},transported));
    assert(near(transported,{1.5f,0,-.2f}));
    assert(!capsulePoint({0,0,0},{0,0,1},{0,0,0},{0,0,2},{.2f,0,.5f},transported));
    // Animated joints change their separation. A point on the forearm follows
    // the same fraction along it, and one beyond the wrist follows the cap.
    assert(capsulePoint({0,0,0},{0,0,1},{0,0,0},{0,0,1.1f},{.2f,0,.25f},transported,true));
    assert(near(transported,{.2f,0,.275f}));
    assert(capsulePoint({0,0,0},{0,0,1},{0,0,0},{0,0,1.1f},{.2f,0,1.15f},transported,true));
    assert(near(transported,{.2f,0,1.25f}));

    contact_feedback::BatchGate gate;
    contact_feedback::Contact hit{12,{-3,0,0},{-3,0,0},{1,0,0}};
    gate.step(1000,1,true,true,nullptr,0);
    assert(!gate.step(1020,1,true,true,&hit,1).milliseconds); // hand/wall travel together
    gate.reset();gate.step(1000,1,true,true,nullptr,0);hit.surfaceVelocity={1,0,0};
    assert(gate.step(1020,1,true,true,&hit,1).milliseconds); // relative approach
    gate.reset();gate.step(1000,1,true,true,nullptr,0);hit.motionKnown=false;
    assert(!gate.step(1020,1,true,true,&hit,1).milliseconds);
    hit.motionKnown=true;
    assert(!gate.step(1040,1,true,true,&hit,1).milliseconds); // becoming known is not a second collision
    gate.step(1060,1,true,true,nullptr,0);gate.step(1100,1,true,true,nullptr,0);
    assert(gate.step(1150,1,true,true,&hit,1).milliseconds); // genuinely new contact can rumble
    puts("Contact motion: translated and rotating material points, unknown/reset refusal, relative-speed haptics PASS");
}
