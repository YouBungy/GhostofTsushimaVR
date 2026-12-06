#include "host_afw_context.hpp"
#include <cstdio>
#include <thread>
using namespace cheeky::foveated_dlss;
int main() {
    int bad=0; auto check=[&](bool v,const char *s){if(!v){printf("FAIL %s\n",s);bad++;}};
    CheekyHostAfwV1 v; v.eye=1;v.width=2816;v.height=2816;v.frame=20;v.epoch=4;
    int cmd,handle,params;v.command=&cmd;v.handle=&handle;v.parameters=&params;
    for(auto &m:v.projection){m[0]=m[5]=1;m[11]=-1;m[14]=.1f;}
    v.projection[0][8]=.15f;v.projection[1][8]=-.15f;
    const auto token=begin_host_afw(&v,7,1000);check(token!=0,"valid context");
    check(begin_host_afw(&v,7,1000)==0,"nested begin rejected");
    { HostAfwEvaluationScope scope(&cmd,&handle,&params,1001);
      check(host_afw.evaluating && host_afw.input.eye==1,"exact call source eye");
      {HostAfwEvaluationScope other(&cmd,&cmd,&params,1001); check(!host_afw.evaluating,"other feature cannot inherit metadata");}
      check(host_afw.evaluating,"outer scope restored");
    }
    check(!host_afw.evaluating,"scope exit clears use");
    {HostAfwEvaluationScope stale(&cmd,&handle,&params,1251);check(!host_afw.evaluating,"stale context");}
    bool otherThread=false;std::thread thread([&]{HostAfwEvaluationScope other(&cmd,&handle,&params,1001);otherThread=host_afw.evaluating;});thread.join();
    check(!otherThread,"context stays on caller thread");
    host_afw_attachment=8;{HostAfwEvaluationScope detached(&cmd,&handle,&params,1001);check(!host_afw.evaluating,"detached owner");}
    end_host_afw(token+1);check(host_afw.token==token,"wrong end token");end_host_afw(token);check(!host_afw.token,"end clears pointers");
    v.version=2;check(!begin_host_afw(&v,7,1001),"unknown ABI");v.version=1;
    v.projection[1][0]=0;check(!begin_host_afw(&v,7,1001),"bad matrix");v.projection[1][0]=1;
    v.eye=2;check(!begin_host_afw(&v,7,1001),"bad eye");v.eye=0;
    v.width=0;check(!begin_host_afw(&v,7,1001),"missing output dimensions");
    // afw2: native stereo (the host draws both eyes) - eye and projection accepted, AFW coverage not asked for; unknown flag bits refused
    v.width=2816;v.eye=1;v.flags=CHEEKY_HOST_AFW_NATIVE_STEREO;
    const auto native=begin_host_afw(&v,7,2000);check(native!=0,"native stereo context");
    { HostAfwEvaluationScope scope(&cmd,&handle,&params,2001);
      check(host_afw.evaluating && !host_afw_warping(),"native stereo: evaluating, not warping");
      float u=0,vv=0; check(host_afw.projection.valid && projection_forward_center(host_afw.projection.projections[1],u,vv) && u>.5f && u<.6f && vv>.49f && vv<.51f,"native stereo: the right eye's forward centre from its projection"); }
    end_host_afw(native);
    v.flags=0;const auto warp=begin_host_afw(&v,7,2002);{HostAfwEvaluationScope scope(&cmd,&handle,&params,2003);check(host_afw_warping(),"AFW context warps");}end_host_afw(warp);
    v.flags=2;check(!begin_host_afw(&v,7,2004),"pack flag without native eye refused");
    v.flags=4;check(!begin_host_afw(&v,7,2004),"unknown flag refused");
    v.flags=3;
    for(int hz:{30,36,45,60,72,75,80,90,100,120,144,165})for(unsigned i=0;i<120;i++){
        const uint64_t now=2100+((uint64_t)i*1000+hz/2)/hz;
        v.eye=i%2;
        auto packed=begin_host_afw(&v,7,now);
        { HostAfwEvaluationScope scope(&cmd,&handle,&params,now+1);
          check(packed && host_afw.evaluating && host_afw.input.eye==i%2 && !host_afw_warping(),"packed eye scoped without AFW"); }
        end_host_afw(packed);
    }
    printf("Cheeky evaluation-bound AFW context: %d failures\n",bad);return bad?1:0;
}
