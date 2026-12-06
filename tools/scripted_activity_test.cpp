#include "../mod/src/scripted_activity.h"
#include <cassert>
#include <cstdio>
using namespace scripted_activity;
int main(){State s;Observation o;o.valid=o.alive=true;o.hero=1;o.count=1;o.members[0]={131,2};
 assert(s.observe(o)==None);s.launch(1,10,haikuStart);assert(s.observe(o)==Haiku);
 s.stop(10);assert(s.observe(o)==Haiku);
 o.valid=false;assert(s.observe(o)==None);o.valid=true;assert(s.observe(o)==Haiku); // idle/action change inside poem is not its exit
 o.members[0].key++;assert(s.observe(o)==None);
 s.launch(1,11,bambooStart);assert(s.observe(o)==Bamboo);s.stop(11);assert(s.observe(o)==Bamboo);
 o.count=0;assert(s.observe(o)==None);o.count=1;
 s.launch(1,12,clashHero);assert(s.observe(o)==Clash&&!s.held.actor);s.launch(3,13,clashEnemy);assert(s.observe(o)==Clash&&!s.held.actor);
 s.launch(2,14,clashEnemy);assert(s.observe(o)==Clash&&s.held.actor==2);o.count=0;assert(s.observe(o)==Clash&&s.held.actor==2);s.stop(12);assert(s.observe(o)==None);o.count=1;
 s.launch(1,12,clashHero);assert(s.observe(o)==Clash);s.launch(1,12,123);assert(s.observe(o)==None);
 // 22 Nov: Jin's side of the Khotun bind is a clash from the tick it is launched - before the scene's membership is seen (count 0) - and ends with it
 o.count=0;s.launch(1,15,clashHeroKhan);assert(s.observe(o)==Clash&&!s.held.actor);s.stop(15);assert(s.observe(o)==None);
 s.launch(1,15,0xf415045c2b3907ddULL);assert(s.observe(o)==Clash);s.launch(1,15,123);assert(s.observe(o)==None);o.count=1;
 o.scene=2+0x930;assert(s.observe(o)==Cutscene);o.scene++;assert(s.observe(o)==None);
 s.launch(1,20,haikuStart);assert(s.observe(o)==Haiku);o.alive=false;assert(s.observe(o)==None);
 o.alive=true;o.hero=4;assert(s.observe(o)==None);o.valid=false;assert(s.observe(o)==None);
 o.valid=o.alive=true;o.hero=1;assert(s.observe(o)==None); // death cleared action seeds
 // Unknown content: native hostile pair plus coordinated actions, no hash allowlist.
 auto fixture=[](){Observation v;v.hero=1;v.valid=v.alive=true;v.count=1;v.members[0]={70,2};v.combatPartner=2;v.time=1300;return v;};
 auto seed=[](State &v){v.launch(1,100,0x111,80,1000);v.launch(2,200,0x222,80,1010);};
 for(unsigned variant=0;variant<32;++variant){State v;auto q=fixture();v.launch(1,100,0x1000+variant,80,1000);v.launch(2,200,0x2000+variant,80,1010);assert(v.observe(q)==Clash&&v.held.actor==2);}
 {State v;auto q=fixture();seed(v);q.count=0;assert(v.observe(q)==None);q.count=1;q.combatPartner=0;assert(v.observe(q)==None);q.combatPartner=3;assert(v.observe(q)==None);}
 {State v;auto q=fixture();seed(v);q.standoff=true;assert(v.observe(q)==None);q.standoff=false;q.scene=99;assert(v.observe(q)==None);}
 {State v;auto q=fixture();v.launch(1,100,11,80,1000);v.launch(2,200,22,81,1010);assert(v.observe(q)==None);v.launch(2,200,22,80,1060);assert(v.observe(q)==None);}
 {State v;auto q=fixture();seed(v);q.time=2600;assert(v.observe(q)==None);q.time=900;assert(v.observe(q)==None);}
 {State v;auto q=fixture();seed(v);assert(v.observe(q)==Clash);q.valid=false;assert(v.observe(q)==None);q.valid=true;q.combatPartner=0;v.stop(200);assert(v.observe(q)==Clash);q.count=0;assert(v.observe(q)==Clash);v.stop(100);assert(v.observe(q)==None);}
 {State v;auto q=fixture();seed(v);assert(v.observe(q)==Clash);q.count=0;v.launch(1,100,99,90,1400);assert(v.observe(q)==None);} // address reuse cannot own recovery
 {State v;auto q=fixture();seed(v);assert(v.observe(q)==Clash);q.members[0].key++;q.combatPartner=0;assert(v.observe(q)==None);}
 {State v;auto q=fixture();seed(v);assert(v.observe(q)==Clash);q.scene=2+0x930;assert(v.observe(q)==Cutscene&&!v.pairedHero.object);q.scene=0;q.count=0;assert(v.observe(q)==None);}
 {State v;auto q=fixture();seed(v);assert(v.observe(q)==Clash);q.alive=false;assert(v.observe(q)==None);q.alive=true;assert(v.observe(q)==None);}
 {State v;auto q=fixture();seed(v);assert(v.observe(q)==Clash);q.hero=3;assert(v.observe(q)==None);}
 {State v;auto q=fixture();seed(v);assert(v.observe(q)==Clash);for(int i=0;i<256;i++)v.launch(9,1000+i,999,90,1400);assert(v.evictions>0);q.count=0;assert(v.observe(q)==None);}
 InputGate gate;uint32_t btn=3;float t=1,g=1;
 bool changed=gate.transition(true);gate.filter(0,changed,btn,t,g);assert(!btn&&t==1&&!g);   // 26 Nov: the trigger that started the activity stays held (a hold-to-use push)
 btn=3;t=g=1;gate.filter(0,false,btn,t,g);assert(!btn&&t==1&&!g);   // still held: buttons and grip stay off, the trigger stays on
 btn=0;t=g=0;gate.filter(0,false,btn,t,g);
 btn=3;t=g=1;gate.filter(0,false,btn,t,g);assert(btn==3&&t==1&&g==1);
 changed=gate.transition(false);gate.filter(0,changed,btn,t,g);assert(!btn&&!t&&!g);
 assert(gazeAxis(0)==0&&gazeAxis(20)>0&&gazeAxis(-20)<0&&gazeAxis(90)==.65f);
 assert(profile("/interaction_profiles/valve/frame_controller_valve")==FramePad);
 assert(strstr(prompt(FramePad,2),"D-pad down")&&strstr(prompt(IndexAB,2),"left A")&&strstr(prompt(VivePad,0),"right pad"));
 Facing f;f.begin(350);float sum=0;for(int i=0;i<120;i++)sum+=f.step(1.f/90);assert(fabsf(sum+10)<.001f&&!f.active);
 f.begin(180);sum=0;for(int i=0;i<300;i++){float d=f.step(1.f/90);assert(fabsf(d)<=120.f/90+.001f);sum+=d;}assert(fabsf(sum-180)<.001f);
 f.begin(INFINITY);assert(!f.active);
 assert(!nativeBody(Cutscene)&&nativeBody(Bamboo)&&nativeBody(Haiku)&&nativeBody(Clash));
 puts("PASS scripted activity lifetimes, pair identity, both clash participants, death/owner/reset, shortest entry tween");}
