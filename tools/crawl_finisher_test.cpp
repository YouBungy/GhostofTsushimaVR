#include "../mod/src/crawl_finisher.h"
#include <cstdio>
#include <cstdlib>
// 22 Nov: the crawler's finisher - only inside a recognised swing, and never when the katana is on its way into the scabbard.
static void check(bool ok,const char *what){if(!ok){std::printf("FAIL %s\n",what);std::exit(1);}}
int main(){
    using namespace crawl_finisher;
    check(!swingRecent(1000,0)&&swingRecent(1000,1000)&&swingRecent(1499,1000)&&!swingRecent(1500,1000)&&!swingRecent(900,1000),"a recognised swing in the last 500 ms");
    Pending p;check(!p.waiting()&&p.step(5,true)==Wait,"nothing asked, nothing pressed");
    // the owner's case: touch at 648766062, the tip in the scabbard's mouth 31 ms later
    p.ask(648766062,0x10);check(p.waiting()&&p.step(648766078,true)==Wait,"held for 80 ms");
    check(p.step(648766093,false)==Cancel&&!p.waiting(),"the katana went into the scabbard: no finisher");
    check(p.step(648766200,true)==Wait,"and it stays cancelled");
    // a real swing at a crawler: the katana is still free in the hand 80 ms later
    p.ask(1000,0x20);check(p.step(1040,true)==Wait&&p.step(1079,true)==Wait&&p.step(1080,true)==Press&&!p.waiting(),"pressed 80 ms after the touch");
    check(p.step(1100,true)==Wait,"once");
    // the blade step did not run for a while (katana put away): a stale request is dropped, never pressed late
    p.ask(2000,0x30);check(p.step(2400,true)==Cancel,"too late is not pressed");
    p.ask(3000,0x40);check(p.step(2999,true)==Cancel,"a clock that went back is not pressed");
    p.ask(0,0x50);check(p.waiting(),"time zero still counts as asked");
    std::puts("Crawl finisher: recognised swing, 80 ms hold, no press on the way into the scabbard PASS");
}
