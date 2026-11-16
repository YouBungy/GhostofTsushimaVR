#include "../mod/src/image_lease.h"
#include <atomic>
#include <cstdio>
#include <thread>
using namespace image_lease;
int main() {
    int errors=0; auto check=[&](const char *n,bool v){printf("%s: %s\n",n,v?"PASS":"FAIL");errors+=!v;};
    std::atomic<std::uint64_t> s{0};
    check("producer reserves free image",claim(s,1,Writer));
    check("consumer cannot read during publication",!claim(s,1,Reader));
    check("wrong owner cannot release",!release(s,1,Reader));
    check("publication releases writer",release(s,1,Writer));
    check("consumer reserves published image",claim(s,1,Reader));
    check("producer cannot overwrite borrowed image",!claim(s,1,Writer));
    Retirement r{50,false};
    check("stalled consumer cannot retire",!r.ready(49));
    r.selected=true;check("selected history remains borrowed",!r.ready(100));
    r.selected=false;check("GPU-complete unused image retires",r.ready(50));
    check("new generation is independent",claim(s,2,Writer));
    check("old consumer cannot free new generation",!release(s,1,Reader));
    check("new generation retains ownership",s.load()==token(2,Writer));
    check("old host cannot claim newer generation",!claim(s,1,Reader));
    release(s,2,Writer);
    std::atomic<int> inside{0},overlaps{0};
    auto run=[&](Role role){for(int i=0;i<100000;i++) if(claim(s,2,role)) {
        if(inside.fetch_add(1)!=0) overlaps++;
        inside.fetch_sub(1); release(s,2,role);
    }};
    std::thread a(run,Writer),b(run,Reader);a.join();b.join();
    check("200000 concurrent claim attempts never overlap",overlaps==0);
    return errors?1:0;
}
