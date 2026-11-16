#include "../mod/src/afw_live_policy.h"
#include "../mod/src/afw_cache_inputs.h"
#include <cassert>
#include <cstdio>
int main(){
    afw_live::Policy p;uint32_t seen=0;
    for(const auto&e:afw_live::entries){
        assert(!(seen&e.bit));seen|=e.bit;
        assert(p.enabled(e.bit)==e.defaultOn);
        const auto before=p.disabled;
        assert(!p.set(e.key,2)&&p.disabled==before);
        assert(!p.set(e.key,-1)&&p.disabled==before);
        assert(p.set(e.key,!e.defaultOn));
        assert((p.disabled^before)==e.bit);
        afw_cache::Inputs a,b;a.add(before);b.add(p.disabled);
        assert(!a.same(b));
        assert(p.set(e.key,e.defaultOn)&&p.disabled==before);
    }
    const auto before=p.disabled;
    assert(!p.set("afw_r3_unknown",1)&&p.disabled==before);
    assert(!p.set(nullptr,0)&&p.disabled==before);
    for(const auto&e:afw_live::entries)assert(p.set(e.key,1));
    assert(p.disabled==0);
    assert((seen&((1u<<17)-1))==0);
    puts("AFW policy: guide defaults, independent live switches, invalid input and cache discrimination PASS; host/shader integration still required.");
}
