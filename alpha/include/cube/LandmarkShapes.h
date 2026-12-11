#pragma once
// 2.2.40 world-scale landmarks (WorldLandmarks.h, notes2240\landmarks.md): the voxel shapes.
//
// Pure geometry in a site's local frame: +v runs from the approach into the site, u across it, and
// h is an absolute block height. Header-only and free of World, so the zone builder
// (WorldLandmarks.cpp) and the offline probe (notes2240\landmarks-probe) draw the very same blocks.
//   Sink:   void put(int u, int v, int h, int mat);   void feature(int what, int u, int v, int h, int arg);
//   Ground: int operator()(int u, int v)  the top solid ground block of a column (trees left out).
// put() calls apply in order, a later one wins; Clear makes air, Keep does nothing. Every shape is
// one connected body standing on its ground (the Hanging Keep is one body hanging in the air, as the
// sky islands do), built column by column so no stone is ever left hanging on its own.
#include "cube/WollayLands.h"
#include <algorithm>
#include <cmath>

namespace cube { namespace landmarks { namespace shape {

enum Mat {
    Keep, Clear, Bark, BarkDark, Leaf, LeafLight, LeafGold, Wood, WoodDark, Rope, Stone, StoneDark, StoneMoss,
    Rock, RockDark, Dirt, Turf, Bone, BoneDark, Horn, Iron, Rust, Thatch, MatCount
};
// Features the builder turns into lamps, chests and resident creatures (arg: Reward or Resident).
enum Feature { Lamp, Chest, Resident };
enum Reward { StairReward, KeepReward };
enum ResidentKind { Owl, Parrot, Squirrel, Monkey };

struct Rgb { unsigned char r, g, b; };
inline Rgb color(int m, unsigned salt)
{
    // Alpha's soft, saturated voxel palette: warm bark and planks, two greens and a rare gold leaf,
    // pale weathered stone with darker courses, ivory bone.
    static const Rgb table[MatCount] = {
        {0, 0, 0}, {0, 0, 0}, {106, 77, 52}, {80, 58, 41}, {58, 126, 60}, {90, 156, 72}, {184, 166, 72},
        {152, 113, 72}, {112, 81, 53}, {180, 154, 104}, {172, 166, 152}, {130, 126, 119}, {112, 136, 92},
        {118, 110, 100}, {90, 86, 82}, {120, 91, 63}, {98, 142, 70}, {230, 220, 192}, {200, 185, 152},
        {126, 109, 92}, {94, 89, 92}, {140, 86, 55}, {188, 162, 96}};
    const Rgb c = table[m < 0 || m >= MatCount ? 0 : m];
    const int s = int(salt % 11u) - 5;
    auto ch = [s](unsigned char x) { return static_cast<unsigned char>(std::clamp(int(x) + s, 0, 255)); };
    return {ch(c.r), ch(c.g), ch(c.b)};
}
inline unsigned hash3(unsigned key, int x, int y, int z) { return wollay::landHash(key ^ (unsigned(z) * 0x2c1b3c6du), x, y); }
// The structural kinds: Bark and Leaf types are tree blocks, Rock and Dirt natural ground, Turf grass.
inline bool solid(int m) { return m > Clear && m < MatCount; }

constexpr float Pi = 3.14159265f, Tau = 6.2831853f;
inline float wrap(float a)
{
    a = std::fmod(a, Tau);
    return a < 0.f ? a + Tau : a;
}

struct P3 { float u, v, h; };
// A tapered tube between two points (radii never below .9, so a diagonal stays face-connected).
template <class S, class F> void tube(S &s, P3 a, P3 b, float ra, float rb, F pick)
{
    ra = (std::max)(ra, .9f); rb = (std::max)(rb, .9f);
    const float r = (std::max)(ra, rb);
    const int u0 = int(std::floor((std::min)(a.u, b.u) - r)), u1 = int(std::ceil((std::max)(a.u, b.u) + r));
    const int v0 = int(std::floor((std::min)(a.v, b.v) - r)), v1 = int(std::ceil((std::max)(a.v, b.v) + r));
    const int h0 = int(std::floor((std::min)(a.h, b.h) - r)), h1 = int(std::ceil((std::max)(a.h, b.h) + r));
    const float dx = b.u - a.u, dy = b.v - a.v, dz = b.h - a.h, len2 = dx * dx + dy * dy + dz * dz;
    for (int u = u0; u <= u1; ++u)
        for (int v = v0; v <= v1; ++v)
            for (int h = h0; h <= h1; ++h) {
                float t = len2 > 0.f ? ((u - a.u) * dx + (v - a.v) * dy + (h - a.h) * dz) / len2 : 0.f;
                t = std::clamp(t, 0.f, 1.f);
                const float px = a.u + dx * t - u, py = a.v + dy * t - v, pz = a.h + dz * t - h, rr = ra + (rb - ra) * t;
                if (px * px + py * py + pz * pz <= rr * rr) s.put(u, v, h, pick(u, v, h, t));
            }
}
// A curve drawn as a chain of tubes: at(t) for t in [0, 1], radius from r0 to r1.
template <class S, class C, class F> void curve(S &s, C at, int steps, float r0, float r1, F pick)
{
    P3 last = at(0.f);
    for (int i = 1; i <= steps; ++i) {
        const float t0 = float(i - 1) / steps, t1 = float(i) / steps;
        const P3 next = at(t1);
        tube(s, last, next, r0 + (r1 - r0) * t0, r0 + (r1 - r0) * t1, [&](int u, int v, int h, float t) {
            return pick(u, v, h, t0 + (t1 - t0) * t);
        });
        last = next;
    }
}
// A lumpy ellipsoid. The lumps are smooth (products of sines), so the body stays one piece.
template <class S, class F> void blob(S &s, P3 c, float ru, float rv, float rh, unsigned key, F pick)
{
    const float k1 = float(key % 97u) * .1f, k2 = float((key >> 8) % 89u) * .1f, k3 = float((key >> 16) % 83u) * .1f;
    for (int u = int(std::floor(c.u - ru * 1.2f)); u <= int(std::ceil(c.u + ru * 1.2f)); ++u)
        for (int v = int(std::floor(c.v - rv * 1.2f)); v <= int(std::ceil(c.v + rv * 1.2f)); ++v)
            for (int h = int(std::floor(c.h - rh * 1.2f)); h <= int(std::ceil(c.h + rh * 1.2f)); ++h) {
                const float du = (u - c.u) / ru, dv = (v - c.v) / rv, dh = (h - c.h) / rh;
                const float lump = .14f * std::sin(u * .55f + k1) * std::sin(v * .5f + k2) + .1f * std::sin(h * .7f + k3 + u * .2f);
                if (du * du + dv * dv + dh * dh <= 1.f + lump) s.put(u, v, h, pick(u, v, h, dh));
            }
}

struct Site {
    unsigned key = 0;
    int base = 0, a = 0, b = 0;
};

// ===================================================================================== Elder Tree
// A tree older than any road: buttress roots, a ridged trunk with a plank spiral round it up to the
// Nest Ring (a deck of twig huts, lanterns and canopy creatures), limbs carrying great leaf
// clusters, and a second spiral up through the crown to a lookout above the leaves.
constexpr int TreePitch = 26, TreeRing = 63, TreeTop = 103, TreeLook = 104, TreeReach = 50;
inline float trunkRadius(int hr)
{
    if (hr < 0) hr = 0;
    if (hr > 70) return (std::max)(1.8f, 6.2f - float(hr - 70) * .14f);
    return 6.2f + 3.2f * std::exp(-float(hr) / 7.f) + float(70 - hr) * .028f;
}
// The two spirals start on the approach side (-v) and across the ring.
constexpr float TreeLowStart = -Pi / 2.f, TreeHighStart = Pi / 2.f;
template <class S, class G> void tree(const Site &p, G &ground, S &s)
{
    const unsigned key = p.key;
    const int g0 = p.base;
    auto leaf = [&](int u, int v, int h, float up) {
        const unsigned n = hash3(key, u, v, h);
        if (n % 31u == 0) return int(LeafGold);
        return up > .3f || n % 7u == 0 ? int(LeafLight) : int(Leaf);
    };
    auto wood = [&](int u, int v, int h, float) { return hash3(key, u, v, h) % 5u == 0 ? int(BarkDark) : int(Bark); };
    // The limbs leave the trunk midway between two turns of the upper spiral, so its stair never cuts one.
    struct Limb { float a, hs, len, r; int side; };
    Limb limbs[7];
    for (int i = 0; i < 7; ++i) {
        const unsigned n = hash3(key, i, 7, 3);
        Limb &l = limbs[i];
        l.a = TreeHighStart + Tau * (float(i) + .15f + float(n % 70u) * .01f) / 7.f;
        const float phase = wrap(l.a - TreeHighStart) / Tau;
        l.hs = float(TreeRing + 1) + (phase - 1.f) * TreePitch + TreePitch * .5f;
        if (l.hs < 68.f) l.hs += TreePitch;
        l.len = 25.f + float((n >> 8) % 9u);
        l.r = 10.f + float((n >> 12) % 6u) * .5f;
        l.side = (n >> 20) & 1u ? 1 : -1;
    }
    // 1. Leaves: the crown round the trunk top and a cluster at the end of every limb and fork.
    blob(s, {0.f, 0.f, float(g0 + 92)}, 18.f, 18.f, 10.5f, key, leaf);
    for (int i = 0; i < 7; ++i) {
        const Limb &l = limbs[i];
        const float ca = std::cos(l.a), sa = std::sin(l.a);
        blob(s, {ca * l.len, sa * l.len, float(g0) + l.hs + l.len * .42f + 2.f}, l.r, l.r, l.r * .6f, key + unsigned(i) * 977u, leaf);
        const float fa = l.a + .6f * float(l.side), fl = l.len * .5f;
        const P3 fork{ca * l.len * .55f, sa * l.len * .55f, float(g0) + l.hs + l.len * .55f * .42f};
        blob(s, {fork.u + std::cos(fa) * fl, fork.v + std::sin(fa) * fl, fork.h + fl * .7f + 1.5f}, 6.5f, 6.5f, 4.2f,
             key + unsigned(i) * 131u + 7u, leaf);
    }
    // 2. The limbs and their forks.
    for (int i = 0; i < 7; ++i) {
        const Limb &l = limbs[i];
        const float ca = std::cos(l.a), sa = std::sin(l.a);
        const P3 root{0.f, 0.f, float(g0) + l.hs}, end{ca * l.len, sa * l.len, float(g0) + l.hs + l.len * .42f};
        tube(s, root, end, 2.8f, 1.3f, wood);
        const float fa = l.a + .6f * float(l.side), fl = l.len * .5f;
        const P3 fork{ca * l.len * .55f, sa * l.len * .55f, float(g0) + l.hs + l.len * .55f * .42f};
        tube(s, fork, {fork.u + std::cos(fa) * fl, fork.v + std::sin(fa) * fl, fork.h + fl * .7f}, 1.6f, .9f, wood);
    }
    // 3. The trunk: ridged bark, darker in the grooves, standing on the lowest ground under it.
    for (int u = -13; u <= 13; ++u)
        for (int v = -13; v <= 13; ++v) {
            const float d = std::sqrt(float(u * u + v * v)), th = std::atan2(float(v), float(u));
            if (d > 12.5f) continue;
            const int lo = (std::min)(ground(u, v), g0) - 3;
            for (int h = lo; h <= g0 + TreeTop; ++h) {
                const int hr = h - g0;
                const float ridge = std::sin(7.f * th + float(hr) * .08f);
                if (d > trunkRadius(hr) + .45f * ridge) continue;
                s.put(u, v, h, ridge < -.5f || hash3(key, u, v, h) % 41u == 0 ? BarkDark : Bark);
            }
        }
    // 4. Buttress roots between the spiral's foot and its first turn, sinking into the ground.
    for (int i = 0; i < 7; ++i) {
        const unsigned n = hash3(key, i, 11, 5);
        const float a = TreeLowStart + Tau * (float(i) + .5f) / 7.f + (float(n % 21u) - 10.f) * .01f;
        const float len = 13.f + float((n >> 6) % 7u), ca = std::cos(a), sa = std::sin(a);
        for (int u = -26; u <= 26; ++u)
            for (int v = -26; v <= 26; ++v) {
                const float along = u * ca + v * sa, across = std::abs(-u * sa + v * ca);
                if (along < 3.f || along > 3.f + len) continue;
                const float t = (along - 3.f) / len, half = 2.4f * (1.f - t) + .7f;
                if (across > half) continue;
                const int top = g0 + int(std::floor(9.f * std::pow(1.f - t, 1.6f) * (1.f - .35f * across / half))) - 1;
                const int gr = ground(u, v);
                if (top < gr - 1) continue;
                for (int h = gr - 3; h <= top; ++h) s.put(u, v, h, h == top && (n >> 12) % 3u == 0 ? BarkDark : Bark);
            }
    }
    // 5. The Nest Ring: a plank deck round the trunk on struts, and the lookout deck on top.
    const float ringR = trunkRadius(TreeRing);
    for (int j = 0; j < 8; ++j) {
        const float a = TreeLowStart + Pi / 8.f + float(j) * Pi / 4.f, ca = std::cos(a), sa = std::sin(a);
        const float r0 = trunkRadius(TreeRing - 11) - .5f;
        tube(s, {ca * r0, sa * r0, float(g0 + TreeRing - 11)}, {ca * (ringR + 8.f), sa * (ringR + 8.f), float(g0 + TreeRing - 2)}, .9f, .9f,
             [](int, int, int, float) { return int(WoodDark); });
    }
    for (int u = -19; u <= 19; ++u)
        for (int v = -19; v <= 19; ++v) {
            const float d = std::sqrt(float(u * u + v * v));
            if (d > ringR - .5f && d <= ringR + 9.5f) {
                s.put(u, v, g0 + TreeRing - 1, WoodDark);
                s.put(u, v, g0 + TreeRing, (int(std::floor(d)) & 1) ? WoodDark : Wood);
            } else if (d > ringR + 9.5f && d <= ringR + 10.5f) {
                s.put(u, v, g0 + TreeRing - 1, WoodDark);
                s.put(u, v, g0 + TreeRing, WoodDark);
                s.put(u, v, g0 + TreeRing + 1, Wood);
            }
            if (d <= 4.5f) s.put(u, v, g0 + TreeTop, WoodDark);
            if (d <= 5.5f) s.put(u, v, g0 + TreeLook, d > 2.5f && (int(std::floor(d * 2.f)) & 1) ? WoodDark : Wood);
            else if (d <= 6.5f) { s.put(u, v, g0 + TreeLook, WoodDark); s.put(u, v, g0 + TreeLook + 1, Wood); }
            if (d <= 6.5f) for (int h = 1; h <= 5; ++h) if (d <= 5.5f || h > 1) s.put(u, v, g0 + TreeLook + h, Clear);
        }
    // 6. The spirals: headroom first (it carves the stairwells through the decks and the crown).
    auto spiral = [&](float start, int from, int to, bool planks) {
        for (int u = -18; u <= 18; ++u)
            for (int v = -18; v <= 18; ++v) {
                const float d = std::sqrt(float(u * u + v * v)), phase = wrap(std::atan2(float(v), float(u)) - start) / Tau;
                for (int k = 0; k < 4; ++k) {
                    const int hr = from + int(std::floor((phase + float(k)) * TreePitch));
                    if (hr > to) break;
                    const float r = trunkRadius(hr);
                    const int h = g0 + hr;
                    const bool walk = d >= r + .3f && d < r + 2.7f, rail = d >= r + 2.7f && d < r + 3.7f;
                    if (!walk && !rail) continue;
                    if (!planks) {
                        if (walk) for (int c = 1; c <= 4; ++c) s.put(u, v, h + c, Clear);
                        continue;
                    }
                    if (hr <= 6) for (int f = ground(u, v) + 1; f < h; ++f) s.put(u, v, f, BarkDark);
                    s.put(u, v, h - 1, WoodDark);
                    s.put(u, v, h, walk && (int(std::floor(phase * 60.f)) & 1) ? WoodDark : Wood);
                    if (rail) s.put(u, v, h + 1, (int(std::floor(phase * 40.f)) % 5) ? Wood : WoodDark);
                }
            }
    };
    spiral(TreeLowStart, 1, TreeRing - 1, false);
    spiral(TreeHighStart, TreeRing + 1, TreeTop, false);
    spiral(TreeLowStart, 1, TreeRing - 1, true);
    spiral(TreeHighStart, TreeRing + 1, TreeTop, true);
    // 7. The nest huts on the ring: round twig walls, a thatched cone, a door to the trunk.
    for (int j = 0; j < 4; ++j) {
        const float a = TreeLowStart + Pi / 4.f + float(j) * Pi / 2.f, ca = std::cos(a), sa = std::sin(a);
        const float cu = ca * (ringR + 6.f), cv = sa * (ringR + 6.f);
        const int f = g0 + TreeRing;
        for (int u = int(cu) - 4; u <= int(cu) + 4; ++u)
            for (int v = int(cv) - 4; v <= int(cv) + 4; ++v) {
                const float du = u - cu, dv = v - cv, d = std::sqrt(du * du + dv * dv);
                const bool door = d > .1f && (-du * ca - dv * sa) / d > .72f;
                for (int h = 1; h <= 3; ++h)
                    if (d >= 1.6f && d < 2.7f && !(door && h <= 2)) s.put(u, v, f + h, (u + v + h) % 3 ? WoodDark : Thatch);
                for (int h = 4; h <= 6; ++h)
                    if (d < 3.4f - float(h - 4) * 1.f) s.put(u, v, f + h, Thatch);
                if (d < .5f) s.put(u, v, f + 7, Wood);
                if (d < 1.2f) s.put(u, v, f + 1, Thatch); // the nest
            }
    }
    // 8. Lanterns on the ring rail, and the residents.
    for (int j = 0; j < 4; ++j) {
        const float a = TreeLowStart + float(j) * Pi / 2.f;
        const int u = int(std::lround(std::cos(a) * (ringR + 10.f))), v = int(std::lround(std::sin(a) * (ringR + 10.f)));
        s.put(u, v, g0 + TreeRing + 2, WoodDark);
        s.feature(Lamp, u, v, g0 + TreeRing + 3, 0);
    }
    static const int residents[] = {Owl, Parrot, Squirrel, Parrot, Owl, Squirrel, Monkey};
    for (int j = 0; j < 7; ++j) {
        const float a = TreeLowStart + Pi * .55f + float(j) * Tau / 7.f;
        const float r = ringR + 2.f;
        s.feature(Resident, int(std::lround(std::cos(a) * r)), int(std::lround(std::sin(a) * r)), g0 + TreeRing + 1, residents[j]);
    }
}

// ================================================================================== Sky Stair
// A straight stair of pale stone rising one block a step on a row of ever taller piers and arches,
// to a small landing high in the air with a lone chest and a doorway that opens on nothing.
// a: the rise (steps). The foot is at v = stairFoot(rise).
inline int stairFoot(int rise) { return -(rise + 7) / 2; }
template <class S, class G> void stair(const Site &p, G &ground, S &s)
{
    const unsigned key = p.key;
    const int g0 = p.base, rise = p.a, v0 = stairFoot(rise), top = g0 + 1 + rise;
    auto stone = [&](int u, int v, int h, int gr) {
        const unsigned n = hash3(key, u, v, h);
        if (h <= gr + 4 && n % 3u == 0) return int(StoneMoss);
        if (n % 17u == 0) return int(StoneMoss);
        return h % 4 == 0 || n % 13u == 0 ? int(StoneDark) : int(Stone);
    };
    // Piers every fourteen steps, and the landing's own tower.
    int piers[16], count = 0;
    for (int i = 14; i <= rise - 6 && count < 15; i += 14) piers[count++] = i;
    auto pierAt = [&](int i) {
        for (int k = 0; k < count; ++k) if (std::abs(i - piers[k]) <= 1) return k;
        return -1;
    };
    for (int i = 0; i < rise; ++i) {
        const int v = v0 + i, step = g0 + 1 + i;
        // The arch soffit between the faces of the supports either side (an ellipse, a circle when short).
        int left = -1, right = rise + 1;
        for (int k = 0; k < count; ++k) {
            if (piers[k] + 1 < i) left = piers[k] + 1;
            if (piers[k] - 1 > i) { right = piers[k] - 1; break; }
        }
        const float half = float(right - left) * .5f, mid = float(right + left) * .5f, rh = (std::min)(half * 1.6f, 14.f);
        const float x = (float(i) - mid) / half, drop = rh * (1.f - std::sqrt((std::max)(0.f, 1.f - x * x)));
        const int soffit = step - 3 - int(std::floor(drop));
        const bool pier = pierAt(i) >= 0;
        for (int u = -3; u <= 3; ++u) {
            const int gr = ground(u, v);
            if (std::abs(u) == 3) { // the piers' plinths
                if (pier) for (int h = gr - 2; h <= gr + 3 && h < step - 2; ++h) s.put(u, v, h, stone(u, v, h, gr));
                continue;
            }
            int lo = pier ? gr - 3 : soffit;
            if (lo <= gr + 1) lo = gr - 2;
            for (int h = lo; h < step; ++h) s.put(u, v, h, h == lo && !pier && lo > gr ? StoneDark : stone(u, v, h, gr));
            if (std::abs(u) <= 1) {
                for (int c = 1; c <= 4; ++c) s.put(u, v, step + c, Clear);
                s.put(u, v, step, hash3(key, u, v, step) % 9u ? Stone : StoneMoss);
            } else {
                s.put(u, v, step, StoneDark);
                s.put(u, v, step + 1, StoneDark);
            }
        }
    }
    // The plinth's ends (one more step either side of each pier, near the ground only).
    for (int k = 0; k < count; ++k)
        for (int di = -2; di <= 2; di += 4) {
            const int i = piers[k] + di, v = v0 + i;
            for (int u = -3; u <= 3; ++u) {
                const int gr = ground(u, v);
                for (int h = gr - 2; h <= gr + 3 && h < g0 + 1 + i - 3; ++h) s.put(u, v, h, stone(u, v, h, gr));
            }
        }
    // The landing: a tower under it, a low parapet, a bench, the chest and the doorway into the sky.
    for (int i = rise; i <= rise + 6; ++i) {
        const int v = v0 + i;
        for (int u = -3; u <= 3; ++u) {
            const int gr = ground(u, v);
            if (std::abs(u) <= 2 && i >= rise + 1 && i <= rise + 5)
                for (int h = gr - 3; h < top - 2; ++h) s.put(u, v, h, stone(u, v, h, gr));
            if (std::abs(u) == 3 && i >= rise + 1 && i <= rise + 5) s.put(u, v, top - 3, StoneDark);
            s.put(u, v, top - 2, Stone);
            s.put(u, v, top - 1, Stone);
            s.put(u, v, top, std::abs(u) == 3 || i == rise + 6 ? StoneDark : Stone);
            for (int c = 1; c <= 5; ++c) s.put(u, v, top + c, Clear);
            if (std::abs(u) == 3 && i < rise + 6) s.put(u, v, top + 1, StoneDark);
        }
    }
    const int door = v0 + rise + 6;
    for (int u = -3; u <= 3; ++u) {
        if (std::abs(u) >= 2) for (int h = 1; h <= 6; ++h) s.put(u, door, top + h, h % 3 == 0 ? StoneDark : Stone);
        s.put(u, door, top + 7, StoneDark);
        if (std::abs(u) <= 2) s.put(u, door, top + 8, Stone);
    }
    s.put(0, door, top + 9, StoneDark);
    s.put(2, v0 + rise + 2, top + 1, StoneDark);
    s.put(2, v0 + rise + 3, top + 1, StoneDark);
    s.feature(Chest, -2, v0 + rise + 3, top + 1, StairReward);
}

// =============================================================================== Hanging Keep
// An abandoned fortress on a rock keel hanging over a valley: broken curtain walls and corner
// towers, a roofless keep with the last chest, a snapped bridge pointing at the ridge it once
// reached, a broken anchor chain under the keel and its anchor stone in the valley. On the ridge (-v)
// a mooring ledge, or where the ridge is too low a mooring tower with a stair, high enough to glide in.
// base: the deck. a: the ridge's distance (-v). b: the launch floor.
constexpr int KeepWall = 12;
inline float keepRim(unsigned key, float th)
{
    return 25.f + 1.8f * std::sin(3.f * th + float(key % 7u)) + 1.2f * std::sin(5.f * th + float((key >> 4) % 7u));
}
inline int keepDepth(unsigned key, int u, int v)
{
    const float d = std::sqrt(float(u * u + v * v)), rim = keepRim(key, std::atan2(float(v), float(u)));
    if (d > rim) return -1;
    const float q = (std::max)(0.f, 1.f - (d / rim) * (d / rim));
    const float lump = 2.f * std::sin(u * .5f + float(key % 13u)) * std::sin(v * .45f + float((key >> 5) % 11u));
    return 3 + int(std::floor(21.f * std::pow(q, .7f) + lump * q));
}
template <class S, class G> void keep(const Site &p, G &ground, S &s)
{
    const unsigned key = p.key;
    const int deck = p.base, ridge = p.a, launch = p.b;
    auto stone = [&](int u, int v, int h) {
        const unsigned n = hash3(key, u, v, h);
        return n % 11u == 0 ? int(StoneMoss) : (h - deck) % 4 == 0 || n % 9u == 0 ? int(StoneDark) : int(Stone);
    };
    // The island: turf, earth, then the rock keel tapering to a point.
    for (int u = -29; u <= 29; ++u)
        for (int v = -29; v <= 29; ++v) {
            const int depth = keepDepth(key, u, v);
            if (depth < 0) continue;
            const bool yard = std::abs(u) < KeepWall && std::abs(v) < KeepWall;
            for (int h = deck - depth; h < deck - 2; ++h)
                s.put(u, v, h, (h + (u + v) / 5) % 3 == 0 || hash3(key, u, v, h) % 7u == 0 ? RockDark : Rock);
            s.put(u, v, deck - 2, Dirt);
            s.put(u, v, deck - 1, Dirt);
            s.put(u, v, deck, yard ? ((u * 3 + v) % 5 == 0 ? StoneDark : Stone) : Turf);
        }
    // Curtain walls with broken tops (each column stops at its own height: nothing hangs).
    for (int u = -KeepWall; u <= KeepWall; ++u)
        for (int v = -KeepWall; v <= KeepWall; ++v) {
            if (std::abs(u) != KeepWall && std::abs(v) != KeepWall) continue;
            if (v == -KeepWall && std::abs(u) <= 1) { // the gate: an opening under a lintel
                for (int h = 5; h <= 7; ++h) s.put(u, v, deck + h, StoneDark);
                continue;
            }
            const unsigned n = hash3(key, (u + 40) / 3, (v + 40) / 3, 9);
            // The gate's lintel rests on whole wall either side.
            const int broken = n % 7u < 3u && !(v == -KeepWall && std::abs(u) <= 3) ? 1 + int((n >> 4) % 5u) : 0;
            const int topH = 6 - broken + (broken == 0 && ((u + v) & 1) ? 1 : 0);
            for (int h = 1; h <= topH; ++h) s.put(u, v, deck + h, stone(u, v, deck + h));
        }
    // Corner towers; one has fallen, its stones heaped on the turf.
    const int fallen = int(key >> 9 & 3u);
    for (int t = 0; t < 4; ++t) {
        const int cu = (t & 1) ? KeepWall : -KeepWall, cv = (t & 2) ? KeepWall : -KeepWall;
        const int height = t == fallen ? 3 + int(key >> 13 & 1u) : 14;
        for (int u = cu - 3; u <= cu + 3; ++u)
            for (int v = cv - 3; v <= cv + 3; ++v) {
                const float d = std::sqrt(float((u - cu) * (u - cu) + (v - cv) * (v - cv)));
                if (d <= 2.6f) {
                    for (int h = 0; h <= height; ++h) s.put(u, v, deck + h, stone(u, v, deck + h));
                    if (t != fallen && ((u + v) & 1)) s.put(u, v, deck + height + 1, StoneDark);
                } else if (t == fallen && d <= 4.6f && std::abs(u) < KeepWall + 3 && std::abs(v) < KeepWall + 3) {
                    const int heap = int(hash3(key, u, v, 21) % 3u) - (d > 3.6f ? 1 : 0);
                    for (int h = 1; h <= heap; ++h) s.put(u, v, deck + h, hash3(key, u, v, h) % 3u ? Stone : StoneMoss);
                }
            }
    }
    // The keep: roofless, windows high up, a door toward the gate, one floor of planks left.
    for (int u = -5; u <= 5; ++u)
        for (int v = 1; v <= 11; ++v) {
            const bool wall = std::abs(u) == 5 || v == 1 || v == 11;
            if (!wall) {
                if (v >= 7 && std::abs(u) <= 4) s.put(u, v, deck + 9, (u & 1) ? WoodDark : Wood);
                continue;
            }
            // Broken tops column by column; a column over a window stops at the window's lintel course.
            const unsigned n = hash3(key, u + 50, v + 50, 31);
            const bool high = (std::abs(u) == 5 && v == 6) || ((v == 1 || v == 11) && u == 0);
            const int topH = high ? 13 : 22 - int(n % 7u);
            for (int h = 1; h <= topH; ++h) {
                if (v == 1 && std::abs(u) <= 1 && h <= 4) continue;
                const bool window = (h == 7 || h == 8) && std::abs(u) == 5 && v == 6;
                if (window) continue;
                s.put(u, v, deck + h, stone(u, v, deck + h));
            }
        }
    s.feature(Chest, 0, 8, deck + 1, KeepReward);
    // The snapped bridge toward the ridge, on stepped corbels.
    for (int u = -2; u <= 2; ++u) {
        const int end = -KeepWall - 18 - int(hash3(key, u, 0, 41) % 3u);
        for (int v = end; v <= -KeepWall; ++v) {
            s.put(u, v, deck, (v & 1) ? Stone : StoneDark);
            s.put(u, v, deck - 1, Stone);
            if (keepDepth(key, u, v) < 0) {
                const int below = v >= end + 4 ? 2 : v >= end + 2 ? 1 : 0;
                for (int h = 2; h <= 1 + below; ++h) s.put(u, v, deck - h, StoneDark);
            }
            if (std::abs(u) == 2 && v > end + 2) s.put(u, v, deck + 1, StoneDark);
        }
    }
    // The snapped anchor chain under the keel: links in alternate planes, the last one broken.
    const int bottom = deck - keepDepth(key, 0, 0), below = ground(0, 0);
    const int links = std::clamp((bottom - 1 - below - 8) / 3, 0, 5);
    for (int j = 0; j < links; ++j) {
        const int topH = bottom - 1 - 3 * j;
        const bool last = j == links - 1;
        for (int k = -1; k <= 1; ++k) {
            const int a = (j & 1) ? 0 : k, b = (j & 1) ? k : 0;
            s.put(a, b, topH, Iron);
            if (!last) s.put(a, b, topH - 3, Rust);
        }
        for (int dh = 1; dh <= 2; ++dh) {
            if (j & 1) { s.put(0, -1, topH - dh, Iron); if (!last) s.put(0, 1, topH - dh, Rust); }
            else { s.put(-1, 0, topH - dh, Rust); if (!last) s.put(1, 0, topH - dh, Iron); }
        }
    }
    // The anchor stone in the valley, its great ring standing on it.
    {
        const int au = 7, av = 8, gr = ground(au, av);
        for (int u = au - 2; u <= au + 2; ++u)
            for (int v = av - 2; v <= av + 2; ++v) {
                const int gg = ground(u, v);
                for (int h = (std::min)(gg, gr) - 2; h <= gr + 2; ++h) s.put(u, v, h, hash3(key, u, v, h) % 4u ? StoneDark : StoneMoss);
            }
        for (int u = au - 3; u <= au + 3; ++u)
            for (int h = gr + 3; h <= gr + 9; ++h) {
                const float du = float(u - au), dh = float(h - (gr + 6)), d = std::sqrt(du * du + dh * dh);
                if (std::abs(d - 2.6f) < .6f && h >= gr + 3) s.put(u, av, h, (h & 1) ? Rust : Iron);
            }
        for (int v = av + 3; v <= av + 6; ++v) s.put(au, v, ground(au, v) + 1, v == av + 4 ? Iron : Rust);
    }
    // The ridge: a mooring ledge, or a mooring tower with an outside stair where the ridge is low.
    const int gt = ground(0, -ridge);
    if (launch - gt <= 3) {
        const int floor = (std::max)(launch, gt + 1);
        for (int u = -3; u <= 3; ++u)
            for (int v = -ridge - 3; v <= -ridge + 3; ++v) {
                for (int h = (std::min)(ground(u, v), floor) - 2; h < floor; ++h) s.put(u, v, h, stone(u, v, h));
                s.put(u, v, floor, (u + v) & 1 ? Stone : StoneDark);
                for (int c = 1; c <= 4; ++c) s.put(u, v, floor + c, Clear);
            }
        for (int u = -2; u <= 2; u += 4) {
            s.put(u, -ridge + 3, floor + 1, StoneDark);
            s.put(u, -ridge + 3, floor + 2, Iron);
        }
        for (int u = -1; u <= 1; ++u)
            for (int v = -ridge + 4; v <= -ridge + 6 + int(hash3(key, u, 5, 51) % 2u); ++v) {
                s.put(u, v, floor, Stone);
                for (int h = (std::min)(ground(u, v), floor) - 2; h < floor; ++h) s.put(u, v, h, stone(u, v, h));
            }
        return;
    }
    const int start = gt + 1;
    for (int u = -6; u <= 6; ++u)
        for (int dv = -6; dv <= 6; ++dv) {
            const int v = -ridge + dv, c = (std::max)(std::abs(u), std::abs(dv)), gr = ground(u, v);
            if (c <= 3) for (int h = (std::min)(gr, gt) - 2; h < launch; ++h) s.put(u, v, h, h <= gr + 3 && hash3(key, u, v, h) % 3u == 0 ? StoneMoss : stone(u, v, h));
            // the top floor and its parapet, open toward the keep
            if (c <= 5) { s.put(u, v, launch, (u + dv) & 1 ? Stone : StoneDark); s.put(u, v, launch - 1, Stone); }
            if (c == 6) {
                s.put(u, v, launch, StoneDark);
                s.put(u, v, launch - 1, Stone);
                if (!(dv == 6 && std::abs(u) <= 2)) {
                    s.put(u, v, launch + 1, StoneDark);
                    if ((u + dv) & 1) s.put(u, v, launch + 2, Stone);
                }
            }
        }
    // The stair round the tower: 18 blocks a turn, headroom first, then the steps and a rail.
    for (int pass = 0; pass < 2; ++pass)
        for (int u = -6; u <= 6; ++u)
            for (int dv = -6; dv <= 6; ++dv) {
                const int v = -ridge + dv, c = (std::max)(std::abs(u), std::abs(dv));
                if (c < 4) continue;
                const float phase = wrap(std::atan2(float(dv), float(u)) + Pi / 2.f) / Tau;
                for (int k = 0; k < 8; ++k) {
                    const int h = start + int(std::floor((phase + float(k)) * 18.f));
                    if (h >= launch) break;
                    if (pass == 0) {
                        if (c <= 5) for (int q = 1; q <= 3; ++q) s.put(u, v, h + q, Clear);
                        continue;
                    }
                    if (h <= start + 4) for (int f = ground(u, v) + 1; f < h; ++f) s.put(u, v, f, stone(u, v, f));
                    s.put(u, v, h - 1, StoneDark);
                    s.put(u, v, h, c <= 5 ? Stone : StoneDark);
                    if (c == 6 && h + 1 < launch) s.put(u, v, h + 1, StoneDark);
                }
            }
}

// ================================================================================== Long Span
// A colossal old bridge across a great valley: a parapeted deck on tall piers and arches, end pylons,
// and a fallen midsection crossed by a rope-and-plank walk, its stones heaped on the valley floor.
// base: the deck. The frame's middle is the valley's lowest point; the ends are where the ground
// reaches the deck (found again from the zone's own ground). Returns false where it cannot stand.
constexpr int SpanReach = 112, SpanPier = 26;
template <class G> bool spanEnds(int deck, G &ground, int &a, int &b)
{
    a = b = 0;
    for (int v = -4; v >= -SpanReach; --v) if (ground(0, v) >= deck - 1) { a = v; break; }
    for (int v = 4; v <= SpanReach; ++v) if (ground(0, v) >= deck - 1) { b = v; break; }
    return a < 0 && b > 0 && b - a >= 40;
}
template <class S, class G> bool span(const Site &p, G &ground, S &s)
{
    const unsigned key = p.key;
    const int deck = p.base;
    int a = 0, b = 0;
    if (!spanEnds(deck, ground, a, b)) return false;
    auto stone = [&](int u, int v, int h, int gr) {
        const unsigned n = hash3(key, u, v, h);
        if (h <= gr + 5 && n % 3u == 0) return int(StoneMoss);
        if (n % 19u == 0) return int(StoneMoss);
        return (h - deck) % 5 == 0 || n % 11u == 0 ? int(StoneDark) : int(Stone);
    };
    // Piers every 26 blocks, one either side of the lowest point, wherever the valley is deep.
    int piers[12], count = 0;
    for (int j = -6; j <= 6 && count < 12; ++j) {
        const int v = -SpanPier / 2 + SpanPier * j;
        if (v - 2 <= a + 4 || v + 2 >= b - 4 || ground(0, v) >= deck - 8) continue;
        piers[count++] = v;
    }
    bool ruin = false;
    for (int k = 0; k + 1 < count; ++k) if (piers[k] == -SpanPier / 2 && piers[k + 1] == SpanPier / 2) ruin = true;
    auto gapAt = [&](int u, int v) {
        if (!ruin) return false;
        const unsigned n = hash3(key, u, 0, 61), m = hash3(key, u, 0, 62);
        return v >= -6 + int(n % 3u) - 1 && v <= 6 + int(m % 3u) - 1;
    };
    for (int v = a - 4; v <= b + 4; ++v) {
        int left = a, right = b, pier = 0;
        bool onPier = false;
        for (int k = 0; k < count; ++k) {
            if (std::abs(v - piers[k]) <= 2) { pier = piers[k]; onPier = true; }
            if (piers[k] + 2 < v) left = piers[k] + 2;
            if (piers[k] - 2 > v && right == b) right = piers[k] - 2;
        }
        const float half = (std::max)(1.f, float(right - left) * .5f), mid = float(right + left) * .5f, rh = (std::min)(half, 14.f);
        const float x = (float(v) - mid) / half, drop = rh * (1.f - std::sqrt((std::max)(0.f, 1.f - x * x)));
        const bool inGapSpan = ruin && v > -SpanPier / 2 + 2 && v < SpanPier / 2 - 2;
        const bool stub = !inGapSpan || v <= -SpanPier / 2 + 5 || v >= SpanPier / 2 - 5;
        for (int u = -6; u <= 6; ++u) {
            const int gr = ground(u, v), au = std::abs(u);
            const bool gap = gapAt(u, v);
            if (au >= 5) {
                // Cutwaters on the piers and the cornice under the parapet; pylons at both ends.
                if (onPier && ((au == 5 && std::abs(v - pier) <= 1) || (au == 6 && v == pier)))
                    for (int h = gr - 2; h <= gr + (std::min)(10, (deck - 3 - gr) / 2); ++h) s.put(u, v, h, stone(u, v, h, gr));
                if (au == 5 && v >= a && v <= b && !gap) s.put(u, v, deck - 2, StoneDark);
                if ((v >= a - 3 && v <= a - 2) || (v >= b + 2 && v <= b + 3)) {
                    for (int h = gr - 2; h <= deck + 7; ++h) s.put(u, v, h, h >= deck + 7 ? StoneDark : stone(u, v, h, gr));
                    if (au == 5) s.put(u, v, deck + 8, StoneDark);
                }
                continue;
            }
            if (!gap) {
                // The body under the deck: pier, arch spandrel (or broken stub), or the abutments.
                int lo = deck - 3;
                if (onPier) lo = gr - 3;
                else if (v < a || v > b) lo = gr - 2;
                else if (stub) lo = deck - 3 - int(std::floor(drop));
                if (lo <= gr + 1) lo = gr - 2;
                const int bodyTop = (inGapSpan && !stub) ? deck - 3 : deck;
                for (int h = lo; h < bodyTop; ++h) s.put(u, v, h, h == lo && !onPier && lo > gr ? StoneDark : stone(u, v, h, gr));
                if (inGapSpan && !stub) { s.put(u, v, deck - 2, Stone); s.put(u, v, deck - 1, Stone); }
                s.put(u, v, deck, au == 3 || (v - a) % 5 == 0 ? StoneDark : (hash3(key, u, v, deck) % 13u ? Stone : StoneMoss));
                for (int c = 1; c <= 5; ++c) s.put(u, v, deck + c, Clear);
                const bool nearGap = ruin && std::abs(v) <= 9;
                if (au == 4 && v >= a - 1 && v <= b + 1 && !nearGap) {
                    s.put(u, v, deck + 1, Stone);
                    if ((v - a) % 6 == 0) s.put(u, v, deck + 2, StoneDark);
                }
            }
        }
    }
    if (!ruin) return true;
    // The rope crossing over the fallen middle, sagging two blocks, rope rails each side.
    auto sag = [deck](int v) {
        const float t = float(v + 8) / 16.f;
        return deck - int(std::lround(2.f * 4.f * t * (1.f - t)));
    };
    for (int v = -8; v <= 8; ++v) {
        // Each plank reaches down to its lower neighbour, so the walk is one piece.
        const int h = sag(v), lowest = (std::min)({h, sag((std::max)(v - 1, -8)), sag((std::min)(v + 1, 8))});
        for (int f = lowest; f <= h; ++f) {
            for (int u = -1; u <= 1; ++u) s.put(u, v, f, (v & 1) ? Wood : WoodDark);
            for (int u = -2; u <= 2; u += 4) s.put(u, v, f, Rope);
        }
        for (int u = -2; u <= 2; u += 4) s.put(u, v, h + 1, Rope);
    }
    for (int v = -8; v <= 8; v += 16)
        for (int u = -2; u <= 2; u += 4) { s.put(u, v, deck + 1, WoodDark); s.put(u, v, deck + 2, WoodDark); }
    // The fallen stones heaped below.
    for (int u = -10; u <= 10; ++u)
        for (int v = -9; v <= 9; ++v) {
            const float d = std::sqrt(float(u * u) * .8f + float(v * v));
            if (d > 9.f) continue;
            const int gr = ground(u, v), heap = int(std::floor(4.5f * (1.f - d * d / 81.f))) + int(hash3(key, u, v, 71) % 3u) - 1;
            for (int h = gr + 1; h <= gr + heap; ++h) s.put(u, v, h, hash3(key, u, v, h) % 3u == 0 ? StoneMoss : (h & 1 ? Stone : StoneDark));
        }
    return true;
}

// ================================================================================== Bone Field
// The bones of a beast older than the road, half sunk in a plain: a spine with a row of great ribs
// curling over, a horned skull with its jaw agape, the tail trailing into the ground, a tusk arching
// out of the grass, a clawed foot reaching up, and loose vertebrae scattered round. Drawn at BoneScale
// times the sketch below (block units), so the ribs stand as tall as a watchtower.
constexpr float BoneScale = 1.5f;
template <class S, class G> void bones(const Site &p, G &ground, S &s)
{
    const unsigned key = p.key;
    const float k = BoneScale;
    auto low = [&](float u0, float v0, float u1, float v1) {
        int m = 1 << 20;
        for (int u = int(u0 * k); u <= int(u1 * k); u += 4) for (int v = int(v0 * k); v <= int(v1 * k); v += 4) m = (std::min)(m, ground(u, v));
        return m;
    };
    auto bone = [&](int u, int v, int h, float) {
        const unsigned n = hash3(key, u, v, h);
        return n % 9u == 0 ? int(BoneDark) : int(Bone);
    };
    // A point of the sketch (u, v scaled; h scaled above a base height).
    auto at = [k](float u, float v, int base, float h) { return P3{u * k, v * k, float(base) + h * k}; };
    const int spine = low(-2.f, -28.f, 2.f, 14.f) - 1;
    // The tusk, rising out of the grass and arching over.
    {
        const int base = low(-42.f, 10.f, -14.f, 22.f) - 1;
        curve(s, [&](float t) {
            const float a = .32f + t * 2.18f;
            return at(-28.f + 15.f * std::cos(a), 16.f + 3.f * std::sin(a * 1.2f), base, -5.f + 15.f * std::sin(a));
        }, 22, 2.3f * k, .9f, [&](int u, int v, int h, float t) { return t > .8f ? int(BoneDark) : bone(u, v, h, t); });
    }
    // The clawed foot: a long bone on the ground and three talons curling up.
    {
        const float cu = 30.f, cv = -38.f;
        const int base = low(cu - 6.f, cv - 6.f, cu + 6.f, cv + 12.f);
        tube(s, at(cu, cv + 2.f, base, 0.f), at(cu - 2.f, cv + 14.f, base, 0.f), 1.8f * k, 1.4f * k, bone);
        for (int j = -1; j <= 1; ++j) {
            const float a = -Pi / 2.f + float(j) * .55f, du = std::cos(a), dv = std::sin(a);
            curve(s, [&](float t) {
                const float q = t * 2.2f;
                return at(cu + du * (1.5f + 4.f * std::sin(q)), cv + dv * (1.5f + 4.f * std::sin(q)), base,
                          6.f * (1.f - std::cos(q)) + (j == 0 ? 1.5f * t : 0.f));
            }, 12, 1.6f * k, .9f, [&](int u, int v, int h, float t) { return t > .75f ? int(Horn) : bone(u, v, h, t); });
        }
    }
    // The skull at the spine's head: a hollow cranium with two sockets, a long snout, teeth, horns.
    {
        const P3 c = at(0.f, -33.f, spine, 3.f);
        const float ru = 6.f * k, rv = 7.f * k, rh = 5.5f * k, wall = 1.7f;
        for (int u = int(-ru) - 1; u <= int(ru) + 1; ++u)
            for (int v = int(c.v - rv) - 1; v <= int(c.v + rv) + 1; ++v)
                for (int h = int(c.h - rh) - 1; h <= int(c.h + rh) + 1; ++h) {
                    const float du = (u - c.u) / ru, dv = (v - c.v) / rv, dh = (h - c.h) / rh;
                    const float iu = (u - c.u) / (ru - wall), iv = (v - c.v) / (rv - wall), ih = (h - c.h) / (rh - wall);
                    if (du * du + dv * dv + dh * dh > 1.f || iu * iu + iv * iv + ih * ih < 1.f) continue;
                    bool socket = false;
                    for (int side = -1; side <= 1; side += 2) {
                        const P3 e = at(4.2f * float(side), -37.f, spine, 5.f);
                        const float su = u - e.u, sv = v - e.v, sh = h - e.h;
                        if (su * su + sv * sv + sh * sh <= 4.4f * k * k) socket = true;
                    }
                    if (!socket) s.put(u, v, h, bone(u, v, h, 0.f));
                }
        for (int v = int(-52.f * k); v <= int(-39.f * k) + 1; ++v) {
            const float t = std::clamp((-39.f * k - float(v)) / (13.f * k), 0.f, 1.f);
            const float w = (4.2f - 1.6f * t) * k;
            const int topH = spine + int(std::lround((6.f - 2.f * t) * k)), bottom = spine + int(std::lround(3.f * k));
            for (int u = int(-w) - 1; u <= int(w) + 1; ++u) {
                if (std::abs(float(u)) > w) continue;
                for (int h = bottom; h <= topH; ++h) {
                    const bool nostril = t > .85f && h == topH && std::abs(u) == 1;
                    if (!nostril) s.put(u, v, h, bone(u, v, h, 0.f));
                }
                // The upper teeth hang to the ground from the snout's edges.
                if (std::abs(float(u)) > w - 1.f && (v & 1)) for (int h = spine + 1; h < bottom; ++h) s.put(u, v, h, Bone);
            }
        }
        for (int side = -1; side <= 1; side += 2) {
            const float fs = float(side);
            tube(s, at(4.2f * fs, -38.f, spine, 1.f), at(4.6f * fs, -53.f, spine, 1.f), 1.1f * k, 1.f * k, bone);
            for (int v = int(-52.f * k); v <= int(-40.f * k); v += 3) {
                const P3 j = at(4.4f * fs, float(v) / k, spine, 2.f);
                s.put(int(std::lround(j.u)), v, int(std::lround(j.h)), Bone);
                s.put(int(std::lround(j.u)), v, int(std::lround(j.h)) + 1, Bone);
            }
            curve(s, [&](float t) {
                const float a = Pi - t * 2.2f;
                return at(fs * (4.5f + (Pi - a) * .8f), -27.f + 7.f * std::cos(a), spine, 6.f + 7.f * std::sin(a));
            }, 14, 1.6f * k, .9f, [](int, int, int, float) { return int(Horn); });
        }
    }
    // The spine and its spikes, half sunk.
    tube(s, at(0.f, -27.f, spine, 1.f), at(0.f, 13.f, spine, 1.f), 1.8f * k, 1.6f * k, bone);
    for (int v = -25; v <= 12; v += 3) tube(s, at(0.f, float(v), spine, 2.f), at(-1.5f, float(v), spine, 5.f), .9f * k, .9f, bone);
    // The ribs, longest in the middle, curling over toward +u; a few broken short.
    for (int r = 0; r < 9; ++r) {
        const float v = -22.f + 4.f * float(r);
        const float radius = 7.f + 8.f * std::sin(Pi * (float(r) + .5f) / 9.f);
        const float reach = hash3(key, r, 3, 81) % 4u == 0 ? 1.6f : 2.55f;
        curve(s, [&](float t) {
            const float a = t * reach;
            return at(radius - radius * std::cos(a), v, spine, 1.f + radius * std::sin(a));
        }, 18, 1.5f * k, .9f, bone);
    }
    // The tail trailing off into the ground.
    curve(s, [&](float t) { return at(7.f * std::sin(t * 1.4f), 13.f + 28.f * t, spine, 1.5f - 2.f * t); }, 14, 1.5f * k, .9f, bone);
    // Loose vertebrae in the grass.
    for (int j = 0; j < 6; ++j) {
        const unsigned n = hash3(key, j, 9, 91);
        const float a = float(n % 628u) * .01f, d = (30.f + float((n >> 10) % 22u)) * k;
        const int cu = int(std::cos(a) * d), cv = int(std::sin(a) * d);
        if (cu > -6.f * k && cu < 34.f * k && cv > -56.f * k && cv < 44.f * k) continue;
        if (cu > -45.f * k && cu < -10.f * k && cv > 8.f * k && cv < 24.f * k) continue;
        const int gr = ground(cu, cv);
        for (int u = -1; u <= 1; ++u)
            for (int v = -1; v <= 1; ++v) {
                if (u || v) s.put(cu + u, cv + v, gr + 1, (u + v) & 1 ? BoneDark : Bone);
                s.put(cu + u, cv + v, gr, Bone);
            }
        s.put(cu, cv, gr + 2, Bone);
        s.put(cu, cv, gr + 1, Bone);
    }
}

} } } // namespace cube::landmarks::shape
