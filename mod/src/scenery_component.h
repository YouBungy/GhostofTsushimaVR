#pragma once
#include "scenery_strike.h"

// Read-only counterpart of the retail class-22 door's component callback BB2D90.
namespace scenery_component {
using Address=uintptr_t;
struct Link {
    Address family{},node{},table{},binding{},context{},entry{},piece{},partner{};
    int16_t pieceId{},partnerId{};
    uint8_t flag{};
    bool sameList(const Link &v)const{
        return family==v.family && node==v.node && table==v.table && binding==v.binding &&
               context==v.context && entry==v.entry && pieceId==v.pieceId && partnerId==v.partnerId;
    }
};
struct Snapshot{
    Link links[16]{};
    unsigned count{};
    bool complete{}, familyAvailable{};
};
template<class Read,class T> bool field(Read &read,Address base,size_t offset,T &out){
    return base && base<=UINTPTR_MAX-offset && read(base+offset,&out,sizeof(out));
}
template<class Read> bool resolve(Read &read,Address ctx,Address binding,int16_t local,Address &piece){
    Address registry{},banks{},map{},instances{};
    int16_t bank{},first{},slot{};
    if(local<0 || !field(read,binding,0x40,bank) || bank<0 || !field(read,ctx,0x18,registry) ||
       !field(read,registry,0x10,banks) || !field(read,banks,size_t(bank)*32+0x16,first) ||
       int(first)+local<0 || !field(read,registry,0x40,map) ||
       !field(read,map,size_t(int(first)+local)*2,slot)) return false;
    if(slot<0){piece=0;return true;}
    return field(read,ctx,0x68,instances) && field(read,instances,size_t(slot)*sizeof(Address),piece);
}
template<class Read> Snapshot observe(Read read,Address actor){
    Snapshot snap{};
    Address family{},node{},seen[16]{};
    if(!field(read,actor,0x5b8,family) || !field(read,family,0x5d0,node))return snap;
    snap.familyAvailable=true;
    for(unsigned n=0;node;++n){
        if(n==16)return snap;
        for(unsigned j=0;j<n;++j)if(seen[j]==node)return snap;
        seen[n]=node;
        Address def{},table{};int count{};
        if(!field(read,node,0x28,def) || !field(read,def,0x330,table) ||
           !field(read,def,0x338,count) || count<0 || count>16)return snap;
        for(int i=0;i<count;++i){
            const size_t offset=size_t(i)*12;
            Link item{};
            if(!field(read,table,offset+6,item.pieceId))return snap;
            if(item.pieceId==-1)continue;
            if(snap.count==16 || !field(read,table,offset+4,item.partnerId) ||
               !field(read,node,0x30,item.binding) || !field(read,item.binding,0x38,item.context) ||
               !resolve(read,item.context,item.binding,item.pieceId,item.piece) ||
               !resolve(read,item.context,item.binding,item.partnerId,item.partner))return snap;
            if(item.piece && !field(read,item.piece,0x5f7,item.flag))return snap;
            item.family=family;item.node=node;item.table=table;item.entry=table+offset;
            snap.links[snap.count++]=item;
        }
        if(!field(read,node,0x5c0,node))return snap;
    }
    snap.complete=true;
    return snap;
}
inline Address changed(const Snapshot &before,const Snapshot &after){
    if(!before.complete || !after.complete)return 0;
    for(unsigned i=0;i<before.count;++i){
        const auto &a=before.links[i];
        if(!a.piece || !a.partner || a.flag!=0)continue;
        for(unsigned j=0;j<after.count;++j){
            const auto &b=after.links[j];
            if(a.sameList(b) && a.piece==b.piece && a.partner==b.partner && b.flag==1)return a.piece;
        }
    }
    return 0;
}
// Only the fingerprinted one-command door and a single explicit component pair
// qualify for a retry. Other authored actions keep their native availability.
template<class Read> bool singleDoorStage(Read read,Address stage){
    uint64_t key{},command[4]{};Address actions{};int filters{},count{};
    return field(read,stage,0,key) && key==0x80e22405f8b30f78ULL &&
           field(read,stage,0x10,filters) && filters==0 && field(read,stage,0x28,count) &&
           count==1 && field(read,stage,0x20,actions) && actions && read(actions,command,sizeof command) &&
           command[0]==12 && command[1]==0x4469f85aba6e6a36ULL && !command[2] && !command[3];
}
struct Stage {
    Address def{},instance{},states{},row{},stage{};
    bool same(const Stage &v)const{
        return def==v.def && instance==v.instance && states==v.states && row==v.row && stage==v.stage;
    }
};
struct Retry {
    scenery_strike::Hit hit{};Stage stage{};Link link{};
    uint64_t last{};
};
struct Queue{
    Retry pending[8]{};
    bool any()const{for(const auto &p:pending)if(p.hit.at)return true;return false;}
    void put(const Retry &item){
        for(auto &p:pending)if(!p.hit.at){p=item;return;}
    }
    bool take(uint64_t now,uint64_t rig,uint64_t continuity,Retry &out){
        for(auto &p:pending){
            if(!p.hit.at)continue;
            if(p.hit.rig!=rig || p.hit.continuity!=continuity || now<p.hit.at || now-p.hit.at>scenery_strike::lifetimeMs){p={};continue;}
            if(p.last==now)continue;
            out=p;p={};return true;
        }
        return false;
    }
};
}
