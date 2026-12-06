#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#endif
#include <cassert>
#include <cmath>
#include <cstdio>
#include <limits>
#include "../mod/src/contact_blade_drive.h"

using namespace contact_blade_drive;
using contact_blade_anchor::faceGap;
static const fbik::Rot identity{{1,0,0,0,1,0,0,0,1}};

static Hit wall(){
    Hit result;result.touching=true;result.kind=Kind::World;result.surface=82;
    result.point={0,.45f,0};result.normal={1,0,0};return result;
}

static contact_runtime::Frame katana(bool support){
    contact_runtime::Frame f;f.epoch=9;f.time=1000000000;f.playerBlade=f.hands=f.weapons=true;f.holder=1;f.support=support;
    auto &h=f.hand[1];h.valid=true;h.item=17;h.wrist={.0135f,0,0};h.weapons=3;
    h.weapon[0]={{.0135f,.045f,0},{.0135f,.36f,.005f},.003f,.32f,false,{.009f,0,0}};
    h.weapon[1]={{.0135f,.36f,.005f},{.0135f,.84f,0},.003f,.481f,false,{.009f,0,0}};
    h.weapon[2]={{.018f,-.09f,0},{.018f,.035f,0},.008f,.126f,true,{}};
    return f;
}

static void coupled(){
    auto h=katana(false).hand[1];auto hit=wall();
    h.weapon[1].b.x-=.055f;
    const float initial=-faceGap(h,hit);
    auto r=identity;V w=h.wrist;assert(project(h,hit,r,w));
    const auto shown=place(h,r,w);
    assert(initial>.05f&&faceGap(shown,hit)>.00135f);
    assert(w.x-h.wrist.x>0&&w.x-h.wrist.x<initial*.35f);
    assert(std::abs(shown.weapon[1].halfWidth.y)>1e-4f);
    const auto radians=std::acos(std::clamp((r.m[0]+r.m[4]+r.m[8]-1.f)*.5f,-1.f,1.f));
    assert(radians>.03f);
    // A contact close to the wrist needs more translation. Include a round
    // pommel and both signed edges of a rotated, rounded blade.
    h.weapon[2].a.x=h.weapon[2].b.x=-.025f;
    r=identity;w=h.wrist;assert(project(h,hit,r,w));
    const auto broad=place(h,r,w);
    assert(faceGap(broad,hit)>.00135f&&w.x-h.wrist.x>.02f);
    h.weapon[1].radius=std::nanf("");assert(!project(h,hit,r,w));
    std::printf("tip deficit %.2f mm, accepted steel clearance %.3f mm, coupled turn %.2f deg\n",
                initial*1000,faceGap(shown,hit)*1000,radians*57.29578f);
}

static void slide(bool joined,float step,unsigned hz){
    auto tracked=katana(joined),shown=tracked;auto hit=wall();
    contact_runtime::translateDrawn(tracked.hand[1],{-.16f,0,0});
    Binding binding;binding.publish(tracked,shown,hit);
    assert(binding.sample==tracked.time);
    auto next=tracked;next.time+=1000000000/hz;
    contact_runtime::translateDrawn(next.hand[1],{-.00035f,step,0});
    auto r=identity;V w{};
    assert(binding.target(tracked,shown,next,hit,r,w)&&project(next.hand[1],hit,r,w));
    auto output=next;output.hand[1]=place(next.hand[1],r,w);
    assert(faceGap(output.hand[1],hit)>.00135f);
    const auto prior=material(shown.hand[1],binding.station),after=material(output.hand[1],binding.station);
    assert(std::abs(prior.x-after.x)<.0001f&&std::abs(after.y-prior.y-step)<.0001f);
    // Locked-axis controller pressure must not accumulate, and a stationary
    // controller must not drive a second scrape along the old rail.
    binding.publish(next,output,hit);
    auto stationary=next;stationary.time+=1000000000/hz;
    assert(binding.target(next,output,stationary,hit,r,w));
    assert(length(sub(w,output.hand[1].wrist))<.0001f);
    auto retired=stationary;retired.epoch++;assert(!binding.target(next,output,retired,hit,r,w));
    retired=stationary;retired.hand[1].item++;assert(!binding.target(next,output,retired,hit,r,w));
    retired=stationary;retired.support=!joined;assert(!binding.target(next,output,retired,hit,r,w));
    retired=stationary;retired.time+=200000000;assert(!binding.target(next,output,retired,hit,r,w));
    auto second=hit;second.surface++;assert(!binding.target(next,output,stationary,second,r,w));
    second=hit;second.point.x+=.02f;assert(!binding.target(next,output,stationary,second,r,w));
    second=hit;second.normal={0,1,0};assert(!binding.target(next,output,stationary,second,r,w));
    retired=stationary;contact_runtime::translateDrawn(retired.hand[1],{.025f,0,0});
    assert(!binding.target(next,output,retired,hit,r,w));
    retired=stationary;contact_runtime::translateDrawn(retired.hand[1],{-.035f,.002f,0});
    assert(!binding.target(next,output,retired,hit,r,w));
    second=hit;second.surfaceVelocity={.3f,0,0};binding.publish(next,output,second);assert(!binding.sample);
}
static void hilt(){
    auto f=katana(false);auto &other=f.hand[0];other.valid=true;other.palm={.4f,-.05f,0};other.radius=.022f;
    assert(!handOnHilt(f));
    f.gripTaken[0]=true;assert(handOnHilt(f));f.gripTaken[0]=false;
    other.shape.count=1;other.shape.pads[0].radius=.015f;other.shape.pads[0].offset={-.38f,0,0};
    assert(handOnHilt(f));
    other.palm.z=.07f;assert(!handOnHilt(f));
    other.palm={.02f,-.055f,0};other.shape.count=0;assert(handOnHilt(f));
    f.support=true;assert(!handOnHilt(f));
}
static void directedWithdrawal(){
    const auto goal=katana(false).hand[1];
    const auto shifted=place(goal,identity,add(goal.wrist,{.20f,0,0}));
    float delta=0;
    assert(returnAlong(shifted,goal,{-1,0,0},.15f,.08f,delta));
    assert(std::fabs(delta-.12f)<.00001f);
    assert(!returnAlong(shifted,goal,{1,0,0},.50f,.08f,delta));
    assert(!returnAlong(shifted,goal,{-1,0,0},.10f,.08f,delta));
    auto wider=shifted;
    wider.weapon[0].halfWidth.z+=.09f;
    assert(!returnAlong(wider,goal,{-1,0,0},.50f,.08f,delta));
    auto corrupt=shifted;
    corrupt.weapon[1].a.y=std::numeric_limits<float>::quiet_NaN();
    assert(!returnAlong(corrupt,goal,{-1,0,0},.50f,.08f,delta));
    assert(returnAlong(goal,goal,{1,0,0},.02f,.001f,delta)&&delta==0.f);
}


int main(){
    coupled();hilt();directedWithdrawal();
    for(bool joined:{false,true})for(unsigned hz:{30u,45u,72u,90u,120u,144u})
        for(float travel:{-.095f,-.001f,0.f,.001f,.095f})slide(joined,travel,hz);
    std::puts("PASS 60 one/two-hand slow, fast, stationary, corner, withdrawal and identity traces");
}
