#pragma once
#include <cstdint>
#include <cstring>

// Native PSO key context+10 bit4 becomes RasterizerState.DepthClipEnable at
// 50C4AE..50C4F5. The native lookup clears context+171 at 5019CC. Participate
// in its key/cache normally; never rewrite a cached PSO object or its hash.
namespace headwear_clip {
// Hide ownership is published by simulation. A native right eye increments
// the render ID once more without running simulation. A current-render
// publication is also valid when the camera has just refreshed it.
inline bool hasFirstPersonSample(uint32_t render,int nativePhase,uint32_t published){
    return uint32_t(render-published)<=2u ||
        (nativePhase==1 && uint32_t(render-1u-published)<=2u);
}
struct Bound {
    uintptr_t context=0,renderer=0,binding=0,part=0,mesh=0,owner=0;
    uintptr_t current=0,source=0;
    uint64_t rig=0;uint32_t frame=0,renderEpoch=0;
};
struct KeyScope {
    static constexpr unsigned mask=0x10;
    unsigned char *context=nullptr;
    KeyScope *parent=nullptr;
    unsigned prior=0,native=0;
    bool active=false;
    static unsigned bits(const unsigned char *p){unsigned v;std::memcpy(&v,p+0x10,4);return v;}
    static void write(unsigned char *p,unsigned selected){
        const unsigned old=bits(p),next=(old&~mask)|(selected&mask);
        if(old!=next){std::memcpy(p+0x10,&next,4);p[0x171]=1;}
    }
    KeyScope(unsigned char *ctx,bool eligible,KeyScope *&top):context(ctx),parent(top){
        if(!context)return;
        prior=native=bits(context)&mask;bool inherited=false;
        for(auto *p=parent;p;p=p->parent)if(p->active&&p->context==context){native=p->native;inherited=true;break;}
        if(!eligible&&!inherited)return;
        // An unrelated nested draw must see native clipping, even inside an
        // eligible outer hat draw. Another context never inherits its state.
        write(context,eligible?0:native);active=true;top=this;
    }
    void finish(KeyScope *&top){
        if(!active)return;
        // Keep every unrelated change native drawing made. Re-dirty when
        // restoring the owned bit so the next draw binds its normal PSO.
        write(context,prior);top=parent;active=false;
    }
    KeyScope(const KeyScope&)=delete;
    KeyScope&operator=(const KeyScope&)=delete;
};
}
