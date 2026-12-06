// Match subpixel sampling between paired views of a small emissive ribbon.
// The native vertex and pixel shaders still determine geometry, material and depth.
cbuffer SparkView : register(b0) {
    float4 nativeView[10];
    float4 pixelSize;
};

struct SparkVertex {
    float3 normal : TEXCOORD0;
    float4 tangent : TEXCOORD1;
    float4 uv : TEXCOORD2;
    float4 color : TEXCOORD3;
    float3 dither : TEXCOORD4;
    float seed : TEXCOORD5;
    float3 material : TEXCOORD6;
    float4 previous : TEXCOORD7;
    float4 position : SV_Position;
};

float2 centerPixel(float4 clip, float2 scale, float2 skew) {
    float4 local = clip - nativeView[3];
    return (local.xy / local.w - skew) * scale + .5 / pixelSize.xy;
}

[maxvertexcount(3)]
void main(triangle SparkVertex vertices[3], uint primitive : SV_PrimitiveID,
          inout TriangleStream<SparkVertex> stream) {
    // Both triangles of the four-index strip share this exact diagonal.
    uint first = (primitive & 1u) == 0 ? 1u : 0u;
    uint second = first + 1u;
    float4 a = vertices[first].position;
    float4 b = vertices[second].position;
    float2 step = pixelSize.xy;
    float2 deltaClip = 0;
    if (a.w > 0 && b.w > 0 && all(step > 0) && all(step < .01) &&
        vertices[0].color.w >= 1.0 && !isfinite(vertices[0].previous.w)) {
        float2 scale = float2(.5, -.5) / step;
        float2 pa = a.xy / a.w * scale + .5 / step;
        float2 pb = b.xy / b.w * scale + .5 / step;
        float strength = 1.0 - smoothstep(2.0, 4.0, length(pa - pb));
        float3 forward = float3(nativeView[0].w, nativeView[1].w, nativeView[2].w);
        float len2 = dot(forward, forward);
        float2 skew = float2(dot(forward, float3(nativeView[0].x, nativeView[1].x, nativeView[2].x)),
                             dot(forward, float3(nativeView[0].y, nativeView[1].y, nativeView[2].y))) / max(len2, 1e-8);
        if (strength > 0 && min(a.w,b.w) > nativeView[3].w + .001 && len2 > .1) {
            // Both eyes render relative to the same world origin. Remove the
            // view translation and off-axis optical shift for sampling only.
            float2 reference = (centerPixel(a, scale, skew) + centerPixel(b, scale, skew)) * .5;
            float2 shift = frac(reference - (pa + pb) * .5 + .5) - .5;
            deltaClip = shift * strength * float2(2, -2) * step;
        }
    }
    [unroll] for (uint i=0; i<3; ++i) {
        SparkVertex v = vertices[i];
        v.position.xy += deltaClip * v.position.w;
        stream.Append(v);
    }
}

