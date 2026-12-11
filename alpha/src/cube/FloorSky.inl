// 2.2.12 floor skies (the player: "depending on the dungeon biome, they could have their own skybox so they don't
// even look like they're underground. Each biome should feel like its own natural ecosystem"). Included by
// GameControllerRender.cpp inside namespace cube, after the bloom and region light.
//
// A revision-7 town floor whose catalogue theme has an Open or Mist sky (deep_floors::skies, generated
// from C:\nova-wave\notes2211\tools\deep_floors_sky.py) is drawn as its own world:
//   - survey: the viewer's floor, its theme and its sky line (render only; the blocks, collision and the
//     server are untouched);
//   - grade: the dome's colours, the fog, the theme's direct and fill light and its light direction
//     replace the cavern gallery's;
//   - drawDome: on the background, with the fixed-function pipeline in the sky's view space (the stars'
//     and the sun's): stars, an aurora or nebula, planets, the theme's sun / giant / moon / eclipse /
//     sea-surface shimmer / lone star, clouds, and two rings of far silhouettes on the horizon;
//   - cut: while the terrain, plants, objects, creatures, particles and water are drawn, a user clip
//     plane (CubeShader::SkyCut) hides everything above the sky line, so the rock roof, the floors
//     above and the surface are not drawn. The cut stays over the arrival (the stair's Landing, the
//     cup and its lift) and opens beyond it, so the way back up keeps its rock and the land opens to
//     the sky ahead like a cave mouth. It follows the land's shared descent, and it never comes
//     within 14 blocks over the eye: a traveler who climbs a wall toward the hidden roof sees the
//     rock close in over them instead of looking into the cut;
//   - weather: ash, embers, snow, spores, bubbles, motes, pollen, dust, petals or fireflies around the
//     traveler, as the theme's air has them (ParticleLeaf falls or drifts lit; Firefly motes glow).
// NOVA_DISABLE=floor_sky gives the cavern of 2.2.11; NOVA_SCOPE(FloorSky) times the CPU side.
namespace floor_sky {
using V3 = plasma::Vector<3, float>;
constexpr float KeepHeight = 66.f;   // over the datum: above every roof (pitch-10 = 62), the cut stays shut
constexpr float EyeMargin = 14.f;    // the cut never comes nearer than this over the eye
constexpr float Pi = 3.14159265f;

struct State {
    bool active = false;
    int look = -1, floor = -1;
    const deep_floors::Sky *sky = nullptr;
    bool north = false;
    bool level = false;   // patch 712: a linked floor (laid out about its own origin, no shared descent)
    int origin = 0;       // the town-relative row of the floor's origin
    int townX = 0, townY = 0;
    float base = 0.f;     // the floor's datum (absolute z of its bed)
    float ahead = -1.f;   // y sign of the way the land runs out from the arrival
    V3 body{0, 0, 1};     // toward the light source drawn on the dome
    V3 light{0, 0, 1};    // the shader's light direction (raised so the ground takes it)
    float day = 0.f;      // 0..1
};

inline float ease(float t) { t = (std::min)(1.f, (std::max)(0.f, t)); return t * t * (3.f - 2.f * t); }
inline float unit(unsigned char c) { return float(c) / 255.f; }
inline unsigned mixHash(unsigned a, unsigned b) { return deep_floors::mix(a, b); }
inline float rnd(unsigned &s) { s = s * 1664525u + 1013904223u; return float(s >> 8) * (1.f / 16777216.f); }
inline D3DCOLOR argb(float a, float r, float g, float b)
{
    auto q = [](float v) { return (std::min)(255, (std::max)(0, int(v * 255.f + .5f))); };
    return D3DCOLOR_ARGB(q(a), q(r), q(g), q(b));
}
inline V3 color(const unsigned char c[3]) { return V3(unit(c[0]), unit(c[1]), unit(c[2])); }
inline V3 blend(const V3 &a, const V3 &b, float t)
{
    return V3(a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t);
}
// A direction from azimuth (degrees from "ahead", positive to the right as one faces ahead) and elevation.
inline V3 direction(const State &s, float azimuth, float elevation)
{
    const float a = azimuth * Pi / 180.f, e = elevation * Pi / 180.f;
    const float across = std::sin(a) * std::cos(e), along = std::cos(a) * std::cos(e);
    // Facing +y (ahead = 1) the right hand is +x; facing -y it is -x.
    return V3(across * -s.ahead, along * s.ahead, std::sin(e));
}

// The cut's absolute height over a row (FloorSkyLine.h: shut over the arrival, opening to the theme's
// sky line beyond it, ahead and behind, along the land's descent).
inline float cutHeight(const State &s, int y)
{
    return s.base + floor_sky_line::cut(s.north, y - s.townY - s.origin, s.sky->line, s.floor == 0 || s.level, s.level);
}

inline State survey(GameController &g, Zone *zone, bool mineAir, int floor, bool underwater)
{
    State s;
    if (!NOVA_ON(FloorSky) || !mineAir || underwater || !zone || !zone->m_cavernLandscape || g.m_mapOpen ||
        g.m_drawPlayerOnly || floor < 0 || floor >= zone->m_depthPlan.count || zone->m_depthTownX < 0)
        return s;
    // The theme is town_depths::lookOf's deal (a pure function of the town), remembered per floor.
    struct Seen { int x = -1, y = 0, salt = 0, count = 0, floor = -1, look = -1, skyFloor = -1; };
    static Seen seen;
    const int dealt = town_depths::dealSalt(zone->m_depthPlan); // 2.2.20: with the world's own seed
    if (seen.x != zone->m_depthTownX || seen.y != zone->m_depthTownY || seen.salt != dealt ||
        seen.count != zone->m_depthPlan.count || seen.floor != floor) {
        seen.x = zone->m_depthTownX; seen.y = zone->m_depthTownY; seen.salt = dealt;
        seen.count = zone->m_depthPlan.count; seen.floor = floor;
        const unsigned key = deep_floors::townKey(seen.x, seen.y, seen.salt);
        seen.look = deep_floors::themeOf(key, floor, seen.count);
        // A town shows one sky at most (the player: "a huge wow moment ... not a thing on every other floor").
        seen.skyFloor = deep_floors::skyFloorOf(key, seen.count);
    }
    if (seen.look < 0 || seen.look >= deep_floors::Count || seen.skyFloor != floor)
        return s;
    const auto &sky = deep_floors::skies[seen.look];
    if (sky.mode == deep_floors::SkyCave)
        return s;
    s.active = true;
    s.look = seen.look;
    s.floor = floor;
    s.sky = &sky;
    s.townX = zone->m_depthTownX;
    s.townY = zone->m_depthTownY;
    const auto frame = town_depths::floorFrame(*zone, floor);
    s.north = frame.north;
    s.level = frame.linked;
    s.origin = frame.origin;
    s.ahead = s.north ? 1.f : -1.f;
    // town_depths::base for a landscape floor: landToe (72) under the grade, then landPitch (72) a floor.
    s.base = float(zone->m_depthGrade - 72 - floor * 72);
    s.body = direction(s, float(sky.azimuth), float(sky.elevation));
    s.light = direction(s, float(sky.azimuth), (std::max)(38.f, float(sky.elevation)));
    s.day = float(sky.day) / 100.f;
    return s;
}

// The theme's light and air in place of the gallery's.
inline void grade(const State &s, plasma::Vector<4, float> &sky0, plasma::Vector<4, float> &sky1,
                  plasma::Vector<4, float> &sky2, plasma::Vector<4, float> &front, plasma::Vector<4, float> &back,
                  plasma::Vector<4, float> &fog, plasma::Vector<4, float> &ambient, V3 &lightDirection)
{
    const auto &k = *s.sky;
    const auto *mood=underland_light::mood(s.look);
    // CubeShader::setSky(sky0, sky1, sky2): the gradient's foot and top, then the pixel shaders' fog
    // (the horizon band and what the land fades into).
    for (int i = 0; i < 3; ++i) {
        sky0[i] = unit(k.horizon[i]);
        sky1[i] = unit(k.zenith[i]);
        sky2[i] = unit(k.fog[i]);
        fog[i] = unit(k.fog[i]);
        front[i] = 1.05f * unit(k.sun[i]);
        back[i] = unit(k.shade[i]);
        // Even under a visible sky the rock returns some of this floor's own light.
        if(mood)back[i]=.76f*back[i]+.24f*unit(mood->bounce[i]);
        ambient[i] = .40f * fog[i] + .55f * back[i];
    }
    lightDirection = s.light;
}
// Tells the chunk mesher which floor's rock to leave out (Chunk::skyHide): the open cells' roofs and all
// over the sky line, while the eye stays well under it. A traveler who climbs toward the hidden roof (or
// stands high on the stair over the land) gets the whole rock back, with only the clip plane's cut 14
// blocks over the eye, so nobody climbs into rock they cannot see. Kept while the map is open.
inline void publishHide(GameController &g, const State &s)
{
    if (g.m_mapOpen)
        return;
    static bool hiding = false;
    uint64_t key = 0;
    if (s.active) {
        const float eye = float(g.m_cameraPosition[2]);
        const float line = cutHeight(s, int(std::floor(float(g.m_cameraPosition[1]))));
        hiding = hiding ? eye < line - 8.f : eye < line - 14.f;
        if (hiding)
            key = floor_sky_line::pack(s.townX, s.townY, s.floor);
    } else {
        hiding = false;
    }
    Chunk::skyHide().store(key, std::memory_order_relaxed);
}
inline float sight(const State &s, float loaded) { return (std::min)(loaded, 1.6f*float(s.sky->sight)); }
inline float darkness(const State &s) { return 1.f - .85f * s.day; }
// How strongly the body throws bloom shafts, and their colour.
inline float shaft(const State &s, float tint[3])
{
    const auto &k = *s.sky;
    for (int i = 0; i < 3; ++i)
        tint[i] = unit(k.bodyColor[i]);
    switch (k.body) {
    case deep_floors::BodySun: return .55f + .45f * s.day;
    case deep_floors::BodyGiant: return .70f;
    case deep_floors::BodyShimmer: return 1.f;
    case deep_floors::BodyEclipse: return .55f;
    case deep_floors::BodyStar: return .40f;
    case deep_floors::BodyMoon: return .30f;
    case deep_floors::BodyPlanet: return .20f;
    default: return 0.f;
    }
}

// ---------------------------------------------------------------------------------------------------
// The dome. Everything is in the sky's view space (skyView: the camera's rotation, as the stars and the
// sun use), drawn without depth before the world, so the land covers whatever stands behind it.
struct SkyVertex { V3 position; D3DCOLOR color; };
struct Batch {
    std::vector<SkyVertex> v;
    void tri(const V3 &a, const V3 &b, const V3 &c, D3DCOLOR ca, D3DCOLOR cb, D3DCOLOR cc)
    {
        v.push_back({a, ca}); v.push_back({b, cb}); v.push_back({c, cc});
    }
    void quad(const V3 &a, const V3 &b, const V3 &c, const V3 &d, D3DCOLOR ca, D3DCOLOR cb, D3DCOLOR cc, D3DCOLOR cd)
    {
        tri(a, b, c, ca, cb, cc); tri(a, c, d, ca, cc, cd);
    }
    // Alpha's stepped-corner disc (the moon's), facing the screen.
    void disc(const V3 &at, float rx, float ry, D3DCOLOR edge, D3DCOLOR middle)
    {
        constexpr float u[] = {-.42f, .42f, 1.f, 1.f, .42f, -.42f, -1.f, -1.f, -.42f};
        constexpr float w[] = {-1.f, -1.f, -.42f, .42f, 1.f, 1.f, .42f, -.42f, -1.f};
        for (int i = 0; i < 8; ++i)
            tri(at, at + V3(rx * u[i], ry * w[i], 0), at + V3(rx * u[i + 1], ry * w[i + 1], 0), middle, edge, edge);
    }
    void draw(IDirect3DDevice9 *device)
    {
        if (v.size() >= 3) {
            device->DrawPrimitiveUP(D3DPT_TRIANGLELIST, UINT(v.size() / 3), v.data(), sizeof(SkyVertex));
            ::cube::nova_perf::countDraw();
        }
        v.clear();
    }
};

// Deterministic per theme: the stars and the two silhouette rings.
struct Star { V3 dir; float size, phase, bright; };
constexpr int RingSegments = 144;
struct Scene {
    int look = -1;
    float ahead = 0.f;
    std::vector<Star> stars;
    float ring[2][RingSegments]{};   // the far and the near ring's height (degrees) per segment
    float feature[2][RingSegments]{};  // the shape's own parts (spire, cap, tree, column, island, strand)
};

inline float ringNoise(unsigned seed, float x)
{
    const int i = int(std::floor(x));
    const float f = x - float(i);
    auto at = [&](int k) { return float(mixHash(seed, unsigned(k % RingSegments + RingSegments) % RingSegments) & 0xffff) / 65535.f; };
    const float t = f * f * (3.f - 2.f * f);
    return at(i) + (at(i + 1) - at(i)) * t;
}

inline void buildScene(Scene &scene, const State &s)
{
    const auto &k = *s.sky;
    scene.look = s.look;
    scene.ahead = s.ahead;
    unsigned seed = mixHash(0x5c1e5u, unsigned(s.look));
    scene.stars.clear();
    const int count = int(k.stars) * 3 / 2;
    for (int i = 0; i < count; ++i) {
        const float az = rnd(seed) * 2.f * Pi;
        const float z = .04f + .96f * std::sqrt(rnd(seed));
        const float r = std::sqrt((std::max)(0.f, 1.f - z * z));
        Star star;
        star.dir = V3(r * std::cos(az), r * std::sin(az), z);
        const float b = rnd(seed);
        star.size = .14f + .34f * b * b;
        star.phase = rnd(seed) * 6.28f;
        star.bright = .45f + .55f * rnd(seed);
        scene.stars.push_back(star);
    }
    for (int layer = 0; layer < 2; ++layer) {
        const unsigned ls = mixHash(seed, 77u + unsigned(layer));
        const float peak = float(k.skylineHeight) * (layer ? .72f : 1.f);
        for (int i = 0; i < RingSegments; ++i) {
            const float x = float(i);
            float h = 0.f, f = 0.f;
            const float n1 = ringNoise(ls, x / 9.f), n2 = ringNoise(ls ^ 0x9e37u, x / 3.f);
            const unsigned pick = mixHash(ls ^ 0x51u, unsigned(i));
            const float roll = float(pick & 0xffff) / 65535.f;
            switch (k.skyline) {
            case deep_floors::SkylineMountains: h = peak * (.30f + .55f * n1 + .15f * n2); break;
            case deep_floors::SkylinePeaks: {
                const float tooth = 1.f - std::fabs(2.f * (x / 6.f - std::floor(x / 6.f)) - 1.f);
                h = peak * (.25f + .45f * n1 + .30f * tooth * n2);
                break;
            }
            case deep_floors::SkylineMesas: {
                const float q = std::floor(ringNoise(ls, std::floor(x / 7.f) * 1.7f) * 3.f) / 3.f;
                h = peak * (.12f + .78f * q);
                break;
            }
            case deep_floors::SkylineSpires:
                h = peak * (.12f + .18f * n1);
                f = roll < .16f ? peak * (.55f + .45f * n2) : 0.f;
                break;
            case deep_floors::SkylineCaps:
                h = peak * (.10f + .16f * n1);
                f = roll < .12f ? peak * (.45f + .55f * n2) : 0.f;
                break;
            case deep_floors::SkylineTrees:
                h = peak * (.32f + .30f * n1 + .22f * n2);
                f = roll < .07f ? peak * (.80f + .35f * n2) : 0.f;
                break;
            case deep_floors::SkylineRuins:
                h = peak * (.14f + .20f * n1);
                f = roll < .14f ? peak * (.45f + .50f * n2) : 0.f;
                break;
            case deep_floors::SkylineIslands:
                h = 0.f;
                f = roll < .05f ? peak * (.40f + .60f * n2) : 0.f;
                break;
            case deep_floors::SkylineKelp:
                h = peak * .10f * n1;
                f = roll < .30f ? peak * (.35f + .65f * n2) : 0.f;
                break;
            default: break;
            }
            scene.ring[layer][i] = h;
            scene.feature[layer][i] = f;
        }
    }
}

inline void drawDome(GameController &g, IDirect3DDevice9 *device, const State &s, const plasma::Matrix<float> &skyView)
{
    if (!s.active)
        return;
    NOVA_SCOPE(FloorSky);
    static Scene scene;
    if (scene.look != s.look || scene.ahead != s.ahead)
        buildScene(scene, s);
    const auto &k = *s.sky;
    const float clock = float(g.m_world.m_clock % 3600000) / 1000.f;   // seconds, wrapped hourly
    const V3 zenith = color(k.zenith), horizon = color(k.horizon);
    auto at = [&](const V3 &dir, float r) { return skyView * (dir * r); };
    auto dome = [&](float azimuth, float elevation, float r) { return at(direction(s, azimuth, elevation), r); };
    // An absolute azimuth round the ring: segment i of RingSegments.
    auto ringPoint = [&](float i, float elevation, float r) { return dome(i * 360.f / float(RingSegments), elevation, r); };
    static Batch alpha, glow;
    device->SetTexture(0, nullptr);
    device->SetFVF(D3DFVF_XYZ | D3DFVF_DIFFUSE);
    device->SetRenderState(D3DRS_ALPHABLENDENABLE, TRUE);
    device->SetRenderState(D3DRS_SRCBLEND, D3DBLEND_SRCALPHA);
    device->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    auto flushGlow = [&]() {
        device->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_ONE);
        glow.draw(device);
        device->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
    };

