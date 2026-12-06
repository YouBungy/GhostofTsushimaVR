// Isolated loader/startup test. No game, simulator, window, or XR session.
#include <windows.h>
#include <d3d12.h>
#include <cstdio>
#include <string>
#include <cstring>
#include <fstream>
#include "runtime_host_api.hpp"
#include "../mod/src/cheeky_afw_api.h"
#include "mock_ngx_parameters.hpp"
#include "../mod/src/cheeky_runtime_adapter.h"
static_assert(sizeof(CheekyRuntimeStart)==sizeof(cheeky_runtime::Start),"Upstream ABI agreement");
using namespace cheeky::foveated_dlss;
int wmain(int argc,wchar_t**argv){
 if(argc<2)return 2;
 HMODULE fake=argc>3?LoadLibraryExW(argv[3],nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32):nullptr;
 if(argc>3 && !fake)return 11;
 auto dll=LoadLibraryExW(argv[1],nullptr,LOAD_LIBRARY_SEARCH_DLL_LOAD_DIR|LOAD_LIBRARY_SEARCH_SYSTEM32);
 if(!dll){printf("Runtime load failed Windows error %lu\n",GetLastError());return 3;}
 const char*names[]={"CheekyRuntime_Start","CheekyRuntime_Tick","CheekyRuntime_Command","CheekyRuntime_Snapshot","CheekyRuntime_Detach","CheekyRuntime_BeginHostAfwV1","CheekyRuntime_EndHostAfwV1"};
 for(auto name:names)if(!GetProcAddress(dll,name)){printf("Missing export %s\n",name);return 4;}
 puts("Runtime loader and all 7 required exports PASS");
 if(argc<3)return 0;
 cheeky_runtime::Adapter adapter;
 if(!adapter.start(dll,argv[2])){puts("Runtime startup FAIL");return 6;}
 char snapshot[32768]{};
 if(!adapter.state(snapshot,sizeof snapshot) || !strstr(snapshot,"\"ready\":false")){printf("Runtime should wait for actual graphics: %.480s\n",snapshot);return 21;}
 adapter.frame(nullptr,nullptr);
 ID3D12Device*dev=nullptr;ID3D12CommandQueue*queue=nullptr;
 if(FAILED(D3D12CreateDevice(nullptr,D3D_FEATURE_LEVEL_11_0,IID_PPV_ARGS(&dev))))return 5;
 D3D12_COMMAND_QUEUE_DESC desc{};desc.Type=D3D12_COMMAND_LIST_TYPE_DIRECT;
 if(FAILED(dev->CreateCommandQueue(&desc,IID_PPV_ARGS(&queue))))return 5;
 auto get=(CheekyRuntimeSnapshotFn)(void*)GetProcAddress(dll,names[3]);
 adapter.frame(dev,queue);
 if(!get(snapshot,sizeof snapshot) || !strstr(snapshot,"\"ready\":true"))return 7;
 adapter.frame(nullptr,nullptr);if(!get(snapshot,sizeof snapshot) || !strstr(snapshot,"\"ready\":false"))return 22;
 adapter.frame(dev,queue);if(!get(snapshot,sizeof snapshot) || !strstr(snapshot,"\"ready\":true"))return 23;
 if(FILE*f=_wfopen((std::wstring(argv[2])+L"/snapshot.json").c_str(),L"wb")){fwrite(snapshot,1,strlen(snapshot),f);fclose(f);}else return 8;
 auto begin=(CheekyBeginHostAfwV1)(void*)GetProcAddress(dll,names[5]);auto end=(CheekyEndHostAfwV1)(void*)GetProcAddress(dll,names[6]);
 CheekyHostAfwV1 scope;scope.eye=0;scope.width=scope.height=2816;scope.frame=17;scope.epoch=1;scope.command=&scope;scope.handle=&adapter;scope.parameters=snapshot;
 for(auto&p:scope.projection){p[0]=p[5]=1;p[10]=-1;p[11]=-1;p[14]=-.05f;}
 auto token=begin(&scope);if(!token){puts("Live runtime AFW begin FAIL");return 9;}end(token);
 if(fake){
  bool hooked=false;for(int i=0;i<400;i++){
   std::ifstream log(std::wstring(argv[2])+L"/CheekyFoveatedDLSS-Standalone.log");
   std::string text((std::istreambuf_iterator<char>(log)),{});
   if(text.find("Direct detour installed export=NVSDK_NGX_D3D12_ReleaseFeature")!=std::string::npos){hooked=true;break;}Sleep(25);
  }
  if(!hooked){puts("NGX fixture interception timeout");return 12;}
  ID3D12CommandAllocator* allocator=nullptr;ID3D12GraphicsCommandList* cmd=nullptr;
  if(FAILED(dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT,IID_PPV_ARGS(&allocator)))||FAILED(dev->CreateCommandList(0,D3D12_COMMAND_LIST_TYPE_DIRECT,allocator,nullptr,IID_PPV_ARGS(&cmd))))return 13;
  using Create=NgxResult(*)(ID3D12GraphicsCommandList*,unsigned,NgxParameters*,NgxHandle**);
  using Eval=NgxResult(*)(ID3D12GraphicsCommandList*,const NgxHandle*,const NgxParameters*,NgxProgressCallback);
  using Release=NgxResult(*)(NgxHandle*);
  auto create=(Create)(void*)GetProcAddress(fake,"NVSDK_NGX_D3D12_CreateFeature");auto eval=(Eval)(void*)GetProcAddress(fake,"NVSDK_NGX_D3D12_EvaluateFeature");auto release=(Release)(void*)GetProcAddress(fake,"NVSDK_NGX_D3D12_ReleaseFeature");
  MockNgxParameters params;params.Set("Width",128U);params.Set("Height",128U);params.Set("OutWidth",256U);params.Set("OutHeight",256U);NgxHandle*handle=nullptr;
  if(!ngx_succeeded(create(cmd,1,&params,&handle)))return 14;
  scope.command=cmd;scope.handle=handle;scope.parameters=&params;scope.width=scope.height=256;
  token=begin(&scope);if(!token)return 15;
  const auto result=eval(cmd,handle,&params,nullptr);end(token);
  if(!ngx_succeeded(result)||!get(snapshot,sizeof snapshot))return 16;
  const char*key=strstr(snapshot,"\"host_afw_matched_evaluations\":");
  if(!key||strtoull(strchr(key,':')+1,nullptr,10)==0){puts("Intercepted NGX evaluation failed AFW identity match");return 17;}
  const auto matches=strtoull(strchr(key,':')+1,nullptr,10);
  scope.parameters=&scope;token=begin(&scope);if(!token)return 18;
  const auto mismatchResult=eval(cmd,handle,&params,nullptr);end(token);
  if(!ngx_succeeded(mismatchResult)||!get(snapshot,sizeof snapshot))return 19;
  key=strstr(snapshot,"\"host_afw_matched_evaluations\":");
  if(!key||strtoull(strchr(key,':')+1,nullptr,10)!=matches)return 20;
  puts("Actual intercepted NGX fixture evaluation matched AFW context PASS (no NVIDIA rendering)");
  puts("Mismatched intercepted NGX parameters rejected by AFW context PASS");
  release(handle);cmd->Close();cmd->Release();allocator->Release();
 }
 adapter.stop();if(begin(&scope)){puts("Detached context incorrectly accepted");return 10;}
 puts("D3D12 runtime deferred startup, real device/queue, pause/resume, settings snapshot, AFW begin/end and detach rejection PASS");
 return 0;
}
