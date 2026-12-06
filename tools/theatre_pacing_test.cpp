#include "../mod/src/theatre_pacing.h"
#include <cassert>
#include <cstdio>

int main() {
    using theatre_pacing::State;
    using theatre_pacing::update;
    State state;
    int cap = update(state,72,72,10,72,5,false);
    assert(cap==72);
    cap = update(state,cap,72,10,72,5,true);
    assert(cap==72);
    cap = update(state,cap,72,71,72,5,true);
    assert(cap==72);

    // Reproduce the archive's steady 30-35 compositor frames and 4-6 ms
    // source work after the menu was capped at 20.
    cap = 20;
    for (int second=0;second<60;second++)
        cap = update(state,cap,72,32,72,5,true);
    assert(cap>=30);
    for (int second=0;second<12;second++)
        assert(update(state,cap,72,32,72,5,true)==cap);
    for (int second=0;second<20;second++)
        cap = update(state,cap,72,71,72,8,true);
    assert(cap==72);

    // Owner's observed return to 88-89 Hz after the opening movie was capped
    // at 21. Source frames cost 2.1-2.2 ms before and after the rhythm recovers.
    State recovery{};
    cap=21;
    for(auto sample:{88.0,88.0,89.0,89.0})
        cap=update(recovery,cap,90,sample,90,2.2,true);
    assert(cap==65);
    // Keep gradual recovery if rendering cannot afford full display cadence,
    // including the 19.9-20.5 ms loading windows in the same capture.
    recovery={};cap=21;
    for(int second=0;second<4;++second)cap=update(recovery,cap,90,89,90,20.5,true);
    assert(cap==35);
    // A healthy producer never outruns a compositor still at 30 fps.
    recovery={};cap=21;
    for(int second=0;second<12;++second)cap=update(recovery,cap,90,30,90,2.2,true);
    assert(cap<=35);
    // A recovery interrupted before a second good sample must not accelerate.
    recovery={};cap=21;
    cap=update(recovery,cap,90,89,90,2.2,true);
    cap=update(recovery,cap,90,19,90,2.2,true);
    assert(cap==21);

    State overloaded;
    int low=90;
    for (int second=0;second<10;second++)
        low = update(overloaded,low,90,7,90,45,true);
    assert(low==20);
    for (int second=0;second<8;second++)
        assert(update(overloaded,low,90,8,90,35,true)==20);
    assert(update(overloaded,20,90,30,90,3,false)==90);
    assert(update(overloaded,12,12,72,72,3,true)==12);
    assert(update(overloaded,0,0,72,72,0,true)==0);
    std::puts("PASS theatre pacing: transition hitch, observed 20 fps lock, recovery, sustained overload, explicit cap and uncapped mode");
}
