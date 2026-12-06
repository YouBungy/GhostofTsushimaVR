#include "combat_contact_identity.h"
#include "combat_policy.h"
#include "blow_times_seed.h"
#include "melee.h"
#include <cstdio>

static int errors;
static void check(bool ok,const char *description) {
    if(!ok) { ++errors; std::printf("FAIL %s\n",description); }
}

int main() {
    int enemy[2]{};
    combat_contact::AttackBook book;
    auto &a=book.forActor(enemy);
    a.query(77,1000); a.query(77,1200); a.startWindup(1210); a.query(77,1250);
    check(a.first==1000 && a.windup==1210,"first query survives a later native wind-up");
    auto &b=book.forActor(enemy+1); b.query(88,1240);
    check(!book.unique(1250),"two active enemies cannot train timing from a shared animation");
    a.startWindup(1300); a.query(77,1310);
    check(a.first==1310 && a.windup==1300,"enemy reusing the same attack ID gets a fresh clock");
    a.query(78,1320); check(a.first==1320,"a distinct attack takes its own clock");
    unsigned duration=0;
    for(auto &s:blow_times::kVerified)if(s.atk==0xb345122913721652ull)duration=s.ms;
    check(duration==969 && !combat_policy::blowDue(73742625,73742218,duration,200,4)
          && combat_policy::blowDue(73743100,73742218,duration,200,4),
          "logged early cut allowed; cut just before the blow remains protected");
    combat_contact::BladePass pass;
    check(pass.sample(1020,1000,0,false,true,false,0,40)==1000,"a raw contact can precede recognition");
    pass.sample(1036,0,0,false,true,false,0,40);
    check(pass.sample(1052,1036,1036,true,false,false,0,40)==1000,"a brief dip does not split a recognized slash");
    check(pass.sample(1100,1080,1036,false,true,false,0,40)==1000,"same continuous sweep through another actor");
    check(pass.sample(1120,1100,1100,true,false,false,1,40)==1100,"a deliberate reversal is a fresh swing");
    pass.sample(1150,0,1100,false,false,false,1,40);
    pass.sample(1200,0,1100,false,true,true,1,40);
    check(pass.sample(1220,1200,1100,false,true,false,1,40)==1200,"pause then swing makes a distinct pass");
    pass.sample(1236,1200,1200,true,false,false,1,40);
    pass.sample(1252,0,1200,false,true,true,1,40);
    check(pass.sample(1268,1252,1200,false,true,false,1,40)==1252,
          "a brief measured stop after recognition arms the existing detector for a new counter");
    combat_contact::ContactMotion motion;
    motion.touch(54320,54390);
    check(motion.overlaps(54320,54370,54406,40) && motion.overlaps(54398,54398,54406,40) &&
          motion.overlaps(54398,54370,54500,40) && !motion.overlaps(54440,54440,54465,40),
          "logged 16 ms post-contact step and late helper cannot run on any target; next cut can approach");
    check(combat_contact::advancingGrip(12,225) && !combat_contact::advancingGrip(1,225) &&
          !combat_contact::advancingGrip(-12,225),"only the wrist travelling toward an enemy can move Jin");
    check(!combat_contact::stickAfterParry(995,1000,1015) && combat_contact::stickAfterParry(1010,1000,1015),
          "stick turn before native parry does not cancel it; later stick turn takes control");
    check(!combat_contact::freshCounter(960,1030,1000,1310,300) &&
          !combat_contact::freshCounter(1060,1110,1000,1130,300) &&
          combat_contact::freshCounter(1330,1380,1000,1400,300),"fresh counter keeps the existing protected interval");
    combat_contact::StrokeReceipts receipts[2];
    check(receipts[0].begin(5,71) && !receipts[0].begin(5,71),"native callback cannot reenter on the same enemy");
    check(receipts[1].begin(8,71),"another enemy during the same delivery can take its own hit");
    receipts[0].finish(5,71,false);
    check(receipts[0].begin(5,71),"a refused delivery leaves the same contact retryable");
    receipts[0].finish(5,71,true); receipts[1].finish(8,71,true);
    check(!receipts[0].begin(5,71) && !receipts[1].begin(8,71),"both enemies recorded exactly once");
    check(receipts[0].begin(6,71),"a new actor in a reused slot can take the stroke");
    receipts[0].finish(5,71,true);
    check(!receipts[0].contains(6,71) && receipts[0].claimed(6,71),"old completion cannot settle the new occupant");
    receipts[0].finish(6,71,false);
    receipts[0].settle(5,73); receipts[1].settle(8,73);
    check(receipts[0].contains(5,73) && receipts[1].contains(8,73),"two enemies can settle the same stroke");
    receipts[0].settle(5,74);
    check(receipts[0].contains(5,73),"a delayed callback cannot duplicate the earlier hit");
    check(!receipts[0].contains(6,73),"new character reusing a registry slot is independent");
    combat_contact::StrokeReceipts guard[2];
    guard[0].settle(4,77811300);
    check(guard[0].overlapsGuard(4,77811516,77811300,77811500,77811516,true,40,220),
          "helper 16 ms after physical damage cannot repeat the pass");
    check(guard[0].overlapsGuard(4,77811531,77811300,77811500,77811531,false,40,220),
          "helper 31 ms after resolved guard cannot repeat that reaction");
    check(!guard[1].overlapsGuard(4,77811516,77811300,77811500,77811516,true,40,220),
          "another combatant remains eligible");
    check(!guard[0].overlapsGuard(4,77811800,77811300,77811500,77811800,false,40,220) &&
          !guard[0].overlapsGuard(5,77811516,77811300,77811500,77811516,true,40,220),
          "next stroke and a new actor generation can both be judged");
    combat_contact::GuardRequest guardRequest{enemy,10,85085078,101,85086359,2};
    check(combat_contact::GuardRequest::beforeNextHit(85086359,85086234,220,60) &&
          !combat_contact::GuardRequest::beforeNextHit(85143578,85143359,220,60),
          "125 ms after the counter is too early; a pulse spanning the existing cooldown stays eligible");
    check(guardRequest.pending(enemy,2,10,85085078,102,85086937,900) &&
          !guardRequest.pending(enemy,2,10,85085078,103,85087400,900) &&
          !guardRequest.pending(enemy,2,10,85086700,102,85086937,900) &&
          !guardRequest.pending(enemy+1,2,10,85085078,102,85086937,900) &&
          !guardRequest.pending(enemy,3,10,85085078,102,85086937,900) &&
          !guardRequest.pending(enemy,2,11,85085078,102,85086937,900),
          "recorded repeat suppressed; expired, newly earned and unrelated guards remain independent");
    combat_contact::Reaction list[]={{1,2},{1,0},{1,7},{1,9},{1,11}}, kept[5];
    int n=combat_contact::nonlethalReactions(list,5,true,kept);
    check(n==4 && kept[0].outcome==9 && kept[1].outcome==0 && kept[2].outcome==7 && kept[3].outcome==11,
          "standing guard retains native block, dodge and other legal reactions");
    n=combat_contact::nonlethalReactions(list,5,false,kept);
    check(n==4 && kept[0].outcome==0,"unguarded target retains ordinary damage");
    check(!combat_contact::nonlethalReactions(list,1,false,kept),"exclusively lethal helper plan rejected");
    melee::Core blade; melee::Cfg cfg; cfg.oneTarget=0;
    melee::Target targets[3]; melee::Hit hits[4];
    for(int i=0;i<3;++i) {
        auto &t=targets[i]; t.id=i+1; t.owner=i==1?1:t.id; t.stroke=100;
        t.a=melee::v3(i==0?70:132,0,0); t.b=melee::v3(i==0?70:132,0,170);t.r=22; t.reevalPass=true;
    }
    int count[4]{}; uint64_t time=1000;
    for(int x=0;x<=208;x+=8) {
        time+=20;
        // The guard arm does not even exist when the body is struck.
        int nHits=blade.step(time,melee::v3(x,-60,95),melee::v3(x,40,95),targets,x<90?1:3,cfg,hits,4);
        for(int k=0;k<nHits;++k)++count[hits[k].target];
    }
    check(count[1]==1 && !count[2] && count[3]==1,"late guard arm cannot duplicate the hit; same stroke still hits its neighbour");
    melee::Core counter; melee::Target close{};
    close.id=1; close.owner=1; close.stroke=777; close.a=melee::v3(0,0,0);
    close.b=melee::v3(0,0,175); close.r=115; close.reevalPass=true;
    int brushes=0, counters=0;
    for (int i=0;i<23;++i) {
        const uint64_t at=4000+i*20;
        if (i>=12) close.stroke=888;
        const float x=i<12 ? -85.f+7.f*i : -8.f-7.f*(i-12);
        const int n=counter.step(at,melee::v3(x,-40,90),melee::v3(x,40,90),&close,1,cfg,hits,4);
        if (n && i<12) { ++brushes; counter.rejectStroke(1,777,at); }
        if (n && i>=12) ++counters;
    }
    check(brushes==1 && counters==1,"defensive brush stays refused; new swing hits once without withdrawing from the body");
    std::printf("combat contact identity: %d failures\n",errors); return errors!=0;
}
