// CubeShader's vertex shader (m_vertexShader), used with every pixel shader. Input: CubeShader's
// vertex declaration, a UBYTE4 position whose fourth byte names the face (0..5: +x, -x, +y, -y,
// +z, -z) and a D3DCOLOR. It lights the vertex (the directional light from both sides, the ambient
// colour and up to sixteen point lights, darkened towards darknessColor), blends it to white by
// white, and passes the fog terms and directions the pixel shaders use. The registers are those
// CubeShader::initialize sets (worldViewProjMatrix 20.. white 39, pointLightPositions 44,
// pointLightColors 60, lampResponse 76); the C++ uploads all sixteen of each light array (2.2.11;
// Alpha had ten at c0 and c10, which plasma's widget shader shares). A point light counts four times
// its incidence, between 0.3 and 1; the lighting is capped at 1.2 (+ lampResponse.y); the view-space
// normal passed on is doubled.
float4 pointLightPositions[16] : register(c44);
float3 pointLightColors[16] : register(c60);
float4x4 worldViewProjMatrix : register(c20);
float4x3 worldViewMatrix : register(c24);
float4x3 worldMatrix : register(c27);
float fogScale : register(c30);
float fogGradientTranslation : register(c31);
float4 materialColor : register(c32);
float3 lightDirection : register(c33);
float4 lightFrontColor : register(c34);
float4 lightBackColor : register(c35);
float3 cameraPosition : register(c36);
float4 darknessColor : register(c37);
float4 ambientColor : register(c38);
float white : register(c39);

// Renders the diffuse return from the night sky. RGB is radiance and W is
// the current exterior exposure. The UI, clouds and indoor passes bind zero.
float4 moonBounce : register(c40);
float4 lampGlass : register(c41);
float4 rainFilm : register(c42);
float4 hemMotion : register(c43);
// 2.2.11 (LampGlow.h): x the share of the point light added on top unweighted by the surface
// colour (glow), y the extra lighting cap. The world pass sets it after dark; zero is Alpha's light.
float4 lampResponse : register(c76);
// 2.2.16 (NovaShadows.inl): the one shadowed point light (xyz draw space, w radius, 0 none) and its
// colour, the shadowed body (xyz toward the sun or moon, w 1 while the world pass casts shadows) and
// its colour, and the sun map's rows (u, v, depth in blocks). All zero: no shadow terms.
float4 shadowPoint : register(c77);
float4 shadowPointColor : register(c78);
float4 shadowBody : register(c79);
float4 shadowBodyColor : register(c80);
float4 shadowU : register(c81);
float4 shadowV : register(c82);
float4 shadowD : register(c83);
// 2.2.17 (GameControllerRender.cpp creatureRim): a creature's soft rim, rgb its colour and strength, w 1
// while it is drawn. Zero everywhere else (NovaShadows.inl zero(), CubeShader::initialize).
float4 rimLight : register(c103);
// 2.2.20 (GameControllerRender.cpp roomFill): the light of the room the traveler stands in, rgb on an upper
// face, w 1 while set: the daylight its windows and doors scatter round it (by night the lamps' bounce),
// which the baked sky light (color.a, 15% less a block from the openings, none after 16) leaves out. A
// floor under the sky term (sun, back light and ambient times the baked light): walls take .70 of it,
// ceilings .44, so the faces stay apart. Zero everywhere else (NovaShadows.inl zero(), CubeShader::initialize).
float4 roomFill : register(c104);
float4 stoneOrigin : register(c105); // centre in draw space, transition coverage
float4 stoneScale : register(c106);  // inverse height, erosion phase
// 2.2.17b (RopeSway.inl): up to six rope bridges near the camera sway as they are drawn; their blocks
// (and so the walk) stay put. ropeClock: x the sway's phase (radians, wrapping every 7 s), y 1 while
// any span is set. Per span: A the first end (xyz, draw space, its walked deck block) and the second
// end's x; B the second end's y and z, the sag at midspan and the half-width; C x the sway at
// midspan in blocks (0 unused), y its own phase. All zero outside the world pass.
float4 ropeClock : register(c84);
float4 ropeSpanA[6] : register(c85);
float4 ropeSpanB[6] : register(c91);
float4 ropeSpanC[6] : register(c97);

