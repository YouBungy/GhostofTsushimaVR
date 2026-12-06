#pragma once
#include "game_layout.h"
#include "training_attack.h"
#include "training_thrust.h"
#include <cstring>

// A physical contact authorizes one native tutorial hit. The tutorial observes
// the native action/receiver, so an adult hit-record copy is not a substitute.
// No objective or health values are written. Adult/scene owners never enter.
namespace training_contact {
using Context=training_thrust::Context;
enum class Route { Other, Refuse, Native };
// Child physical contacts need their own native action. An old queued adult
// outcome, forced kill or unavailable training owner must never fall back to an
// adult hit template. Exact plain katana is the physical request boundary;
// decorated names identify downstream synthetic guard/counter/stance outcomes.
inline Route route(int rig,bool eligible,bool kill,const char *source){
    if(rig!=634||!source)return Route::Other;
    const bool physical=std::strcmp(source,"katana")==0;
    if(!physical&&std::strncmp(source,"katana (",8)!=0)return Route::Other;
    return physical&&eligible&&!kill?Route::Native:Route::Refuse;
}
inline bool same(Context a,Context b){return a.training&&b.training&&a.hero&&a.epoch&&a.hero==b.hero&&a.epoch==b.epoch;}
// The physical swing can touch up to eight targets in one tick. Remember which
// contacts actually published a controller pulse before their native receiver.
struct PhysicalCues {
    struct Cue {Context owner{};uintptr_t target=0;uint64_t stroke=0,at=0;int kind=-1;};
    Cue recent[8]{};unsigned next=0;
    void remember(Context c,uintptr_t target,uint64_t stroke,int kind,uint64_t at){
        if(c.training&&target&&stroke&&at&&kind>=0&&kind<=2)
            recent[next++%8]={c,target,stroke,at,kind};
    }
    bool covered(Context c,uintptr_t target,uint64_t stroke,int kind,uint64_t now)const{
        for(const auto &cue:recent)
            if(same(c,cue.owner)&&target==cue.target&&stroke==cue.stroke&&kind==cue.kind&&
               cue.at&&now>=cue.at&&now-cue.at<=1200)return true;
        return false;
    }
};
// Lights can share a damage definition with a different native attack. These
// exact style/tag combinations identify the action in the full wooden-sword
// lesson. An unrecognised variant does not contradict its live native owner.
template<class Read> int recordKind(uintptr_t record,Read read){
    constexpr uint64_t light[]={0x2aa56e558ull,0xf2874a9522ull,0x10b270f67787a36bull,
                                0x2aa56e558ull,0x2a4612bdcull};
    uint32_t style=0,count=0;uintptr_t tags=0;
    if(!record||!read(record+0x30,&style,sizeof style)||
       !read(record+0xf8,&count,sizeof count))return -1;
    const int kind=style==0x505f&&count==5?0:style==0x545f&&count==6?1:style==0x545f&&count==7?2:-1;
    if(kind<0||!read(record+0xf0,&tags,sizeof tags)||!tags||(tags&7))return -1;
    uint64_t values[7];
    const uint64_t *expected=kind==0?light:kind==1?training_attack::heavyTags:training_attack::thrustTags;
    const size_t bytes=count*sizeof values[0];
    return read(tags,values,bytes)&&std::memcmp(values,expected,bytes)==0?kind:-1;
}
inline bool attack(int kind,uint64_t id){
    if(id==0x522baf4ff6ced206ull)return true; // native guarded contact
    // Complete native wooden-sword lesson capture (29 hits, no dropped events):
    // lights share style 0x505f / five tags / zero posture, heavies 0x545f /
    // six tags / posture 50, and both Piercing contacts the same live action /
    // seven tags / posture 6.25. Keep exact observed variants, never ID ranges.
    if(kind==2)return training_thrust::isPiercingHit(id);
    if(kind==1)return id==0x522baba1b8c7943cull||id==0x522baba1b8c7943dull||
        id==0x522baba1b8c7943eull;
    if(kind!=0)return false;
    return id==0x74bf08798839b183ull||id==0x74bf08798839b184ull||
        id==0x74bf02936aeeeb48ull||id==0x74bf02936aeeeb49ull||
        id==0x74bf02936aefda5eull||id==0x74bf02936aefda5full||
        id==0x0e406240d0e78dbcull||id==0x95611255ef4e58ccull;
}
// Authenticate the live native melee producer instead of assigning an input
// type to its damage hash. Native X can select moving/combination variants whose
// hashes also occur on heavy attacks. The child lesson capture verified these
// record/callback identity on all 29 native contacts. The native hit callback
// 0x870FF0 identifies its player through component+0x5A8 -> +0x28; a cached
// pointer search in hero+0x408 is not its ownership contract. No adult record
// is constructed.
template<class Read,class ClassOf,class HasMove>
bool nativeSword(uintptr_t record,Context c,uintptr_t base,Read read,
                 ClassOf classOf,HasMove hasMove,unsigned *stage=nullptr){
    if(stage)*stage=0;
    const auto fail=[&](unsigned n){if(stage)*stage=n;return false;};
    if(!c.training||!c.hero||!c.epoch||!record||!base)return fail(1);
    uintptr_t vt=0,attacker=0,component=0,callbacks=0,object=0,currentObject=0,ownerLink=0,ownerActor=0,componentVtable=0;
    uint64_t id=0;
    if(!read(record,&vt,sizeof vt)||vt!=base+GV_RVA(0x11f3b40)||
       !read(record+0x58,&attacker,sizeof attacker)||attacker!=c.hero)return fail(2);
    if(!read(record+0x60,&component,sizeof component)||!component||(component&7)||
       !read(record+0x78,&callbacks,sizeof callbacks)||callbacks!=component)return fail(3);
    if(!read(record+0x68,&object,sizeof object)||!object||
       !read(component+0x318,&currentObject,sizeof currentObject)||object!=currentObject)return fail(4);
    if(!read(record+0x80,&id,sizeof id)||!id||
       !read(component,&componentVtable,sizeof componentVtable)||!componentVtable||classOf(component)!=24)return fail(5);
    if(!read(component+0x5a8,&ownerLink,sizeof ownerLink)||!ownerLink||(ownerLink&7))return fail(6);
    if(!read(ownerLink+0x28,&ownerActor,sizeof ownerActor)||ownerActor!=c.hero)return fail(7);
    // The callback also requires the player class before comparing this owner
    // to the game's current hero. Context already supplies that current hero.
    uintptr_t heroVtable=0;
    if(!read(c.hero,&heroVtable,sizeof heroVtable)||!heroVtable||classOf(c.hero)!=15)return fail(7);
    return hasMove(component,id)?true:fail(8);
}
struct Gate {
    Context owner{};uintptr_t target=0;uint64_t at=0,stroke=0,serial=0;
    int kind=-1;bool consumed=false;
    bool spentInput(Context c,uint64_t input)const {
        return consumed&&same(c,owner)&&input&&input==serial;
    }
    bool arm(Context c,uint64_t now,uintptr_t victim,uint64_t swing,uint64_t input,int type){
        if(!c.training||!c.hero||!c.epoch||!now||!victim||victim==c.hero||!swing||!input||type<0||type>2)return false;
        // A repeated contact/queued retry cannot replenish a delivered stroke.
        if(same(c,owner)&&stroke==swing&&target==victim){
            if(consumed)return false;
            // An idempotent contact never extends its lifetime. If the native
            // input was denied and contact() sent a fresh press, however, this
            // still-unconsumed authorization must own that new serial.
            if(serial==input)return true;
        }
        owner=c;target=victim;at=now;stroke=swing;serial=input;kind=type;consumed=false;return true;
    }
    bool takeNative(Context c,uint64_t now,uintptr_t attacker,uintptr_t victim,
                    uint64_t input,int issuedKind,bool ownedNativeSword){
        if(consumed||!same(c,owner)||attacker!=owner.hero||victim!=target||
           !at||now<at||now-at>1200||input!=serial||issuedKind!=kind||!ownedNativeSword)return false;
        consumed=true;return true;
    }
    // Retain exact historical-ID replay for offline capture fixtures. Runtime
    // admission uses the issued input and authenticated native producer above.
    bool take(Context c,uint64_t now,uintptr_t attacker,uintptr_t victim,uint64_t input,uint64_t id){
        return takeNative(c,now,attacker,victim,input,kind,attack(kind,id));
    }
};
}
