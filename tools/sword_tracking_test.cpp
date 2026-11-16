#include "../mod/src/sword.h"
#include <cassert>
#include <cstdio>
int main() {
 for (int state=0;state<4;++state) for(int home=0;home<2;++home) {
  sword::Sys s; sword::Cfg c; sword::In i{}; sword::Out o{};
  c.releaseHome=c.autoHome=home;s.state=state;s.s=state?35:0;s.onHilt=true;
  i.dt=.011f;i.unitsPerCm=1;i.axis[2]=1;i.bladeOk=true;i.dir[2]=1;
  const float before=s.s;
  s.pauseGeometry();assert(s.state==state&&s.s==before&&s.onHilt&&s.trackingPaused);
  for(int n=0;n<200;++n){s.step(i,c,o);assert(s.state==state&&s.s==before&&s.onHilt&&!o.event&&!o.rumble);}
  i.valid[1]=true;i.hand[1][2]=-100;i.grip[1]=1;
  s.step(i,c,o);assert(s.state==state&&s.s==before&&!o.event);
  if(state==sword::S_DRAWN){i.grip[1]=0;s.step(i,c,o);assert(s.state==(home?sword::S_SHEATHED:sword::S_DRAWN));}
 }
 puts("sword tracking: dropout freezes ownership, recovery rebases, real release works PASS");
 for(int state=0;state<4;++state) {
  sword::Sys s;sword::Cfg c;sword::In i{};sword::Out o{};
  s.state=state;s.onHilt=true;s.s=42;s.resetForScene();
  i.dt=.011f;i.unitsPerCm=1;i.axis[2]=1;i.valid[0]=i.valid[1]=true;
  i.grip[0]=i.grip[1]=1;i.hand[1][2]=sword::Sys::rightT(c);
  for(int n=0;n<180;++n){s.step(i,c,o);assert(s.state==sword::S_SHEATHED&&!s.onHilt&&!o.event&&!o.rumble);}
  // A lost controller reporting zero must not rearm the held grip.
  i.valid[1]=false;i.grip[1]=0;s.step(i,c,o);assert(s.requireGripRelease);
  i.valid[1]=true;i.grip[1]=1;s.step(i,c,o);assert(!s.onHilt);
  i.grip[1]=0;s.step(i,c,o);assert(!s.requireGripRelease&&!s.onHilt);
  i.grip[1]=1;s.step(i,c,o);assert(s.onHilt);
  i.hand[1][2]+=c.drawCm+10;s.step(i,c,o);assert(s.state==sword::S_DRAWN);
 }
 puts("sword scene reset: all states stowed, held grip blocked, tracking loss ignored, fresh physical draw works PASS");
}
