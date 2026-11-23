#pragma once
#include "fbik.h"
#include "contact_runtime.h"
#include <vector>

// Apply an accepted contact translation to a FINAL model-space arm pose.
// Tracking, camera, native locomotion and combat targets are never inputs to a
// write here. The hand (including fingers) and its held item keep their exact
// rotation/scale and relative placement. Only the shoulder/elbow bend changes.
// This is transactional: an unreachable target or a bad ownership set leaves
// the original pose byte-identical and must not generate impact feedback.
namespace contact_pose {
using contact_constraints::V;
using contact_constraints::finite;
using contact_constraints::length;
using contact_constraints::sub;
using contact_constraints::mul;
using contact_constraints::dot;
struct Held {
    // Explicit extra joints of the held item, after their normal placement.
    // Descendants of the hand already follow it and must not appear here.
    const uint16_t *joints=nullptr;unsigned count=0;
};
struct Result {bool accepted=false,moved[2]{};};
using Validate=bool(*)(void*,const float*,int);
struct Basis {
    V row[3]{};float square=0,units=0;
    bool set(const float *m,float nativeUnits){
        if(!m||!std::isfinite(nativeUnits)||nativeUnits<=0||nativeUnits>10000)return false;
        for(unsigned i=0;i<16;++i)if(!std::isfinite(m[i]))return false;
        if(m[3]!=0||m[7]!=0||m[11]!=0||m[15]!=1)return false;
        for(unsigned i=0;i<3;++i)row[i]={m[i*4],m[i*4+1],m[i*4+2]};
        square=dot(row[0],row[0]);units=nativeUnits;
        if(square<.0001f||square>10000)return false;
        for(unsigned i=0;i<3;++i){
            if(fabsf(dot(row[i],row[i])-square)>square*.0001f)return false;
            for(unsigned j=i+1;j<3;++j)if(fabsf(dot(row[i],row[j]))>square*.0001f)return false;
        }
        return dot(contact_geometry::cross(row[0],row[1]),row[2])>0;
    }
    V modelVector(V metres)const{return {dot(row[0],metres)*units/square,
        dot(row[1],metres)*units/square,dot(row[2],metres)*units/square};}
    float metres(float modelLength)const{return modelLength*std::sqrt(square)/units;}
};
class Workspace {
    std::vector<float> scratch;
    std::vector<uint8_t> member,armOwner,rigidOwner;
    static V point(const float *pose,int j){const auto p=fbik::P(pose,j);return {p[0],p[1],p[2]};}
    bool subtree(const int16_t *parents,int count,int root,const uint16_t *set,int size){
        if(root<0||root>=count||size<=0||size>fbik::MAXSUB)return false;
        member.assign(count,0);
        for(int i=0;i<size;++i){if(set[i]>=count||member[set[i]])return false;member[set[i]]=1;}
        if(!member[root])return false;
        for(int j=0;j<count;++j)if(j!=root){
            const bool descendant=parents[j]>=0&&member[parents[j]];
            if(bool(member[j])!=descendant)return false;
        }
        return true;
    }
public:
    Result apply(float *pose,int count,const int16_t *parents,const fbik::Arm arms[2],
                 const Held held[2],const float *node,float units,float bodyYaw,
                 const contact_runtime::Output &contact,bool support,
                 Validate validate=nullptr,void *context=nullptr){
        Result result;bool active[2]{};
        for(unsigned h=0;h<2;++h){
            if(!contact.valid[h])continue;
            if(!finite(contact.translation[h])||length(contact.translation[h])>.75f)return result;
            active[h]=length(contact.translation[h])>1e-7f;
        }
        // The disabled/clear path does not even inspect or copy an arm pose.
        if(!active[0]&&!active[1]){result.accepted=!validate||validate(context,pose,count);return result;}
        if(support&&(!contact.valid[0]||!contact.valid[1]||
           length(sub(contact.translation[0],contact.translation[1]))>1e-7f))return result;
        Basis basis;
        if(!pose||!parents||!arms||!held||count<=0||count>fbik::MAXJ||
           !fbik::parentsOk(parents,count)||!std::isfinite(bodyYaw)||!basis.set(node,units))return result;
        armOwner.assign(count,0);rigidOwner.assign(count,0);
        for(unsigned h=0;h<2;++h)if(active[h]){
            const auto &a=arms[h];const int roots[3]={a.sh,a.el,a.hand};
            if(a.clav<0||a.clav>=count)return result;
            for(unsigned part=0;part<3;++part){
                if(!subtree(parents,count,roots[part],a.sub[part+1],a.nSub[part+1]))return result;
                if(part==0){
                    if(a.el<0||a.el>=count||!member[a.el]||a.hand<0||a.hand>=count||!member[a.hand])return result;
                    for(int j=0;j<count;++j)if(member[j]){
                        if(armOwner[j])return result;armOwner[j]=h+1;
                    }
                }
                if(part==1&&!member[a.hand])return result;
                if(part==2)for(int j=0;j<count;++j)if(member[j])rigidOwner[j]=h+1;
            }
            if(held[h].count>fbik::MAXSUB||(held[h].count&&!held[h].joints))return result;
        }
        // Extra item sets may not alias a hand, arm or one another. Their native
        // ownership must already be established by the caller; a joint number
        // alone is not permission to move a sheath, bow or training sword.
        for(unsigned h=0;h<2;++h)if(active[h])for(unsigned i=0;i<held[h].count;++i){
            const unsigned j=held[h].joints[i];
            if(j>=unsigned(count)||armOwner[j]||rigidOwner[j])return result;
            rigidOwner[j]=h+1;
        }
        scratch.assign(pose,pose+size_t(count)*16);
        V delta[2]{};
        for(unsigned h=0;h<2;++h)if(active[h]){
            delta[h]=basis.modelVector(contact.translation[h]);
            auto a=arms[h];a.nSub[0]=0;a.nTw=0; // no second shrug or twist pass
            fbik::Target target{};const auto p=point(pose,a.hand);
            target.pos[0]=p.x+delta[h].x;target.pos[1]=p.y+delta[h].y;target.pos[2]=p.z+delta[h].z;
            target.orient=false; // restore exact complete hand subtree below
            fbik::Params parameters;parameters.bodyYaw=bodyYaw;parameters.clavMaxDeg=0;
            parameters.stretch=0;parameters.twist=0;
            const float stretchBefore=fbik::lastStretchCm[h],twistBefore=fbik::lastTwistDeg[h];
            fbik::solveArm(scratch.data(),a,h,target,1,parameters);
            fbik::lastStretchCm[h]=stretchBefore;fbik::lastTwistDeg[h]=twistBefore;
            const V wanted{target.pos[0],target.pos[1],target.pos[2]};
            if(basis.metres(length(sub(point(scratch.data(),a.hand),wanted)))>.0005f)return result;
            const int pair[3]={a.sh,a.el,a.hand};
            for(unsigned k=0;k<2;++k){
                const float before=length(sub(point(pose,pair[k]),point(pose,pair[k+1])));
                const float after=length(sub(point(scratch.data(),pair[k]),point(scratch.data(),pair[k+1])));
                if(!std::isfinite(after)||fabsf(before-after)>std::max(.0001f,before*.0001f))return result;
            }
        }
        for(int j=0;j<count;++j){
            auto out=scratch.data()+size_t(j)*16;
            if(rigidOwner[j]){
                const auto d=delta[rigidOwner[j]-1];memcpy(out,pose+size_t(j)*16,64);
                out[12]+=d.x;out[13]+=d.y;out[14]+=d.z;
            }
            for(unsigned k=0;k<16;++k)if(!std::isfinite(out[k]))return result;
        }
        // A weapon has changed the arm it must not intersect. Validate against
        // the resulting skeleton BEFORE publishing any pose or contact rumble.
        if(validate&&!validate(context,scratch.data(),count))return result;
        memcpy(pose,scratch.data(),size_t(count)*64);result.accepted=true;
        result.moved[0]=active[0];result.moved[1]=active[1];return result;
    }
};
}
