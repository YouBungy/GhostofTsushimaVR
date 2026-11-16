// CPU-only diagnostics. No frame readback or file I/O on the normal present path.
namespace afw_trace {
struct Record {u64 present=0,submitted=0,completed=0;LONG generation=0,epoch=0;int eye=0,model=-1;afw::WarpTrace warp;Shown source[2];};
static Record records[256],frozen[256],previous[2];static bool havePrevious[2]{};
static u64 head=0;static unsigned pending=0,frozenCount=0;
static void note(const Shown* pick,int freshEye,LONG epoch,u64 submitted){
 for(int e=0;e<2;e++){const auto& w=afw::trace[e];if(!w.called)continue;
  Record r;r.present=pres::presFrame;r.submitted=submitted;r.completed=ownFence?ownFence->GetCompletedValue():0;r.generation=texGen;r.epoch=epoch;r.eye=e;r.model=freshEye>=0&&e!=freshEye?r3m::lastReason:-1;r.warp=w;
  const afw::Src* src[2]={&w.a,&w.b};for(int s=0;s<2;s++)for(int p=0;p<2;p++)if(pick[p].valid&&(int)pick[p].tex==src[s]->tex&&pick[p].fence==src[s]->fence)r.source[s]=pick[p];
  bool transition=false;if(havePrevious[e] && previous[e].epoch==epoch){const auto& old=previous[e];
   transition=r.model!=old.model || r.warp.actual!=old.warp.actual || r.warp.success!=old.warp.success;
   double deg,mm;pres::delta(r.warp.dst,old.warp.dst,deg,mm);transition=transition||deg>15||mm>250;
  }
  records[head++&255u]=r;previous[e]=r;havePrevious[e]=true;
  if(!pending && !frozenCount && transition){pending=17;logf("AFW trace: model/resolve/camera transition at present %llu; retaining input records around it",(unsigned long long)r.present);}
  if(pending && !--pending){frozenCount=(unsigned)(head<256?head:256);for(unsigned i=0;i<frozenCount;i++)frozen[i]=records[(head-frozenCount+i)&255u];}
 }
}
static void camera(FILE* f,const char* label,const GvPose& p,const float* fov){
 fprintf(f,"  %s q %.9g %.9g %.9g %.9g p %.9g %.9g %.9g fov %.9g %.9g %.9g %.9g\n",label,p.q[0],p.q[1],p.q[2],p.q[3],p.p[0],p.p[1],p.p[2],fov[0],fov[1],fov[2],fov[3]);
}
static void write(FILE* f,const Record& r){
 fprintf(f,"present %llu eye %d gen %ld epoch %ld model %d requested %d actual %d cache %d success %d submit %llu completed %llu\n",(unsigned long long)r.present,r.eye,r.generation,r.epoch,r.model,r.warp.requested,r.warp.actual,r.warp.reused,r.warp.success,(unsigned long long)r.submitted,(unsigned long long)r.completed);
 const afw::Src* s[2]={&r.warp.a,&r.warp.b};for(int i=0;i<2;i++){const auto& p=r.source[i];
  fprintf(f," source %c texture %d fence %llu imgFrame %u depthFrame %u epoch %u rebaseFrame %u mask %d hero %d near %.9g depthSize %u %u\n",'A'+i,s[i]->tex,(unsigned long long)s[i]->fence,p.imgFrame,p.dFrame,p.epoch,p.rebFrame,s[i]->cam.moveBit,s[i]->cam.heroBit,s[i]->cam.nearM,s[i]->cam.dW,s[i]->cam.dH);
  camera(f,"shader",s[i]->cam.pose,s[i]->cam.fov);camera(f,"image",p.imgPose,p.imgFov);camera(f,"raw",p.raw,p.imgFov);
 }
 camera(f,"destination",r.warp.dst,r.warp.dfov);
}
static void dump(int id){wchar_t path[MAX_PATH];swprintf(path,MAX_PATH,L"%ls\\afw_inputs_%d.txt",g_dir,id);FILE* f=_wfopen(path,L"w");if(!f)return;
 fprintf(f,"# %s\n# Actual shader inputs; completion is sampled after queue submission, not an assertion of visual correctness.\n",HOST_VERSION);
 fprintf(f,"# retained transition window (%u records)\n",frozenCount);for(unsigned i=0;i<frozenCount;i++)write(f,frozen[i]);
 fprintf(f,"# latest window\n");u64 start=head>256?head-256:0;for(u64 i=start;i<head;i++)write(f,records[i&255u]);fclose(f);frozenCount=pending=0;
}
}
