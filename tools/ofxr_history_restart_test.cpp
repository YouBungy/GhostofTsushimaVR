#include "../mod/src/ofxr_history_restart.h"
#include <cstdio>
#include <cstdlib>
using ofxr_history_restart::State;
static void check(bool ok, const char* what) { if(!ok){std::printf("FAIL: %s\n",what);std::exit(1);} }
static void pair(State& s,unsigned f,bool a,bool b){s.published(0,f,a);s.published(1,f,b);}
int main(){
 State s;
 pair(s,100,true,true);auto p=s.plan(true,100,100);
 check(p.valid&&p.space==0,"first valid pair primes in original space");s.submitted(p,true);
 pair(s,102,false,false);p=s.plan(true,102,102);check(p.valid&&p.space==0,"continuous pair retains space");s.submitted(p,true);
 pair(s,108,true,true);p=s.plan(true,108,108);check(p.valid&&p.space==1,"real missed-history boundary announces early restart");
 s.submitted(p,false);check(s.space==0&&s.presented==102,"failed end cannot commit");
 check(s.plan(true,108,108).space==1,"failed end retries same destination");s.submitted(p,true);
 check(s.plan(true,108,108).space==1,"held reset image cannot repeatedly flip spaces");
 s.published(0,109,true);check(!s.plan(true,109,109).valid&&s.plan(true,109,109).space==1,"missing peer guide retains committed space");
 pair(s,110,false,false);p=s.plan(true,110,110);check(p.space==1,"fresh successor can pair in new space");s.submitted(p,true);
 pair(s,112,false,true);p=s.plan(true,112,112);check(p.space==0,"one-eye reset reprimes whole stereo transaction");s.submitted(p,true);
 s.published(0,114,true);check(!s.plan(true,114,114).valid,"refused right publication cannot restart partial stereo");
 check(!s.plan(true,114,112).valid,"mixed color frames refused");
 pair(s,114,true,true);check(!s.plan(false,114,114).valid,"menus optical AFW stale and no-alias paths disabled");
 p=s.plan(true,114,114);s.submitted(p,true);s.clearInputs();
 check(!s.plan(true,114,114).valid,"mode or epoch reset discards old publications");
 pair(s,2,true,true);p=s.plan(true,2,2);check(p.valid&&p.space==0,"new epoch starts without reusing old image identity");
 s.submitted(p,true);
 s.clearInputs();pair(s,2,true,true);p=s.plan(true,2,2);check(p.space==1,"same numeric frame in a new generation is not a repeated image");s.submitted(p,true);
 unsigned changes=0;
 for(unsigned f=4;f<20004;f+=2){pair(s,f,f%38==0,f%38==0);p=s.plan(true,f,f);changes+=p.space!=s.space;s.submitted(p,true);check(s.plan(true,f,f).space==s.space,"repeat after submit stable");}
 check(changes==20002/38,"only actual reset frames switch across long run");
 State resume;pair(resume,10,true,true);resume.submitted(resume.plan(true,10,10),true);
 pair(resume,14,true,true);resume.submitted(resume.plan(true,14,14),true);check(resume.space==1,"resume fixture starts on alias");
 resume.submitted(resume.plan(false,0,0),false);check(resume.space==1,"failed menu submission cannot change observed space");
 resume.submitted(resume.plan(false,0,0),true);check(resume.space==0,"successful menu uses base space without claiming a new guide");
 check(resume.presented==14,"menu does not invent accepted source image");resume.clearInputs();pair(resume,18,true,true);
 p=resume.plan(true,18,18);check(p.space==1,"return from menu announces reset against the actual last submission");
 resume.submitted(p,true);check(resume.plan(true,18,18).space==1,"returned image repeat remains stable");
 std::puts("PASS: stereo reset/repeat/failure/epoch/long-run history space ownership");
}
