// Sharpen a single resolved game eye at its original resolution.
Texture2D<float4> eyeImage : register(t0);
cbuffer Settings : register(b0) {
    float kDetectRatio, kDetectThres, kMinContrastRatio, kRatioNorm;
    float kContrastBoost, kEps, kSharpStartY, kSharpScaleY;
    float kSharpStrengthMin, kSharpStrengthScale, kSharpLimitMin, kSharpLimitScale;
    int2 lastPixel;
    uint hdrMode; // NISHDRMode: SDR=0, linear=1, ST 2084 PQ=2
    float signedStrength;
};
#define SHARP_ROOT "DescriptorTable(SRV(t0), visibility=SHADER_VISIBILITY_PIXEL)," \
                   "RootConstants(num32BitConstants=16, b0, visibility=SHADER_VISIBILITY_PIXEL)"
#include "third_party/nis/NIS_SharpenFunctions.h"

[RootSignature(SHARP_ROOT)]
float4 vs(uint id : SV_VertexID) : SV_Position {
    float2 uv = float2((id << 1) & 2, id & 2);
    return float4(uv * float2(2, -2) + float2(-1, 1), 0, 1);
}

float3 sampleEye(int2 p) {
    return eyeImage.Load(int3(clamp(p, int2(0, 0), lastPixel), 0)).rgb;
}

// NIS uses a compressed luma signal for a linear-light eye texture.
static const float hdrCompression = 0.282842712f;
float luma(float3 rgb) {
    // Match the NIS PQ path on display-referred Rec.2020 samples.
    if (hdrMode == 2) return dot(rgb, float3(0.262f, 0.678f, 0.0593f));
    float y = dot(rgb, float3(0.2126f, 0.7152f, 0.0722f));
    return hdrMode == 1 ? sqrt(max(y, 0.0f)) * hdrCompression : y;
}

[RootSignature(SHARP_ROOT)]
float4 ps(float4 position : SV_Position) : SV_Target {
    int2 p = int2(position.xy);
    float4 center = eyeImage.Load(int3(p, 0));
    if (signedStrength <= 0.0f) {
        // GoT maps the lower half of its native slider to a softer reconstruction.
        float3 crossMean = 0.25 * (sampleEye(p + int2(-1, 0)) + sampleEye(p + int2(1, 0))
                               + sampleEye(p + int2(0, -1)) + sampleEye(p + int2(0, 1)));
        return float4(lerp(center.rgb, crossMean, -signedStrength), center.a);
    }

    float neighborhood[5][5];
    [unroll] for (int y = 0; y < 5; ++y)
        [unroll] for (int x = 0; x < 5; ++x)
            neighborhood[y][x] = luma(sampleEye(p + int2(x - 2, y - 2)));
    float change = dot(GetDirUSM(neighborhood), GetEdgeMap(neighborhood, 1, 1));
    change *= saturate(signedStrength * 10.0f);
    if (hdrMode == 1) {
        float oldY = neighborhood[2][2];
        float newY = max(0, oldY + change);
        const float eps = 1e-4f * hdrCompression * hdrCompression;
        center.rgb *= (newY * newY + eps) / (oldY * oldY + eps);
    } else {
        center.rgb += change;
    }
    return center;
}