    // The stars: steady points that breathe a little, fading into the horizon's haze.
    for (const auto &star : scene.stars) {
        const V3 c = at(star.dir, 100.f);
        if (c[2] <= 0.f)
            continue;
        const float fade = ease(star.dir[2] / .22f) * star.bright * (.82f + .18f * std::sin(clock * .7f + star.phase));
        const D3DCOLOR middle = argb(fade, 1.f, 1.f, 1.f), edge = argb(0.f, 1.f, 1.f, 1.f);
        const float r = star.size;
        alpha.tri(c + V3(-r, -r, 0), c + V3(r, -r, 0), c, edge, edge, middle);
        alpha.tri(c + V3(r, -r, 0), c + V3(r, r, 0), c, edge, edge, middle);
        alpha.tri(c + V3(r, r, 0), c + V3(-r, r, 0), c, edge, edge, middle);
        alpha.tri(c + V3(-r, r, 0), c + V3(-r, -r, 0), c, edge, edge, middle);
    }
    alpha.draw(device);

    // Patch 712 (the player, 2026-12-07: "just make the ceiling super high. But like glowing rocks in the ceiling too
    // for illumination"): a mist floor's roof is far out of sight overhead; its glowing rocks show through the
    // mist in clusters, in the floor's own light, each cluster breathing slowly: square stones with a soft halo.
    if (k.mode == deep_floors::SkyMist) {
        const V3 gc = color(k.sun), core = blend(gc, V3(1.f, 1.f, 1.f), .4f);
        unsigned seed = mixHash(0x9a11u, unsigned(s.look));
        for (int cluster = 0; cluster < 54; ++cluster) {
            const float azimuth = rnd(seed) * 360.f, elevation = 26.f + rnd(seed) * 62.f;
            const int rocks = 2 + int(rnd(seed) * 4.f);
            const float phase = rnd(seed) * 6.28f, bright = .5f + .5f * rnd(seed);
            for (int i = 0; i < rocks; ++i) {
                const float da = (rnd(seed) - .5f) * 8.f, de = (rnd(seed) - .5f) * 5.f, r = .4f + rnd(seed) * .85f;
                const V3 c = dome(azimuth + da, elevation + de, 100.f);
                if (c[2] <= 0.f)
                    continue;
                const float pulse = bright * ease((elevation + de - 18.f) / 14.f) * (.72f + .28f * std::sin(clock * .45f + phase + float(i)));
                const D3DCOLOR middle = argb(.42f * pulse, gc[0], gc[1], gc[2]), edge = argb(0.f, gc[0], gc[1], gc[2]);
                const float h = r * 3.4f;
                glow.tri(c + V3(-h, -h, 0), c + V3(h, -h, 0), c, edge, edge, middle);
                glow.tri(c + V3(h, -h, 0), c + V3(h, h, 0), c, edge, edge, middle);
                glow.tri(c + V3(h, h, 0), c + V3(-h, h, 0), c, edge, edge, middle);
                glow.tri(c + V3(-h, h, 0), c + V3(-h, -h, 0), c, edge, edge, middle);
                const D3DCOLOR stone = argb(pulse, core[0], core[1], core[2]);
                alpha.quad(c + V3(-r, -r, 0), c + V3(r, -r, 0), c + V3(r, r, 0), c + V3(-r, r, 0), stone, stone, stone, stone);
            }
        }
        flushGlow();
        alpha.draw(device);
    }

