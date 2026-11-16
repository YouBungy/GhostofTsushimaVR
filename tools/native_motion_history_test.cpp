#include "../mod/src/native_motion_history.h"
#include <cstdio>
int main(){
 native_motion_history::Stamp s;float a[48]{},b[12]{};int fail=0;
 auto check=[&](bool ok,const char *name){if(!ok){std::printf("FAIL: %s\n",name);++fail;}};
 for(unsigned frame=1;frame<100;++frame)for(int eye=0;eye<2;++eye){
  a[0]=(float)frame;a[3]=(float)eye;b[11]=frame*.01f;
  s.clear();check(!s.matches(12,frame,eye,a,b),"no producer");
  s.record(12,frame,eye,a,b);check(s.matches(12,frame,eye,a,b),"same native producer");
  check(!s.matches(12,frame,1-eye,a,b),"other eye");check(!s.matches(12,frame+1,eye,a,b),"stale render");
  check(!s.matches(13,frame,eye,a,b),"recreated resource");
  a[47]=1;check(!s.matches(12,frame,eye,a,b),"changed reprojection");a[47]=0;
  b[10]=1;check(!s.matches(12,frame,eye,a,b),"changed previous camera");b[10]=0;
  s.clear();check(!s.matches(12,frame,eye,a,b),"failed or skipped producer invalidates");
 }
 s.record(0,1,0,a,b);check(!s.matches(0,1,0,a,b),"null resource");
 std::printf("Native motion producer ownership: %s\n",fail?"FAIL":"PASS");return fail?1:0;
}
