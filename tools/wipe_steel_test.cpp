#include <cstdio>
#include "wipe_steel.h"
#include <array>
#include <cassert>
#include <cmath>
#include <limits>

static fing::Aff yaw(float angle,float x,float y,float z) {
    const float c=std::cos(angle),s=std::sin(angle);
    return {{c,-s,0,s,c,0,0,0,1},{x,y,z}};
}

static void expectPoint(const float out[3],const fing::Aff& model,contact_constraints::V v) {
    for(int i=0;i<3;++i) {
        const float expected=model.t[i]+model.R[3*i]*v.x+model.R[3*i+1]*v.y+model.R[3*i+2]*v.z;
        assert(std::fabs(out[i]-expected)<.02f);
    }
}

int main() {
    constexpr int count=655;
    std::array<float,(count+1)*16> palette{};
    float guard[3]{},tip[3]{};
    for(int joint:{592,637}) {
        wipe::SteelAnchor anchor;
        assert(!anchor.sample(palette.data(),count,100,guard,tip));
        const auto model=yaw(.7f,9,30,12);
        const auto placed=joint==592 ? model : yaw(-.8f,4,7,9);
        float local[16];
        fing::toPose(placed,local);
        anchor.bind(joint,local,model);
        auto scene=yaw(-2.f,15562,-20673,130);
        std::array<float,count*16> before{};
        fing::toPose(placed,before.data()+joint*16);
        fing::toPose(yaw(0,-22,0,0),before.data()+16);
        fing::toPose(yaw(0,0,0,0),before.data()+32);
        fing::toPose(yaw(0,0,0,25),before.data()+48);
        float node[16];fing::toPose(scene,node);
        anchor.capture(before.data(),count,node,1,2,3,100.f);
        assert(anchor.approach.pose.armPose && std::fabs(anchor.approach.foreCm-25)<.01f);
        for(int i=0;i<3;++i)assert(std::fabs(anchor.approach.pose.crook[i])<.001f);
        auto frame=scene;frame.t[0]=frame.t[1]=frame.t[2]=0;
        expectPoint(anchor.approach.pose.guard,fing::mul(frame,model),contact_items::adultSteelGuard);
        anchor.capture(before.data(),count,node,1,2,count,100);
        assert(!anchor.approach.foreCm);
        for(int mode=0;mode<2;++mode) {
            // Blending can leave the final root nonuniform. The steel's visible
            // endpoints still follow the same affine transform as the mesh.
            if(mode) {scene.R[1]+=.04f;scene.R[8]=.97f;}
            const auto finalRoot=fing::mul(scene,placed);
            float *slot=palette.data()+(joint+1)*16;
            fing::toPose(finalRoot,slot);
            assert(anchor.sample(palette.data(),count,100,guard,tip));
            const auto worldModel=fing::mul(scene,model);
            expectPoint(guard,worldModel,contact_items::adultSteelGuard);
            expectPoint(tip,worldModel,contact_items::adultSteelTip);
        }
        assert(!anchor.sample(palette.data(),joint,100,guard,tip));
        assert(!anchor.sample(palette.data(),count,0,guard,tip));
        float *slot=palette.data()+(joint+1)*16;
        for(int i=0;i<12;++i)slot[i]=0;
        assert(!anchor.sample(palette.data(),count,100,guard,tip));
        slot[5]=std::numeric_limits<float>::quiet_NaN();
        assert(!anchor.sample(palette.data(),count,100,guard,tip));
        float singular[16]{};
        anchor.bind(joint,singular,model);
        assert(anchor.root==-1);
    }
    // The native animation owns socket 637 while the sheathed blade frame is
    // calibrated from 591/592. Observe its actual steel as the animation
    // turns; direct controller geometry intentionally lies elsewhere.
    const auto hip=yaw(.4f,3,9,100), blade=yaw(-.7f,9,13,97), home=yaw(.27f,-3,6,16);
    const auto nativeHand=yaw(1.12f,41,-23,118);
    fing::Aff homeInv{},hipInv{};assert(fing::inv(home,homeInv)&&fing::inv(hip,hipInv));
    const auto steelLocal=fing::mul(homeInv,fing::mul(hipInv,blade));
    const auto authoredSteel=fing::mul(nativeHand,steelLocal);
    wipe::SteelAnchor animation;float placed[16];fing::toPose(nativeHand,placed);
    animation.bind(637,placed,authoredSteel);
    const auto afterBlend=yaw(.6f,46,-17,119);
    fing::toPose(afterBlend,palette.data()+638*16);
    assert(animation.sample(palette.data(),count,100,guard,tip));
    expectPoint(tip,fing::mul(afterBlend,steelLocal),contact_items::adultSteelTip);
    std::puts("PASS final rendered steel in both native placements, post-contact pose, partial animation blend, collapsed and stale palettes");
}