    // The aurora (or a starfield's nebula band): two curtains across the sky ahead, bright at the foot,
    // fading upward, slowly folding.
    if (k.aurora > 0) {
        const V3 ac = color(k.auroraColor);
        const float strength = float(k.aurora) / 255.f;
        for (int curtain = 0; curtain < 2; ++curtain) {
            const float centre = curtain ? 38.f : -24.f, span = curtain ? 110.f : 150.f;
            const float foot = curtain ? 26.f : 17.f, tall = curtain ? 16.f : 24.f;
            constexpr int Segments = 40;
            for (int i = 0; i < Segments; ++i) {
                const float t0 = float(i) / Segments, t1 = float(i + 1) / Segments;
                auto edgeAt = [&](float t, float &base, float &top, float &a) {
                    const float wave = std::sin(t * 9.f + clock * .21f + curtain * 2.f) * 3.5f +
                                       std::sin(t * 23.f - clock * .37f) * 1.2f;
                    base = foot + wave;
                    top = base + tall * (.75f + .25f * std::sin(t * 13.f + clock * .29f));
                    a = strength * .42f * std::sin(t * Pi) * (.78f + .22f * std::sin(t * 31.f + clock * 1.3f));
                };
                float b0, h0, a0, b1, h1, a1;
                edgeAt(t0, b0, h0, a0);
                edgeAt(t1, b1, h1, a1);
                const float z0 = centre - span * .5f + span * t0, z1 = centre - span * .5f + span * t1;
                const V3 top = blend(ac, V3(1.f, .55f, .85f), .35f);
                glow.quad(dome(z0, b0, 700.f), dome(z1, b1, 700.f), dome(z1, h1, 700.f), dome(z0, h0, 700.f),
                          argb(a0, ac[0], ac[1], ac[2]), argb(a1, ac[0], ac[1], ac[2]), argb(0.f, top[0], top[1], top[2]),
                          argb(0.f, top[0], top[1], top[2]));
                // The bright fringe at the foot.
                glow.quad(dome(z0, b0 - 1.2f, 700.f), dome(z1, b1 - 1.2f, 700.f), dome(z1, b1, 700.f), dome(z0, b0, 700.f),
                          argb(0.f, ac[0], ac[1], ac[2]), argb(0.f, ac[0], ac[1], ac[2]),
                          argb(a1 * .9f, ac[0], ac[1], ac[2]), argb(a0 * .9f, ac[0], ac[1], ac[2]));
            }
        }
        flushGlow();
    }

