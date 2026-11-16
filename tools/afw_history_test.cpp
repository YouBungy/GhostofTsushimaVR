#include "../mod/src/afw_history.h"
#include "../mod/src/afw_source_view.h"
#include <cstdio>
struct R{bool valid=true;unsigned epoch=7;unsigned long long fence=0;int pose=0,imgPose=0;float fov[4]{},imgFov[4]{};unsigned frame=0,imgFrame=0,flags=0,imgFlags=0;};
int main(){int errors=0;auto check=[&](const char* name,bool ok){printf("%s: %s\n",name,ok?"PASS":"FAIL");errors+=!ok;};
 R held;held.fence=40;held.epoch=6;R incoming;incoming.fence=30;
 check("new epoch beats late old completion",afw_history::prefer(incoming,held,7));
 held=incoming;incoming.epoch=6;incoming.fence=50;
 check("old late completion cannot evict current history",!afw_history::prefer(incoming,held,7));
 incoming=held;incoming.fence=31;check("current epoch advances normally",afw_history::prefer(incoming,held,7));
 incoming.fence=held.fence;incoming.imgPose=9;check("equal fence metadata refresh accepted",afw_history::prefer(incoming,held,7));
 incoming.valid=false;check("incomplete image never wins",!afw_history::prefer(incoming,held,7));
 check("recenter rejects retained geometry",!afw_history::current(held,8));
 held.pose=900;held.imgPose=12;held.frame=900;held.imgFrame=20;held.flags=900;held.imgFlags=3;held.fov[0]=8;held.imgFov[0]=-.7f;
 afw_source_view::restoreNative(held);
 check("fallback restores texture camera and identity",held.pose==12&&held.frame==20&&held.flags==3&&held.fov[0]==-.7f);
 incoming=held;incoming.epoch=8;incoming.fence=32;check("one new eye does not make two current eyes",afw_history::current(incoming,8)&&!afw_history::current(held,8));
 held=incoming;check("both eyes resume after new history",afw_history::current(incoming,8)&&afw_history::current(held,8));return errors?1:0;
}
