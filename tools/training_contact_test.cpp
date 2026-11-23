#include "../mod/src/training_contact.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>
int main(){
    using namespace training_contact;
    assert(route(634,true,false,"katana")==Route::Native);
    assert(route(634,false,false,"katana")==Route::Refuse);
    assert(route(634,true,true,"katana")==Route::Refuse);
    for(const char *source:{"katana (enemy guard)","katana (perfect-parry counter)","katana (Ghost Stance: lethal, unblockable)"}){
        assert(route(634,true,false,source)==Route::Refuse);
        assert(route(655,true,false,source)==Route::Other);
    }
    assert(route(634,true,false,nullptr)==Route::Other);
    assert(route(634,true,false,"hotkey")==Route::Other);
    assert(route(655,false,false,"katana")==Route::Other);
    assert(route(655,true,true,"katana")==Route::Other);
    Context child{0x10000,7,true};Gate g;
    // Owner's complete native wooden-sword training capture: classification
    // follows record style, tags, posture and live actions, not adjacent IDs.
    // Every recorded light/heavy/thrust variant must retain one-hit ownership.
    struct Captured {int kind;uint64_t id;};
    const Captured captured[]={
        {0,0x74bf08798839b183ull},{0,0x74bf02936aeeeb48ull},
        {0,0x74bf02936aeeeb49ull},{0,0x74bf02936aefda5eull},
        {0,0x74bf02936aefda5full},{0,0x0e406240d0e78dbcull},
        {0,0x95611255ef4e58ccull},
        {1,0x522baba1b8c7943cull},{1,0x522baba1b8c7943dull},
        {1,0x522baba1b8c7943eull},
        {2,0x150cf80d26dc7606ull},{2,0x150cf80d26dc7608ull}};
    for(const auto &r:captured){
        assert(attack(r.kind,r.id));
        for(int kind=0;kind<3;++kind)if(kind!=r.kind)assert(!attack(kind,r.id));
        g={};assert(g.arm(child,1000,0x20000,100,25,r.kind));
        auto adult=child;adult.training=false;
        assert(!g.take(adult,1400,child.hero,0x20000,25,r.id));
        assert(g.take(child,1400,child.hero,0x20000,25,r.id));
        assert(!g.take(child,1401,child.hero,0x20000,25,r.id));
    }
    // Unseen numeric neighbours are not evidence of another valid variant.
    for(uint64_t unknown:{0x74bf02936aeeeb47ull,0x74bf02936aeeeb4aull,
            0x74bf02936aefda60ull,0x522baba1b8c7943full,0x150cf80d26dc7607ull})
        for(int kind=0;kind<3;++kind)assert(!attack(kind,unknown));
    for(int kind=0;kind<3;++kind){
        g={};assert(g.arm(child,1000,0x20000,100,25,kind));
        const uint64_t ids[]={0x74bf08798839b183ull,0x522baba1b8c7943cull,training_thrust::piercingHit};
        auto wrong=child;wrong.training=false;assert(!g.take(wrong,1400,child.hero,0x20000,25,ids[kind]));
        wrong=child;++wrong.epoch;assert(!g.take(wrong,1400,child.hero,0x20000,25,ids[kind]));
        assert(!g.take(child,999,child.hero,0x20000,25,ids[kind]));
        assert(!g.take(child,2201,child.hero,0x20000,25,ids[kind]));
        assert(!g.take(child,1400,child.hero,0x30000,25,ids[kind]));
        assert(!g.take(child,1400,child.hero,0x20000,26,ids[kind]));
        assert(!g.take(child,1400,child.hero,0x20000,25,ids[(kind+1)%3]));
        assert(g.take(child,1400,child.hero,0x20000,25,ids[kind]));
        assert(!g.take(child,1410,child.hero,0x20000,25,ids[kind]));
        assert(!g.arm(child,1500,0x20000,100,25,kind));
        assert(g.arm(child,1600,0x20000,101,26,kind));
        assert(g.take(child,1700,child.hero,0x20000,26,0x522baf4ff6ced206ull));
    }
    std::puts("training contact: one native hit per physical stroke; actor, mode, kind, time and input ownership PASS");
}
