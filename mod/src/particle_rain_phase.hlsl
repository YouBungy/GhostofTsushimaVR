cbuffer ParticleView : register(b0) {
    float4 nativeView[10];
    float4 pixelSize;
};
cbuffer DrawRoot : register(b14) { uint table; uint perDraw; };
ByteAddressBuffer bindings : register(t1, space1);
struct ParticleType { uint word[29]; };
struct Vertex {
    float4 uv : TEXCOORD0;
    float4 color : TEXCOORD1;
    float4 materialValues : TEXCOORD2;
    nointerpolation int3 material : TEXCOORD3;
    float4 relative : TEXCOORD4;
    float3 lighting : TEXCOORD10;
    float4 clip : SV_Position;
};
// The game's material table and texture indices are allocated anew each run.
// These authored fields and the atlas size together identify the near-rain sheet.
bool nearRain(int type) {
    StructuredBuffer<ParticleType> types=ResourceDescriptorHeap[bindings.Load(table+128)];
    ParticleType m=types[type];
    if(m.word[10]!=1 || m.word[11]!=0 || m.word[14]!=0 || m.word[15]!=1 ||
       m.word[16]!=4 || m.word[17]!=4 || m.word[18]!=asuint(.25) || m.word[19]!=asuint(.25) ||
       m.word[24]!=1 || m.word[25]!=asuint(.15) || m.word[26]!=asuint(2.0)) return false;
    Texture2D<float4> tex=ResourceDescriptorHeap[NonUniformResourceIndex(m.word[12])];
    uint w,h;tex.GetDimensions(w,h);
    return w==128 && h==512;
}
// Use the shared render origin to choose a sample phase. Each eye retains its
// projection, stereo disparity, native depth, illumination and texture lookup.
float2 phase(float4 clip, float2 skew, float2 scale) {
    float4 local=clip-nativeView[3];
    if(clip.w<=.001 || local.w<=.001) return 0;
    float2 shift=((local.xy/local.w-skew)-clip.xy/clip.w)*scale;
    return frac(shift+.5)-.5;
}
[maxvertexcount(3)]
void main(triangle Vertex v[3], inout TriangleStream<Vertex> output) {
    float2 offset[3]={(float2)0,(float2)0,(float2)0};
    if(all(pixelSize.xy>0) && all(pixelSize.xy<.01) && v[0].material.y==-1 && nearRain(v[0].material.x)) {
        float2 scale=float2(.5,-.5)/pixelSize.xy;
        float2 a=v[1].uv.xy-v[0].uv.xy, b=v[2].uv.xy-v[0].uv.xy;
        float determinant=a.x*b.y-a.y*b.x;
        if(abs(determinant)>1e-7 && min(v[0].clip.w,min(v[1].clip.w,v[2].clip.w))>.001) {
            // The native ribbon spans one unit in U. Recover its screen width
            // from the tessellated triangle. Broad nearby streaks remain native.
            float4 du=((v[1].clip-v[0].clip)*b.y-(v[2].clip-v[0].clip)*a.y)/determinant;
            float3 f=float3(nativeView[0].w,nativeView[1].w,nativeView[2].w);
            float2 skew=float2(dot(f,float3(nativeView[0].x,nativeView[1].x,nativeView[2].x)),
                               dot(f,float3(nativeView[0].y,nativeView[1].y,nativeView[2].y)))/max(dot(f,f),1e-8);
            [unroll] for(uint i=0;i<3;++i) {
                float4 p=v[i].clip;
                float width=length((du.xy-du.w*p.xy/p.w)*scale/p.w);
                float weight=1-smoothstep(1.5,3.5,width);
                offset[i]=phase(p,skew,scale)*weight*float2(2,-2)*pixelSize.xy;
            }
        }
    }
    [unroll] for(uint k=0;k<3;++k) {
        Vertex outVertex=v[k];
        outVertex.clip.xy+=offset[k]*outVertex.clip.w;
        output.Append(outVertex);
    }
}