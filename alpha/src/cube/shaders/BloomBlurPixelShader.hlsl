// Nova's bloom blur (NovaBloom.inl): one axis of a nine-tap gaussian (sigma about two texels)
// taken as five bilinear taps. Run horizontally then vertically at quarter and eighth size.
// constant0: xy one texel along the axis, times the spread
#include "Bloom.hlsli"

float4 main(float2 uv : TEXCOORD0) : COLOR0
{
    float2 step = constant0.xy;
    float4 sum = tex2D(source0, uv) * 0.2270270;
    sum += (tex2D(source0, uv + step * 1.3846154) + tex2D(source0, uv - step * 1.3846154)) * 0.3162162;
    sum += (tex2D(source0, uv + step * 3.2307692) + tex2D(source0, uv - step * 3.2307692)) * 0.0702703;
    return sum;
}
