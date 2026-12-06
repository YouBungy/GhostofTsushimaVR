cbuffer View : register(b0){
    float4 gripRotation,gripPosition,eyeRotation,eyePosition,frustum;
    float4 options;
    float4 objectRight,objectUp,objectForward; // active part, pressed-part mask, tutorial-geometry sign/config
};
float3 rot(float4 q,float3 p){return p+2*cross(q.xyz,cross(q.xyz,p)+q.w*p);}
struct V {float4 clip:SV_Position;float3 view:TEXCOORD0;nointerpolation uint part:TEXCOORD1;};
V vs(int4 packed:POSITION){
    float3 vertex=options.z>0 ? objectRight.xyz*packed.x+objectUp.xyz*packed.y+objectForward.xyz*packed.z : float3(packed.xyz)*.003;
    float3 world=rot(gripRotation,vertex)+gripPosition.xyz;
    float3 relative=rot(float4(-eyeRotation.xyz,eyeRotation.w),world-eyePosition.xyz);
    float d=-relative.z;
    V v;v.view=relative;v.part=packed.w;
    v.clip=float4((2*relative.x-(frustum.y+frustum.x)*d)/(frustum.y-frustum.x),
        (2*relative.y-(frustum.z+frustum.w)*d)/(frustum.z-frustum.w),
        d-.025,d);
    return v;
}
Texture2D cardTexture:register(t0);
SamplerState cardSampler:register(s0);
struct CardVertex { float4 clip:SV_Position;float2 uv:TEXCOORD0; };
CardVertex vsCard(uint id:SV_VertexID){
    static const float2 uv[6]={float2(0,0),float2(1,0),float2(0,1),float2(0,1),float2(1,0),float2(1,1)};
    CardVertex outv;outv.uv=uv[id];
    float2 xy=float2(outv.uv.x-.5,.5-outv.uv.y)*options.xy;
    float3 world=rot(gripRotation,float3(xy,0))+gripPosition.xyz;
    float3 relative=rot(float4(-eyeRotation.xyz,eyeRotation.w),world-eyePosition.xyz);
    float d=-relative.z;
    outv.clip=float4((2*relative.x-(frustum.y+frustum.x)*d)/(frustum.y-frustum.x),
        (2*relative.y-(frustum.z+frustum.w)*d)/(frustum.z-frustum.w),d-.025,d);
    return outv;
}
float4 psCard(CardVertex v):SV_Target{return cardTexture.Sample(cardSampler,v.uv);}
float4 ps(V v):SV_Target{
    float3 n=normalize(cross(ddx(v.view),ddy(v.view)));
    float diffuse=.34+.66*abs(dot(n,normalize(float3(-.4,.72,.85))));
    float3 color=v.part?float3(.36,.39,.42):float3(.15,.18,.22);
    if(v.part>0 && v.part==uint(options.x)) color=float3(.95,.48,.095);
    if(v.part>0 && (uint(options.y)&(1u<<v.part))) color=float3(.20,.72,.73);
    if(options.z>0){
        uint m=(uint)options.z;
        if(m==1)color=float3(.105,.12,.135);
        else if(m==2)color=float3(.71,.80,.86);
        else if(m==3)color=float3(.82,.56,.22);
        else if(m==4)color=float3(.29,.094,.058);
        else if(m==5)color=float3(.49,.255,.105);
        else if(m==6)color=float3(.86,.8,.61);
        else if(m==7)color=float3(.83,.74,.51);
        else if(m==10)color=float3(1,.24,.035);
        else color=float3(.36,.49,.49);
    }
    return float4(color*diffuse,1);
}

