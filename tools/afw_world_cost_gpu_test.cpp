// Compare foreground early-exit GPU output against the supplied previous shader.
// Covers still/moving and tint modes, both axes, 3 camera offsets, 4 pixel phases.
// --size uses analytic seeds for timing only, not a recorded-scene benchmark.
// Headless D3D11: no window, game, OpenXR or VR session.
#include <windows.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <cstdio>
#include <cstdlib>
#include <vector>
#undef far
#define AFW_PIXEL_WORLD_PROBE
#include "afwseed.h"
#include "shader_initializer.inc"
namespace baseline {
#include "shader_baseline.inc"
}
using namespace afwref;
static void check(HRESULT h){if(FAILED(h)){printf("D3D failure %08lx\n",h);exit(2);}}
int main(int argc,char **argv){
 setvbuf(stdout,nullptr,_IONBF,0);
 ID3D11Device *device=nullptr;ID3D11DeviceContext *ctx=nullptr;D3D_FEATURE_LEVEL level;
 check(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_HARDWARE,nullptr,0,nullptr,0,D3D11_SDK_VERSION,&device,&level,&ctx));
 ID3D11VertexShader *vs=nullptr;ID3D11PixelShader *ps=nullptr;
 ID3D11PixelShader *basePS=nullptr;
 {ID3DBlob *code=nullptr;check(D3DCompile(baseline::kSrc,sizeof baseline::kSrc-1,"baseline",nullptr,nullptr,"ps3","ps_5_0",D3DCOMPILE_OPTIMIZATION_LEVEL3,0,&code,nullptr));check(device->CreatePixelShader(code->GetBufferPointer(),code->GetBufferSize(),nullptr,&basePS));code->Release();}
 for(int i=0;i<2;i++){ID3DBlob *code=nullptr,*errors=nullptr;auto hr=D3DCompile(kSrc,sizeof kSrc-1,"parity",nullptr,nullptr,i?"ps3":"vs",i?"ps_5_0":"vs_5_0",D3DCOMPILE_OPTIMIZATION_LEVEL3,0,&code,&errors);if(FAILED(hr)&&errors)printf("%s",(char*)errors->GetBufferPointer());check(hr);
 if(i)check(device->CreatePixelShader(code->GetBufferPointer(),code->GetBufferSize(),nullptr,&ps));else check(device->CreateVertexShader(code->GetBufferPointer(),code->GetBufferSize(),nullptr,&vs));code->Release();if(errors)errors->Release();}
 int failures=0;
 for(int mode=0;mode<8;mode++)for(int axis:{0,1})for(int shift:{-2,0,2})for(int phase=0;phase<4;phase++){
  const int W=argc>1?atoi(argv[1]):64,H=argc>2?atoi(argv[2]):W/2;float constants[128]{};
  for(int c=0;c<3;c++){float *p=constants+20*c;p[3]=.1f;p[4]=p[9]=p[14]=1;p[16]=-1;p[17]=1;p[18]=1;p[19]=-1;}
  constants[axis]=constants[20+axis]=shift*(axis?-4.0f/H:4.0f/W);for(int i=60;i<68;i++)constants[i]=(i%2)?H:W;
  for(int c=0;c<2;c++){float angle=(phase==1?.035f:phase==2?-.035f:phase==3?.07f:0.f);float*p=constants+20*c;p[4]=p[14]=cosf(angle);p[6]=sinf(angle);p[12]=-sinf(angle);}
  constants[123]=(mode&1)?-1.f:0.f;constants[69]=(mode&2)?1.f:0.f;
  std::vector<u32> depth(W*H);std::vector<float> rgb(W*H*3,.1f),rgba(W*H*4,.1f);
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){
    int p=axis?y:x,i=y*W+x;float z=8.f+.01f*x+.015f*y;
    if(mode==1 && p==16+phase)z=3.f;
    if(mode==2 && p>16+phase)z=1e30f;
    if(mode==3 && p>16+phase)z=2.f;
    if(mode==4 && p>16+phase)z=.4f;
    if(mode==5)z=(p%3==0)?8.f:8.f*1.05f+.009f;
    if(mode==6)z=4.f+float((x*727+y*997+phase*113)%101)*.03f;
    if(mode==7)z=1.f+float(p)*.8f;
    depth[i]=asU(z>1e29?0.f:.1f/z)&~63u;
    rgb[3*i]=rgba[4*i]=float((x*13+y*7)%31)/31.f;
  }
  Src src{};src.d={W,H,depth.data()};src.c={W,H,rgb.data()};afwseed::SCfg cfg;cfg.disabled=getenv("AFW_DISABLED")?(uint32_t)strtoul(getenv("AFW_DISABLED"),nullptr,0):0;cfg.grid=3;
  afwseed::SrcCam cam{&src,0,W,H,.1f,false,.6f};afwseed::SStats stats;std::vector<afwseed::Seed> seeds;
  if(argc<=1)afwseed::seedMap(K{constants},cam,W/2,H/2,cfg,seeds,stats,0);
  else {seeds.resize((W/2)*(H/2));for(int y=0;y<H/2;y++)for(int x=0;x<W/2;x++){auto &v=seeds[y*(W/2)+x];v.u=(x+.5f)/(W/2);v.v=(y+.5f)/(H/2);v.z=8.f;v.ok=1;v.fg=0;v.key=.9f;}}
  std::vector<float> packed(seeds.size()*4);for(size_t i=0;i<seeds.size();i++){auto &s=seeds[i];packed[4*i]=s.u;packed[4*i+1]=s.v;packed[4*i+2]=std::isfinite(s.z)?s.z:1e30f;packed[4*i+3]=s.ok?float(1|(s.sheet?2:0)|(s.fg?4:0))+s.key*.999f:0;}
  
  std::vector<IUnknown*> cleanup;
  auto texture=[&](int w,int h,DXGI_FORMAT fmt,const void *data,int stride,UINT bind){D3D11_TEXTURE2D_DESC d{};d.Width=w;d.Height=h;d.MipLevels=d.ArraySize=d.SampleDesc.Count=1;d.Format=fmt;d.BindFlags=bind;D3D11_SUBRESOURCE_DATA init{data,(UINT)(w*stride),0};ID3D11Texture2D *t=nullptr;check(device->CreateTexture2D(&d,data?&init:nullptr,&t));cleanup.push_back(t);return t;};
  auto srv=[&](ID3D11Texture2D *t){ID3D11ShaderResourceView *v=nullptr;check(device->CreateShaderResourceView(t,nullptr,&v));cleanup.push_back(v);return v;};
  auto *color=srv(texture(W,H,DXGI_FORMAT_R32G32B32A32_FLOAT,rgba.data(),16,D3D11_BIND_SHADER_RESOURCE));
  auto heldRgba=rgba;for(size_t i=0;i<heldRgba.size();i+=4){heldRgba[i]*=.3f;heldRgba[i+2]=.8f;}
  auto *heldColor=srv(texture(W,H,DXGI_FORMAT_R32G32B32A32_FLOAT,heldRgba.data(),16,D3D11_BIND_SHADER_RESOURCE));
  auto *dep=srv(texture(W,H,DXGI_FORMAT_R32_FLOAT,depth.data(),4,D3D11_BIND_SHADER_RESOURCE));
  auto *seed=srv(texture(W/2,H/2,DXGI_FORMAT_R32G32B32A32_FLOAT,packed.data(),16,D3D11_BIND_SHADER_RESOURCE));
  ID3D11ShaderResourceView *views[11]={color,dep,heldColor,nullptr,dep,nullptr,nullptr,nullptr,nullptr,seed,seed};
  auto *out=texture(W,H,DXGI_FORMAT_R32G32B32A32_FLOAT,nullptr,16,D3D11_BIND_RENDER_TARGET);
  auto *outDepth=texture(W,H,DXGI_FORMAT_R32_FLOAT,nullptr,4,D3D11_BIND_RENDER_TARGET);
  ID3D11RenderTargetView *rt[2]{};check(device->CreateRenderTargetView(out,nullptr,&rt[0]));check(device->CreateRenderTargetView(outDepth,nullptr,&rt[1]));cleanup.push_back(rt[0]);cleanup.push_back(rt[1]);
  auto buffer=[&](UINT size,UINT bind,const void *data){D3D11_BUFFER_DESC d{};d.ByteWidth=size;d.BindFlags=bind;D3D11_SUBRESOURCE_DATA init{data,0,0};ID3D11Buffer *b=nullptr;check(device->CreateBuffer(&d,data?&init:nullptr,&b));cleanup.push_back(b);return b;};
  const u32 zero[32]{};const u32 which[4]={cfg.disabled,0,0,0};ID3D11Buffer *cb[2]={buffer(sizeof constants,D3D11_BIND_CONSTANT_BUFFER,constants),buffer(16,D3D11_BIND_CONSTANT_BUFFER,which)};
  auto *counters=buffer(sizeof zero,D3D11_BIND_UNORDERED_ACCESS,zero);D3D11_UNORDERED_ACCESS_VIEW_DESC ud{};ud.Format=DXGI_FORMAT_R32_UINT;ud.ViewDimension=D3D11_UAV_DIMENSION_BUFFER;ud.Buffer.NumElements=32;ID3D11UnorderedAccessView *uav=nullptr;check(device->CreateUnorderedAccessView(counters,&ud,&uav));cleanup.push_back(uav);
  D3D11_SAMPLER_DESC sd{};sd.Filter=D3D11_FILTER_MIN_MAG_MIP_LINEAR;sd.AddressU=sd.AddressV=sd.AddressW=D3D11_TEXTURE_ADDRESS_CLAMP;sd.MaxLOD=D3D11_FLOAT32_MAX;ID3D11SamplerState *sampler=nullptr;check(device->CreateSamplerState(&sd,&sampler));cleanup.push_back(sampler);
  D3D11_VIEWPORT vp{0,0,(float)W,(float)H,0,1};ctx->RSSetViewports(1,&vp);ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);ctx->VSSetShader(vs,nullptr,0);ctx->PSSetShader(ps,nullptr,0);ctx->PSSetShaderResources(0,11,views);ctx->PSSetConstantBuffers(0,2,cb);ctx->PSSetSamplers(0,1,&sampler);ctx->OMSetRenderTargetsAndUnorderedAccessViews(2,rt,nullptr,2,1,&uav,nullptr);ctx->Draw(3,0);
  D3D11_TEXTURE2D_DESC rd{};out->GetDesc(&rd);rd.BindFlags=0;rd.Usage=D3D11_USAGE_STAGING;rd.CPUAccessFlags=D3D11_CPU_ACCESS_READ;ID3D11Texture2D *read=nullptr;check(device->CreateTexture2D(&rd,nullptr,&read));cleanup.push_back(read);ctx->CopyResource(read,out);D3D11_MAPPED_SUBRESOURCE map{};check(ctx->Map(read,0,D3D11_MAP_READ,0,&map));
  std::vector<float> actual(W*H*4);
  for(int y=0;y<H;y++)memcpy(actual.data()+y*W*4,(const char*)map.pData+y*map.RowPitch,W*16);
  ctx->Unmap(read,0);
  D3D11_TEXTURE2D_DESC depthReadDesc=rd;depthReadDesc.Format=DXGI_FORMAT_R32_FLOAT;
  ID3D11Texture2D *depthRead=nullptr;check(device->CreateTexture2D(&depthReadDesc,nullptr,&depthRead));cleanup.push_back(depthRead);
  ctx->CopyResource(depthRead,outDepth);check(ctx->Map(depthRead,0,D3D11_MAP_READ,0,&map));
  std::vector<float> actualDepth(W*H);
  for(int y=0;y<H;y++)memcpy(actualDepth.data()+y*W,(const char*)map.pData+y*map.RowPitch,W*sizeof(float));
  ctx->Unmap(depthRead,0);
  ctx->PSSetShader(basePS,nullptr,0);ctx->Draw(3,0);ctx->CopyResource(read,out);
  ctx->CopyResource(depthRead,outDepth);
  check(ctx->Map(read,0,D3D11_MAP_READ,0,&map));int mismatches=0;float maxError=0;
  int filled=0;
  std::vector<bool> filledPixels(W*H);
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){
   const float*base=(const float*)((const char*)map.pData+y*map.RowPitch)+4*x;const float*now=actual.data()+(y*W+x)*4;
   bool black=base[0]==0 && base[1]==0 && base[2]==0;
   bool changed=false;for(int c=0;c<4;c++){float delta=fabsf(base[c]-now[c]);maxError=fmaxf(maxError,delta);changed|=!std::isfinite(delta)||delta>1e-6;}
   bool valid=true;for(int c=0;c<4;c++)valid&=std::isfinite(now[c]);
   if(changed && black && valid && getenv("AFW_ALLOW_BLACK_FILL")){filled++;filledPixels[y*W+x]=true;continue;}
   if(changed)mismatches++;
  }
  if(filled)printf("verified formerly-black pixels filled: %d\n",filled);
  ctx->Unmap(read,0);
  check(ctx->Map(depthRead,0,D3D11_MAP_READ,0,&map));
  int depthMismatches=0;
  for(int y=0;y<H;y++)for(int x=0;x<W;x++){
   const float base=((const float*)((const char*)map.pData+y*map.RowPitch))[x];
   const float now=actualDepth[y*W+x];
   if(!std::isfinite(base) || !std::isfinite(now) || fabsf(base-now)>1e-7f) {
    const bool permittedFill=filledPixels[y*W+x] && base==0.0f && std::isfinite(now);
    if(!permittedFill)depthMismatches++;
   }
  }
  ctx->Unmap(depthRead,0);
  failures+=mismatches!=0 || depthMismatches!=0;
  printf("world cost mode %d axis %d shift %d phase %d: differing pixels %d max %.9f, depth differences %d\n",mode,axis,shift,phase,mismatches,maxError,depthMismatches);
  if(argc>1) {
    for(int pass=0;pass<2;pass++) {
      ID3D11Query *disjoint=nullptr,*start=nullptr,*end=nullptr;D3D11_QUERY_DESC qd{D3D11_QUERY_TIMESTAMP_DISJOINT,0};check(device->CreateQuery(&qd,&disjoint));qd.Query=D3D11_QUERY_TIMESTAMP;check(device->CreateQuery(&qd,&start));check(device->CreateQuery(&qd,&end));
      ctx->PSSetShader(pass?ps:basePS,nullptr,0);for(int i=0;i<4;i++)ctx->Draw(3,0);
      ctx->Begin(disjoint);ctx->End(start);for(int i=0;i<32;i++)ctx->Draw(3,0);ctx->End(end);ctx->End(disjoint);ctx->Flush();
      D3D11_QUERY_DATA_TIMESTAMP_DISJOINT timing{};const auto began=GetTickCount64();HRESULT hr;
      while((hr=ctx->GetData(disjoint,&timing,sizeof timing,0))==S_FALSE){if(GetTickCount64()-began>10000)return 3;Sleep(1);}check(hr);
      UINT64 a=0,b=0;check(ctx->GetData(start,&a,sizeof a,0));check(ctx->GetData(end,&b,sizeof b,0));
      printf("GPU %dx%d %s: %.4f ms/draw, disjoint %d\n",W,H,pass?"prototype":"baseline",timing.Frequency?1000.0*(b-a)/timing.Frequency/32:0,timing.Disjoint);
      disjoint->Release();start->Release();end->Release();
    }
  }
  ctx->ClearState();for(auto *p:cleanup)p->Release();if(argc>1)return failures?1:0;
 }
 ps->Release();vs->Release();ctx->Release();device->Release();return failures?1:0;
}

