#pragma once
// Shared by the plain eye presentation and the depth-corrected sample.
// HDR10 PQ to linear Rec.709. The sRGB render target performs encoding once.
#define GOTVR_HDR_EYE_HLSL \
    "float3 pq(float3 e) { const float m1 = 0.1593017578125, m2 = 78.84375, c1 = 0.8359375, c2 = 18.8515625, c3 = 18.6875;\n" \
    "  float3 n = pow(saturate(e), 1.0 / m2); return 10000.0 * pow(max(n - c1, 0.0) / (c2 - c3 * n), 1.0 / m1); }\n" \
    "float roll(float x) { return x <= 0.8 ? x : 0.8 + 0.2 * (1.0 - exp(-(x - 0.8) / 0.2)); }\n" \
    "float4 eyeHDR(float4 c, float paperWhite) { float3 n = pq(c.rgb);\n" \
    "  float3 l = float3(dot(n, float3(1.6605, -0.5876, -0.0728)), dot(n, float3(-0.1246, 1.1329, -0.0083)), dot(n, float3(-0.0182, -0.1006, 1.1187)));\n" \
    "  l = max(l, 0.0) / max(paperWhite, 1.0); return float4(roll(l.r), roll(l.g), roll(l.b), 1.0); }\n"