    // A shaded body: a disc with the night side slid across it, and a ring on some.
    auto sphere = [&](const V3 &dir, float r, const V3 &c, float lit, bool ring) {
        const V3 p = at(dir, 100.f);
        if (p[2] <= 0.f)
            return;
        glow.disc(p, r * 1.7f, r * 1.7f, argb(0.f, c[0], c[1], c[2]), argb(.16f, c[0], c[1], c[2]));
        alpha.disc(p, r, r, argb(1.f, c[0] * .92f, c[1] * .92f, c[2] * .92f), argb(1.f, c[0], c[1], c[2]));
        const V3 dark = blend(zenith, c, .18f);
        alpha.disc(p + V3(r * lit, r * .18f, 0), r * .96f, r * .96f, argb(.86f, dark[0], dark[1], dark[2]),
                   argb(.86f, dark[0], dark[1], dark[2]));
        if (ring) {
            constexpr int Steps = 24;
            const V3 rc = blend(c, V3(1, 1, 1), .35f);
            for (int i = 0; i < Steps; ++i) {
                const float a0 = 2.f * Pi * i / Steps, a1 = 2.f * Pi * (i + 1) / Steps;
                auto ringAt = [&](float a, float radius) {
                    const float x = std::cos(a) * radius, y = std::sin(a) * radius * .26f;
                    return p + V3(x * .96f - y * .28f, y * .96f + x * .28f, 0);   // tilted a little
                };
                alpha.quad(ringAt(a0, r * 1.45f), ringAt(a1, r * 1.45f), ringAt(a1, r * 2.0f), ringAt(a0, r * 2.0f),
                           argb(.55f, rc[0], rc[1], rc[2]), argb(.55f, rc[0], rc[1], rc[2]),
                           argb(.30f, rc[0], rc[1], rc[2]), argb(.30f, rc[0], rc[1], rc[2]));
            }
        }
    };
    // The planets (an orrery's turn slowly round the sky).
    if (k.planets > 0) {
        const V3 pc = color(k.planetColor);
        for (int i = 0; i < k.planets; ++i) {
            const bool orrery = k.planets >= 3;
            const float az = -55.f + 47.f * i + (orrery ? clock * (1.4f - .25f * i) : 0.f);
            const float el = 16.f + 13.f * float((i * 7) % 4) + (orrery ? 5.f * std::sin(clock * .05f + i) : 0.f);
            const V3 c(pc[(i + 0) % 3] * .6f + pc[0] * .4f, pc[(i + 1) % 3] * .6f + pc[1] * .4f, pc[(i + 2) % 3] * .6f + pc[2] * .4f);
            sphere(direction(s, az, el), 2.2f + 1.6f * float((i * 5) % 3), c, i % 2 ? -1.2f : 1.3f, i % 2 == 1);
        }
        flushGlow();
        alpha.draw(device);
    }

