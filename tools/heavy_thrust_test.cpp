#include "../mod/src/heavy_thrust.h"
#include "../mod/src/melee.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
using atk::v3;
int main(){
    using heavy_thrust::Detector;
    const auto forward=v3(0,1,0);
    Detector d;int n=0;
    for(int i=0;i<12;i++)n+=d.step(1000+i*20,v3(0,i*5.f,0),forward,true,true).thrust;
    assert(n==1); // one deliberate 2.5 m/s thrust, independent of weapon length
    for(int i=0;i<10;i++)assert(!d.step(1240+i*20,v3(0,55,0),forward,true,true).thrust);
    for(int i=0;i<12;i++)n+=d.step(1440+i*20,v3(0,55+i*5.f,0),forward,true,true).thrust;
    assert(n==2);
    for(int mode=0;mode<6;mode++){
        d.reset();n=0;
        for(int i=0;i<20;i++){
            auto grip=v3(0,i*5.f,0),axis=forward;
            if(mode==0)grip=v3(i*5.f,0,0); // side slash
            if(mode==1)grip=v3(0,-i*5.f,0); // pulling back
            if(mode==2){grip={};axis=v3(sinf(i*.3f),cosf(i*.3f),0);} // wrist rotation
            if(mode==3)grip=v3(0,i*.3f,0); // slow push
            n+=d.step(1000+i*20,grip,axis,mode!=4,mode!=5).thrust;
        }
        assert(!n);
    }
    // Locomotion translates the coherent head and hand equally: no thrust.
    d.reset();for(int i=0;i<100;i++){
        float h[3]={i*.2f,1.7f,-i*.3f},p[3]={h[0]+.2f,h[1]-.4f,h[2]-.3f};
        assert(!d.step(1000+i*11,atk::relativeGrip(p,h),forward,true,true).thrust);
    }
    // A vertical blade uses its actual axis, not an assumed controller -Z.
    d.reset();n=0;for(int i=0;i<12;i++)n+=d.step(1000+i*20,v3(0,0,i*5.f),v3(0,0,1),true,true).thrust;
    assert(n==1);
    d.reset();d.step(1000,{},forward,true,true);
    assert(!d.step(1200,v3(0,90,0),forward,true,true).thrust); // tracking gap
    assert(!d.step(1100,v3(0,180,0),forward,true,true).thrust); // clock reversal
    assert(!d.step(1100,v3(0,270,0),forward,true,true).thrust); // duplicate sample
    assert(!d.step(1120,v3(NAN,0,0),forward,true,true).thrust);
    assert(!d.step(1140,v3(0,300,0),forward,true,true).thrust); // first recovered pose
    // An uncharged thrust cannot turn into a new stroke when charge becomes ready.
    d.reset();for(int i=0;i<12;i++)assert(!d.step(1000+i*20,v3(0,i*5.f,0),forward,true,false).thrust);
    assert(!d.step(1240,v3(0,60,0),forward,true,true).thrust);
    // Use the real charge/swing state, including its early tip recognizer and
    // post-contact spend. A stab may not become a second slash or leak into the
    // next charge. Replay at different game tick rates.
    for(int dt:{11,20,33}) {
        atk::Cfg cfg;atk::Intent intent;Detector thrust;
        atk::V3 hands[2]={{-.2f,0,0},{0,0,0}};uint64_t now=1000;int strokes=0;
        auto tick=[&](float distance,float trigger,bool allow=true) {
            now+=dt;hands[1]={0,distance,0};
            const auto r=thrust.step(now,hands[1],forward,allow,intent.charge==2);
            const auto ev=intent.step(now,atk::add(hands[1],atk::mul(forward,37.5f)),hands,false,trigger,cfg,allow,r.thrust);
            if(ev&atk::E_SWING)++strokes;
            return ev;
        };
        for(int i=0;i<600/dt;i++)tick(0,1);
        assert(intent.charge==2 && intent.strikeKind()==1);
        float distance=0;
        for(int i=0;i<240/dt;i++){distance+=dt*.35f;tick(distance,1);}
        assert(strokes==1 && intent.heavies==1 && intent.strikeKind()==2);
        const int queued=intent.strikeKind();intent.spend();
        assert(queued==2 && intent.strikeKind()==0); // queued identity outlives charge
        for(int i=0;i<800/dt;i++)tick(distance,1);
        assert(strokes==1 && intent.charge==2 && intent.strikeKind()==1);
        // A lateral stroke still uses the old heavy/slash path.
        for(int i=0;i<240/dt;i++) {
            now+=dt;hands[1].x+=dt*.35f;
            const auto r=thrust.step(now,hands[1],forward,true,intent.charge==2);
            intent.step(now,atk::add(hands[1],atk::mul(forward,37.5f)),hands,false,1,cfg,true,r.thrust);
        }
        assert(intent.swings==2 && intent.heavies==2 && intent.strikeKind()==1);
    }
    // Actual owner thresholds, with a still charged hold before motion: at 90 Hz
    // the shorter tip ring previously spent a stab as kind 1 before the grip
    // ring qualified it. Both adult and child use these same gesture classes.
    for(int dt:{8,11,20,33})for(bool stab:{false,true}) {
        atk::Cfg cfg;cfg.minSpeed=1.8f;cfg.minTravelCm=14;
        atk::Intent intent;Detector thrust;atk::V3 hands[2]{};uint64_t now=1000;
        for(int i=0;i<600/dt;i++) {
            now+=dt;thrust.step(now,hands[1],forward,true,intent.charge==2);
            intent.step(now,{0,37.5f,0},hands,false,1,cfg);
        }
        assert(intent.charge==2);const auto began=now;float distance=0;int events=0;
        for(int i=0;i<240/dt;i++) {
            now+=dt;distance+=dt*.35f;hands[1]=stab?v3(0,distance,0):v3(distance,0,0);
            const auto r=thrust.step(now,hands[1],forward,true,intent.charge==2);
            const auto ev=intent.step(now,atk::add(hands[1],{0,37.5f,0}),hands,false,1,cfg,true,r.thrust);
            if(ev&atk::E_SWING) {
                ++events;assert(intent.strikeKind()==(stab?2:1));
                assert(now-began<=uint64_t(40+dt)); // required 14 cm at 3.5 m/s, plus one tick
                assert(intent.swingBeganAt==began); // defense uses onset, not recognition
            }
        }
        assert(events==1);
    }
    // Contact timing must also exclude the held charge. Keep light contacts on
    // the existing window, and never invent 100 ms of travel for a short charged
    // segment. This is the actual physical-hit core, with no game functions.
    assert(melee::selfTest());
    for(int dt:{11,20,33})for(bool chargedWindow:{false,true}) {
        melee::Core core{};melee::Cfg cfg;cfg.minSpeed=1.8f;cfg.minTravelCm=14;cfg.contactCm=0;
        melee::Target target;target.id=1;target.a={14,40,-10};target.b={14,40,10};target.r=14;target.reeval=true;
        melee::Hit hit[2];uint64_t now=1000;const melee::V3 body{};
        for(int i=0;i<600/dt;i++){now+=dt;core.step(now,{0,0,0},{0,80,0},&target,1,cfg,hit,2,{},&body);}
        const auto began=now;float distance=0;int hits=0;uint64_t firstHit=0;
        for(int i=0;i<240/dt;i++) {
            now+=dt;distance+=dt*.35f;target.swingAt=now;
            const int n=core.step(now,{distance,0,0},{distance,80,0},&target,1,cfg,hit,2,{},&body,chargedWindow?began:0);
            if(n){if(!firstHit)firstHit=now-began;assert(hit[0].travel>=14);}
            hits+=n;
        }
        if(chargedWindow){assert(hits==1);assert(firstHit<=uint64_t(40+dt));}
        else if(dt==11){assert(hits==1&&firstHit==55);} // unchanged ordinary-contact path
        else assert(hits==0); // old held-history window missed these complete passes
    }
    for(float speed:{.5f,3.5f}) {
        melee::Core core{};melee::Cfg cfg;cfg.minSpeed=1.8f;cfg.minTravelCm=14;
        melee::Target target;target.id=2;target.a={0,40,-10};target.b={0,40,10};target.r=30;target.reeval=true;
        melee::Hit hit[2];const melee::V3 body{};
        core.step(1000,{0,0,0},{0,80,0},&target,1,cfg,hit,2,{},&body);
        const float distance=speed; // 10 ms, 0.5 or 3.5 cm: too short even at high speed
        assert(!core.step(1010,{distance,0,0},{distance,80,0},&target,1,cfg,hit,2,{},&body,1000));
    }
    // The current blade orientation is calibrated and can be pitched upward.
    // Game turning/scaling cancels in the orientation-only inverse; world
    // translation never reaches either the classifier or this conversion.
    for(float yaw:{0.f,.7f,2.f}) {
        const float c=cosf(yaw),s=sinf(yaw),scale=2.f;
        const float basis[16]={c*scale,s*scale,0,0,-s*scale,c*scale,0,0,0,0,scale,0,999,-777,88,1};
        const auto desired=v3(.2f,.8f,.6f);
        const auto world=v3(-basis[4]*desired.x+basis[0]*desired.y+basis[8]*desired.z,
                            -basis[5]*desired.x+basis[1]*desired.y+basis[9]*desired.z,
                            -basis[6]*desired.x+basis[2]*desired.y+basis[10]*desired.z);
        assert(atk::len(atk::sub(heavy_thrust::relativeAxis(world,basis),desired))<1e-5f);
    }
    puts("heavy thrust: aligned grip travel, one event, rearm, slash/pull/flick/idle refusal, locomotion and tracking gaps PASS");
}