// The draw-space offset of a point on a swaying rope bridge: a slow side to side swing, a little
// roll about the walked line and a gentle bob, all growing from nothing at the anchors to the most
// at midspan. Anything standing on the planks (a traveller, a creature) is carried with them; the
// water and the ground under the span are not. up: the vertex is on an upper face. The deck line is
// continuous (the blocks round it), so an upper face counts from the line itself (the planks' tops
// lie at least a third of a block over it, the water's at least a third under it) and any other face
// from 0.8 under it (the planks' undersides lie within 0.65 of it).
float3 ropeSway(float3 p, bool up)
{
    float3 offset = 0;
    [loop] for (int i = 0; i < 6; ++i) {
        [branch] if (ropeSpanC[i].x > 0) {
            float3 a = ropeSpanA[i].xyz;
            float3 b = float3(ropeSpanA[i].w, ropeSpanB[i].x, ropeSpanB[i].y);
            float2 ab = b.xy - a.xy;
            float length2 = max(dot(ab, ab), 1);
            float t = dot(p.xy - a.xy, ab) / length2;
            float2 along = ab * rsqrt(length2);
            float2 side = float2(-along.y, along.x);
            float across = dot(p.xy - a.xy, side);
            float halfWidth = ropeSpanB[i].w;
            [branch] if (t > 0 && t < 1 && abs(across) < halfWidth + 2) {
                // The deck line here, as BridgeDeck.h ropeShape hangs it (a catenary eased onto
                // the footings over the tenth of the span at each end).
                float ck = 1.5430806;
                float ease = saturate(min(t, 1 - t) * 10);
                float shape = (ck - cosh(2 * t - 1)) / (ck - 1) * ease * ease * (3 - 2 * ease);
                float h = p.z - (lerp(a.z, b.z, t) - ropeSpanB[i].z * shape);
                float bottom = up ? 0 : -.8;
                float weight = saturate((h - bottom + .25) * 4) * saturate((12 - h) * .25) *
                               saturate((halfWidth + 1.75 - abs(across)) * 2);
                float envelope = sin(3.14159265 * t);
                float swing = sin(ropeClock.x + ropeSpanC[i].y + 2.2 * t);
                float bob = sin(2 * ropeClock.x + 1.3 * ropeSpanC[i].y + 1.1);
                float amount = ropeSpanC[i].x * envelope * weight;
                float roll = .06 * swing * amount;
                offset.xy += side * (amount * swing + roll * max(h, 0));
                offset.z += .30 * amount * bob - roll * across;
            }
        }
    }
    return offset;
}

struct Output {
    float4 position : POSITION;
    float4 color : COLOR0;
    float4 fog : TEXCOORD0;
    float3 normal : TEXCOORD1;
    float3 lightDirection : TEXCOORD2;
    float3 cameraDirection : TEXCOORD3;
    float4 pointShare : TEXCOORD4;   // the shadowed point light's share of the colour; a: the pass casts
    float3 bodyShare : TEXCOORD5;    // the sun's (or moon's) share of the colour
    float3 sunMap : TEXCOORD6;       // u, v and depth in the sun's shadow map
    float3 pointRay : TEXCOORD7;     // from the shadowed point light to the vertex
};

