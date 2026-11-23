#include "prologue_targeting.h"
#include <cassert>
#include <cstdio>
#include <limits>
using namespace prologue_targeting;
static constexpr uintptr_t base=0x140000000ull;
alignas(8) static unsigned char context[0x30],owner[0x110],entry[0x10],rows[0x90],parent[0x10];
static uintptr_t taskTable,parents[4],parentTable,head;
static Node a,b;
static unsigned reads=0;static uintptr_t unreadable=0;
template<class T>void put(void*p,size_t o,T v){std::memcpy((unsigned char*)p+o,&v,sizeof v);}
static bool read(uintptr_t p,void*d,size_t n){
    ++reads;if(unreadable&&p<=unreadable&&unreadable-p<n)return false;
    struct Region{uintptr_t p;const void*data;size_t n;};
    const Region regions[]={{base+taskTableRva,&taskTable,8},{base+parentTableRva,&parentTable,8},{base+timeManagerRva,&head,8},
        {(uintptr_t)context,context,sizeof context},{(uintptr_t)owner,owner,sizeof owner},{(uintptr_t)entry,entry,sizeof entry},
        {(uintptr_t)rows,rows,sizeof rows},{(uintptr_t)parents,parents,sizeof parents},{(uintptr_t)parent,parent,sizeof parent},
        {(uintptr_t)&a,&a,sizeof a},{(uintptr_t)&b,&b,sizeof b}};
    for(auto&r:regions)if(p>=r.p&&p-r.p<=r.n&&n<=r.n-(p-r.p)){std::memcpy(d,(const unsigned char*)r.data+(p-r.p),n);return true;}
    return false;
}
static Frame frame(){return {0x123400,8,655,1000,false};}
static void setup(){
    std::memset(context,0,sizeof context);std::memset(owner,0,sizeof owner);std::memset(entry,0,sizeof entry);
    std::memset(rows,0,sizeof rows);std::memset(parent,0,sizeof parent);std::memset(parents,0,sizeof parents);
    put(context,0x28,(uintptr_t)owner);put(owner,0,base+taskVtable);put(owner,0x108,(uintptr_t)entry);
    put(entry,0,taskKey);put(entry,8,int16_t(2));put(entry,0xa,int16_t(3));taskTable=(uintptr_t)rows;
    put(rows,0x60,(uintptr_t)owner);put(rows,0x80,uint32_t(0x31));parentTable=(uintptr_t)parents;parents[3]=(uintptr_t)parent;
    put(parent,0,parentKey);put(parent,0xc,int16_t(-1));head=0;a={0,113109,1,{0,0,FLT_MAX,.25f}};b=a;b.token=2;
    reads=0;unreadable=0;
}
static Watch armed(){auto f=frame();auto c=beforeCreate(base,(uintptr_t)context,f,read);assert(c.valid);head=(uintptr_t)&a;
    Watch w;assert(w.created(base,c,f,1,read));return w;}
int main(){
    setup();auto w=armed();auto f=frame();assert(w.eligible(f));f.now=1100;assert(w.eligible(f));++f.now;assert(!w.eligible(f));
    assert(w.refresh(base,f,read)&&w.eligible(f));f.now=1000000;assert(w.refresh(base,f,read)); // no arbitrary lesson lifetime cap
    const auto oldReads=reads;assert(w.refresh(base,f,read));assert(reads-oldReads<30); // fixed O(1), no scan
    head=(uintptr_t)&b;assert(!w.refresh(base,f,read)&&!w.eligible(f));head=(uintptr_t)&a;assert(w.refresh(base,f,read));
    w.unlink((uintptr_t)&a,2,a.born);assert(w.eligible(f));w.unlink((uintptr_t)&a,1,a.born);assert(!w.eligible(f)&&!w.refresh(base,f,read));
    setup();w=armed();w.reset();assert(!w.eligible(frame()));
    // Same task/mission alone and retrospective observation cannot arm a watch.
    setup();head=(uintptr_t)&a;auto c=beforeCreate(base,(uintptr_t)context,frame(),read);assert(c.valid);Watch empty;
    assert(!empty.created(base,c,frame(),1,read)&&!empty.eligible(frame()));
    assert(!empty.created(base,{},frame(),1,read));a.born++;assert(empty.created(base,c,frame(),1,read));
    // Current actor/rig and creation-return ownership are mandatory.
    for(int change=0;change<8;++change){setup();auto before=beforeCreate(base,(uintptr_t)context,frame(),read);head=(uintptr_t)&a;auto other=frame();
        if(change==0)other.hero++;if(change==1)other.rigEpoch++;if(change==2)other.rigKind=634;if(change==3)other.flat=true;
        if(change==4)other.hero=0;if(change==5)other.rigKind=0;if(change==6)--other.now;if(change==7)other.rigKind=1200;
        Watch no;assert(!no.created(base,before,other,1,read));assert(!no.eligible(other));}
    setup();c=beforeCreate(base,(uintptr_t)context,frame(),read);head=(uintptr_t)&a;
    assert(!empty.created(base,c,frame(),2,read));assert(!empty.created(base,c,frame(),-1,read));
    a.owner=0x123400;assert(!empty.created(base,c,frame(),1,read));a.owner=0;a.values[0]=.5f;assert(!empty.created(base,c,frame(),1,read));
    // Every live field must still describe the exact creator, task and node.
    for(int change=0;change<18;++change){setup();w=armed();f=frame();++f.now;
        switch(change){case 0:put(context,0x28,uintptr_t(0));break;case 1:put(owner,0,base+taskVtable+8);break;
        case 2:put(entry,0,taskKey+1);break;case 3:put(parent,0,parentKey+1);break;case 4:put(rows,0x60,uintptr_t(0));break;
        case 5:put(rows,0x80,uint32_t(2));break;case 6:put(entry,8,int16_t(-1));break;case 7:put(entry,0xa,int16_t(-1));break;
        case 8:parent[8]=1;break;case 9:put(parent,0xc,int16_t(0));break;case 10:a.owner=9;break;case 11:++a.born;break;
        case 12:++a.token;break;case 13:a.values[1]=.5f;break;case 14:a.values[2]=1;break;case 15:a.values[3]=.5f;break;
        case 16:a.values[0]=std::numeric_limits<float>::quiet_NaN();break;case 17:unreadable=(uintptr_t)&a;break;}
        assert(!w.refresh(base,f,read)&&!w.eligible(f));}
    setup();w=armed();f=frame();++f.rigEpoch;assert(!w.refresh(base,f,read));assert(!w.refresh(base,frame(),read)); // cannot resurrect actor handoff
    setup();w=armed();f=frame();f.flat=true;assert(!w.eligible(f));assert(!w.refresh(base,f,read));
    setup();w=armed();f=frame();f.rigKind=634;assert(!w.eligible(f));
    setup();w=armed();f=frame();f.rigKind=1200;assert(!w.eligible(f));assert(!beforeCreate(base,(uintptr_t)context,f,read).valid);assert(!w.refresh(base,f,read));
    setup();unreadable=(uintptr_t)entry;assert(!readTask(base,(uintptr_t)context,read).valid);
    assert(!readTask(UINTPTR_MAX-4,(uintptr_t)context,read).valid);assert(!readTask(base,UINTPTR_MAX-4,read).valid);
    puts("PASS exact prologue creator/task/parent/node eligibility: safe bounded reads, fresh creation, actor/rig/flat/child refusal, live identity/values, lifecycle and 100ms publication freshness");
}
