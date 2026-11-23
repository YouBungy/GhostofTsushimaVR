#include "../mod/src/melee.h"
#include "../mod/src/prologue_target_reach.h"
#include <cstdio>
#include <cstdlib>
// 22 Nov, fourth headset run: the frozen lesson's long blade swung past an enemy 2.3 m away about fifteen times without one
// blade contact. The blade is sampled 36 times a second; at the enemy's distance it moves most of a metre between two samples.
static void check(bool ok,const char *what){if(!ok){std::printf("FAIL %s\n",what);std::exit(1);}}
using melee::V3;using melee::v3;
struct Swing{float start,rate;};   // degrees, degrees per second, level slash around the vertical through the guard
static void blade(const Swing &w,float seconds,float lengthCm,V3 &guard,V3 &tip){
    const float a=(w.start+w.rate*seconds)*3.14159265f/180.f;
    guard=v3(std::cos(a)*40,std::sin(a)*40,120);tip=v3(std::cos(a)*(40+lengthCm),std::sin(a)*(40+lengthCm),120);
}
// one slash: `lead` samples before the stroke is recognised (the lesson keeps or drops them), then `rest` samples with the target offered
static int slash(const melee::Cfg &rules,bool keepPath,const Swing &w,float lengthCm,const melee::Target &target,int lead,int rest,float stepMs=27.7f){   // stepMs: 36 samples a second, or fewer
    melee::Core core;int hits=0;uint64_t now=100000;V3 g,t;
    for(int i=0;i<lead+rest;++i){
        blade(w,i*stepMs*.001f,lengthCm,g,t);
        if(i<lead){if(keepPath)core.seed(now,g,t,rules);else core.reset();}
        else{melee::Hit h[4];melee::Target one=target;one.reevalPass=true;one.swingAt=1;hits+=core.step(now,g,t,&one,1,rules,h,4);}
        now+=(uint64_t)stepMs;
    }
    return hits;
}
int main(){
    melee::Cfg ordinary;const melee::Cfg lesson=prologue_target_reach::contactRules(1,ordinary);
    check(ordinary.sweepMs==0&&prologue_target_reach::contactRules(0,ordinary).sweepMs==0,"ordinary combat: no whole-blade sweep");
    check(lesson.sweepMs==150&&lesson.sweepStepCm==15.f,"lesson: whole-blade sweep over 150 ms");
    // An enemy 230 cm ahead (on +x), the size the game code gives a standing man.
    melee::Target enemy;enemy.id=7;enemy.a=v3(230,0,25);enemy.b=v3(230,0,170);enemy.r=26;
    // A level slash at 700 deg/s: 19.4 deg a sample. The samples fall 9.7 deg either side of the enemy (39 cm at his distance;
    // his body with the margin is 32 cm): the blade is never ON him at a sample, and its tip is 8 m away.
    const Swing straddle{-9.7f-19.39f*3,700};
    check(slash(ordinary,false,straddle,800,enemy,0,8)==0,"as before: the long blade jumps over the enemy between two samples");
    check(slash(lesson,false,straddle,800,enemy,0,8)==1,"lesson: the whole blade's path is tested - one blow");
    // The stroke is recognised only after the blade has passed him (4 samples in, he was crossed between samples 3 and 4).
    check(slash(lesson,false,straddle,800,enemy,5,4)==0,"path thrown away before the recognition: nothing");
    check(slash(lesson,true,straddle,800,enemy,5,4)==1,"lesson: the path kept before the recognition still finds the crossing");
    check(slash(lesson,true,straddle,800,enemy,5,1)==1,"on the very sample it is recognised");
    // Not everything hits: a slash that stops short of him, a blade pointing elsewhere, a crossing older than the window.
    const Swing shortOf{-120,300};
    check(slash(lesson,true,shortOf,800,enemy,4,6)==0,"a stroke that never reaches his direction does not hit");
    melee::Target behind=enemy;behind.a=v3(-230,0,25);behind.b=v3(-230,0,170);
    check(slash(lesson,true,straddle,800,behind,5,4)==0,"an enemy the blade did not pass is not hit");
    const Swing slowPast{-9.7f-19.39f*3,700};
    {   // crossed, then the blade held still for 300 ms before the stroke is "recognised": too old, and not moving
        melee::Core core;uint64_t now=100000;V3 g,t;int hits=0;
        for(int i=0;i<6;++i){blade(slowPast,i*.0277f,800,g,t);core.seed(now,g,t,lesson);now+=27;}
        for(int i=0;i<12;++i){core.seed(now,g,t,lesson);now+=27;}
        melee::Hit h[4];melee::Target one=enemy;one.reevalPass=true;one.swingAt=1;
        for(int i=0;i<4;++i){hits+=core.step(now,g,t,&one,1,lesson,h,4);now+=27;}
        check(hits==0,"a crossing older than the window, with the blade at rest, is no blow");
    }
    // The ordinary 72 cm blade and ordinary rules are untouched by any of this: same result with and without the lesson rules.
    const Swing level{-40,500};melee::Target nearEnemy=enemy;nearEnemy.a=v3(90,0,25);nearEnemy.b=v3(90,0,170);
    check(slash(ordinary,false,level,72,nearEnemy,0,10)==1&&slash(lesson,false,level,72,nearEnemy,0,10)==1,"an ordinary blow is one blow either way");
    // Ordinary combat (sword_hit_sweep 1 -> sweepMs 1: the latest pair only). The fight after the lesson ran at about 25 samples
    // a second and his recognised swing was 21 m/s: the hand moves 84 cm between two samples. The blade (72 cm, pointing ahead)
    // is carried across an enemy standing 25 cm in front of the guard - where his logged blows landed (15 - 57 cm from the guard).
    // At the two samples the blade is 42 cm to either side of him; its tip's path passes 47 cm in front (his body: 32 cm).
    melee::Cfg swept=ordinary;swept.sweepMs=1;
    auto carried=[](const melee::Cfg &rules,float enemyAhead,float firstY,int samples,int offerFrom){
        melee::Core core;uint64_t now=100000;int hits=0;melee::Hit h[4];
        melee::Target one;one.id=9;one.a=v3(enemyAhead,0,25);one.b=v3(enemyAhead,0,170);one.r=26;one.reevalPass=true;one.swingAt=1;
        for(int i=0;i<samples;++i){const float y=firstY+84.f*i;const V3 g=v3(0,y,120),t=v3(72,y,120);
            if(i<offerFrom)core.seed(now,g,t,rules);else hits+=core.step(now,g,t,&one,1,rules,h,4);now+=40;}
        return hits;
    };
    check(carried(ordinary,25,-42-84*2,6,0)==0,"as before: a fast swing at a low sample rate passes through a close enemy");
    check(carried(swept,25,-42-84*2,6,0)==1,"with the sweep: one blow");
    check(carried(swept,25,-42-84*8,6,0)==0&&carried(swept,160,-42-84*2,6,0)==0,"the sweep hits nothing the blade did not pass");
    check(slash(swept,false,level,72,nearEnemy,0,10)==1,"an ordinary blow stays one blow with the sweep");
    check(carried(swept,25,-42-84*2,7,4)==0,"ordinary combat does not look further back than the latest pair (no late blows)");
    check(carried(lesson,25,-42-84*2,7,4)==1,"the lesson's 150 ms window does");
    // prologue_target_reach::lessonBlade: the cutting edge only, stretched to the lesson length along the real blade.
    float guard[]={0,0,100},tip[]={0,100,100},og[3],ot[3];
    check(prologue_target_reach::lessonBlade(1,70,guard,tip,og,ot)&&std::fabs(og[1]-30)<.0001f&&std::fabs(ot[1]-830)<.0001f&&ot[0]==0&&ot[2]==100,"lesson blade from the tracked blade");
    float same[]={0,0,100};check(!prologue_target_reach::lessonBlade(1,70,guard,same,og,ot),"no blade, no lesson blade");
    std::puts("Melee sweep: long lesson blade found between samples and before recognition; ordinary combat sweeps the latest pair only PASS");
}