Output main(float4 position : POSITION, float4 color : COLOR0)
{
    Output output;
    // WaterSeam.h packs quarter-block offsets above the ordinary
    // face and emitter ranges. Restore the face before lighting it.
    if (position.w >= 16) {
        float level = floor(position.w * .125);
        position.z += (level - 5) * .25;
        position.w -= level * 8;
    }
    // The mesher marks interior luminous voxel faces as 8..13.
    // The six underlying face directions are shared by ordinary faces.
    bool emitter = position.w >= 8 && position.w <= 13;
    if (emitter) position.w -= 8;
    float3 normal;
    if (position.w == 0)
        normal = float3(1, 0, 0);
    else if (position.w == 1)
        normal = float3(-1, 0, 0);
    else if (position.w == 2)
        normal = float3(0, 1, 0);
    else if (position.w == 3)
        normal = float3(0, -1, 0);
    else if (position.w == 4)
        normal = float3(0, 0, 1);
    else
        normal = float3(0, 0, -1);
    float4 vertex = float4(position.xyz, 1);
    // The upper fastening stays on the original chest joint. Only the low
    // fabric, brigandine panels or split links follow the stride and the wind.
    float hem = saturate((hemMotion.z - vertex.z) / max(1.0,hemMotion.z));
    float back = lerp(1.0,saturate((6.5 - vertex.y) * .30),hemMotion.w);
    vertex.xy += hemMotion.xy * hem * hem * back;
    // 2.2.17b: a swaying rope bridge (and whatever stands on it) moves in draw space; the offset is
    // taken back through the model's own matrix (its inverse by cross products) into model space.
    [branch] if (ropeClock.y > 0) {
        float3 sway = ropeSway(mul(vertex, worldMatrix).xyz, position.w == 4);
        [branch] if (dot(sway, sway) > 0) {
            float3 r0 = worldMatrix[0], r1 = worldMatrix[1], r2 = worldMatrix[2];
            float3 c0 = cross(r1, r2), c1 = cross(r2, r0), c2 = cross(r0, r1);
            float determinant = dot(r0, c0);
            [branch] if (abs(determinant) > 1e-9)
                vertex.xyz += float3(dot(sway, c0), dot(sway, c1), dot(sway, c2)) / determinant;
        }
    }
    output.position = mul(vertex, worldViewProjMatrix);
    output.fog.x = output.position.x / output.position.w;
    output.fog.y = output.position.y / output.position.w + fogGradientTranslation;
    float3 worldPosition = mul(vertex, worldMatrix).xyz;
    float3 cameraDirection = cameraPosition - worldPosition;
    output.cameraDirection = cameraDirection;
    output.fog.z = (fogScale * fogScale) * dot(cameraDirection, cameraDirection);
    output.fog.w = (fogScale * fogScale) * dot(cameraDirection.xy, cameraDirection.xy);
    float3 worldNormal = normalize(mul(normal, (float3x3)worldMatrix));
    float3 lighting = max(dot(worldNormal, lightDirection), 0) * lightFrontColor.rgb + ambientColor.rgb;
    lighting += max(dot(worldNormal, -lightDirection), 0) * lightBackColor.rgb;
    lighting *= color.a * materialColor.a;
    float3 sunPart = max(dot(worldNormal, shadowBody.xyz), 0) * shadowBodyColor.rgb * color.a * materialColor.a;
    float3 roomFloor = 0;
    [branch] if (roomFill.w > 0) {
        float face = worldNormal.z >= 0 ? .70 + .30 * worldNormal.z : .70 + .26 * worldNormal.z;
        face += .04 * dot(worldNormal.xy, float2(.6, .8));
        roomFloor = roomFill.rgb * face;
        lighting = max(lighting, roomFloor);
    }
    float3 directional = lighting;
    float3 pointLight = 0;
    [loop] for (int light = 0; light < 16; ++light) {
        // CubeShader::setPointLights packs active lamps in order.
        [branch] if (pointLightPositions[light].w <= 0) break;
        float3 distance = worldPosition - pointLightPositions[light].xyz;
        float attenuation = 1 - min(dot(distance, distance) /
            (pointLightPositions[light].w * pointLightPositions[light].w), 1);
        float incidence = min(max(-4 * dot(worldNormal, normalize(distance)), 0.3), 1);
        pointLight += (attenuation * attenuation) * incidence * pointLightColors[light];
    }
    lighting += pointLight;
    float cap = 1.2 + lampResponse.y;
    lighting = min(max(lighting, 0), cap);
    float3 surface = color.rgb * materialColor.rgb;
    [branch] if (stoneOrigin.w > 0) {
        // Mottled granite on the figure itself. Quantise the veins and
        // mineral inclusions in body space so camera motion cannot move them.
        float3 bodyPos = worldPosition - stoneOrigin.xyz;
        float3 cell = floor(bodyPos * 7.0 + .5);
        float grit = frac(dot(cell, float3(.463, .291, .677)));
        float band = frac(dot(cell, float3(.048, -.025, .147)) + .14 * grit);
        float vein = step(.89, band);
        float fissure = step(band, .10 + stoneScale.y * .10);
        float3 granite = float3(.54,.51,.46) + .16 * floor(grit * 4) / 3 +
                         .13 * vein - (.15 + .23 * stoneScale.y) * fissure;
        float height = saturate(bodyPos.z * stoneScale.x + .5 + .12 * (grit - .5));
        float coverage = smoothstep(0, .21, 1.21 * stoneOrigin.w - height);
        surface = lerp(surface, granite, coverage);
    }
    float3 litColor = darknessColor.rgb * (1 - lighting) + lighting * surface;
    litColor += lampResponse.x * min(max(pointLight, 0), 1.5);
    // 2.2.16: the shares the pixel shader takes back where the shadow maps say the light is blocked.
    // 2.2.17: each share is exactly what the colour loses without that light, after the lighting cap
    // (2.2.16 subtracted the uncapped term, so a capped wall by a fire went black in its shadow
    // instead of keeping the ambient and the other lamps).
    float3 ray = worldPosition - shadowPoint.xyz;
    float3 shadowed = 0;
    [branch] if (shadowPoint.w > 0) {
        float fall = 1 - min(dot(ray, ray) / (shadowPoint.w * shadowPoint.w), 1);
        float facing = min(max(-4 * dot(worldNormal, normalize(ray + float3(0, 0, .0001))), 0.3), 1);
        shadowed = (fall * fall) * facing * shadowPointColor.rgb;
    }
    float3 body = sunPart;
    float3 withoutPoint = min(max(directional + pointLight - shadowed, 0), cap);
    // 2.2.20: in a room the sun's shadow takes the light only down to the room's own (roomFloor).
    float3 withoutBody = min(max(max(directional - body, roomFloor) + pointLight, 0), cap);
    float3 pointPart = (lighting - withoutPoint) * (surface - darknessColor.rgb) +
        lampResponse.x * (min(max(pointLight, 0), 1.5) - min(max(pointLight - shadowed, 0), 1.5));
    float3 bodyPart = (lighting - withoutBody) * (surface - darknessColor.rgb);
    // At night the material's value also scatters blue light into the eye.
    // Otherwise even sky-exposed green grass has no blue channel to return.
    [branch] if (moonBounce.w != 0) {
        float skyAccess = saturate(color.a * materialColor.a * 1.7);
        // Upper faces see the most sky; trunks and walls keep at least a third of it on
        // their shaded sides so a tree line reads as wood rather than a black cut-out.
        float skyView = saturate(0.50 + dot(worldNormal, float3(-0.16, -0.20, 0.56)));
        float albedo = dot(color.rgb * materialColor.rgb, float3(0.25, 0.56, 0.19));
        float lamp = saturate(dot(lighting, float3(0.30, 0.55, 0.15)));
        float diffuseReturn = (0.15 + 0.85 * sqrt(saturate(albedo))) * sqrt(skyAccess);
        litColor += moonBounce.rgb * moonBounce.w * skyView * diffuseReturn * (1.0 - lamp);
    }
    [branch] if (lampGlass.x != 0) {
        float brightest = max(color.r,max(color.g,color.b));
        float pane = saturate((brightest - lampGlass.y) * 12.0);
        float layer = saturate(position.z - lampGlass.z + 1.0) * saturate(lampGlass.w - position.z + 1.0);
        float3 flame = saturate(color.rgb * 1.16 + float3(0.072, 0.040, 0.012));
        litColor = lerp(litColor, max(litColor,flame),lampGlass.x*pane*layer);
    }
    // Open upper faces darken when wet. At a shallow viewing angle those
    // same broad voxel faces return a little sky and light from nearby lamps.
    [branch] if (rainFilm.x != 0) {
        float wet = rainFilm.x * saturate((worldNormal.z - .55) * 3) * saturate((color.a - .48) * 2.4);
        float gaze = saturate(dot(worldNormal, cameraDirection * rsqrt(max(.001,dot(cameraDirection,cameraDirection)))));
        float reflection = (1 - gaze) * (1 - gaze);
        float3 skySheen = lerp(float3(.036,.063,.108),float3(.15,.18,.23),rainFilm.y);
        litColor = litColor * (1 - wet * .22) + wet * reflection * (skySheen + .045 * saturate(lighting));
    }
    // 2.2.17 (the player: "hard to see whats going on. Especially fighting green enemies and my character is
    // also green"): a creature's faces seen at a slant take a faint rim of its own colour (enemies warm,
    // the traveler cool), so a body reads against grass of the same green.
    [branch] if (rimLight.w > 0) {
        float3 toEye = cameraDirection * rsqrt(max(.0001, dot(cameraDirection, cameraDirection)));
        float edge = 1 - saturate(dot(worldNormal, toEye));
        litColor += rimLight.rgb * (edge * edge);
    }
    if (emitter) {
        float face = .88 + .10 * worldNormal.z + .035 * dot(worldNormal.xy,float2(.6,.8));
        litColor = surface * face;
        pointPart = 0;
        bodyPart = 0;
    }
    output.color.rgb = lerp(litColor, 1, white);
    output.color.a = color.a;
    output.pointShare = float4(max(pointPart, 0) * (1 - white), shadowBody.w);
    output.bodyShare = max(bodyPart, 0) * (1 - white);
    float4 mapped = float4(worldPosition, 1);
    output.sunMap = float3(dot(mapped, shadowU), dot(mapped, shadowV), dot(mapped, shadowD));
    // Patch 764: the cube is drawn from shadowPointColor.w over the light (NovaShadows.inl), so it is looked up from there.
    output.pointRay = ray - float3(0, 0, shadowPointColor.w);
    output.normal = 2 * normalize(mul(normal, (float3x3)worldViewMatrix));
    output.lightDirection = lightDirection;
    return output;
}
