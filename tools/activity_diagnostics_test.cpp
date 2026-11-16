#include "../mod/src/activity_diagnostics.h"
#include <cassert>
#include <cstring>
#include <cstdio>
int main(){
 using namespace activity_diagnostics;Keys k;
 const char* names[]={"cutscene:owner-mark","clash:owner-mark","bamboo:owner-mark","haiku:owner-mark","hot_spring:owner-mark","climb:owner-mark"};
 for(unsigned i=1;i<=6;i++){
  assert(!std::strcmp(label(i),names[i-1]));
  assert(k.poll(1u<<(i-1),true,false)==i);
  assert(k.poll(1u<<(i-1),true,false)==0);k.poll(0,true,false);
 }
 assert(!label(0)&&!label(9));
 assert(!std::strcmp(label(7),"assassination:available:owner-mark"));
 assert(!std::strcmp(label(8),"assassination:unavailable:owner-mark"));
 assert(k.poll(64,true,false)==7);
 assert(!k.poll(64,true,true,true)); // Holding 7 while adding Ctrl is not a new observation.
 k.poll(0,true,false);assert(k.poll(64,true,true,true)==8);
 assert(!k.poll(64,true,true,true));k.poll(0,true,false);
 assert(!k.poll(64,false,true,true));assert(!k.poll(64,true,true,true));k.poll(0,true,false);
 assert(!k.poll(64,true,true,false));k.poll(0,true,false); // Alt/Shift/legacy chords.
 assert(!k.poll(1,true,true,true));k.poll(0,true,false); // Ctrl does not relabel other activities.
 assert(!k.poll(1,false,false));assert(!k.poll(1,true,false));k.poll(0,true,false);
 assert(!k.poll(2,true,true));assert(!k.poll(2,true,false));k.poll(0,true,false);
 assert(k.poll(2,true,false)==2);
 puts("Activity diagnostic labels, edge ownership, focus and modifier isolation: PASS");
}
