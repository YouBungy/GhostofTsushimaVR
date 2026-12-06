#pragma once
#include "game_layout.h"
#include <cstdint>
#include <cstddef>
#include <cstring>
#include <cfloat>

// Exact creator/token eligibility only; never changes native time or gameplay.
// Caller serializes Watch and supplies a fault-contained, bounded read callback.
namespace prologue_targeting {
constexpr uint64_t taskKey=0xbb3b87c5c1a21901ull,parentKey=0x6767b1d2b27aaa3full;
const uintptr_t taskVtable=GV_RVA(0x1136fb0),taskTableRva=GV_RVA(0x33b5020),parentTableRva=GV_RVA(0x33b5028),timeManagerRva=GV_RVA(0x34d8c58);
constexpr uint64_t freshnessMs=100;
struct Frame {uintptr_t hero=0;uint64_t rigEpoch=0;int rigKind=0;uint64_t now=0;bool flat=false;};
inline bool valid(Frame f){return f.hero&&f.rigEpoch&&f.rigKind==655&&f.now&&!f.flat;}
inline bool same(Frame a,Frame b){return valid(a)&&valid(b)&&a.hero==b.hero&&a.rigEpoch==b.rigEpoch&&a.rigKind==b.rigKind;}
template<class T,class Read> bool field(uintptr_t p,size_t offset,T &value,Read &read){
    return p&&offset<=UINTPTR_MAX-p&&sizeof(T)-1<=UINTPTR_MAX-(p+offset)&&read(p+offset,&value,sizeof value);
}
struct Task {
    uintptr_t context=0,owner=0,entry=0,table=0,row=0,parentTable=0,parent=0;
    int16_t index=-1,parentIndex=-1;bool valid=false;
};
template<class Read> Task readTask(uintptr_t base,uintptr_t context,Read read){
    Task t{};uintptr_t vt=0,back=0;uint64_t key=0,parent=0;uint32_t state=0;uint8_t type=255;int16_t ancestor=0;
    if(!base||base>UINTPTR_MAX-taskVtable||!field(context,0x28,t.owner,read)||!t.owner||
       !field(t.owner,0,vt,read)||vt!=base+taskVtable||!field(t.owner,0x108,t.entry,read)||!t.entry||
       !field(t.entry,0,key,read)||key!=taskKey||!field(t.entry,8,t.index,read)||t.index<0||
       !field(t.entry,0xa,t.parentIndex,read)||t.parentIndex<0||
       !field(base,taskTableRva,t.table,read)||!t.table||
       uintptr_t(t.index)*0x30>UINTPTR_MAX-t.table)return {};
    t.row=t.table+uintptr_t(t.index)*0x30;
    if(!field(t.row,0,back,read)||back!=t.owner||!field(t.row,0x20,state,read)||(state&15)!=1||
       !field(base,parentTableRva,t.parentTable,read)||!t.parentTable||
       !field(t.parentTable,uintptr_t(t.parentIndex)*8,t.parent,read)||!t.parent||
       !field(t.parent,0,parent,read)||parent!=parentKey||!field(t.parent,8,type,read)||type!=0||
       !field(t.parent,0xc,ancestor,read)||ancestor!=-1)return {};
    t.context=context;t.valid=true;return t;
}
inline bool same(Task a,Task b){return a.valid&&b.valid&&a.context==b.context&&a.owner==b.owner&&
    a.entry==b.entry&&a.table==b.table&&a.row==b.row&&a.parentTable==b.parentTable&&a.parent==b.parent&&
    a.index==b.index&&a.parentIndex==b.parentIndex;}
struct Node {uint64_t owner=0;uint32_t born=0,token=0;float values[4]{};};
static_assert(sizeof(Node)==32,"native ownerless time-node prefix");
inline bool frozen(const Node &n){static constexpr float values[]={0,0,FLT_MAX,.25f};return !n.owner&&!std::memcmp(n.values,values,sizeof values);}
inline bool sameNode(const Node&a,const Node&b){return a.owner==b.owner&&a.born==b.born&&a.token==b.token&&!std::memcmp(a.values,b.values,sizeof a.values);}
struct Creation {Task task{};Frame frame{};uintptr_t head=0;Node previous{};bool valid=false;};
// Take immediately before the actual native create, while its script context is
// known. No retrospective node scan or task-key-only arming is supported.
template<class Read> Creation beforeCreate(uintptr_t base,uintptr_t context,Frame frame,Read read){
    Creation c{};if(!valid(frame))return c;c.task=readTask(base,context,read);
    if(!c.task.valid||!field(base,timeManagerRva,c.head,read)||(c.head&&!field(c.head,0,c.previous,read)))return {};
    c.frame=frame;c.valid=true;return c;
}
struct Watch {
    Task task{};Frame frame{};uintptr_t node=0;Node createdNode{};uint64_t publishedAt=0;
    void reset(){*this={};}
    void unlink(uintptr_t address,uint32_t token,uint32_t birth){if(address==node&&token==createdNode.token&&birth==createdNode.born)reset();}
    template<class Read> bool created(uintptr_t base,const Creation&before,Frame current,int token,Read read){
        if(!before.valid||!same(before.frame,current)||current.now<before.frame.now||token<0)return false;
        const auto liveTask=readTask(base,before.task.context,read);uintptr_t head=0;Node n{};
        if(!same(before.task,liveTask)||!field(base,timeManagerRva,head,read)||!head||!field(head,0,n,read)||
           n.token!=(uint32_t)token||!frozen(n)||
           (head==before.head&&n.token==before.previous.token&&n.born==before.previous.born))return false;
        task=liveTask;frame=current;node=head;createdNode=n;publishedAt=current.now;return true;
    }
    // A newer head temporarily suspends eligibility; unlink/reset owns lifetime.
    // A refresh can extend freshness, never manufacture a lesson duration.
    template<class Read> bool refresh(uintptr_t base,Frame current,Read read){
        publishedAt=0;if(!node||!same(frame,current)||current.now<frame.now){reset();return false;}
        const auto liveTask=readTask(base,task.context,read);uintptr_t head=0;Node n{};
        if(!same(task,liveTask)||!field(base,timeManagerRva,head,read)||head!=node||!field(node,0,n,read)||
           !sameNode(n,createdNode)||!frozen(n))return false;
        frame.now=current.now;publishedAt=current.now;return true;
    }
    bool eligible(Frame current)const{return node&&publishedAt&&same(frame,current)&&current.now>=publishedAt&&current.now-publishedAt<=freshnessMs;}
};
}