    // The light source.
    {
        const V3 bc = color(k.bodyColor);
        const V3 p = at(s.body, 100.f);
        const float r = float(k.size) / 10.f;
        if (p[2] > 0.f && r > 0.f) {
            const D3DCOLOR clear = argb(0.f, bc[0], bc[1], bc[2]);
            switch (k.body) {
            case deep_floors::BodySun:
                glow.disc(p, r * 4.2f, r * 4.2f, clear, argb(.20f, bc[0], bc[1], bc[2]));
                glow.disc(p, r * 2.1f, r * 2.1f, clear, argb(.38f, bc[0], bc[1], bc[2]));
                flushGlow();
                alpha.disc(p, r, r, argb(1.f, bc[0], bc[1], bc[2]), argb(1.f, 1.f, 1.f, .96f));
                break;
            case deep_floors::BodyGiant:
                glow.disc(p, r * 2.6f, r * 2.2f, clear, argb(.26f, bc[0], bc[1], bc[2]));
                flushGlow();
                alpha.disc(p, r, r, argb(.96f, bc[0] * .86f, bc[1] * .80f, bc[2] * .80f), argb(.98f, bc[0], bc[1], bc[2]));
                alpha.disc(p + V3(r * .2f, r * .25f, 0), r * .55f, r * .55f, argb(0.f, 1.f, .95f, .80f), argb(.30f, 1.f, .95f, .80f));
                break;
            case deep_floors::BodyMoon: {
                glow.disc(p, r * 2.3f, r * 2.3f, clear, argb(.22f, bc[0], bc[1], bc[2]));
                flushGlow();
                alpha.disc(p, r, r, argb(.96f, bc[0], bc[1], bc[2]), argb(.96f, bc[0], bc[1], bc[2]));
                const V3 sea = blend(bc, zenith, .30f);
                alpha.disc(p + V3(-r * .30f, r * .22f, 0), r * .28f, r * .24f, argb(.8f, sea[0], sea[1], sea[2]), argb(.8f, sea[0], sea[1], sea[2]));
                alpha.disc(p + V3(r * .34f, -r * .18f, 0), r * .20f, r * .20f, argb(.7f, sea[0], sea[1], sea[2]), argb(.7f, sea[0], sea[1], sea[2]));
                alpha.disc(p + V3(r * .05f, -r * .46f, 0), r * .14f, r * .12f, argb(.6f, sea[0], sea[1], sea[2]), argb(.6f, sea[0], sea[1], sea[2]));
                break;
            }
            case deep_floors::BodyEclipse: {
                const float breath = .85f + .15f * std::sin(clock * .4f);
                glow.disc(p, r * 2.9f, r * 2.9f, clear, argb(.22f * breath, bc[0], bc[1], bc[2]));
                glow.disc(p, r * 1.45f, r * 1.45f, clear, argb(.75f * breath, bc[0], bc[1], bc[2]));
                flushGlow();
                const V3 dark = zenith * .5f;
                alpha.disc(p, r, r, argb(1.f, dark[0], dark[1], dark[2]), argb(1.f, dark[0], dark[1], dark[2]));
                break;
            }
            case deep_floors::BodyShimmer: {
                // The bright face of the water far overhead, with slow rays falling from it.
                glow.disc(p, r, r, clear, argb(.34f, bc[0], bc[1], bc[2]));
                glow.disc(p, r * .45f, r * .45f, clear, argb(.42f, bc[0], bc[1], bc[2]));
                for (int ray = 0; ray < 11; ++ray) {
                    const float az = float(ray) * 32.7f + 8.f * std::sin(clock * .11f + ray);
                    const float width = 1.6f + .9f * std::sin(ray * 1.7f);
                    const float a = .10f + .06f * std::sin(clock * .5f + ray * 2.1f);
                    glow.quad(dome(az - width * .2f, 80.f, 600.f), dome(az + width * .2f, 80.f, 600.f),
                              dome(az + width, 22.f, 600.f), dome(az - width, 22.f, 600.f),
                              argb(a, bc[0], bc[1], bc[2]), argb(a, bc[0], bc[1], bc[2]), clear, clear);
                }
                flushGlow();
                break;
            }
            case deep_floors::BodyStar: {
                glow.disc(p, r * 3.f, r * 3.f, clear, argb(.30f, bc[0], bc[1], bc[2]));
                const float len = r * 7.f, thin = r * .22f;
                const D3DCOLOR hot = argb(.55f, bc[0], bc[1], bc[2]);
                glow.quad(p + V3(-len, 0, 0), p + V3(0, -thin, 0), p + V3(len, 0, 0), p + V3(0, thin, 0), clear, hot, clear, hot);
                glow.quad(p + V3(0, -len, 0), p + V3(thin, 0, 0), p + V3(0, len, 0), p + V3(-thin, 0, 0), clear, hot, clear, hot);
                flushGlow();
                alpha.disc(p, r, r, argb(1.f, bc[0], bc[1], bc[2]), argb(1.f, 1.f, 1.f, 1.f));
                break;
            }
            case deep_floors::BodyPlanet:
                sphere(s.body, r, bc, 1.25f, true);
                flushGlow();
                break;
            default: break;
            }
            alpha.draw(device);
        }
    }

