#define NOMINMAX
#include <windows.h>
#include <d3d11.h>
#include <d3dcompiler.h>
#include <wrl/client.h>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
using u32=uint32_t;using u64=uint64_t;
#define GOTVR_MVFIX_MATH_ONLY
#define GOTVR_MVFIX_SHADER_SOURCE
#include "../mod/src/mvfix.h"
#include "aer_character_motion_fixture.h"
using Microsoft::WRL::ComPtr;
static void check(HRESULT hr){if(FAILED(hr)){std::fprintf(stderr,"Direct3D error %08lx\n",(unsigned long)hr);std::exit(2);}}
int main(){
    ComPtr<ID3DBlob> code,errors;
    HRESULT hr=D3DCompile(mvfix::kCs,sizeof(mvfix::kCs)-1,"live AER motion shader",nullptr,nullptr,"main","cs_5_0",D3DCOMPILE_OPTIMIZATION_LEVEL3,0,&code,&errors);
    if(FAILED(hr)&&errors)std::fprintf(stderr,"%s",(const char*)errors->GetBufferPointer());check(hr);
    ComPtr<ID3D11Device> device;ComPtr<ID3D11DeviceContext> ctx;D3D_FEATURE_LEVEL level;
    check(D3D11CreateDevice(nullptr,D3D_DRIVER_TYPE_WARP,nullptr,0,nullptr,0,D3D11_SDK_VERSION,&device,&level,&ctx));
    ComPtr<ID3D11ComputeShader> shader;check(device->CreateComputeShader(code->GetBufferPointer(),code->GetBufferSize(),nullptr,&shader));
    ctx->CSSetShader(shader.Get(),nullptr,0);
    constexpr int w=128,h=64;
    auto texture=[&](int n,UINT binds,const float* pixels,bool readback=false){
        D3D11_TEXTURE2D_DESC desc{};desc.Width=w;desc.Height=h;desc.MipLevels=desc.ArraySize=desc.SampleDesc.Count=1;
        desc.Format=n==2?DXGI_FORMAT_R32G32_FLOAT:DXGI_FORMAT_R32_FLOAT;
        desc.BindFlags=binds;desc.Usage=readback?D3D11_USAGE_STAGING:D3D11_USAGE_DEFAULT;desc.CPUAccessFlags=readback?D3D11_CPU_ACCESS_READ:0;
        D3D11_SUBRESOURCE_DATA data{pixels,UINT(w*n*sizeof(float)),0};
        ComPtr<ID3D11Texture2D> t;check(device->CreateTexture2D(&desc,pixels?&data:nullptr,&t));return t;
    };
    auto cbo=[&](const float* f,UINT len){
        D3D11_BUFFER_DESC d{};d.ByteWidth=len;d.BindFlags=D3D11_BIND_CONSTANT_BUFFER;d.Usage=D3D11_USAGE_DEFAULT;
        D3D11_SUBRESOURCE_DATA i{f,0,0};ComPtr<ID3D11Buffer>b;check(device->CreateBuffer(&d,&i,&b));return b;
    };
    std::array<float,w*h*2> motion{},previous{};std::array<float,w*h> depth{},priorDepth{};depth.fill(.5f);
    auto out=texture(2,D3D11_BIND_UNORDERED_ACCESS,nullptr),read=texture(2,0,nullptr,true);
    ComPtr<ID3D11UnorderedAccessView> uav;check(device->CreateUnorderedAccessView(out.Get(),nullptr,&uav));
    bool ok=true;
    constexpr float shifts[8]={-.42f,-.28f,-.13f,.08f,.21f,.34f,.44f,-.36f};
    unsigned interiorSamples=0;
    float maxInteriorError=0,maxNearestError=0;
    actor_fixture::Result portraits[2];
    unsigned planeRows[2]{},planeWrong[2]{};float planeMax[2]{};
    unsigned parityRows=0,parityWrong=0;
    unsigned curvedRows[2]{},curvedWrong[2]{};float curvedPeak[2]{};
    for(int variant=0;variant<106;++variant){
        const bool curved=variant>=42;
        const actor_fixture::CurvedSubject sphere(w,h,curved?variant-42:0);
        const bool parity=variant>=36&&variant<42;
        const int parityMode=(variant-36)%3;
        const bool feed=variant<39;
        const bool slope=variant>=28&&variant<36;
        const actor_fixture::Plane plane(w,h,variant-28);
        const bool portrait=variant>=12&&variant<28;
        const int shot=portrait?(variant-12)/8:0;
        const actor_fixture::Image image(w,h,(variant-12)&7,shot!=0);
        const bool surface=variant>=4&&variant<12;
        const float dx=surface?shifts[variant-4]:variant==0?.65f:.25f;
        const float dy=surface?shifts[(variant-4+3)&7]:0.f;
        for(int i=0;i<w*h;i++){
            const int x=i%w,y=i/w;
            previous[i*2]=surface?.07f+x*.0015f+y*.002f:variant==1?x*.001f:x==40?.07f:.3f;
            previous[i*2+1]=surface?-.02f+x*.0003f-y*.0013f:0.f;
            priorDepth[i]=surface||variant==1?.5f:variant==0&&x==40?.5f:.05f;
            motion[i*2]=.27f;
            if(portrait){
                const int left=image.which(x+.5f,y+.5f,false),right=image.which(x+.5f,y+.5f,true);
                priorDepth[i]=.1f/image.z(left);depth[i]=.1f/image.z(right);
                previous[i*2]=actor_fixture::feature[left].vx/w;previous[i*2+1]=actor_fixture::feature[left].vy/h;
            }else if(slope){
                const float u=(x+.5f)/w,v=(y+.5f)/h;
                priorDepth[i]=plane.depth(u,v,false);depth[i]=plane.depth(u,v,true);
                previous[i*2]=plane.vectorX(u,v)/w;previous[i*2+1]=plane.vectorY(u,v)/h;
            }else if(parity){
                depth[i]=priorDepth[i]=.05f;
                motion[i*2]=1.75f/w;motion[i*2+1]=-.5f/h;
                previous[i*2]=.75f/w;previous[i*2+1]=.25f/h;
            }else if(curved){
                const double left=sphere.distance(x,y,false),right=sphere.distance(x,y,true);
                priorDepth[i]=sphere.depth(left);depth[i]=sphere.depth(right);
                previous[i*2]=sphere.vx(left)/w;previous[i*2+1]=sphere.vy(left)/h;
            }
        }
        float k[60]{},r[4*(5+5*14)]{};const int bases[]={0,24,36,48};
        for(int b:bases){k[b]=1;k[b+5]=1;k[b+11]=1;}
        k[12]=w;k[13]=h;k[14]=1.f/w;k[15]=1.f/h;k[19]=1;k[21]=variant==3?1.f:2.f;
        k[39]=dx/w;k[43]=dy/h;
        if(portrait){k[39]=image.offset/w;k[38]=image.baseline/(w*.1f);k[43]=0;}
        if(slope)plane.parameters(k);
        if(curved)sphere.parameters(k);
        if(parity){
            k[18]=1;k[19]=feed?1.f:0.f;k[21]=parityMode==2?3.f:float(parityMode);
            k[22]=.1f;k[23]=10.f;k[39]=k[43]=0;
        }
        auto k0=cbo(k,sizeof k),k1=cbo(r,sizeof r);ID3D11Buffer* buffers[]={k0.Get(),k1.Get()};ctx->CSSetConstantBuffers(0,2,buffers);
        ComPtr<ID3D11Texture2D> sources[]={texture(2,D3D11_BIND_SHADER_RESOURCE,motion.data()),texture(1,D3D11_BIND_SHADER_RESOURCE,depth.data()),texture(2,D3D11_BIND_SHADER_RESOURCE,previous.data()),texture(1,D3D11_BIND_SHADER_RESOURCE,priorDepth.data())};
        ComPtr<ID3D11ShaderResourceView> views[4];ID3D11ShaderResourceView* srv[4]{};
        for(int i=0;i<4;i++){check(device->CreateShaderResourceView(sources[i].Get(),nullptr,&views[i]));srv[i]=views[i].Get();}
        ctx->CSSetShaderResources(0,4,srv);ID3D11UnorderedAccessView* dest=uav.Get();ctx->CSSetUnorderedAccessViews(0,1,&dest,nullptr);ctx->Dispatch(w/8,h/8,1);
        dest=nullptr;ctx->CSSetUnorderedAccessViews(0,1,&dest,nullptr);ctx->CopyResource(read.Get(),out.Get());
        D3D11_MAPPED_SUBRESOURCE mapped{};check(ctx->Map(read.Get(),0,D3D11_MAP_READ,0,&mapped));
        if(curved){
            const int route=sphere.stationary?1:0;
            for(int y=1;y<h-1;++y){
                const float *row=(const float*)((const char*)mapped.pData+y*mapped.RowPitch);
                for(int x=1;x<w-1;++x){
                    const double z=sphere.distance(x,y,true);
                    if(!sphere.binocular(x,y,z))continue;
                    const float e=std::hypot(row[2*x]*w-sphere.vx(z),row[2*x+1]*h-sphere.vy(z));
                    curvedRows[route]++;curvedWrong[route]+= e>(route==1?.000001f:.05f);
                    curvedPeak[route]=std::fmax(curvedPeak[route],e);
                }
            }
        }else if(parity){
            const float vx=feed?(parityMode==0?3.5f:parityMode==1?1.75f:2.5f):1.75f;
            const float vy=feed?(parityMode==0?-1.f:parityMode==1?-.5f:-.25f):-.5f;
            for(int y=2;y<h-2;++y){
                const float *row=(const float*)((const char*)mapped.pData+y*mapped.RowPitch);
                for(int x=3;x<w-3;++x){
                    parityRows++;
                    parityWrong+=std::fabs(row[x*2]*w-vx)+std::fabs(row[x*2+1]*h-vy)>.000001f;
                }
            }
        }else if(slope){
            const int route=variant>=32;
            for(int y=1;y<h-1;y++){
                const float *row=(const float*)((const char*)mapped.pData+y*mapped.RowPitch);
                for(int x=1;x<w-1;x++){
                    float lu,lv;plane.donor((x+.5f)/w,(y+.5f)/h,lu,lv);
                    if(lu<1.f/w||lv<1.f/h||lu>1-1.f/w||lv>1-1.f/h)continue;
                    const float error=std::hypot(row[x*2]*w-plane.vectorX(lu,lv),row[x*2+1]*h-plane.vectorY(lu,lv));
                    planeRows[route]++;planeWrong[route]+=error>.001f;planeMax[route]=std::fmax(planeMax[route],error);
                }
            }
        }else if(portrait){
            for(int y=1;y<h-1;y++){
                const float *row=(const float*)((const char*)mapped.pData+y*mapped.RowPitch);
                for(int x=1;x<w-1;x++)portraits[shot].note(image,x,y,row[x*2]*w,row[x*2+1]*h);
            }
        }else if(surface){
            for(int y=1;y<h-1;y++) {
                const float* row=(const float*)((const char*)mapped.pData+y*mapped.RowPitch);
                for(int x=1;x<w-1;x++) {
                    const float vx=.07f+(x+dx)*.0015f+(y+dy)*.002f;
                    const float vy=-.02f+(x+dx)*.0003f-(y+dy)*.0013f;
                    maxInteriorError=std::fmax(maxInteriorError,std::fmax(std::fabs(row[x*2]-vx),std::fabs(row[x*2+1]-vy)));
                    maxNearestError=std::fmax(maxNearestError,std::fabs(previous[(y*w+x)*2]-vx));
                    interiorSamples++;
                }
            }
        }else{
            const float actual=((const float*)((const char*)mapped.pData+2*mapped.RowPitch))[2*40];
            const float expected=variant==0?.07f:variant==1?.04025f:variant==2?0.f:.27f;
            ok&=std::fabs(actual-expected)<.00001f;
            std::printf("live shader %s motion %.5f expected %.5f\n",variant==0?"right edge":variant==1?"right subpixel":variant==2?"right occlusion":"left passthrough",actual,expected);
        }
        ctx->Unmap(read.Get(),0);
    }
    std::printf("Whole moving surface %u two-axis samples over 8 frames: max error %.8f, nearest %.8f\n",interiorSamples,maxInteriorError,maxNearestError);
    ok&=interiorSamples==8*(w-2)*(h-2) && maxInteriorError<.00001f && maxNearestError>.0005f;
    std::printf("AFW original and summed motion, native left, and measurement-only controls: %u checked, %u wrong\n",parityRows,parityWrong);
    ok&=parityRows>10000&&parityWrong==0;
    for(int i=0;i<2;++i){
        std::printf("Curved binocular cheek, %s, four optical layouts: %u checked, %u wrong, peak %.5f pixels\n",
            i?"stationary":"moving",curvedRows[i],curvedWrong[i],curvedPeak[i]);
        ok&=curvedRows[i]>100000&&curvedWrong[i]==0;
    }
    for(int i=0;i<2;i++){
        std::printf("Tilted plane donor coordinates, %s: %u observed, %u wrong, maximum %.5f px\n",
            i?"canted/near-plane changes":"parallel stereo",planeRows[i],planeWrong[i],planeMax[i]);
        ok&=planeRows[i]>1000&&planeWrong[i]==0;
    }
    ok&=portraits[0].report("Overlapping character / near surface");
    ok&=portraits[1].report("Overlapping character / far surface");
    return ok?0:1;
}

