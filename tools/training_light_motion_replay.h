#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include "attack.h"
#include "training_stroke.h"
#include "training_sword.h"
#include "support_grip.h"
#include "heavy_thrust.h"
#include "melee.h"

// Included after the real child input/contact hooks in training_swing_input_test.
// Coordinates here are OpenXR metres, with the same grip/head conversion used in game.
namespace training_light_replay {
enum class Move {Hold,Waggle,Walking,MovingGame,DriftingFit,MildWithFit,AxialRoll,CutAndLift,ShortCut,Lateral,Rising,Compact};
constexpr float lever=36.5f; // December 4 guard 17.5, right fist 9, blade-out 45 cm.
const char* name(Move m){
    static const char* names[]={"held","tiny","walking","game body","socket drift","mild+socket","axial roll","cut/lift","short arc","lateral","rising","compact"};
    return names[int(m)];
}
inline float unit(float t,float start,float duration){return std::fmin(1.f,std::fmax(0.f,(t-start)/duration));}
inline double frameSeconds(int rate,int sample){
    if(rate==-72)return (sample%11==5?2.:1.)/72.;
    if(rate==-36)return (sample%4==0?1.:2.)/72.;
    const int mixed[]={30,72,90,120,144};
    return 1./(rate?rate:mixed[(sample*3+sample/7)%5]);
}
struct Counts{int adult=0,oldChild=0,nowChild=0,presses=0,hits=0,overRise=0;};
inline Counts run(int rate,Move m){
    reset();atk::Cfg cfg;cfg.minSpeed=1.8f;cfg.minTravelCm=14;
    atk::Intent adult{},oldChild{},child{};training_stroke::Pass pass;training_stroke::RoomBlade history;
    Counts counts;
    double elapsed=0;float oldAxis=0;unsigned ticks=0;
    for(;elapsed<1.2;++ticks){
        elapsed+=frameSeconds(rate,ticks);const float t=float(elapsed),f=unit(t,.4f,.085f),lift=unit(t,.58f,.095f);
        const u64 now=7000+(u64)std::llround(elapsed*1000);clockNow=now;
        float head[3]={0,1.72f,0},hand[3]={.22f,1.14f,-.45f},q[4]={0,0,0,1};
        float axis[3]={0,0,-1},angle=0,drift=0,gameX=0;
        if(m==Move::Waggle){hand[0]+=.008f*std::sin(75*t);angle=.034f*std::sin(75*t);}
        if(m==Move::Walking){head[0]+=.8f*t;hand[0]+=.8f*t;}
        if(m==Move::MovingGame)gameX=.8f*unit(t,.35f,.12f);
        if(m==Move::DriftingFit){if(ticks>=36&&ticks<54)oldAxis+=2.45f*.01745329252f;drift=oldAxis;}
        if(m==Move::MildWithFit){
            const float part=unit(t,.40f,.145f);
            hand[0]+=.072f*part;angle=-.105f*part;
            if(t>.40f&&t<=.55f)oldAxis+=2.45f*.01745329252f;
            drift=oldAxis;
        }
        if(m==Move::AxialRoll){q[2]=std::sin(f*.45f);q[3]=std::cos(f*.45f);}
        if(m==Move::CutAndLift){hand[1]-=.39f*f-.027f*lift;hand[2]-=.09f*f;}
        if(m==Move::ShortCut){hand[0]+=.12f*f;angle=-.62f*f;}
        if(m==Move::Lateral)hand[0]+=.33f*f;
        if(m==Move::Rising){hand[1]+=.36f*f;hand[2]-=.20f*f;}
        if(m==Move::Compact)hand[0]+=.18f*f;
        if(m!=Move::AxialRoll){q[1]=std::sin(.5f*angle);q[3]=std::cos(.5f*angle);}
        const auto grip=atk::relativeGrip(hand,head);atk::V3 hands[2]={{},grip};
        // Native game motion changes both world frames. Run the same fitted
        // attachment calculation as the game, including its GoT -> XR mapping.
        const float cs=std::cos(gameX*2),sn=std::sin(gameX*2),ca=std::cos(drift),sa=std::sin(drift);
        const fing::Aff controller={{cs,-sn,0,sn,cs,0,0,0,1},{gameX+hand[0],hand[1],hand[2]}};
        const fing::Aff attachment={{0,sa,ca,0,ca,-sa,-1,0,0},{.09f,0,0}};
        const auto model=fing::mul(controller,attachment);
        check(training_sword::controllerBlade(controller,model,axis),"actual rendered socket supplies its own controller-local axis");
        const training_stroke::RoomBlade::Rotation rot={q[0],q[1],q[2],q[3],now};
        const auto displayed=training_stroke::RoomBlade::tip(grip,rot,{axis[0],axis[1],axis[2]},lever);
        const auto adultTip=atk::relativeTip(hand,q,head,lever);
        const auto a=adult.step(now,adultTip,hands,false,0,cfg);
        const auto o=oldChild.step(now,displayed,hands,false,0,cfg);
        counts.adult+=(a&atk::E_SWING)!=0;
        auto allows=[](const atk::Intent& i){return training_stroke::attacks(i.swingGrip.y,i.swingGrip.z,i.swingGrip.x,i.swDy,i.swDz,i.swDx,i.thrustStroke);};
        counts.oldChild+=((o&atk::E_SWING)&&allows(oldChild));
        atk::V3 corrected{};check(history.project(child,now,grip,q,axis,lever,corrected),"valid coherent XR grip history");
        const auto ev=child.step(now,corrected,hands,false,0,cfg);const bool recognized=(ev&atk::E_SWING)!=0,accepted=recognized&&allows(child);
        pass.sample(child.swingBeganAt,child.motionAt,recognized,true,accepted,now,40);
        if(accepted){
            ++counts.nowChild;recognizedStroke=pass.stroke;
            counts.overRise+=child.swDz>18.f;
            const int priorEffects=nativeEffects;nativeDelivery(record);
            check(nativeEffects==priorEffects,"native animation alone cannot deal damage");
            const auto before=vrin::nForced.load();precontact(0,true,child.swDz>18.f&&!pass.owns(child.swingBeganAt));
            counts.presses+=vrin::nForced.load()!=before;
            check(!contactGate.at,"native telegraph alone owns no hit");
            check(contact((u8*)20,0,pass.stroke),"physical contact can own this qualified light");
            nativeDelivery(record);nativeDelivery(record);
            counts.hits+=nativeEffects-priorEffects;
        }
        if(t>1.0f){
            check(!pass.stroke,"a stopped blade cannot arm another body hit");
            const int effects=nativeEffects;nativeDelivery(record);
            check(nativeEffects==effects,"quiet controller cannot deliver a native animation or duplicate hit");
        }
    }
    check(counts.nowChild==counts.adult,"child/adult recognition parity on matched room motions");
    check(counts.presses==counts.nowChild&&counts.hits==counts.nowChild,"one native X and one real contact per accepted physical pass");
    return counts;
}
inline void supportCourse(int rate,bool joined,int action,float& maximumSteering){
    reset();atk::Cfg cfg;cfg.minSpeed=1.8f;cfg.minTravelCm=14.f;
    atk::Intent adult{},child{};training_stroke::Pass pass;training_stroke::RoomBlade history;
    heavy_thrust::Detector adultStab,childStab;support_grip::Grace gap;bool twoHand=false;
    float weight=0,steering=0;int grabs=0,releases=0,events=0,adultEvents=0,receipts=0,paid=0;
    int sampled=0;double elapsed=0;const int mixed[]={30,72,90,120,144};
    const float basis[16]={1,0,0,0,0,1,0,0,0,0,1,0,0,0,0,1},q[4]={0,0,0,1},head[3]={0,1.7f,0};
    const fing::Aff item={{0,0,1,0,1,0,-1,0,0},{0,0,0}};
    const fing::Aff support={{1,0,0,0,1,0,0,0,1},{0,0,-.10f}};
    while(elapsed<1.9){
        const float dt=1.f/(rate?rate:mixed[(sampled++*3)%5]);elapsed+=dt;
        const float t=float(elapsed),forward=unit(t,1.10f,.085f);
        const u64 now=14000+(u64)std::llround(elapsed*1000);clockNow=now;
        const float trigger=action==2&&t>=.46f&&t<1.50f?1.f:0.f;
        const float squeeze=joined&&((t>=.12f&&t<.32f)||(t>=.42f&&t<1.60f))?.95f:0.f;
        const float raw[3]={.19f+(action==1?.32f*forward:0.f),1.17f,-.4f-(action==2?.34f*forward:0.f)};
        const fing::Aff primary={{1,0,0,0,1,0,0,0,1},{-raw[2],-raw[0],raw[1]}};
        const auto fitted=fing::mul(primary,item),socket=fing::mul(fitted,support);
        float local[3];check(training_sword::controllerBlade(primary,fitted,local),"fitted primary precedes support rotation");
        float left[3]={socket.t[0],socket.t[1],socket.t[2]};
        if(t>.52f&&t<.88f){left[1]+=.065f*std::sin((t-.52f)*38);left[2]+=.027f*std::sin((t-.52f)*23);}
        const float rawLeft[]={-left[1],left[2],-left[0]};
        const auto supportSample=support_grip::read(true,21,squeeze,rawLeft,21,raw);
        if(!twoHand&&squeeze>.65f&&training_sword::withinSupportGrip(left,socket.t,primary.t,.01f)){twoHand=true;gap={};++grabs;}
        else if(twoHand){
            const auto why=support_grip::reason(supportSample,true,false,false,true,true,true,true);
            if(gap.update(why,now,300).end!=support_grip::Reason::None){twoHand=false;++releases;}
        }
        weight=std::clamp(weight+(twoHand?dt:-dt)/.15f,0.f,1.f);
        const auto aimed=fing::mul(training_sword::steer(primary,item,support,left,weight,.5f),item);
        const auto axis=heavy_thrust::relativeAxis({aimed.R[2],aimed.R[5],aimed.R[8]},basis);
        steering=std::max(steering,float(std::acos(std::clamp(axis.y,-1.f,1.f))*57.2957795));
        atk::V3 hands[2]={atk::relativeGrip(rawLeft,head),atk::relativeGrip(raw,head)},tip{};
        check(history.project(child,now,hands[1],q,local,lever,tip),"support does not replace the primary tracked history");
        const bool charged=child.charge==2;const auto began=child.chargeAt,released=child.releasedAt;
        const auto thrust=childStab.step(now,hands[1],axis,true,charged);
        const auto adultThrust=adultStab.step(now,hands[1],{0,1,0},true,adult.charge==2);
        const auto a=adult.step(now,atk::relativeTip(raw,q,head,lever),hands,weight>.5f,trigger,cfg,true,adultThrust.thrust);
        const auto ev=child.step(now,tip,hands,weight>.5f,trigger,cfg,true,thrust.thrust);
        adultEvents+=(a&atk::E_SWING)!=0;
        const bool recognized=(ev&atk::E_SWING)!=0;
        const bool attack=recognized&&training_stroke::attacks(child.swingGrip.y,child.swingGrip.z,child.swingGrip.x,child.swDy,child.swDz,child.swDx,child.thrustStroke);
        pass.sample(child.swingBeganAt,child.motionAt,recognized,true,attack,now,40);
        if(!attack)continue;
        ++events;const int kind=child.strikeKind();const auto heldTo=released?released:now;
        const bool physicalCharge=charged&&child.thrustStroke&&began&&heldTo>=began&&heldTo-began>=training_thrust::holdMs;
        paid+=physicalCharge;
        check(kind==(action==2?2:0)&&kind==adult.strikeKind(),"handedness preserves adult kind");
        check(!joined||weight>.99f,"both hands are on the handle during a coordinated cut or stab");
        recognizedStroke=pass.stroke;precontact(kind);
        check(inputKind==kind&&vrin::nForced==1&&vrin::forceMask==(kind==2?vrin::XB_Y:vrin::XB_X),"actual native X or charged Y preparation");
        check(!contactGate.at&&contact((u8*)20,kind,pass.stroke),"genuine coordinated passage alone arms its owned native receipt");
        if(kind==2)*(u64*)(record+0x80)=training_thrust::piercingHit;
        const int before=nativeEffects;nativeDelivery(record);nativeDelivery(record);receipts+=nativeEffects-before;
    }
    const int expected=action!=0;
    check(events==expected&&adultEvents==expected&&receipts==expected&&vrin::nForced==u64(expected),"one/two hand classification, teaching input and receiver match");
    check(paid==(action==2),"only genuine paid physical axial thrust");
    check(grabs==(joined?2:0)&&releases==grabs,"squeeze, release, new grab and final release tracked independently");
    check(joined?steering>10.f:steering<.01f,"jitter moves the supported blade with a stationary primary, without issuing an attack");
    maximumSteering=std::max(maximumSteering,steering);
}
inline bool isAttack(const atk::Intent& stroke){
    return training_stroke::attacks(stroke.swingGrip.y,stroke.swingGrip.z,stroke.swingGrip.x,
                                    stroke.swDy,stroke.swDz,stroke.swDx,stroke.thrustStroke);
}
inline void orientationCourse(int rate,int prior,int direction,int pitch,int yaw){
    reset();atk::Cfg cfg;cfg.minSpeed=1.8f;cfg.minTravelCm=14;
    atk::Intent adult{},child{};training_stroke::RoomBlade history;training_stroke::Pass pass;
    const float head[]={0,1.7f,0},local[]={0.f,0.f,-1.f};unsigned adultCount=0,nativeCount=0;
    double elapsed=0;
    for(int i=0;elapsed<1.15;++i){
        elapsed+=frameSeconds(rate,i);
        const float t=rate==64?std::floor(float(elapsed)*72)/72:float(elapsed);
        const float cut=unit(t,.24f,.08f),gentle=unit(t,.68f,.055f)-unit(t,.82f,.08f);
        const float xd=(pitch+direction*3.f*gentle)*.00872664626f,yd=yaw*.00872664626f;
        const float cx=std::cos(xd),sx=std::sin(xd),cy=std::cos(yd),sy=std::sin(yd);
        const float q[]={cy*sx,sy*cx,-sy*sx,cy*cx};
        const float hand[]={.22f,1.16f+prior*.32f*cut+direction*.006f*gentle,-.54f-(prior?.18f*cut:0)};
        const auto grip=atk::relativeGrip(hand,head);const atk::V3 hands[2]={{},grip};
        const u64 now=18000+u64(std::llround(1000*elapsed));clockNow=now;
        atk::V3 physical{};check(history.project(child,now,grip,q,local,lever,physical),"tracked absolute sword pose");
        const auto a=adult.step(now,atk::relativeTip(hand,q,head,lever),hands,false,0,cfg);
        const auto ce=child.step(now,physical,hands,false,0,cfg);
        const bool recognized=(ce&atk::E_SWING)!=0,good=recognized&&isAttack(child);
        pass.sample(child.swingBeganAt,child.motionAt,recognized,true,good,now,40);
        adultCount+=bool(a&atk::E_SWING);
        if(good){
            check(t<.50f,"tiny upward or downward reversal became a fresh attack");
            recognizedStroke=pass.stroke;precontact(0,true,child.swDz>18&&!pass.owns(child.swingBeganAt));
            check(contact((u8*)20,0,pass.stroke),"real initial contact owns a matching native result");
            nativeDelivery(record);++nativeCount;
        }
        if(t>.60f){
            check(!pass.stroke&&!contact((u8*)20,0,pass.stroke),"no old or new result on a gentle repositioning");
            nativeDelivery(record);
        }
    }
    check(adultCount==unsigned(prior!=0)&&nativeCount==adultCount&&vrin::nForced==adultCount&&unsigned(nativeEffects)==adultCount,
          "both small directions, one preceding genuine action at most, same as adult");
}
enum class Outage{RightGrip,HeldLeft,Turn,Scene,Attachment};
inline int interruptedCourse(int rate,Outage outage){
    reset();atk::Cfg cfg;cfg.minSpeed=1.8f;cfg.minTravelCm=14;
    atk::Intent legacy{},child{};training_stroke::RoomBlade history;training_stroke::Pass pass;
    const float q[]={0.f,0.f,0.f,1.f},local[]={0.f,0.f,-1.f},head[]={0.f,1.7f,0.f};
    double elapsed=0;int falseBefore=0,realAfter=0;float previousT=0;
    for(int i=0;elapsed<1.5;++i){
        elapsed+=frameSeconds(rate,i);const float t=float(elapsed);const u64 now=24000+u64(std::llround(1000*elapsed));clockNow=now;
        const bool draw=outage==Outage::Scene,turn=outage==Outage::Turn;
        const bool suppressed=(draw||turn)&&t<(draw?.60f:.35f);
        const bool dropout=!draw&&!turn&&t>=.40f&&t<.46f;
        if(dropout){
            if(outage!=Outage::Attachment)pass.interrupt(child);
            previousT=t;continue;
        }
        // Before a missing grip, or while the scene/turn owns the controls:
        // one location. First returned grip: a new location, then held there.
        const float origin=(draw||turn)?(suppressed?0.f:.34f):(t<.46f?0.f:.34f);
        const float hand[]={.15f+(outage==Outage::Attachment?0.f:origin)+.34f*unit(t,1.02f,.08f),1.17f,-.40f};
        const auto grip=atk::relativeGrip(hand,head);const atk::V3 hands[2]={{},grip};
        atk::V3 tip{};check(history.project(child,now,grip,q,local,lever,tip),"raw history can restart after a real missing grip");
        const auto old=legacy.step(now,atk::relativeTip(hand,q,head,lever),hands,false,0,cfg,!suppressed);
        const auto ce=child.step(now,tip,hands,false,0,cfg,!suppressed);
        const bool recognized=(ce&atk::E_SWING)!=0,good=recognized&&isAttack(child);
        pass.sample(child.swingBeganAt,child.motionAt,recognized,!suppressed,good,now,40);
        if(suppressed)pass.interrupt(child);
        if((old&atk::E_SWING)&&t<.95f)++falseBefore;
        if(good){check(t>=1.02f,"first visible pose after an interruption must not become a stroke");
            ++realAfter;recognizedStroke=pass.stroke;precontact(0);check(contact((u8*)20,0,pass.stroke),"fresh cut after resume");nativeDelivery(record);}
        if(t<.95f){nativeDelivery(record);check(!vrin::nForced&&!nativeEffects&&!pass.stroke,"no input or damage on resume");}
        previousT=t;
    }
    check(realAfter==1&&nativeEffects==1&&vrin::nForced==1,"independent real cut works after a lost pose, turn, scene, or fit-only gap");
    (void)previousT;return falseBefore;
}
inline void chargedPointReplay(){
    unsigned improved=0,controls=0;
    for(int rate:{30,72,90,120,144,0})for(int route=0;route<9;++route){
        atk::Cfg cfg;cfg.minTravelCm=14;cfg.minSpeed=1.8f;
        atk::Intent motion{};
        heavy_thrust::Detector previous,wooden;
        double seconds=0;
        int before=0,after=0;
        for(unsigned tick=0;seconds<1.1;++tick){
            seconds+=frameSeconds(rate,tick);
            const float t=float(seconds);
            const u64 stamp=1000+u64(std::llround(seconds*1000.));
            const float draw=route==1?5.5f*unit(t,.65f,.043f):0.f;
            const float speedTime=route==4?.30f:.098f;
            float drive=(route==3?7.f:16.5f)*unit(t,.70f,speedTime);
            atk::V3 axis{0,1,0},grip{0,drive-draw,0};
            if(route==1)grip.x=.32f*drive;
            if(route==2)grip={drive*.42f,drive,0};
            if(route==5)grip={drive,0,0};
            if(route==6)grip={0,-drive,0};
            if(route==7){grip={};axis={sinf(t*8),cosf(t*8),0};}
            const bool charged=motion.charge==2;
            before+=previous.step(stamp,grip,axis,true,route!=8 && t>.62f).thrust;
            const auto thrust=training_stroke::thrust(wooden,stamp,grip,axis,true,charged);
            atk::V3 hands[2]={{},grip};const auto tip=atk::add(grip,atk::mul(axis,36.5f));
            const auto event=motion.step(stamp,tip,hands,false,route==8?0.f:1.f,cfg,true,thrust.thrust);
            if((event&atk::E_SWING)&&motion.strikeKind()==2){++after;check(t>=.70f,"wind-up cannot deliver a thrust");}
        }
        if(route<3){
            check(after==1,"charged short, angled, and draw-back pushes each own exactly one thrust");
            improved+=before==0;
        }else{check(after==0,"tiny, slow, lateral, reverse, wrist-only, and uncharged motions cannot stab");++controls;}
    }
    check(improved>=12,"original thresholds reproduced missed deliberate thrusts");
    std::printf("Paid wooden thrust: %u previously missed geometry cases recovered, %u negative controls\n",improved,controls);
    for(const int rate:{30,72,90,120,144,0}){
        melee::Cfg original;original.minSpeed=1.8f;original.minTravelCm=14;original.contactCm=0;
        const auto wooden=training_stroke::contactRules(original,true);
        const auto regular=training_stroke::contactRules(original,false);
        check(regular.minSpeed==original.minSpeed&&regular.minTravelCm==original.minTravelCm&&
              wooden.contactCm==original.contactCm&&wooden.rearmMs==original.rearmMs,"only the paid child's kinetic thresholds vary");
        melee::Core oldCore{},newCore{};
        melee::Target target{};target.id=1;target.a={0,55,-12};target.b={0,55,12};target.r=3;target.reeval=true;
        const melee::V3 body{};melee::Hit hit[2];int oldHits=0,newHits=0;
        double t=0;heavy_thrust::Detector point;float measured=0;
        for(unsigned frame=0;t<.28;++frame){
            t+=frameSeconds(rate,frame);
            const u64 at=2000+u64(std::llround(t*1000));
            const float advance=std::min(16.5f, std::max(0.f,float(t-.10)*165.f));
            const melee::V3 grip{0,advance,0},tip{0,40+advance,0};
            const auto event=training_stroke::thrust(point,at,{0,advance,0},{0,1,0},true,true);
            if(event.thrust)measured=event.travelCm;
            if(!measured){
                oldCore.seed(at,grip,tip,original,&body);newCore.seed(at,grip,tip,wooden,&body);
            }else{
                target.stroke=target.swingAt=2100;
                oldHits+=oldCore.step(at,grip,tip,&target,1,original,hit,2,{},&body,2100);
                auto matched=wooden;training_stroke::useMeasuredPush(matched,newCore,at,2100,measured);
                newHits+=newCore.step(at,grip,tip,&target,1,matched,hit,2,{},&body,2100);
            }
        }
        if(oldHits!=0||newHits!=1)std::fprintf(stderr,"axial contact rate %d hits %d/%d candidates %u speed refusals %u travel refusals %u peak %.3f\n",rate,oldHits,newHits,newCore.contacts,newCore.tooSlow,newCore.tooShort,newCore.peakSpeed);
        check(oldHits==0&&newHits==1,"a qualified point-first push reaches the unchanged body capsule once");
    }
}
inline void bodyTurnCourses(){
    for(int hz:{72,90,120})for(int sign:{-1,1})for(bool supported:{false,true})for(bool cuts:{false,true}){
        atk::Intent motion{};training_stroke::RoomBlade history;atk::Cfg cfg{};
        const float axis[]={0,0,-1};bool paid=false,sawRecognition=false;
        for(int i=0;i<hz/2;++i){
            const float seconds=float(i)/hz;
            const float angle=sign*std::fmin(1.f,seconds/.22f);
            const float x=std::cos(angle),y=std::sin(angle);
            const float relative=cuts?std::fmin(1.f,seconds/.16f):0.f;
            const float qAngle=angle+relative*1.8f;
            const float q[]={0,-std::sin(qAngle/2),0,std::cos(qAngle/2)};
            const float head[]={0,-std::sin(angle/2),0,std::cos(angle/2)};
            const float gx=18.f+relative*42.f,gy=35.f;
            atk::V3 hands[]={{0,30,0},{x*gx+y*gy,x*gy-y*gx,-18}};
            atk::V3 tip;const uint64_t at=1000+uint64_t(i)*1000/hz;
            check(history.project(motion,at,hands[1],q,axis,66.f,tip,head),"same-time head and hand samples");
            if(motion.step(at,tip,hands,supported,0,cfg,true)&atk::E_SWING){
                sawRecognition=true;paid|=!history.rigidTurn(motion);
            }
        }
        check(sawRecognition&&paid==cuts,"a carried sword cannot attack; a deliberate cut while turning can");
    }
}
inline void runAll(){
    bodyTurnCourses();
    chargedPointReplay();
    unsigned runs=0,falseBefore=0,mildBefore=0,trueAfter=0,compact=0,trueRise=0;
    for(int rate:{30,36,64,72,-72,90,120,144,0})for(auto m:{Move::Hold,Move::Waggle,Move::Walking,Move::MovingGame,Move::DriftingFit,Move::MildWithFit,Move::AxialRoll,Move::CutAndLift,Move::ShortCut,Move::Lateral,Move::Rising,Move::Compact}){
        auto c=run(rate,m);++runs;
        if(m==Move::DriftingFit)falseBefore+=c.oldChild;
        if(m==Move::MildWithFit)mildBefore+=c.oldChild;
        if(m==Move::Rising)trueRise+=c.overRise;
        if((int)m<=(int)Move::AxialRoll)check(!c.nowChild,"stationary, millimetre wiggle, rigid walking and axial-only motions do not qualify");
        else if(m==Move::Compact)compact+=c.nowChild;
        else{check(c.nowChild==1,"clear short, lateral, rising and down/lift cuts receive exactly one strike");trueAfter+=c.nowChild;}
        std::printf("room gesture %-11s rate %d adult %d old-child %d new-child %d actual-X %d actual-native-hit %d over-18cm-rise %d\n",name(m),rate,c.adult,c.oldChild,c.nowChild,c.presses,c.hits,c.overRise);
    }
    check(falseBefore>=2,"reproduced fitted-axis startup on quiet hardware");
    reset();clockNow=1000;recognizedStroke=301;precontact(0);
    training_stroke::Pass paid;paid.sample(301,301,true,true,true,1000,40);
    check(contact((u8*)20,0,paid.stroke),"first tracked contact already owns this native receiver");
    paid.sample(301,0,false,true,false,1010,40);paid.sample(301,0,false,true,false,1051,40);
    clockNow=1120;nativeDelivery(record);
    check(!paid.stroke&&nativeEffects==1,"quiet blade retires new physical hits but preserves an earned delayed native receipt");
    check(trueRise>0,"a true forward rising cut actually crosses the lunge rise cutoff and retains its native input");
    std::printf("PASS %u room gesture courses, %u stationary and %u mild old false fit triggers, %u deliberate and %u compact passes agreed with adult, %u rising cuts crossed 18 cm.\n",runs,falseBefore,mildBefore,trueAfter,compact,trueRise);
    float maximumSteering=0;int supportCourses=0;
    for(int rate:{30,72,90,120,144,0})for(bool joined:{false,true})for(int action:{0,1,2}){
        supportCourse(rate,joined,action,maximumSteering);++supportCourses;
    }
    std::printf("PASS %d one/two-hand support courses: two squeezes/releases, %.2f degrees of actual left-hand steering, 12 quiet, 12 cuts, 12 paid thrusts; 24 native receipts once each.\n",supportCourses,maximumSteering);
    int orientationCases=0,interrupted=0,oldOutages=0;
    for(int rate:{36,64,72,-72,-36,90}){
        for(int pitch=-90;pitch<=90;pitch+=30)for(int yaw=0;yaw<360;yaw+=45)
            for(int prior:{-1,0,1})for(int direction:{-1,1}){
                orientationCourse(rate,prior,direction,pitch,yaw);++orientationCases;
            }
        for(auto outage:{Outage::RightGrip,Outage::HeldLeft,Outage::Turn,Outage::Scene,Outage::Attachment}){
            oldOutages+=interruptedCourse(rate,outage);++interrupted;
        }
    }
    check(oldOutages>=12,"prior bridge or final muted sample produced false lights at player rates");
    std::printf("PASS %d signed wrist courses (both tiny directions, still or after a genuine up/down cut, 56 absolute orientations); %d interruption courses, old phantom starts %d, corrected 0.\n",orientationCases,interrupted,oldOutages);
}
}