    // Clouds: flat stepped banks in the theme's colour, drifting slowly along the sky.
    if (k.clouds > 0) {
        const V3 cc = color(k.cloudColor), under = blend(cc, zenith, .25f);
        const int count = 3 + int(k.clouds) / 9;
        unsigned seed = mixHash(0xc10du, unsigned(s.look));
        for (int i = 0; i < count; ++i) {
            const float az0 = rnd(seed) * 360.f, el = 7.f + 30.f * rnd(seed) * rnd(seed) + 4.f;
            const float width = 9.f + 16.f * rnd(seed), depth = 1.4f + 2.2f * rnd(seed);
            const float a = (.45f + .40f * float(k.clouds) / 255.f) * (.75f + .25f * rnd(seed));
            const float az = az0 + clock * (.08f + .05f * rnd(seed));
            const float w = width / std::cos(el * Pi / 180.f);
            for (int step = 0; step < 3; ++step) {
                const float inset = w * (.10f + .18f * step) * (step == 1 ? .4f : 1.f);
                const float lo = el + depth * step * .45f, hi = lo + depth * (step == 2 ? .5f : .65f);
                const V3 c = step ? cc : under;
                const D3DCOLOR col = argb(a, c[0], c[1], c[2]);
                alpha.quad(dome(az - w * .5f + inset, lo, 640.f), dome(az + w * .5f - inset * .7f, lo, 640.f),
                           dome(az + w * .5f - inset * .7f, hi, 640.f), dome(az - w * .5f + inset, hi, 640.f), col, col, col, col);
            }
        }
        alpha.draw(device);
    }

