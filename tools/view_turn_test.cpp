#include "../mod/src/view_turn.h"
#include <cstdio>
#include <cstdlib>
#include <thread>
#include <vector>
static void check(bool ok,const char *why){if(!ok){std::fprintf(stderr,"FAIL: %s\n",why);std::exit(1);}}
static bool near(float a,float b){return std::fabs(view_turn::wrap(a-b))<.00001f;}
int main(){
    view_turn::State state;
    state.restore({170,170});state.add(30,true);
    auto s=state.read();check(near(s.hold,-160)&&near(s.turn,-160),"snap wraps both values together");
    state.add(-12,false);s=state.read();
    check(near(s.hold,-172)&&near(s.turn,-160),"native camera compensation never turns body");
    state.setHold(0);s=state.read();
    check(s.hold==0&&s.turn==-160,"load/menu alignment preserves turn total");
    state.add(NAN,true);state.add(INFINITY,false);state.setHold(NAN);
    s=state.read();check(s.hold==0&&s.turn==-160,"invalid input cannot corrupt tracking");
    // Multiple concurrent turn producers: every observed pair must retain its
    // original difference, including when either float wraps through +/-180.
    state.restore({45,0});std::atomic<bool> go{false},failed{false};std::atomic<unsigned> done{0};
    std::vector<std::thread> writers;
    for(unsigned i=0;i<3;++i)writers.emplace_back([&,i]{while(!go.load())std::this_thread::yield();
        for(unsigned n=0;n<150000;++n)state.add(i==1?-.25f:.5f,true);++done;});
    go=true;unsigned reads=0;
    while(done.load()!=3){s=state.read();if(!near(s.hold-s.turn,45))failed=true;++reads;}
    for(auto &t:writers)t.join();
    check(reads&&!failed,"readers never observe a partial player turn");
    s=state.read();check(near(s.turn,150000.f*.75f)&&near(s.hold-s.turn,45),"concurrent writers lose no turns");
    // Camera bleed and a turn may race. Their two linear operations must both
    // survive; the bleed affects hold alone, independent of which finishes first.
    state.restore({0,0});go=false;
    std::thread turn([&]{while(!go.load())std::this_thread::yield();for(unsigned n=0;n<150000;++n)state.add(.25f,true);});
    std::thread bleed([&]{while(!go.load())std::this_thread::yield();for(unsigned n=0;n<150000;++n)state.add(-.25f,false);});
    go=true;turn.join();bleed.join();s=state.read();
    check(near(s.hold,0)&&near(s.turn,37500),"native bleed cannot overwrite an explicit turn");
    std::printf("view turn: coherent snapshots under contention (%u reads), wrapping, bleed and context resets PASS\n",reads);
}
