#pragma once
#include <cstring>
#include "fingers.h"
#include "scabbard_slide.h"

// The native joint and the grip can have different axes. Preserve the entire
// orientation measured at pickup, including the katana's authored edge roll.
namespace scabbard_mount {
using scabbard_slide::Pose;
using scabbard_slide::V;
inline bool railPose(const fing::Aff& source,const float axis[3],float guardOffset,float units,Pose &p) {
    if(!(units>0) || !std::isfinite(units))return false;
    p.out={axis[0],axis[1],axis[2]};
    if(!contact_geometry::normal(p.out,p.out))return false;
    // The authored X column normally points across the katana. Where it is
    // the calibrated rail instead, the authored Y column supplies the roll.
    V side{source.R[0],source.R[3],source.R[6]};
    if(std::fabs(scabbard_slide::dot(side,p.out))>.9f*scabbard_slide::length(side))
        side={source.R[1],source.R[4],source.R[7]};
    if(!contact_geometry::normal(scabbard_slide::sub(side,scabbard_slide::mul(p.out,scabbard_slide::dot(side,p.out))),p.side))return false;
    for(int c=0;c<3;++c)p.guard[c]=(source.t[c]+p.out[c]*guardOffset)/units;
    return scabbard_slide::validPose(p);
}
inline fing::Aff frame(const Pose &p,float units) {
    fing::Aff a{};const V middle=scabbard_slide::cross(p.out,p.side);
    for(int i=0;i<3;++i){
        a.R[3*i]=p.side[i];a.R[3*i+1]=middle[i];a.R[3*i+2]=p.out[i];a.t[i]=p.guard[i]*units;
    }
    return a;
}
inline bool placed(const Pose &native,const Pose &target,const fing::Aff &source,float units,fing::Aff &out) {
    if(!scabbard_slide::validPose(native)||!scabbard_slide::validPose(target))return false;
    fing::Aff inverse;
    if(!fing::inv(frame(native,units),inverse))return false;
    out=fing::mul(frame(target,units),fing::mul(inverse,source));
    return std::isfinite(out.t[0]+out.t[1]+out.t[2]+out.R[0]+out.R[4]+out.R[8]);
}
// Convert the calibrated controller-in-native-socket placement to a guard
// in the controller's frame. A forgiving hip pickup radius must not become
// a permanent offset between the sheath and the player's physical hand.
inline bool guardInGrip(const fing::Aff& gripInSocket,const fing::Aff& socket,const Pose& native,float units,fing::Aff& out) {
    fing::Aff socketFromWorld,gripFromSocket;
    if(!fing::inv(socket,socketFromWorld)||!fing::inv(gripInSocket,gripFromSocket))return false;
    out=fing::mul(gripFromSocket,fing::mul(socketFromWorld,frame(native,units)));
    return true;
}
// The mouth and the native joint share their basis. Only the mouth offset in
// that joint's local coordinates separates them, even at distant map origins.
inline fing::Aff jointAtRail(const fing::Aff& worldToModel,const fing::Aff& rail,const float mouthLocal[3]) {
    fing::Aff joint=rail;
    for(int r=0;r<3;++r)
        joint.t[r]-=rail.R[r*3]*mouthLocal[0]+rail.R[r*3+1]*mouthLocal[1]+rail.R[r*3+2]*mouthLocal[2];
    return fing::mul(worldToModel,joint);
}
// Model offset for one native world unit along the rail as actually posed.
// The node and the carried wrist can both have rotated since the input tick.
inline bool modelAxis(const fing::Aff& seat,const float direction[3],const float node[16],float out[3]){
    float axis[3]{},world[3]{};
    for(int r=0;r<3;++r)
        for(int c=0;c<3;++c)axis[r]+=seat.R[3*r+c]*direction[c];
    for(int r=0;r<3;++r)
        world[r]=node[r]*axis[0]+node[4+r]*axis[1]+node[8+r]*axis[2];
    const float scale=fbik::len3f(world);
    if(!(scale>.001f)||!std::isfinite(scale))return false;
    for(int c=0;c<3;++c)out[c]=axis[c]/scale;
    return true;
}
// The native hand socket is placed at mesh * parked^-1 * case * home.
// Recover the visible mesh from that exact equation for the free hand.
inline bool bladeModel(const fing::Aff& hand,const fing::Aff& home,const fing::Aff& seat,
                       const fing::Aff& parked,fing::Aff& visible){
    fing::Aff inverseHome,inverseSeat;
    if(!fing::inv(home,inverseHome)||!fing::inv(seat,inverseSeat))return false;
    visible=fing::mul(hand,fing::mul(inverseHome,fing::mul(inverseSeat,parked)));
    for(float v:visible.R)if(!std::isfinite(v))return false;
    for(float v:visible.t)if(!std::isfinite(v))return false;
    return true;
}
// The insertion pivot is measured around the case on the input tick. Apply
// its change in the current rendered mouth's frame, including an eased wrist
// or a case stopped at scenery while the locomotion root moves.
inline bool insertion(const fing::Aff& sampledMouth,const fing::Aff& seat,const float mouthLocal[3],
                      const fing::Aff& worldPivot,fing::Aff& blade){
    auto posedMouth=seat;
    for(int r=0;r<3;++r)for(int c=0;c<3;++c)posedMouth.t[r]+=seat.R[3*r+c]*mouthLocal[c];
    fing::Aff inverseSample,inversePosed;
    if(!fing::inv(sampledMouth,inverseSample)||!fing::inv(posedMouth,inversePosed))return false;
    // Compute the translation about the mouth before changing basis. A pair
    // of full affine inverses loses resolution at distant map coordinates.
    auto sampleBasis=sampledMouth;
    for(int r=0;r<3;++r){sampleBasis.t[r]=0;inverseSample.t[r]=0;}
    auto about=worldPivot;
    for(int r=0;r<3;++r){
        double shift=worldPivot.t[r];
        for(int c=0;c<3;++c)shift+=(double(worldPivot.R[3*r+c])-(r==c?1.:0.))*sampledMouth.t[c];
        about.t[r]=float(shift);
    }
    const auto relative=fing::mul(inverseSample,fing::mul(about,sampleBasis));
    const auto result=fing::mul(posedMouth,fing::mul(relative,fing::mul(inversePosed,blade)));
    for(float v:result.R)if(!std::isfinite(v))return false;
    for(float v:result.t)if(!std::isfinite(v))return false;
    blade=result;return true;
}
inline bool hiltLine(const fing::Aff& seat,const float mouthLocal[3],const float railLocal[3],const float node[16],
                     float offset,const fing::Aff& sampledMouth,const fing::Aff* pivot,float point[3],float direction[3]){
    if(!modelAxis(seat,railLocal,node,direction))return false;
    auto hilt=seat;
    for(int r=0;r<3;++r){
        for(int c=0;c<3;++c)hilt.t[r]+=seat.R[3*r+c]*mouthLocal[c];
        hilt.t[r]+=offset*direction[r];
    }
    if(pivot&&(!insertion(sampledMouth,seat,mouthLocal,*pivot,hilt)||!modelAxis(hilt,railLocal,node,direction)))return false;
    std::memcpy(point,hilt.t,sizeof hilt.t);
    return fbik::norm3(direction);
}
// Keep a freely carried case in the same animation sample as the wrist that
// holds it. A copied eye palette may be older than the latest input and node.
struct WristMount {
    fing::Aff jointInGrip{};
    bool valid=false;
    fbik::Target tracked{};
    bool trackedValid=false;
    static bool basis(const float* finger,const float* thumb,fing::Aff& frame) {
        float side[3];fbik::cross3(finger,thumb,side);
        const float area=fbik::dot3(side,side);if(!(area>1e-6f) || !std::isfinite(area))return false;
        constexpr float x[]={1,0,0},y[]={0,1,0};
        const auto r=fbik::frameTo(x,y,finger,thumb);
        std::memcpy(frame.R,r.m,sizeof frame.R);return true;
    }
    void bind(const fing::Aff& rail,const float mouth[3],const float wrist[3],const float finger[3],const float thumb[3]) {
        fing::Aff axes{},inverse;
        valid=basis(finger,thumb,axes)&&fing::inv(axes,inverse);
        if(!valid)return;
        // Subtract the wrist before rotating at the map's distant coordinates.
        auto localRail=rail;
        for(int i=0;i<3;++i)localRail.t[i]-=wrist[i];
        jointInGrip=jointAtRail(inverse,localRail,mouth);
    }
    // The right hand is already calibrated in the input tick's rail frame.
    // Invert the same mount on the actual placed joint so a late pose update
    // or a world-constrained rail cannot move one hand without the other.
    bool wristAt(const fing::Aff& joint,fbik::Target& target)const{
        fing::Aff inverse;
        if(!valid||!fing::inv(jointInGrip,inverse))return false;
        const auto grip=fing::mul(joint,inverse);
        fbik::Target t{};t.orient=true;
        for(int i=0;i<3;++i){t.pos[i]=grip.t[i];t.fing[i]=grip.R[3*i];t.thumb[i]=grip.R[3*i+1];}
        if(!std::isfinite(t.pos[0]+t.pos[1]+t.pos[2])||!fbik::norm3(t.fing)||!fbik::norm3(t.thumb))return false;
        target=t;return true;
    }
    void remember(const float wrist[3],const float finger[3],const float thumb[3]){
        fing::Aff test{};
        trackedValid=std::isfinite(wrist[0]+wrist[1]+wrist[2])&&basis(finger,thumb,test);
        if(!trackedValid)return;
        std::memcpy(tracked.pos,wrist,12);std::memcpy(tracked.fing,finger,12);std::memcpy(tracked.thumb,thumb,12);tracked.orient=true;
    }
    // A copied native skin can have either eye's old forearm. Apply only
    // the carried left wrist, from the same publication as the case. The
    // position is subtracted before rotating at distant map coordinates.
    bool retarget(float* pose,int count,const fbik::Arm& arm,const float node[16],
                  const fbik::Target& world,fbik::Params params,float units) const{
        if(!trackedValid)return false;
        fbik::Target local{};local.orient=true;
        const float relative[]={world.pos[0]-node[12],world.pos[1]-node[13],world.pos[2]-node[14]};
        for(int i=0;i<3;++i){
            float axis[]={node[4*i],node[4*i+1],node[4*i+2]};
            if(!fbik::norm3(axis))return false;
            local.pos[i]=fbik::dot3(axis,relative);local.fing[i]=fbik::dot3(axis,world.fing);local.thumb[i]=fbik::dot3(axis,world.thumb);
        }
        return retargetModel(pose,count,arm,0,local,params,units);
    }
    static bool retargetModel(float* pose,int count,const fbik::Arm& arm,int side,
                              fbik::Target local,fbik::Params params,float units){
        if(!arm.frame||arm.sh<0||arm.el<0||arm.hand<0||arm.clav<0||
           arm.sh>=count||arm.el>=count||arm.hand>=count||arm.clav>=count||!(units>0)||
           !std::isfinite(local.pos[0]+local.pos[1]+local.pos[2])||
           !fbik::norm3(local.fing)||!fbik::norm3(local.thumb))return false;
        const auto wrist=fing::fromPose(pose+16*arm.hand);
        fbik::Rot rotation;std::memcpy(rotation.m,wrist.R,sizeof rotation.m);
        float finger[3],thumb[3];fbik::rotv(rotation,arm.fl,finger);fbik::rotv(rotation,arm.tl,thumb);
        if(!fbik::norm3(finger)||!fbik::norm3(thumb))return false;
        const float error[]={wrist.t[0]-local.pos[0],wrist.t[1]-local.pos[1],wrist.t[2]-local.pos[2]};
        if(fbik::len3f(error)<.0005f*units&&fbik::dot3(finger,local.fing)>.99999f&&fbik::dot3(thumb,local.thumb)>.99999f)return false;
        const auto sh=fbik::P(pose,arm.sh),el=fbik::P(pose,arm.el);
        const float upper[]={el[0]-sh[0],el[1]-sh[1],el[2]-sh[2]},lower[]={wrist.t[0]-el[0],wrist.t[1]-el[1],wrist.t[2]-el[2]};
        const float current=fbik::len3f(upper)+fbik::len3f(lower);
        if(!(current>0))return false;
        // solveArm measures the current segments. A copied already-stretched
        // arm must never stretch a second time beyond the calibrated limit.
        params.stretch=std::clamp((1.f+params.stretch)*(arm.upper+arm.lower)/current-1.f,0.f,params.stretch);
        params.clavMaxDeg=0; // preserve the shoulder already solved on this skin
        fbik::solveArm(pose,arm,side,local,1.f,params);
        return true;
    }
    bool inPose(const float* pose,int count,const fbik::Arm& left,fing::Aff& joint) const {
        if(!valid||!pose||!left.frame||left.hand<0||left.hand>=count)return false;
        fing::Aff axes{};if(!basis(left.fl,left.tl,axes))return false;
        const float* bone=pose+size_t(left.hand)*16;
        float cross[3];fbik::cross3(bone,bone+4,cross);
        const float det=fbik::dot3(cross,bone+8);
        if(!(std::fabs(det)>.001f) || !std::isfinite(det))return false;
        const auto wrist=fing::fromPose(bone);
        joint=fing::mul(wrist,fing::mul(axes,jointInGrip));
        return std::isfinite(joint.t[0]+joint.t[1]+joint.t[2]+joint.R[0]+joint.R[4]+joint.R[8]);
    }
};
// Move the complete calibrated hand by exactly the correction the physical
// sheath received. Working around the grip avoids a second world translation.
inline void followGrip(const fing::Aff& tracked,const fing::Aff& shown,float wrist[3],float finger[3],float thumb[3],float palm[3]) {
    float rotation[9];
    for(int r=0;r<3;++r)for(int c=0;c<3;++c)
        rotation[r*3+c]=shown.R[r*3]*tracked.R[c*3]+shown.R[r*3+1]*tracked.R[c*3+1]+shown.R[r*3+2]*tracked.R[c*3+2];
    const auto rotate=[&](float p[3]){
        const float x=p[0],y=p[1],z=p[2];
        for(int r=0;r<3;++r)p[r]=rotation[r*3]*x+rotation[r*3+1]*y+rotation[r*3+2]*z;
    };
    for(int c=0;c<3;++c)wrist[c]-=tracked.t[c];
    rotate(wrist);rotate(finger);rotate(thumb);rotate(palm);
    for(int c=0;c<3;++c)wrist[c]+=shown.t[c];
}
}