    // The far silhouettes: a pale far ring and a darker near one, rising from below the horizon.
    if (k.skyline != deep_floors::SkylineNone) {
        const V3 sc = color(k.skylineColor);
        for (int layer = 0; layer < 2; ++layer) {
            const V3 c = blend(sc, horizon, layer ? .22f : .58f);
            const D3DCOLOR col = argb(1.f, c[0], c[1], c[2]);
            const float r = layer ? 820.f : 950.f, low = -6.f;
            const float sway = std::sin(clock * .6f + layer) * .5f;
            for (int i = 0; i < RingSegments; ++i) {
                const int j = (i + 1) % RingSegments;
                const float h0 = scene.ring[layer][i], h1 = scene.ring[layer][j];
                const float x0 = float(i) + layer * .5f, x1 = x0 + 1.f;
                const bool flat = k.skyline == deep_floors::SkylineMesas;
                if (h0 > 0.f || h1 > 0.f)
                    alpha.quad(ringPoint(x0, low, r), ringPoint(x1, low, r), ringPoint(x1, flat ? h0 : h1, r),
                               ringPoint(x0, h0, r), col, col, col, col);
                const float f = scene.feature[layer][i];
                if (f <= 0.f)
                    continue;
                const float mid = x0 + .5f;
                switch (k.skyline) {
                case deep_floors::SkylineSpires:   // a needle on a broad foot
                    alpha.quad(ringPoint(mid - .45f, h0, r), ringPoint(mid + .45f, h0, r), ringPoint(mid + .08f, f, r),
                               ringPoint(mid - .08f, f, r), col, col, col, col);
                    break;
                case deep_floors::SkylineCaps:     // a stalk under a broad cap
                    alpha.quad(ringPoint(mid - .12f, low, r), ringPoint(mid + .12f, low, r), ringPoint(mid + .12f, f, r),
                               ringPoint(mid - .12f, f, r), col, col, col, col);
                    alpha.quad(ringPoint(mid - .9f, f - 1.2f, r), ringPoint(mid + .9f, f - 1.2f, r),
                               ringPoint(mid + .55f, f + .9f, r), ringPoint(mid - .55f, f + .9f, r), col, col, col, col);
                    break;
                case deep_floors::SkylineTrees:    // a tall tree over the wood
                    alpha.quad(ringPoint(mid - .07f, low, r), ringPoint(mid + .07f, low, r), ringPoint(mid + .07f, f * .7f, r),
                               ringPoint(mid - .07f, f * .7f, r), col, col, col, col);
                    alpha.quad(ringPoint(mid - .55f, f * .55f, r), ringPoint(mid + .55f, f * .55f, r),
                               ringPoint(mid + .35f, f, r), ringPoint(mid - .35f, f, r), col, col, col, col);
                    break;
                case deep_floors::SkylineRuins:    // a broken column, some with their lintel
                    alpha.quad(ringPoint(mid - .14f, low, r), ringPoint(mid + .14f, low, r), ringPoint(mid + .14f, f, r),
                               ringPoint(mid - .14f, f * .94f, r), col, col, col, col);
                    if ((i & 3) == 1)
                        alpha.quad(ringPoint(mid - .2f, f - .5f, r), ringPoint(mid + 1.4f, f - .5f, r),
                                   ringPoint(mid + 1.4f, f, r), ringPoint(mid - .2f, f, r), col, col, col, col);
                    break;
                case deep_floors::SkylineIslands: {   // a floating isle: a flat top over a hanging root of rock
                    const float bob = std::sin(clock * .15f + i) * .4f;
                    const float top = f + bob, under = top - 1.6f - f * .25f;
                    alpha.quad(ringPoint(mid - 1.6f, top, r), ringPoint(mid + 1.6f, top, r), ringPoint(mid + 1.1f, top - .6f, r),
                               ringPoint(mid - 1.2f, top - .6f, r), col, col, col, col);
                    alpha.tri(ringPoint(mid - 1.2f, top - .6f, r), ringPoint(mid + 1.1f, top - .6f, r),
                              ringPoint(mid + .1f, under, r), col, col, col);
                    break;
                }
                case deep_floors::SkylineKelp: {   // a tall swaying strand
                    float prev = low, lean = 0.f;
                    for (int part = 1; part <= 4; ++part) {
                        const float hh = low + (f - low) * part / 4.f;
                        const float next = std::sin(part * .9f + i) * .25f + sway * part * .18f;
                        alpha.quad(ringPoint(mid - .1f + lean, prev, r), ringPoint(mid + .1f + lean, prev, r),
                                   ringPoint(mid + .1f + next, hh, r), ringPoint(mid - .1f + next, hh, r), col, col, col, col);
                        prev = hh; lean = next;
                    }
                    break;
                }
                default: break;
                }
            }
        }
        alpha.draw(device);
    }
    device->SetRenderState(D3DRS_DESTBLEND, D3DBLEND_INVSRCALPHA);
}

// ---------------------------------------------------------------------------------------------------
// The cut: the clip heights round the land, held for the frame (CubeShader keeps a pointer to it).
inline const CubeShader::SkyCut *cut(GameController &g, const State &s, const plasma::Matrix<float> &projection,
                                     const plasma::Matrix<float> &view)
{
    if (!s.active)
        return nullptr;
    constexpr int Count = 161;   // 1,280 rows centred on the town
    static float heights[Count];
    static CubeShader::SkyCut result;
    // Patch 712: a linked floor's land runs up to a thousand rows one way from its own origin.
    result.y0 = s.townY + s.origin + (s.level ? int(s.ahead) * 400 : 0) - (Count / 2) * CubeShader::SkyCut::Step;
    for (int i = 0; i < Count; ++i)
        heights[i] = cutHeight(s, result.y0 + i * CubeShader::SkyCut::Step);
    result.heights = heights;
    result.count = Count;
    result.originY = float(g.m_drawOriginY);
    result.floorZ = float(g.m_cameraPosition[2]) + EyeMargin;
    result.fixedY = float(g.m_cameraPosition[1]) + result.originY;
    plasma::Matrix<float> inverse = projection * view;
    if (!inverse.invert())
        return nullptr;
    for (int i = 0; i < 16; ++i)
        result.inverse[i] = inverse[i];
    return &result;
}

