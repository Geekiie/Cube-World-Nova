// Shared by Nova's bloom pixel shaders (2.2.9, NovaBloom.inl). They run with the fixed-function
// vertex pipeline on pre-transformed quads (ps_2_0), so each reads one texture coordinate. Their
// constants sit at c24 and up, clear of CubeShader's and plasma's registers; NovaBloom.inl saves
// and restores c24..c29 around the passes.
#ifndef BLOOM_HLSLI
#define BLOOM_HLSLI

sampler2D source0 : register(s0);
sampler2D source1 : register(s1);
sampler2D source2 : register(s2);
sampler2D source3 : register(s3);

float4 constant0 : register(c24);
float4 constant1 : register(c25);
float4 constant2 : register(c26);
float4 constant3 : register(c27);
float4 constant4 : register(c28);
float4 constant5 : register(c29);

float peakOf(float3 c) { return max(c.r, max(c.g, c.b)); }

#endif
