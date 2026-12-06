cbuffer View : register(b0) {
    float4 gripRotation, gripPosition, eyeRotation, eyePosition, frustum;
    float4 options;
};
Texture2D<float4> finish : register(t0);
SamplerState surfaceSampler : register(s0);
float3 rotate(float4 q, float3 p) { return p + 2 * cross(q.xyz, cross(q.xyz,p) + q.w*p); }
struct Input {
    int4 positionPart : POSITION;
    float4 normal : NORMAL;
    float2 uv : TEXCOORD0;
};
struct Vertex {
    float4 clip : SV_Position;
    float3 normal : NORMAL;
    float2 uv : TEXCOORD0;
    nointerpolation uint part : TEXCOORD1;
    float3 toEye : TEXCOORD2;
};
Vertex vs(Input v) {
    float3 world = rotate(gripRotation, float3(v.positionPart.xyz) * .0001) + gripPosition.xyz;
    float3 eye = rotate(float4(-eyeRotation.xyz,eyeRotation.w), world-eyePosition.xyz);
    float d = -eye.z;
    Vertex result;
    result.clip = float4((2*eye.x-(frustum.y+frustum.x)*d)/(frustum.y-frustum.x),
                         (2*eye.y-(frustum.z+frustum.w)*d)/(frustum.z-frustum.w), d-.025, d);
    result.normal = rotate(gripRotation,v.normal.xyz);
    result.uv = v.uv;
    result.part = v.positionPart.w;
    result.toEye = eyePosition.xyz-world;
    return result;
}
float4 ps(Vertex v) : SV_Target {
    float3 base = finish.Sample(surfaceSampler, v.uv).rgb;
    float3 normal = normalize(v.normal), view = normalize(v.toEye);
    float3 light = normalize(float3(-.35,.85,.40));
    float illumination = .62 + .38 * saturate(dot(normal,light));
    // A broad reflection keeps the low-albedo molded plastic readable in the black room.
    float reflection = .035 * pow(saturate(dot(normal,normalize(light+view))),9);
    float3 color = base * illumination + reflection;
    if (v.part && v.part == uint(options.x))
        color = lerp(color,float3(.95,.48,.095),.42);
    if (v.part && (uint(options.y)&(1u<<v.part)))
        color = lerp(color,float3(.20,.72,.73),.52);
    return float4(color,1);
}
