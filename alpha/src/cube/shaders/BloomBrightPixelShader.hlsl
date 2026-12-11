// Nova's bloom bright pass (NovaBloom.inl): reads the full-size copy of the frame (source0) into a
// quarter-size target. Four bilinear taps one source texel either side of the output pixel's
// centre average its 4 x 4 source block. A pixel blooms by its brightness over the threshold,
// squared through the knee. Brightness mixes luma and the brightest channel (constant3.y of the
// channel): by day mostly luma, so Alpha's saturated blue sky does not bloom; in the dark mostly
// the channel, so blue glowcaps, red embers and lamp-lit stone do while mid-tone stone does not.
// In daylight the saturation bias also holds back neutral whites (cloud tops, snow, pale stone)
// so the world is not washed out.
// Alpha carries the light-shaft source: very bright pixels near the shaft centre.
// constant0: xy one source texel, zw unused
// constant1: x threshold, y 1 / (1 - threshold), z saturation bias (0..1), w gain
// constant2: xy shaft centre (texture space), z 1 / radius squared, w shaft threshold
// constant3: x aspect (width / height), y channel share of the bloom brightness, z of the shaft
//            brightness
#include "Bloom.hlsli"

float4 main(float2 uv : TEXCOORD0) : COLOR0
{
    float2 t = constant0.xy;
    float3 c = tex2D(source0, uv + float2(-t.x, -t.y)).rgb + tex2D(source0, uv + float2(t.x, -t.y)).rgb +
               tex2D(source0, uv + float2(-t.x, t.y)).rgb + tex2D(source0, uv + float2(t.x, t.y)).rgb;
    c *= 0.25;
    float peak = peakOf(c);
    float low = min(c.r, min(c.g, c.b));
    float saturation = (peak - low) / max(peak, 0.001);
    float luma = dot(c, float3(0.299, 0.587, 0.114));
    float weight = saturate((lerp(luma, peak, constant3.y) - constant1.x) * constant1.y);
    weight *= weight;
    weight *= lerp(1.0, 0.3 + 0.7 * saturation, constant1.z);
    float2 d = (uv - constant2.xy) * float2(constant3.x, 1.0);
    float nearCentre = saturate(1.0 - dot(d, d) * constant2.z);
    float shaft = saturate((lerp(luma, peak, constant3.z) - constant2.w) * 5.0) * nearCentre * nearCentre;
    return float4(c * weight * constant1.w, shaft);
}
