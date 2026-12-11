// Nova's light shafts (NovaBloom.inl): a radial blur of the bright pass's shaft source (alpha)
// toward the light's place on screen, at quarter size. Twelve taps, each 0.9 of the one before,
// walk constant0.z of the way to the centre.
// constant0: xy centre (texture space), z reach (0..1)
#include "Bloom.hlsli"

float4 main(float2 uv : TEXCOORD0) : COLOR0
{
    float2 delta = (constant0.xy - uv) * (constant0.z / 12.0);
    float2 p = uv;
    float sum = 0;
    float weight = 1;
    for (int i = 0; i < 12; ++i) {
        sum += tex2D(source0, p).a * weight;
        weight *= 0.9;
        p += delta;
    }
    // The weights sum to about 7.2.
    float s = sum * (1.0 / 7.2);
    return float4(s, s, s, s);
}
