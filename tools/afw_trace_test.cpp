// Exercise production diagnostic recording without opening a device/runtime.
#define wWinMain unusedHostEntry
#include "../mod/src/host.cpp"
#undef wWinMain
int main(){int errors=0;auto check=[&](const char* n,bool p){printf("%s: %s\n",n,p?"PASS":"FAIL");errors+=!p;};
 Shown pick[2]{};pick[0].valid=true;pick[0].tex=1;pick[0].fence=9;pick[0].imgFrame=23;pick[0].epoch=7;
 afw::trace[0]=afw::WarpTrace{};auto& w=afw::trace[0];w.called=w.success=true;w.actual=w.requested=3;w.dst.q[3]=1;w.a.tex=1;w.a.fence=9;w.a.cam.pose.q[3]=1;w.a.cam.fov[0]=-.7f;
 afw_trace::note(pick,0,7,10);
 check("records actual input camera and native identity",afw_trace::head==1 && afw_trace::records[0].source[0].imgFrame==23 && afw_trace::records[0].warp.a.cam.fov[0]==-.7f);
 for(int i=0;i<300;i++){pres::presFrame++;afw_trace::note(pick,0,7,10);}
 check("stable frames do not trigger transition",!afw_trace::pending&&!afw_trace::frozenCount);
 w.actual=1;afw_trace::note(pick,0,7,11);
 check("fallback transition arms delayed window",afw_trace::pending==16);
 for(int i=0;i<16;i++)afw_trace::note(pick,0,7,11);
 check("retained window fills bounded ring",afw_trace::frozenCount==256&&!afw_trace::pending);
 check("window preserves both sides of transition",afw_trace::frozen[238].warp.actual==3&&afw_trace::frozen[239].warp.actual==1&&afw_trace::frozen[255].warp.actual==1);
 const auto saved=afw_trace::frozen[255].submitted;w.actual=3;for(int i=0;i<300;i++)afw_trace::note(pick,0,8,22);
 check("later activity does not overwrite retained incident",afw_trace::frozen[255].submitted==saved);
 afw_trace::frozenCount=0;w.dst.p[0]=.5f;afw_trace::note(pick,0,8,23);check("large camera step captured",afw_trace::pending==16);
 return errors?1:0;
}
