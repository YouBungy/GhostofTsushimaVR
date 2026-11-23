#include "../mod/src/training_attachment.h"
#include <cassert>
#include <cstdio>
int main(){
    using namespace training_attachment;
    Snapshot hand{0x10000,0x20000,7,634,7,616};hand.rotation[3]=1;
    hand.position[0]=2;hand.position[3]=1;
    Snapshot park=hand;park.joint=583;park.position[0]=10;
    State s;Snapshot out;
    assert(!s.plan(park,true,out)); // no invented fit
    assert(!s.plan(hand,true,out));
    assert(!s.plan(park,false,out)); // cutscene owns the blade
    assert(s.plan(park,true,out)&&out.joint==616&&out.position[0]==2);
    s.committed(park,out);
    assert(!s.plan(hand,true,out));
    assert(s.plan(hand,false,out)&&out.joint==583&&out.position[0]==10);
    s.committed(hand,out);assert(!s.plan(park,false,out));
    auto other=park;other.epoch++;assert(!s.plan(other,true,out));
    s.plan(hand,true,out);other=park;other.item++;assert(!s.plan(other,true,out));
    s.plan(hand,true,out);other=park;other.rig=655;assert(!s.plan(other,true,out));
    s.plan(hand,true,out);other=park;other.slot=41;assert(!s.plan(other,true,out));
    s.plan(hand,true,out);other=park;other.joint=-1;assert(!s.plan(other,true,out));
    s.plan(hand,true,out);assert(s.plan(park,true,out));s.committed(park,out);
    other=hand;other.position[1]=5;assert(!s.plan(other,false,out)); // native replacement wins
    // Invalid transient scene data cannot authorize a write or erase an exact
    // item's good fit. A later valid parked attachment can recover without B.
    s={};assert(!s.plan(hand,false,out));
    other=park;other.rotation[3]=0;out.joint=777;
    assert(!s.plan(other,false,out)&&out.joint==777&&s.have);
    assert(s.plan(park,true,out)&&out.joint==616&&out.position[0]==2);
    other=park;other.position[0]=NAN;
    assert(!s.plan(other,true,out)&&s.have);
    assert(s.plan(park,true,out)&&out.position[0]==2);
    // Never retain a fit across a change of owner, item, rig epoch, rig or slot,
    // even when the new snapshot is also invalid. Valid parked data is not a fit.
    for(int field=0;field<5;++field){
        s={};assert(!s.plan(hand,false,out));other=park;other.rotation[3]=0;
        if(field==0)other.hero++;else if(field==1)other.item++;
        else if(field==2)other.epoch++;else if(field==3)other.rig=655;else other.slot=41;
        assert(!s.plan(other,false,out)&&!s.have);
        assert(!s.plan(park,true,out)&&!s.have);
    }
    std::puts("training attachment: cutscene exit, restoration, owner/epoch/slot/adult refusal PASS");
}
