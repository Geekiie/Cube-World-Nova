// Nova's bloom composite (NovaBloom.inl), full size into the back buffer before the interface.
// The frame copy (source0) is graded (saturation, a gentle contrast about mid grey, the
// shadows lifted toward the place's own light), then the near bloom (source1, quarter size), the
// wide bloom (source2, eighth size) and the light shafts (source3) are screened over it, so
// bright areas soften instead of clipping. Alpha is the frame's own.
// constant0: rgb near bloom colour times strength
// constant1: rgb wide bloom colour times strength
// constant2: rgb shaft colour times strength
// constant3: x saturation, y contrast, z the low-life edge grey (2.2.39, 0..1), w the aspect
// constant4: rgb shadow lift
// constant5: rgb highlight gain
#include "Bloom.hlsli"

float4 main(float2 uv : TEXCOORD0) : COLOR0
{
    float4 frame = tex2D(source0, uv);
    float3 c = frame.rgb;
    float luma = dot(c, float3(0.299, 0.587, 0.114));
    c = lerp(float3(luma, luma, luma), c, constant3.x);
    c = (c - 0.5) * constant3.y + 0.5;
    float shade = 1.0 - luma;
    c += constant4.rgb * (shade * shade);
    c *= constant5.rgb;
    // 2.2.39: low life drains the colour from the edges inward (NovaUiFeel.h); the middle stays.
    float2 off = (uv - 0.5) * float2(constant3.w, 1.0);
    float edge = saturate(dot(off, off) * 2.6 - 0.18);
    float grey = dot(c, float3(0.299, 0.587, 0.114));
    c = lerp(c, float3(grey, grey, grey) * 0.94, constant3.z * edge * edge);
    float3 glow = tex2D(source1, uv).rgb * constant0.rgb + tex2D(source2, uv).rgb * constant1.rgb +
                  tex2D(source3, uv).r * constant2.rgb;
    c = 1.0 - (1.0 - saturate(c)) * (1.0 - saturate(glow));
    return float4(c, frame.a);
}
