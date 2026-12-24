// CubeShader's default pixel shader (m_pixelShader): blocks, objects and creatures. The vertex
// colour is fogged towards fogColor over the camera distance, then towards the sky gradient behind
// it over the horizontal distance; shiny materials (shininess > 0, CubeShader::setShininess)
// shimmer with a cosine of the screen position and the normal. The numbers are
// hand-set: the sky fades in from a horizontal fog term of 0.6 (times 2.5), the gradient rises at
// 0.6 of the height and the horizon band at twice it, the fog starts at 0.025 (times 1.5) and
// covers at most three quarters, the shimmer is 0.3 strong (10 and 5 times the screen position),
// the horizon 0.2 sky, 0.8 fog.
#include "World.hlsli"

// 2.2.16 (NovaShadows.inl): x the sun/moon shadow's strength (0: no sun map), y the point light
// shadow's strength (0: no cube), z one sun-map texel in uv, w the sun map's depth bias (map units);
// shadowQuality x 1 for the 3x3 filter (else 2x2), y the point bias (cube units), z the sun map's
// edge fade, w the cube's scale (1 / its farthest distance).
float4 shadowParams : register(c10);
float4 shadowQuality : register(c11);
// The short, authored horizon can fall in front of the cloud layer. Fade
// through to the sky already painted there instead of replacing it with
// the gradient mixed into the opaque surface. c12 and c13 are shadow axes.
float4 backdrop : register(c14);
sampler2D sunShadow : register(s4);
samplerCUBE pointShadow : register(s5);

// The share of the sun's light that reaches this pixel (1 lit, 0 blocked), from the map's R32F
// depths.
// 2.2.17 (the player: "they tend to shift about moving back and forth a lot"): 2.2.16's box of hard taps
// at fixed offsets made each shadow edge jump a whole texel at a time as the receiver or the map
// moved. The taps are now on the map's own texel centres, weighted by where the pixel lies between
// them (bilinear PCF): Low 2 x 2 texels, High a 3 x 3 tent over 4 x 4 texels, so an edge slides
// smoothly instead of stepping.
float sunVisible(float3 at)
{
    float edge = saturate(min(min(at.x, 1 - at.x), min(at.y, 1 - at.y)) * shadowQuality.z);
    float texel = shadowParams.z;
    float depth = at.z - shadowParams.w;
    float2 p = at.xy / texel - .5;
    float2 f = frac(p);
    float2 base = (floor(p) + .5) * texel;
    float lit = 0;
    [branch] if (shadowQuality.x > 0.5) {
        float wx[4] = {1 - f.x, 1, 1, f.x};
        float wy[4] = {1 - f.y, 1, 1, f.y};
        [unroll] for (int y = 0; y < 4; ++y)
            [unroll] for (int x = 0; x < 4; ++x)
                lit += wx[x] * wy[y] *
                    (tex2Dlod(sunShadow, float4(base + float2(x - 1, y - 1) * texel, 0, 0)).r >= depth ? 1 : 0);
        lit *= 1.0 / 9.0;
    } else {
        float a = tex2Dlod(sunShadow, float4(base, 0, 0)).r >= depth ? 1 : 0;
        float b = tex2Dlod(sunShadow, float4(base + float2(texel, 0), 0, 0)).r >= depth ? 1 : 0;
        float c = tex2Dlod(sunShadow, float4(base + float2(0, texel), 0, 0)).r >= depth ? 1 : 0;
        float d = tex2Dlod(sunShadow, float4(base + float2(texel, texel), 0, 0)).r >= depth ? 1 : 0;
        lit = lerp(lerp(a, b, f.x), lerp(c, d, f.x), f.y);
    }
    return lerp(1, lit, edge);
}

// The same for the shadowed point light, from its cube of distances.
float pointVisible(float3 ray)
{
    float distance = length(ray) * shadowQuality.w - shadowQuality.y;
    float3 side = normalize(cross(ray, abs(ray.z) < .9 * length(ray) ? float3(0, 0, 1) : float3(1, 0, 0)));
    float3 other = cross(normalize(ray), side);
    // 2.2.17: a tighter spread (was .012 x distance + .04), so a fire's shadows read as shapes.
    float spread = .007 * length(ray) + .03;
    float lit = 0;
    lit += texCUBElod(pointShadow, float4(ray + side * spread, 0)).r >= distance ? 1 : 0;
    lit += texCUBElod(pointShadow, float4(ray - side * spread, 0)).r >= distance ? 1 : 0;
    lit += texCUBElod(pointShadow, float4(ray + other * spread, 0)).r >= distance ? 1 : 0;
    lit += texCUBElod(pointShadow, float4(ray - other * spread, 0)).r >= distance ? 1 : 0;
    return lit * .25;
}

float4 main(PixelInput input) : COLOR0
{
    float3 base = input.color.rgb;
    [branch] if (input.pointShare.a > 0.5) {
        [branch] if (shadowParams.x > 0 && dot(input.bodyShare, 1) > .001)
            base -= input.bodyShare * (shadowParams.x * (1 - sunVisible(input.sunMap)));
        [branch] if (shadowParams.y > 0 && dot(input.pointShare.rgb, 1) > .001)
            base -= input.pointShare.rgb * (shadowParams.y * (1 - pointVisible(input.pointRay)));
        base = max(base, 0);
    }
    float height = input.fog.y;
    // 2.2.222e (the player: "the render distance was still SUPER small"): the land was meshed out to ~985
    // blocks, but Alpha's curve turned it 30% fog-blue by 40% of that reach and 57% by 60%, so the
    // country read as a blue wall a few hundred blocks out. The fog now begins at 45% of the reach
    // and closes by 91%; the sky takes over only over the last 15%.
    float skyAmount = saturate((input.fog.w - 0.72) * 3.6);
    float3 sky = lerp(skyColor1.rgb, skyColor2.rgb, smoothCurve(saturate(0.6 * height)));
    float fogAmount = saturate((input.fog.z - 0.2) * 1.6);
    fogAmount = fogAmount * fogAmount * (3 - 2 * fogAmount);
    float horizonAmount = smoothCurve(saturate(2 * height + 1));
    skyAmount = smoothCurve(skyAmount);
    skyAmount *= skyAmount;
    float shimmer = 1 + 0.3 * cos(10 * input.fog.y + 5 * input.fog.x + input.normal.y + input.normal.x);
    float3 horizon = 0.2 * skyColor1.rgb + 0.8 * fogColor.rgb;
    sky = lerp(horizon, sky, horizonAmount);
    float3 color = lerp(base, fogColor.rgb, fogAmount * 0.75);
    float through = skyAmount * backdrop.x;
    color = lerp(color, sky, skyAmount - through);
    if (shininess > 0)
        color *= shimmer;
    return float4(color, alpha * (1 - through));
}
