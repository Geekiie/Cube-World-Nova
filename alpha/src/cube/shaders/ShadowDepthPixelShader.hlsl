// 2.2.16 (NovaShadows.inl): the shadow maps' depth pass, drawn with CubeShader's vertex shader. The
// pass sets cameraPosition to the light (a point light's centre, or the sun map's centre), so the
// interpolated cameraDirection runs from the surface to it. A point light's cube stores the distance
// to the light (mode x 1); the sun map stores the depth along the sun's rays, dot(cameraDirection,
// toward the sun) (mode x 0, axis xyz toward the sun). Both are scaled by axis w and offset by mode y
// into 0..1, so a target cleared to white (1.0) reads as nothing in the way. R32F targets, so only
// red matters.
float4 depthAxis : register(c12);
float4 depthMode : register(c13);

struct DepthInput {
    float4 color : COLOR0;
    float4 fog : TEXCOORD0;
    float3 normal : TEXCOORD1;
    float3 lightDirection : TEXCOORD2;
    float3 cameraDirection : TEXCOORD3;
};

float4 main(DepthInput input) : COLOR0
{
    float depth = (depthMode.x > .5 ? length(input.cameraDirection) : dot(input.cameraDirection, depthAxis.xyz)) *
        depthAxis.w + depthMode.y;
    return float4(depth, depth, depth, 1);
}