// ---------------------------------------------------------------------------------------------------
// The weather of the theme's air, round the traveler (client particles; no rand() draw).
inline void weather(GameController &g, const State &s)
{
    if (!s.active || !g.m_player || s.sky->weather == deep_floors::WeatherNone || s.sky->rate == 0)
        return;
    NOVA_SCOPE(FloorSky);
    static int lastTick = 0;
    const int tick = g.m_world.m_clock / 100;
    if (tick == lastTick)
        return;
    lastTick = tick;
    const auto &k = *s.sky;
    static unsigned seed = 0x9e3779b9u;
    seed ^= unsigned(tick) * 0x85ebca6bu;
    const auto &body = g.m_player->m_entityData;
    const float px = float(body.position[0]), py = float(body.position[1]);
    const float feet = float(body.position[2]) - body.appearance.size[2] * .5f;
    const float eye = float(g.m_cameraPosition[2]);
    // About rate/33 motes a tick (a tenth of a second), at most 4.
    float want = float(k.rate) / 33.f;
    int n = int(want);
    if (rnd(seed) < want - float(n))
        ++n;
    n = (std::min)(n, 4);
    const V3 c = color(k.weatherColor);
    for (int q = 0; q < n; ++q) {
        Particle p;
        p.age = 0;
        p.motionDisabled = 0;
        p.matrix.identity();
        const float x = px + 22.f * (2.f * rnd(seed) - 1.f), y = py + 22.f * (2.f * rnd(seed) - 1.f);
        float z = feet;
        V3 velocity(0, 0, 0);
        const float drift = 2.f * rnd(seed) - 1.f, drift2 = 2.f * rnd(seed) - 1.f;
        p.type = ParticleLeaf;
        p.collidesWithBlocks = true;
        p.color = plasma::Vector<4, float>(c[0], c[1], c[2], 1.f);
        p.spin = V3(0, 0, 0);
        switch (k.weather) {
        case deep_floors::WeatherAsh:
            z = eye + 9.f + 7.f * rnd(seed); velocity = V3(.45f + .2f * drift, .2f * drift2, -1.05f);
            p.size = .07f + .05f * rnd(seed); p.lifetime = 9000; p.spin = V3(40.f * drift, 30.f * drift2, 0);
            break;
        case deep_floors::WeatherSnow:
            z = eye + 9.f + 7.f * rnd(seed); velocity = V3(.25f + .2f * drift, .12f * drift2, -1.35f);
            p.size = .09f + .04f * rnd(seed); p.lifetime = 9000;
            break;
        case deep_floors::WeatherBubbles:
            z = feet - .5f + 2.5f * rnd(seed); velocity = V3(.06f * drift, .06f * drift2, 1.1f + .4f * rnd(seed));
            p.size = .09f + .09f * rnd(seed); p.lifetime = 5000; p.color[3] = .8f;
            break;
        case deep_floors::WeatherPollen:
            z = feet + 1.f + 5.f * rnd(seed); velocity = V3(.30f + .1f * drift, .14f * drift2, -.04f + .08f * drift);
            p.size = .045f; p.lifetime = 6000; p.collidesWithBlocks = false;
            break;
        case deep_floors::WeatherDust:
            z = feet + 4.f * rnd(seed); velocity = V3(1.1f + .3f * drift, .35f * drift2, .02f);
            p.size = .045f; p.lifetime = 4000; p.collidesWithBlocks = false;
            break;
        case deep_floors::WeatherPetals:
            z = eye + 6.f + 6.f * rnd(seed); velocity = V3(.40f + .15f * drift, .2f * drift2, -.62f);
            p.size = .11f; p.lifetime = 8000; p.spin = V3(70.f * drift, 50.f * drift2, 30.f);
            p.matrix.scale(1.f, .62f, .16f);
            break;
        default: {
            // The glowing motes (no gravity; ecology::Firefly glow and blink): embers rise, spores drift up,
            // the void's motes and the fireflies wander.
            p.type = ecology::Firefly;
            p.collidesWithBlocks = false;
            p.color[3] = .55f;
            if (k.weather == deep_floors::WeatherEmbers) {
                z = feet - 1.f + 4.f * rnd(seed); velocity = V3(.2f * drift, .2f * drift2, .8f + .5f * rnd(seed));
                p.size = .06f; p.lifetime = 3600; p.color[3] = .85f;
            } else if (k.weather == deep_floors::WeatherSpores) {
                z = feet + 5.f * rnd(seed); velocity = V3(.08f * drift, .08f * drift2, .22f + .1f * rnd(seed));
                p.size = .07f; p.lifetime = 5200;
            } else if (k.weather == deep_floors::WeatherFireflies) {
                z = feet + .5f + 2.5f * rnd(seed); velocity = V3(.22f * drift, .22f * drift2, .06f * drift);
                p.size = .08f; p.lifetime = 4200; p.color[3] = .9f;
            } else {
                z = feet + 1.f + 8.f * rnd(seed); velocity = V3(.14f * drift, .14f * drift2, .05f * drift2);
                p.size = .08f; p.lifetime = 6400; p.color[3] = .5f;
            }
            break;
        }
        }
        p.position = plasma::Vector<3, Fixed>(Fixed(x), Fixed(y), Fixed(z));
        p.startPosition = p.position;
        p.velocity = velocity;
        p.rotation = V3(0, 0, 360.f * rnd(seed));
        // Only into open air: never inside rock or under the floor. What falls out of the sky falls only
        // where the sky is open (not under the arrival's rock).
        const Block at = g.m_world.getBlock(int(std::floor(x)), int(std::floor(y)), int(std::floor(z)), nullptr);
        if (at.isSolid())
            continue;
        const bool falls = k.weather == deep_floors::WeatherAsh || k.weather == deep_floors::WeatherSnow ||
                           k.weather == deep_floors::WeatherPetals;
        if (falls && cutHeight(s, int(std::floor(y))) > s.base + KeepHeight)
            continue;
        g.m_particles.push_front(p);
    }
}
}   // namespace floor_sky
