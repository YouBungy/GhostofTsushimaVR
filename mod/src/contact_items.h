#pragma once
#include "avatar_rig.h"
#include "contact_pose.h"
#include "fingers.h"

// A pose-job publication, filled ONLY by successful existing item placement.
// A configured joint number or an earlier frame is not evidence of ownership.
// This records the joints actually moved; it never places/calibrates an item.
namespace contact_items {
enum Kind : unsigned { Sword=1,TrainingSword=2,Bow=4,Blowgun=8,Arrow=16,Throwable=32 };
struct SwordDimensions {
    float guardCm=0,tipCm=0,hiltCm=0,unitsPerCm=0;
    bool valid()const{return std::isfinite(guardCm)&&std::isfinite(tipCm)&&std::isfinite(hiltCm)&&
        std::isfinite(unitsPerCm)&&guardCm>=-30&&guardCm<=50&&tipCm>=10&&tipCm<=180&&
        hiltCm>=5&&hiltCm<=60&&unitsPerCm>0&&unitsPerCm<=100;}
    uint64_t key()const{
        uint64_t hash=1469598103934665603ull;
        for(float f:{guardCm,tipCm,hiltCm,unitsPerCm}){uint32_t bits;memcpy(&bits,&f,4);hash=(hash^bits)*1099511628211ull;}
        return hash;
    }
};
class Publication {
    avatar_rig::Owner owner{};
    uint32_t tick=0;
    const float *buffer=nullptr;
    const int16_t *parents=nullptr;
    bool enabled=false,valid=false;
    unsigned kinds[2]{},sizes[2]{};
    uint16_t joints[2][fbik::MAXSUB]{};
    uint16_t extra[2][fbik::MAXSUB]{};
    bool nockValid=false;
    float nockPoint[3]{};
    struct Shape {int anchor=0;contact_runtime::Capsule local{};float rootScale=0;};
    struct Metric {int anchor=0;uint64_t key=0;float scale=0,units=0,radius=0,bound=0;};
    Shape shapes[2][8]{};Metric metrics[2][8]{};unsigned shapeCount[2]{};
    bool shapeValid=true;
    static bool under(const int16_t *p,int j,int root){
        for(;j>=0;j=p[j])if(j==root)return true;
        return false;
    }
public:
    void begin(bool on,avatar_rig::Owner now,uint32_t frame,const float *pose,const int16_t *table){
        enabled=on;valid=false;nockValid=false;kinds[0]=kinds[1]=sizes[0]=sizes[1]=0;
        shapeCount[0]=shapeCount[1]=0;shapeValid=true;
        if(!owner.matches(now))for(auto &hand:metrics)for(auto &m:hand)m={};
        owner=now;tick=frame;buffer=pose;parents=table;
        if(on)valid=now.valid()&&now.joints<=fbik::MAXJ&&pose&&table&&fbik::parentsOk(table,now.joints);
    }
    bool active()const{return enabled&&valid;}
    bool matches(avatar_rig::Owner now,uint32_t frame,const float *pose)const{
        return active()&&owner.matches(now)&&tick==frame&&buffer==pose;
    }
    bool has(unsigned hand,unsigned kind)const{return active()&&hand<2&&(kinds[hand]&kind)==kind;}
    void nock(const float *point){
        nockValid=active()&&point;
        if(nockValid)for(unsigned k=0;k<3;++k){nockPoint[k]=point[k];nockValid&=std::isfinite(point[k]);}
    }
    bool hasNock()const{return active()&&nockValid;}
    bool correctedNock(const float *node,float units,contact_constraints::V translation,float *point)const{
        contact_pose::Basis basis;
        if(!active()||!nockValid||!point||!contact_constraints::finite(translation)||
           !basis.set(node,units))return false;
        const auto delta=basis.modelVector(translation);
        for(unsigned k=0;k<3;++k)point[k]=nockPoint[k]+(&delta.x)[k];
        return true;
    }
    bool record(unsigned hand,unsigned kind,const uint16_t *moved,unsigned count,
                const uint16_t *restored=nullptr,unsigned kept=0){
        if(!enabled)return false;
        if(!valid||hand>1||!kind||(kind&~63u)||!moved||!count||count>fbik::MAXSUB||
           kept>fbik::MAXSUB||(kept&&!restored)){valid=false;return false;}
        unsigned added=0;
        for(unsigned i=0;i<count;++i){
            const unsigned j=moved[i];
            if(!j||j>=unsigned(owner.joints)){valid=false;return false;}
            bool skip=false;for(unsigned k=0;k<kept;++k)if(j==restored[k])skip=true;
            if(skip)continue;
            for(unsigned k=0;k<sizes[1-hand];++k)if(j==joints[1-hand][k]){valid=false;return false;}
            for(unsigned k=0;k<sizes[hand];++k)if(j==joints[hand][k])skip=true;
            if(skip)continue;
            if(sizes[hand]==fbik::MAXSUB){valid=false;return false;}
            joints[hand][sizes[hand]++]=uint16_t(j);++added;
        }
        if(added)kinds[hand]|=kind;
        return added!=0;
    }
    bool subtree(unsigned hand,unsigned kind,int root){
        if(!active())return false;
        // Enumerate completely; a truncated subtree could leave visible parts
        // behind when its hand hits a wall.
        if(root<=0||root>=owner.joints){valid=false;return false;}
        uint16_t set[fbik::MAXSUB];unsigned count=0;
        for(int j=root;j<owner.joints;++j)if(under(parents,j,root)){
            if(count==fbik::MAXSUB){valid=false;return false;}set[count++]=uint16_t(j);
        }
        return record(hand,kind,set,count);
    }
    bool capsule(unsigned hand,int anchor,const contact_runtime::Capsule &model,const float *node,float units,uint64_t key){
        using namespace contact_constraints;
        if(!active())return false;
        contact_pose::Basis root,world;fing::Aff inverse;
        bool owned=false;
        if(hand<2)for(unsigned i=0;i<sizes[hand];++i)owned|=joints[hand][i]==anchor;
        if(!shapeValid||hand>1||shapeCount[hand]==8||!owned||anchor<=0||anchor>=owner.joints||!key||
           !finite(model.a)||!finite(model.b)||!std::isfinite(model.radius)||model.radius<=0||
           !root.set(buffer+size_t(anchor)*16,units)||!world.set(node,units)||
           !fing::inv(fing::fromPose(buffer+size_t(anchor)*16),inverse)){shapeValid=false;return false;}
        const unsigned slot=shapeCount[hand];auto &s=shapes[hand][slot];auto &m=metrics[hand][slot];
        const float scale=std::sqrt(root.square*world.square)/units;
        const float radius=model.radius*std::sqrt(world.square)/units;
        const float extent=length(sub(model.b,model.a))*std::sqrt(world.square)/units;
        if(!std::isfinite(radius)||radius<=0||radius>.20f||!std::isfinite(extent)||extent>2.9f){shapeValid=false;return false;}
        if(m.anchor!=anchor||m.key!=key||m.units!=units||fabsf(m.scale-scale)>scale*.001f)
            m={anchor,key,scale,units,radius,extent>1e-5f?extent+.001f:0};
        // Animated scale/geometry that no longer fits its owned metric must not
        // silently expand or re-prime a supposedly rigid blade on every frame.
        if(fabsf(radius-m.radius)>m.radius*.001f||extent>m.bound+1e-5f){shapeValid=false;return false;}
        const auto point=[&](V p){return V{inverse.R[0]*p.x+inverse.R[1]*p.y+inverse.R[2]*p.z+inverse.t[0],
            inverse.R[3]*p.x+inverse.R[4]*p.y+inverse.R[5]*p.z+inverse.t[1],
            inverse.R[6]*p.x+inverse.R[7]*p.y+inverse.R[8]*p.z+inverse.t[2]};};
        s.anchor=anchor;s.rootScale=scale;s.local={point(model.a),point(model.b),m.radius,m.bound};
        ++shapeCount[hand];return true;
    }
    bool sword(unsigned hand,int anchor,contact_constraints::V origin,contact_constraints::V hilt,
               const SwordDimensions &d,const float *node,float units){
        using namespace contact_constraints;
        if(!active())return false;
        if(!d.valid()||!finite(origin)||!finite(hilt)||length(hilt)<.01f||length(hilt)>100){shapeValid=false;return false;}
        const auto guard=add(origin,mul(hilt,d.guardCm*d.unitsPerCm));
        const auto tip=sub(origin,mul(hilt,d.tipCm*d.unitsPerCm));
        const auto end=add(guard,mul(hilt,d.hiltCm*d.unitsPerCm));
        const float cm=length(hilt)*d.unitsPerCm;const auto key=d.key();
        // Conservative blade, hilt and guard volumes, NOT exact mesh triangles.
        // They follow the existing shown item; they never define its rotation.
        if(!capsule(hand,anchor,{guard,tip,2.f*cm},node,units,key^0x101)||
           !capsule(hand,anchor,{guard,end,1.8f*cm},node,units,key^0x202))return false;
        // The native training bokken has no katana tsuba. Inventing the adult
        // 9 cm guard sphere overlaps its wrist in the owner's actual child pose
        // and rejects the entire contact transaction, including the empty hand.
        // Retain both blade and handle volumes; the adult katana is unchanged.
        return has(hand,TrainingSword)||capsule(hand,anchor,{guard,guard,4.5f*cm},node,units,key^0x303);
    }
    bool geometry(const float *pose,const float *node,float units,contact_runtime::Frame &frame)const{
        using namespace contact_constraints;
        if(!active()||!shapeValid||pose!=buffer)return false;
        contact_pose::Basis world;if(!world.set(node,units))return false;
        for(unsigned h=0;h<2;++h){
            if(kinds[h]&&!shapeCount[h])return false; // never advertise unadapted held geometry as empty
            for(unsigned i=0;i<shapeCount[h];++i){
                const auto &s=shapes[h][i];contact_pose::Basis root;
                if(!root.set(pose+size_t(s.anchor)*16,units)||
                   fabsf(std::sqrt(root.square*world.square)/units-s.rootScale)>s.rootScale*.001f)return false;
                auto &out=frame.hand[h].weapon[i];
                const auto point=[&](V p){return contact_scene::worldPoint(contact_scene::worldPoint(p,
                    pose+size_t(s.anchor)*16,{},1),node,{},units);};
                out={point(s.local.a),point(s.local.b),s.local.radius,s.local.lengthBound};
                if(!finite(out.a)||!finite(out.b)||length(sub(out.b,out.a))>out.lengthBound+1e-5f)return false;
            }
            frame.hand[h].weapons=shapeCount[h];
        }
        return true;
    }
    bool held(avatar_rig::Owner now,uint32_t frame,const float *pose,const fbik::Arm arms[2],
              contact_pose::Held out[2],uint64_t identity[2]){
        out[0]={};out[1]={};identity[0]=identity[1]=0;
        if(!matches(now,frame,pose)||!arms)return false;
        for(unsigned h=0;h<2;++h){
            if(arms[h].sh<=0||arms[h].sh>=owner.joints||arms[h].hand<=0||arms[h].hand>=owner.joints)return false;
        }
        for(unsigned h=0;h<2;++h){
            unsigned n=0;uint64_t hash=1469598103934665603ull;
            for(unsigned i=0;i<sizes[h];++i){
                const unsigned j=joints[h][i];
                hash=(hash^j)*1099511628211ull;
                if(under(parents,j,arms[h].hand))continue; // already carried by contact_pose
                if(under(parents,j,arms[0].sh)||under(parents,j,arms[1].sh))return false;
                extra[h][n++]=uint16_t(j);
            }
            out[h]={extra[h],n};
            if(kinds[h])identity[h]=(hash^kinds[h])*1099511628211ull;
        }
        return true;
    }
};
}
