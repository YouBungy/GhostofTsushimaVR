#include "../mod/src/contact_blade_drive.h"
#include <cassert>
#include <cstdio>

int main(){
    using namespace contact_blade_drive;
    contact_runtime::Frame pose;pose.epoch=41;pose.time=1000000000;pose.holder=1;pose.weapons=pose.playerBlade=true;
    auto &hand=pose.hand[1];hand.valid=true;hand.item=17;hand.weapons=1;
    hand.wrist={.40f,0,0};hand.palm=hand.wrist;
    hand.weapon[0]={{.48f,0,0},{.80f,0,0},.005f,.32f,false,{0,0,.009f}};
    contact_scene::Scene scene;scene.epoch=pose.epoch;scene.time=pose.time;scene.complete=true;
    scene.minimum={-2,-2,-2};scene.maximum={2,2,2};
    auto post=std::make_shared<contact_scene::Surface>();post->id=129;post->kind=Kind::World;
    const contact_scene::Triangle faces[]={
        {{1.f,-.10f,-.15f},{1.f,.10f,-.15f},{1.f,.10f,.15f}},
        {{1.f,-.10f,-.15f},{1.f,.10f,.15f},{1.f,-.10f,.15f}}};
    assert(post->mesh.build(faces,2));scene.surfaces.push_back(post);
    Hit face;face.touching=true;face.surface=post->id;face.kind=Kind::World;face.normal={-1,0,0};face.point={1,0,0};
    assert(wallAhead(pose,scene,face,nullptr));
    auto edge=pose;contact_runtime::translateDrawn(edge.hand[1],{0,.095f,0});
    assert(wallAhead(edge,scene,face,nullptr));
    auto outside=pose;contact_runtime::translateDrawn(outside.hand[1],{0,.20f,0});
    assert(!wallAhead(outside,scene,face,nullptr));
    auto wrong=face;wrong.surface++;assert(!wallAhead(pose,scene,wrong,nullptr));
    auto backward=face;backward.normal={1,0,0};assert(!wallAhead(pose,scene,backward,nullptr));
    auto hilt=pose;hilt.hand[1].weapon[0].gripHardware=true;assert(!wallAhead(hilt,scene,face,nullptr));
    scene.surfaces.clear();assert(!wallAhead(pose,scene,face,nullptr));
    std::puts("Detached blade approach certified actual finite steel contact; acquisition, edge travel, leaving the prop, surface replacement, reverse face and hilt-only contact passed.");
}
