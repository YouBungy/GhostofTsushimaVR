#include "../mod/src/contact_avatar.h"
#include <cassert>
#include <cstdio>
#include <limits>

int main(){
    using namespace contact_constraints;
    contact_avatar::Part chest{{0,0,-.30f},{0,0,.30f},.12f};
    contact_runtime::Frame frame;
    auto &hand=frame.hand[frame.holder];
    hand.valid=true;hand.palm={.11f,0,0};hand.radius=.015f;
    V push{};
    assert(contact_avatar::graspChestRelief(frame,chest,push));
    assert(std::fabs(push.x-.0275f)<1.e-5f&&std::fabs(push.y)+std::fabs(push.z)<1.e-6f);
    hand.palm=add(hand.palm,push);
    assert(!contact_avatar::graspChestRelief(frame,chest,push));

    hand.palm={};hand.shape.addPad({-.20f,.105f,0},.012f,-1);
    hand.shape.addPad({.20f,.105f,0},.012f,0);
    assert(length(hand.shape.pads[0].offset)>.132f&&length(hand.shape.pads[1].offset)>.132f);
    assert(contact_avatar::graspChestRelief(frame,chest,push));
    assert(std::fabs(push.y-.0295f)<1.e-5f&&std::fabs(push.x)+std::fabs(push.z)<1.e-6f);
    hand.palm=add(hand.palm,push);
    assert(!contact_avatar::graspChestRelief(frame,chest,push));

    auto &other=frame.hand[1-frame.holder];
    other.valid=true;other.palm={-.06f,0,0};other.radius=.04f;
    assert(!contact_avatar::graspChestRelief(frame,chest,push));
    frame.support=true;
    assert(contact_avatar::graspChestRelief(frame,chest,push)&&std::fabs(push.x+.08f)<1.e-5f);
    other.palmTracked=false;
    assert(!contact_avatar::graspChestRelief(frame,chest,push));
    chest.radius=std::numeric_limits<float>::infinity();
    assert(!contact_avatar::graspChestRelief(frame,chest,push));
    std::puts("Grasp clearance passed for overlapping palm, finger link, free and seated palms, joint limits and invalid torso.");
}
