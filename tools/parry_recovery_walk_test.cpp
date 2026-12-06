#include "../mod/src/parry_recovery_walk.h"
#include "../mod/src/contact_stereo.h"
#include <cassert>
#include <limits>
using namespace parry_recovery_walk;
static float field(const unsigned char* packet,unsigned byte){
    float f;std::memcpy(&f,packet+byte,4);return f;
}
// Independent planar reconstruction of native 6A1BA1/6 -> 6A1D29/38.
// The game rotates the sum of local motion, then adds the world vector.
static void checkPlanar(const Step& step,const float* delta,const float* velocity,float yaw,float speed){
    assert(step.applied && step.replacedLocal);
    const auto* p=step.request;
    for(unsigned i=0;i<2;++i){
        const float* r=i?velocity:delta;
        const float x=r[0]+field(p,0x20+32*i),y=r[1]+field(p,0x24+32*i);
        const float dx=x*std::cos(yaw)-y*std::sin(yaw)+field(p,0x60+32*i);
        const float dy=y*std::cos(yaw)+x*std::sin(yaw)+field(p,0x64+32*i);
        const float wanted=speed*(i?1.f:step.dt);
        assert(std::abs(dx-wanted*std::cos(step.angle))<.002f);
        assert(std::abs(dy-wanted*std::sin(step.angle))<.002f);
    }
}
// Alternate-eye re-enters native input on the frozen tick. Native stereo can
// replay graphics with a non-zero clock step. Neither is a second move.
static float stereoRun(bool alternate,double hz,int trackingHz) {
    constexpr uint64_t at=70000;
    const uintptr_t hero=1234;const uint64_t rig=73;
    State live{};LiveInput input{};
    uint32_t frame=0xffffffd0u;
    unsigned char req[0x90]{};const float zero[2]{};
    double seconds=0;float y=0;
    input.observe(combat_policy::moveRequest(hero,frame,at+469,0,1),100,rig,false);
    for(unsigned i=0;seconds<.71;++i){
        frame+=2;const uint64_t sim=101+i;
        const float dt=float((1+(int(i%3)-1)*.11)/hz);
        const uint64_t now=at+500+uint64_t(seconds*64)*1000/64;
        const uint64_t sampled=at+500+(uint64_t(seconds*trackingHz)*64/trackingHz)*1000/64;
        const auto current=combat_policy::moveRequest(hero,frame,sampled,0,1);
        assert(input.current(sim,rig,false));
        assert(input.request.hero==hero && input.request.magnitude==1.f);
        assert(uint32_t(frame-input.request.frame)==2u);
        assert(combat_policy::recent(now,input.request.ms,100));
        for(unsigned pass=0;pass<3;++pass){
            const bool frozen=contact_stereo::frozenView(pass==2 && alternate,pass==2 && !alternate?1:0);
            if(frozen)input.observe(combat_policy::moveRequest(hero,frame+1,now,0,0),sim,rig,frozen);
            Step st;st.request=req;st.parry=at;st.now=now;st.amount=input.request.magnitude;
            st.flags=observedPacket;st.y=y;st.dt=dt;st.measuredSpeed=i?1.2f:0;st.simulation=sim;
            st.tick=uint32_t(seconds*1000)+(frozen?1:0);st.angle=input.request.heading;st.units=100;
            if(input.current(sim,rig,frozen))st.supply(live,zero,zero);
            assert(st.applied==(pass==0));
            if(st.applied){float dy;std::memcpy(&dy,req+0x64,4);
                const float speed=std::min(420.f,1680.f*float(seconds+dt));
                checkPlanar(st,zero,zero,.7f,speed);
                assert(std::abs(dy-speed*dt)<.0001f);y+=dy;}
            if(pass==1)input.observe(current,sim,rig,false);
        }
        assert(input.request.ms==sampled && input.request.frame==frame);
        for(auto c:req)assert(!c);
        seconds+=dt;
    }
    return y;
}
int main(){
    {
        // A speed clamp alone leaves the heading free to follow a turn.
        // Reversing, redirecting or stopping the request is a real constraint.
        const float before[]={-.6f,.8f},scaled[]={-.21f,.28f};
        const float reversed[]={.3f,-.4f},side[]={.8f,.6f};
        const float zero[]={0.f,0.f},dust[]={-6e-10f,8e-10f};
        const float invalid[]={std::numeric_limits<float>::quiet_NaN(),.5f};
        assert(inputSource(false,before,side)==1);
        assert(inputSource(true,before,before)==1);
        assert(inputSource(true,before,scaled)==1);
        assert(inputSource(true,scaled,before)==1);
        for(const float* other:{reversed,side,zero,dust,invalid}){
            assert(inputSource(true,before,other)==2);
            assert(inputSource(true,other,before)==2);
        }
        for(bool alternate:{false,true}){
            LiveInput input{};
            input.observe(combat_policy::moveRequest(11,20,1000,scaled[0],scaled[1]),
                          41,2,false,inputSource(true,before,scaled));
            const bool frozen=contact_stereo::frozenView(alternate,alternate?0:1);
            input.observe(combat_policy::moveRequest(11,21,1011,reversed[0],reversed[1]),
                          41,2,frozen,inputSource(true,before,reversed));
            assert(frozen && input.current(42,2,false) && input.source==1 && input.request.frame==20);
            input.observe(combat_policy::moveRequest(11,22,1022,reversed[0],reversed[1]),
                          42,2,false,inputSource(true,before,reversed));
            assert(input.current(42,2,false) && input.source==2 && input.request.frame==22);
        }
    }
    {
        LiveInput input{};
        assert(!input.current(0,0,false));
        input.observe(combat_policy::moveRequest(100,17,600,1,0),11,2,false,2);
        assert(input.current(11,2,false) && input.current(12,2,false));
        assert(!input.current(10,2,false) && !input.current(13,2,false) &&
               !input.current(11,3,false) && !input.current(11,2,true));
        input.observe({},12,2,true,1);
        assert(input.source==2);
        assert(input.request.hero==100 && !input.current(13,2,false));
        input.observe({},12,2,false);assert(input.request.hero==0 && input.source==0);
    }
    for(double hz:{30.,36.,45.,59.94,60.,71.928,72.,75.,80.,89.91,90.,100.,119.88,120.,144.,165.})
        for(int tracked:{30,72,90,120})
            assert(stereoRun(true,hz,tracked)==stereoRun(false,hz,tracked));
    for(uint32_t extra : {0u,0x200u,0x800u,0x1000u,0x1a00u}){
        for(uint32_t accepted : {0x09u,0x0bu,0x3bu})
            assert(recoveryRequest(accepted|extra));
        for(uint32_t refused : {0u,0x01u,0x08u,0x32u,0x80u,0x8bu,0x13bu,0x1bbu,0x43bu})
            assert(!recoveryRequest(refused|extra));
    }
    // 10:36 report. A native plain parry and mode 16 begin on the same
    // timestamp. Held-stick standstill ends when native walking resumes.
    constexpr uint64_t at=2348296;
    assert(owns(2349359,at,at,recovery,at+16,0,0));
    assert(owns(at+600,at,at,recovery,at,0,0));
    assert(owns(at+1500,at,at,recovery,at,0,0));
    assert(!owns(at+850,0,at,recovery,at,0,0));
    assert(!owns(at+850,at,at+130,recovery,at,0,0));
    assert(!owns(at+850,at,at,recovery,at,at+500,0));
    assert(!owns(at+850,at,at,recovery,at,0,at+500));
    assert(!owns(at+850,at,at,0x913d73b9fd1eb335ULL,at,0,0));
    State s{};
    unsigned char req[0x90]{};
    float idle[2]{},walking[2]{0,1};
    assert(!requestMoving(req));
    WalkProbe probe{req};
    assert(probe.occupied());
    probe.observe(req+1,idle,idle);assert(probe.occupied());
    probe.observe(req,idle,idle);assert(!probe.occupied());
    probe.observe(req,walking,idle);assert(probe.occupied());
    probe.observe(req,idle,idle);assert(probe.occupied());
    WalkProbe velocity{req};velocity.observe(req,idle,walking);assert(velocity.occupied());
    auto sample=[&](Step& v,uint32_t clock){
        v.request=req;v.parry=at;v.tick=clock;v.simulation=clock;v.flags=0x3b;v.dt=.03f;v.amount=1;v.angle=0;v.units=100;
    };
    {
        Step step;sample(step,10);
        step.supply(s,walking,idle);assert(!step.applied);
        step.supply(s,idle,walking);assert(!step.applied);
        std::memcpy(req+0x24,&walking[1],4);
        step.supply(s,idle,idle);assert(!step.applied);
        std::memset(req+0x24,0,4);
        step.supply(s,idle,idle);assert(step.applied);
        float travel=0;std::memcpy(&travel,req+0x60,4);
        assert(std::abs(travel-50.4f*.03f)<.0001f);
    }
    for(auto c:req)assert(!c);
    Step twice;sample(twice,10);twice.supply(s,idle,idle);assert(!twice.applied);
    {
        Step againstWall;sample(againstWall,11);againstWall.supply(s,idle,idle);
        checkPlanar(againstWall,idle,idle,0,50.4f);
        assert(againstWall.decision.forward==0);
    }
    State native{};native.nativeWalk(at,12);
    Step already;sample(already,12);already.supply(native,idle,idle);assert(!already.applied);
    {
        Step gap;sample(gap,13);gap.supply(native,idle,idle);assert(gap.applied);
    }
    native.nativeWalk(at,14);
    Step resumed;sample(resumed,14);resumed.supply(native,idle,idle);assert(!resumed.applied);
    State stopped{};
    Step neutral;sample(neutral,13);neutral.amount=0;neutral.supply(stopped,idle,idle);assert(!neutral.applied);
    Step frozen;sample(frozen,14);frozen.dt=0;frozen.supply(stopped,idle,idle);assert(!frozen.applied);
    Step invalid;sample(invalid,15);invalid.angle=std::numeric_limits<float>::quiet_NaN();
    invalid.supply(stopped,idle,idle);assert(!invalid.applied);
    for(unsigned flags:{0x09u,0x0bu,0x3bu,0x20bu,0xa09u,0x1a3bu}){
        assert(eligible(flags,true) && !eligible(flags,false));
        // Any nonzero legacy native contribution keeps its original owner.
        for(unsigned lane:{0u,1u,0x20u,0x40u,0x60u,0x80u})for(int axis:{0,1}){
            State untouched{};float tiny[2]{};tiny[axis]=1e-6f;
            if(lane>1)std::memcpy(req+lane,tiny,sizeof tiny);
            unsigned char original[sizeof req];std::memcpy(original,req,sizeof req);
            Step st;sample(st,99);st.flags=flags;
            st.supply(untouched,lane==0?tiny:idle,lane==1?tiny:idle);
            assert(!st.applied && !untouched.last && !std::memcmp(req,original,sizeof req));
            std::memset(req,0,sizeof req);
        }
        for(int hz:{30,36,45,60,72,75,80,90,100,120,144,165}){
            State state{};float x=0;
            for(int i=-4;i<hz;++i){
                Step step;sample(step,100+i);step.x=x;step.dt=1.f/hz;step.amount=.65f;
                step.flags=flags;
                step.supply(state,idle,idle);
                const float expected=std::min(273.f,1680.f*step.dt*std::max(1,i+1));
                checkPlanar(step,idle,idle,0,expected);
                if(i>=0)x+=field(req,0x60); // collision ended, no stick change
            }
            const float integral=273.f*(1.f-.65f/8.f);
            assert(x>=integral-.01f && x<=integral+.02f+136.5f/hz);
            for(auto byte:req)assert(!byte);
        }
    }
    // Captured 13:11:35 parry and action ages. First and last from a
    // presented draw. These must not depend on a previous draw's provenance.
    struct Capture { unsigned age,actionAge;bool presented; };
    const Capture captures[]={{843,609,true},{484,312,false},{1032,797,false},
                              {1094,781,false},{563,313,true}};
    for(auto c:captures){
        auto t=at+c.age;
        assert(eligible(0x209,c.presented));
        assert(owns(t,at,at,recovery,t-c.actionAge,0,0,0x209));
        for(auto wrong:{0u,0x9u,0x20bu,0x3bu,0x289u,0x309u,0x389u,0xa09u})
            assert(!eligible(wrong,false));
        assert(!owns(t,at,at+100,recovery,t-c.actionAge,0,0,0x209));
        assert(!owns(t,at,at,recovery,t-c.actionAge,t-1,0,0x209));
        assert(!owns(t,at,at,recovery,t-c.actionAge,0,at+20,0x209));
        assert(!owns(t,at,at,recovery+1,t-c.actionAge,0,0,0x209));
        assert(!owns(t,at,at,recovery,at-80,0,0,0x209));
    }
    assert(owns(at+440,at,at,recovery,at+20,0,0,0x209));
    assert(owns(at+480,at,at,recovery,at+200,0,0,0x209));
    assert(!eligible(0x289,true));
    assert(eligible(0x3b,true));
    {
        // 13:34 native stereo: block, same enemy attacks again and the game
        // accepts the parry without a second mode-16 transition.
        constexpr uint64_t block=280961234,parry=280961890,launched=280962140,stop=280962968;
        const Witness w{parry,block,73,1234,96};
        assert(w.current(parry,73,1234,96));
        assert(!w.current(parry+1,73,1234,96) && !w.current(parry,74,1234,96));
        assert(!w.current(parry,73,1235,96) && !w.current(parry,73,1234,97));
        assert(!Witness{}.current(parry,73,1234,96));
        assert(!owns(stop,parry,block,recovery,launched,0,0,0x209));
        assert(owns(stop,parry,block,recovery,launched,0,0,0x209,w.entry));
        assert(!owns(stop,parry,block+20,recovery,launched,0,0,0x209,w.entry));
        assert(!owns(stop,parry,block,recovery+1,launched,0,0,0x209,w.entry));
        assert(!owns(stop,parry,block,recovery,parry-1,0,0,0x209,w.entry));
        assert(!owns(stop,parry,block,recovery,launched,stop,0,0x209,w.entry));
        assert(!owns(stop,parry,block,recovery,launched,0,parry+1,0x209,w.entry));
        assert(!owns(stop,parry,block,recovery,launched,0,0,0x3b,w.entry));
        assert(!owns(stop,parry,block,recovery,launched,0,0,0x209,0));
        State live{};float x=0;
        // The outgoing VR hit at 280963109 did not replace the native action.
        // Relative times here are measured from publication, +31ms after commit.
        const unsigned ms[]={1047,1063,1094,1110,1125,1157,1172,1204,1219,1235,1266,1282,1313,1329,1360,1375};
        const float speed[]={.27f,.23f,.21f,.19f,.16f,.15f,.12f,.11f,.09f,.07f,.07f,.05f,.04f,.02f,.01f,.21f};
        for(unsigned i=0;i<16;i++){
            Step st;sample(st,ms[i]);st.parry=parry;st.now=parry+31+ms[i];
            st.actionPtr=11;st.launched=launched;st.flags=observedPacket;st.x=x;st.dt=1.f/45.f;
            st.simulation=1+i;st.measuredSpeed=speed[i];float v[]={speed[i]*100.f,0},d[]={v[0]*st.dt,0};
            if(owns(st.now,parry,block,recovery,launched,0,0,st.flags,w.entry) &&
               st.stillOwns(parry,i<15?16:1,11,recovery,launched,0))st.supply(live,d,v);
            assert(st.applied==(i<15));
            if(st.applied){
                checkPlanar(st,d,v,.6f,std::min(420.f,1680.f*st.dt*(i+1)));
                x+=d[0]+field(req,0x20)+field(req,0x60);
            }
            if(st.applied)assert(std::abs(st.decision.proposed-speed[i])<.0001f);
        }
    }
    // 13:46: two graphics waits advanced wall time. The second hold
    // continued to +2234ms and the actual mode exited just afterwards.
    for(unsigned pause : {0u,490u,4000u}){
        Witness w{at,at,2,77,3};
        w.launch(11,recovery,at+250);
        for(unsigned age : {1547u,1578u,1609u,1625u,1656u,1688u,1703u,1734u,2234u}){
            assert(w.matches(11,at+250,at));
            assert(owns(at+age+pause,at,at,recovery,at+250,0,0,observedPacket,w.entry));
            assert(!owns(at+age+pause,at,at,recovery,at+250,at+1500,0,observedPacket,w.entry));
            assert(!w.matches(11,at+250,at+1));
            assert(!w.matches(11,at+251,at));
            assert(!w.matches(12,at+250,at));
        }
        w.launch(11,recovery,at+250);
        assert(!w.matches(11,at+250,at)); // even same-address same-clock reuse
        w.launch(11,recovery,at+940);
        assert(!w.matches(11,at+940,at));
    }
    {
        Step pending;pending.parry=at;pending.actionPtr=999;pending.launched=at+234;
        assert(pending.stillOwns(at,16,999,recovery,at+234,0));
        assert(!pending.stillOwns(at,16,999,recovery,at+234,at+775));
        assert(!pending.stillOwns(at,16,999,recovery,at+779,0));
        assert(!pending.stillOwns(at,16,999,recovery+1,at+234,0));
        assert(!pending.stillOwns(at,16,456,recovery,at+234,0));
        assert(!pending.stillOwns(at,1,999,recovery,at+234,0));
        assert(!pending.stillOwns(at+400,16,999,recovery,at+234,0));
    }
    auto held=[&](Step& step,unsigned tick){
        sample(step,tick);step.flags=0x209;step.measuredSpeed=.21f;
        step.now=at+550;step.dt=.01f;step.simulation=tick;
    };
    // Native movement owns both the game clock and the logical simulation.
    // Either can advance on its own. Zero is an unknown simulation identity.
    for(unsigned flags:{observedPacket,0x3bu,0x09u}){
        for(uint64_t ownerSim:{0ull,57ull})for(uint64_t sim:{0ull,57ull,58ull})
            for(unsigned clock:{500u,501u})for(bool sameParry:{false,true}){
                State owner{};
                owner.nativeWalk(sameParry?at:at-1,500,ownerSim);
                Step st;held(st,clock);st.flags=flags;st.simulation=sim;
                st.supply(owner,idle,idle);
                const bool occupied=sameParry && (clock==500 || (sim!=0 && sim==ownerSim));
                assert(st.applied==!occupied);
                if(occupied)assert(!owner.last && !requestMoving(req));
                else checkPlanar(st,idle,idle,0,16.8f);
            }
        for(auto b:req)assert(!b);
    }
    for(float exit:{1.5707963f,-1.5707963f,3.1415926f}){
        State live{};
        // No input at parry. Movement begins against a wall, then the
        // player turns. World collision rejects successive requests; they
        // stay at one acceleration step until there is accepted travel.
        for(unsigned i=0;i<8;++i){
            Step st;held(st,i+10);st.measuredSpeed=0;st.now+=i*10;
            if(i<3)st.amount=0;
            if(i==7)st.angle=exit;
            st.supply(live,idle,idle);
            assert(st.applied==(i>=3));
            if(st.applied)checkPlanar(st,idle,idle,0,16.8f);
            if(i>3)assert(std::abs(st.decision.forward)<.0001f);
        }
    }
    {
        // Dec 6, 13:11:35: measured speed per logged time (ms). The final
        // low-speed sample was mode 1, outside the recovery. Unrecorded native
        // root motion is modeled conservatively here as matching actual speed.
        struct Row{int ms;float speed;};
        const Row rows[]={{953,.95f},{984,.94f},{1000,.62f},{1031,.48f},{1047,.27f},
            {1078,.24f},{1094,.23f},{1109,.19f},{1141,.17f},{1156,.15f},{1188,.13f},
            {1203,.12f},{1234,.09f},{1250,.08f},{1266,.06f},{1297,.06f},{1313,.04f},
            {1344,.02f},{1359,.02f},{1391,0.f},{1406,.23f},{1422,.45f}};
        State live{};float x=0;unsigned applied=0;
        for(auto row:rows){
            Step st;held(st,row.ms);st.now=at+row.ms;st.x=x;st.dt=1.f/45.f;
            st.simulation=1+applied;st.measuredSpeed=row.speed;st.launched=at+234;st.actionPtr=11;
            float v[]={100.f*row.speed,0},d[]={v[0]*st.dt,0};
            if(st.stillOwns(at,row.ms<1406?16:1,11,recovery,at+234,0))st.supply(live,d,v);
            assert(st.applied==(row.ms<=1391));
            if(st.applied){
                ++applied;
                checkPlanar(st,d,v,1.1f,std::min(420.f,1680.f*st.dt*applied));
                x+=d[0]+field(req,0x20)+field(req,0x60);
            }
        }
        assert(applied==20);
    }
    // All four XY pairs are borrowed. Include off-axis world contributions,
    // nonzero local motion, and arbitrary Z/rotation fields, then compare bytes.
    for(float yaw:{0.f,1.37f,-1.9f,3.14f}){
        const float delta[]={-.2f,.5f},velocity[]={-20.f,50.f};
        unsigned char before[sizeof req];
        for(unsigned i=0;i<sizeof req;++i)req[i]=static_cast<unsigned char>(i*13+7);
        for(unsigned i=0;i<4;++i){
            const float scale=i%2?100.f:1.f;
            const float pair[]={.22f*scale,-.11f*scale};
            std::memcpy(req+0x20*(i+1),pair,8);
        }
        std::memcpy(before,req,sizeof req);
        State live{};
        {
            Step st;held(st,6);st.angle=-.7f;st.entrySpeed=299;
            st.supply(live,delta,velocity);
            checkPlanar(st,delta,velocity,yaw,315.8f);
            for(unsigned i=0;i<sizeof req;++i)
                if(i<32 || i%32>=8)assert(req[i]==before[i]);
        }
        assert(!std::memcmp(before,req,sizeof req));
        std::memset(req,0,sizeof req);
    }
    const float nan=std::numeric_limits<float>::quiet_NaN();
    // The observed speed of the rendered body does not tell us whether
    // the actor has made progress along the stick direction. The third
    // 13:57 recovery was 134 degrees off over the preceding MOVE/s window.
    for(float shown:{.2f,.30f,.7f,2.f,-1.f,nan}){
        float velocity[]={-200.f,85.f},delta[]={-2.f,.85f};
        State live{};Step st;held(st,5);st.measuredSpeed=shown;
        st.supply(live,delta,velocity);checkPlanar(st,delta,velocity,0,16.8f);
    }
    // Do not turn a teleport, NaN or non-gait motion into a walk, including
    // velocity-only outliers. No partial packet writes on a failed check.
    for(int offset:{0,1,0x20,0x40,0x60,0x80})for(float bad:{900.f,-975.f,nan}){
        State live{};Step st;held(st,5);float full[]={bad,0.f};
        if(offset>1)std::memcpy(req+offset,full,8);
        unsigned char before[sizeof req];std::memcpy(before,req,sizeof req);
        st.supply(live,offset==0?full:idle,offset==1?full:idle);
        assert(!st.applied && !live.last && !std::memcmp(req,before,sizeof req));
        std::memset(req,0,sizeof req);
    }
    // An exact 0x209 request may be a slow walk or strafe. Adjacent
    // packets must never inherit the replacement of existing travel.
    for(float input:{.051f,.25f,.5f,.75f,1.f}){
        State live{};
        for(unsigned flags:{0x09u,0x20bu,0x3bu,0x209u}){
            Step st;held(st,9);st.flags=flags;st.angle=.9f;st.amount=input;
            st.entrySpeed=500;st.curve=380;
            st.supply(live,walking,walking);
            if(flags==observedPacket)checkPlanar(st,walking,walking,1.2f,380.f*input);
            else assert(!st.applied);
        }
    }
    for(float bad:{0.f,.05f,-.01f,1.1f,nan}){
        State live{};Step st;held(st,5);st.amount=bad;
        st.supply(live,idle,idle);assert(!st.applied && !live.last);
    }
    for(float bad:{0.f,-.01f,.051f,nan}){
        State live{};Step st;held(st,5);st.dt=bad;
        st.supply(live,idle,idle);assert(!st.applied && !live.last);
    }
    for(int hz:{30,36,45,60,72,75,80,90,100,120,144,165}){
        const float dt=1.f/hz;
        // A rotating view and a backward shuffling actor are independent.
        // Use the 13:57 directional discrepancies over real-time steps.
        for(float degree:{17.f,94.f,134.f,178.f}){
            const float theta=degree*.01745329252f;
            float velocity[]={200.f*std::cos(theta),200.f*std::sin(theta)};
            float delta[]={velocity[0]*dt,velocity[1]*dt};
            State track{};float x=0;
            for(int i=0;i<hz/2;++i){
                Step st;held(st,100+i);st.dt=dt;st.x=x;
                st.measuredSpeed=i%2?.2f:2.3f;
                st.supply(track,delta,velocity);
                checkPlanar(st,delta,velocity,-.77f,std::min(420.f,1680.f*dt*(i+1)));
                x+=field(req,0x60);
            }
            assert(x>140.f);
        }
        // Native walk owner takes priority even if the request arrives on a
        // different path. Floating point dust is not an independent step.
        const float eps=.1f;
        for(float speed:{.01f,.15f,80.f,nan}){
            const float v[]={speed,0},d[]={speed*dt,0};
            const bool nontrivial=!(speed<=eps);
            for(unsigned off:{0x20u,0x40u,0x60u,0x80u}){
                std::memcpy(req+off,(off==0x20||off==0x60)?d:v,8);
                assert(requestMoving(req,eps,dt)==nontrivial);
                assert(requestMoving(req)); // old strict caller still sees any travel
                std::memset(req,0,sizeof req);
            }
            for(bool velocityOnly:{false,true}){
                WalkProbe probe{req};probe.epsilon=eps;probe.dt=dt;
                probe.observe(req,velocityOnly?idle:d,velocityOnly?v:idle);
                assert(probe.occupied()==nontrivial);
            }
        }
        State live{};float y=0;
        for(int i=0;i<hz;++i){
            Step st;held(st,5500+i);st.dt=dt;st.simulation=1+i;
            st.angle=1.5707963268f;st.y=y;st.now+=i*1000/hz;
            st.measuredSpeed=i?1.2f:.27f;
            float vel[]={0,-27.f*(hz-i)/hz},d[]={0,vel[1]*dt};
            st.supply(live,d,vel);
            checkPlanar(st,d,vel,.9f,std::min(420.f,1680.f*dt*(i+1)));
            y+=field(req,0x64);
        }
        // Integral for a quarter-second acceleration up to 4.2 m/s after
        // one second, with no more than half a tick of integration error.
        assert(y>=367.49f && y<=367.52f+210.f*dt);
        for(float turn:{.5f,1.5707963f,3.1415926f}){
            State test=live;Step st;held(st,8000);st.simulation=hz+1;st.dt=dt;
            st.y=y;st.angle=live.heading+turn;
            const float next=std::min(420.f,420.f*std::max(0.f,std::cos(turn))+1680.f*dt);
            st.supply(test,idle,idle);checkPlanar(st,idle,idle,-.2f,next);
        }
        // One submitted step per simulation AND per native clock, even if
        // the other id changes. A real native walk also owns its entire tick.
        for(int kind:{0,1,2}){
            State test=live;Step st;held(st,live.tick+(kind!=0));st.simulation=live.simulation+(kind!=1);
            if(kind==2)test.nativeWalk(at,st.tick);
            st.supply(test,idle,idle);assert(!st.applied);
        }
        // No collision debt. Hold a straight line through a blocked series,
        // then let an NPC leave without any change of controller direction.
        for(int i=0;i<10;++i){
            Step st;held(st,8000+i);st.simulation=hz+1+i;st.dt=dt;st.angle=live.heading;st.y=y;
            st.supply(live,idle,idle);
            checkPlanar(st,idle,idle,0,i?1680.f*dt:420.f);
        }
        for(int i=1;i<=hz/3;++i){
            y+=live.expected;
            Step st;held(st,8010+i);st.simulation=live.simulation+1;st.dt=dt;st.angle=live.heading;st.y=y;
            st.supply(live,idle,idle);
            checkPlanar(st,idle,idle,0,std::min(420.f,(i+1)*1680.f*dt));
        }
        // Stop and restart. A previously full-speed descriptor cannot be
        // consumed again after a neutral gap, even if less than 1 s old.
        WalkingSample gait;gait.observe(9,44,8900,415,0,430,100);
        {
            Step stopped;held(stopped,9000);stopped.dt=dt;stopped.simulation=live.simulation+1;
            stopped.amount=0;stopped.walking(gait,9,44);
            stopped.supply(live,idle,idle);assert(!stopped.applied);
        }
        for(bool fresh:{false,true}){
            State test=fresh?State{}:live;Step st;held(st,9010);st.dt=dt;st.simulation=live.simulation+2;
            st.walking(gait,9,44);st.supply(test,idle,idle);
            checkPlanar(st,idle,idle,0,fresh?std::min(430.f,415.f+1720.f*dt):1720.f*dt);
        }
        for(auto key:{0,1,2}){
            Step st;held(st,key==2?10340:9010);st.dt=dt;
            st.walking(gait,key==0?10:9,key==1?45:44);
            assert(st.entrySpeed==0);
            if(key!=2)assert(st.curve==0);
        }
        for(auto byte:req)assert(!byte);
    }
}
