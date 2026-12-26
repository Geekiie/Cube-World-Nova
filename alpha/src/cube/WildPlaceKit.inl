// The drawing kit of the overworld places (WildPlaces.h). The player, 2026-12-07, of Wollay's video of the
// dungeons he was building ("They're much bigger and more varied"): "Create new dungeons in the
// overworld for players to explore in this style ... Add at least 5 new kinds of dungeons for each
// overworld biome. When I say dungeon, it doesn't have to be like a literal dungeon. Dungeon is just
// the term for an area of interest/quest/place to do cool shit and explore."
//
// A place is drawn into a box of cells round its site (u east, v north, h over the site's datum, the
// median of its ground) and only then written to the zone, so a shape can carve first and dress what
// it laid bare afterwards. Nothing here knows the engine: the game (WildPlaces.inl) and the offline
// viewer (.nova-work/places-preview) compile the same source. Every choice is a hash of the site's
// key; no rand().
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <vector>

namespace wildshape {
struct Rgb { unsigned char r, g, b; };
inline Rgb rgb(int r, int g, int b) {
    return {static_cast<unsigned char>(std::clamp(r, 0, 255)), static_cast<unsigned char>(std::clamp(g, 0, 255)), static_cast<unsigned char>(std::clamp(b, 0, 255))};
}
inline Rgb shade(Rgb c, int d) { return rgb(c.r + d, c.g + d, c.b + d); }
inline Rgb mix(Rgb a, Rgb b, int share) {   // share of b, 0..100
    return rgb((a.r * (100 - share) + b.r * share) / 100, (a.g * (100 - share) + b.g * share) / 100, (a.b * (100 - share) + b.b * share) / 100);
}
inline unsigned hash3(unsigned k, int a, int b, int c) {
    unsigned h = k ^ 0x9e3779b9u;
    h = (h ^ unsigned(a) * 0x85ebca6bu) * 0xc2b2ae35u; h ^= h >> 15;
    h = (h ^ unsigned(b) * 0x27d4eb2fu) * 0x165667b1u; h ^= h >> 13;
    h = (h ^ unsigned(c) * 0x9e3779b1u) * 0x85ebca77u; h ^= h >> 16;
    return h;
}
inline int mag(int v) { return v < 0 ? -v : v; }
inline bool round(int da, int db, int r) { return da * da + db * db <= r * r + r; }

// What a cell holds. Keep leaves the world as it is.
enum Type : unsigned char { Keep = 0, Stone, Rock, Earth, Turf, Sand, Snow, Leaf, Trunk, Glow, Water, Paving, Air = 255 };
// How the rock a carved cell lays bare is dressed (Grid::skin): a natural cave, or one of two masonries.
enum Style { Cave = 0, Built = 1, Fine = 2, Raw = 3 };
enum Flora { Bare, Meadowy, Ferny, Fungal, Frosty, Dry, Ashen, Reedy, Crystal };
enum What { Lamp, Chest, Foe, Boss, Plant, Ore };
enum Growth { Grass, Flower, Fern, Shroom, Reed, Vine, Web, Scrub, Lily, Torch };

struct Theme {
    Rgb wall, wallDark, floorA, floorB, trim, pillar, glow, accent, rock, moss;
    int flora;
    int variant = 0;     // which of a layout's forms this land builds (a tree or a mushroom, a ship or an airship)
};
struct Feature { int what, u, v, h, arg; Rgb c; bool perch = false; };

struct Grid {
    static constexpr int R = 58, W = 2 * R + 1, Lo = -34, Hi = 72, N = Hi - Lo + 1;
    unsigned key = 0;
    std::vector<unsigned> cells;
    std::vector<short> ground;
    std::vector<Feature> features;
    Grid() : cells(size_t(W) * W * N, 0u), ground(size_t(W) * W, 0) {}

    static bool in(int u, int v, int h) { return u >= -R && u <= R && v >= -R && v <= R && h >= Lo && h <= Hi; }
    static size_t at(int u, int v, int h) { return (size_t(u + R) * W + size_t(v + R)) * N + size_t(h - Lo); }
    // The natural ground's top block at a column (the edge's beyond the box).
    int g(int u, int v) const { return ground[size_t(std::clamp(u, -R, R) + R) * W + size_t(std::clamp(v, -R, R) + R)]; }
    int type(int u, int v, int h) const { return in(u, v, h) ? int(cells[at(u, v, h)] >> 24) : int(Keep); }
    bool open(int u, int v, int h) const {
        const int t = type(u, v, h);
        return t == Air || t == Water || (t == Keep && h > g(u, v));
    }
    bool solid(int u, int v, int h) const { return !open(u, v, h); }
    unsigned hash(int a, int b, int c = 0) const { return hash3(key, a, b, c); }
    // A colour with the grain of laid or weathered stone.
    Rgb grain(Rgb c, int u, int v, int h, int amp = 5) const { return shade(c, int(hash(u * 3 + h * 7, v * 5 - h * 3, 0x61) % unsigned(2 * amp + 1)) - amp); }

    void put(int u, int v, int h, Rgb c, int t = Stone) {
        if (in(u, v, h)) cells[at(u, v, h)] = (unsigned(t) << 24) | (unsigned(c.r) << 16) | (unsigned(c.g) << 8) | c.b;
    }
    void stone(int u, int v, int h, Rgb c, int t = Stone) { put(u, v, h, grain(c, u, v, h), t); }
    void air(int u, int v, int h, int style = Cave) { if (in(u, v, h)) cells[at(u, v, h)] = (255u << 24) | unsigned(style); }
    void box(int u0, int v0, int h0, int u1, int v1, int h1, Rgb c, int t = Stone) {
        for (int u = u0; u <= u1; ++u) for (int v = v0; v <= v1; ++v) for (int h = h0; h <= h1; ++h) stone(u, v, h, c, t);
    }
    void carve(int u0, int v0, int h0, int u1, int v1, int h1, int style = Built) {
        for (int u = u0; u <= u1; ++u) for (int v = v0; v <= v1; ++v) for (int h = h0; h <= h1; ++h) air(u, v, h, style);
    }
    // A rounded hollow: radii ru, rv across and rh up from its floor at h0, its wall rough by a block.
    void blob(int cu, int cv, int h0, int ru, int rv, int rh, int style = Cave, int salt = 0) {
        for (int u = cu - ru - 1; u <= cu + ru + 1; ++u) for (int v = cv - rv - 1; v <= cv + rv + 1; ++v) {
            const float a = float(u - cu) / float(ru), b = float(v - cv) / float(rv);
            const float d = a * a + b * b;
            if (d > 1.25f) continue;
            const float lump = float(int(hash(u / 3 + salt, v / 3, 0x71) % 21u) - 10) * .012f + float(int(hash(u + salt, v, 0x72) % 9u) - 4) * .008f;
            if (d > 1.f + lump) continue;
            const int top = h0 + (std::max)(1, int(std::sqrt((std::max)(0.f, 1.f + lump - d)) * float(rh) + .5f));
            for (int h = h0; h <= top; ++h) air(u, v, h, style);
        }
    }
    // A passage from one floor point to another, `half` either side of its line and `tall` high; the
    // floor steps a block at a time, so keep the fall no longer than the run.
    void passage(int u0, int v0, int h0, int u1, int v1, int h1, int half, int tall, int style = Built) {
        const int n = (std::max)((std::max)(mag(u1 - u0), mag(v1 - v0)), 1);
        for (int i = 0; i <= n; ++i) {
            const int u = u0 + (u1 - u0) * i / n, v = v0 + (v1 - v0) * i / n, h = h0 + (h1 - h0) * i / n;
            for (int a = -half; a <= half; ++a) for (int b = -half; b <= half; ++b) for (int k = 0; k < tall; ++k) air(u + a, v + b, h + k, style);
        }
    }
    // An open cut from the surface down a flight to a floor: from (u,v) at the ground, a step down
    // every block along (du,dv) until `floor`, `half` either side. Returns the run's length.
    int descent(int u, int v, int du, int dv, int floor, int half, int style = Built) {
        int h = g(u, v) + 1, i = 0;
        for (; h > floor && i < 90; ++i, --h) {
            const int cu = u + du * i, cv = v + dv * i;
            for (int s = -half; s <= half; ++s) {
                const int pu = cu + dv * s, pv = cv + du * s;
                const int top = (std::max)(h + 5, g(pu, pv) + 1);
                for (int k = h; k <= top; ++k) air(pu, pv, k, style);
            }
        }
        return i;
    }
    // A round column from h0 to h1 with a foot and a head a block wider.
    void pillar(int u, int v, int h0, int h1, int r, Rgb c) {
        for (int a = -r - 1; a <= r + 1; ++a) for (int b = -r - 1; b <= r + 1; ++b) {
            const bool shaft = round(a, b, r), wide = round(a, b, r + 1);
            if (!wide) continue;
            for (int h = h0; h <= h1; ++h) {
                const bool cap = h <= h0 + 1 || h >= h1 - 1;
                if (shaft || cap) stone(u + a, v + b, h, cap && !shaft ? shade(c, -14) : (h % 5 == 0 ? shade(c, -8) : c));
            }
        }
    }
    // A shaft of daylight: an open well of radius r from a ceiling up through the ground, a kerb round its mouth.
    void lightWell(int u, int v, int ceiling, int r, Rgb kerb) {
        for (int a = -r - 1; a <= r + 1; ++a) for (int b = -r - 1; b <= r + 1; ++b) {
            if (round(a, b, r)) { for (int h = ceiling; h <= g(u + a, v + b) + 6; ++h) air(u + a, v + b, h, Raw); }
            else if (round(a, b, r + 1)) { const int top = g(u + a, v + b); stone(u + a, v + b, top + 1, kerb); if (((a + b) & 1) == 0) stone(u + a, v + b, top + 2, kerb); }
        }
    }
    void feature(int what, int u, int v, int h, int arg = 0, Rgb c = Rgb{255, 200, 120}) { features.push_back({what, u, v, h, arg, c}); }
    // A fire bowl on a foot: the glowing block lights the room, the lamp over it colours it.
    void brazier(int u, int v, int h, const Theme &t, int foot = 1) {
        for (int k = 0; k < foot; ++k) stone(u, v, h + k, t.trim);
        put(u, v, h + foot, t.glow, Glow);
        feature(Lamp, u, v, h + foot + 1, 0, t.glow);
    }
    void sconce(int u, int v, int h, const Theme &t) { put(u, v, h, t.glow, Glow); }
    // A crystal: a glowing spar `tall` high with shards at its foot.
    void crystal(int u, int v, int h, int tall, Rgb c) {
        for (int k = 0; k < tall; ++k) put(u, v, h + k, k == tall - 1 ? shade(c, 30) : c, Glow);
        const unsigned q = hash(u, v, 0x44);
        static const int d[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
        for (int i = 0; i < 4; ++i) if ((q >> i) & 1u) for (int k = 0; k < (std::max)(1, tall / 2 - int((q >> (4 + i)) & 1u)); ++k) put(u + d[i][0], v + d[i][1], h + k, shade(c, -18), Glow);
    }
    // Level ground for something built on the surface: fill up to h under it, clear over it.
    void terrace(int u0, int v0, int u1, int v1, int h, Rgb fill, int clear = 8) {
        for (int u = u0; u <= u1; ++u) for (int v = v0; v <= v1; ++v) {
            for (int k = (std::min)(g(u, v), h); k <= h; ++k) stone(u, v, k, fill);
            for (int k = h + 1; k <= (std::max)(g(u, v), h) + clear; ++k) air(u, v, k, Raw);
        }
    }

    // Dresses the natural rock a carved cell lays bare, by that cell's style, and returns nothing: a
    // cave keeps mottled rock with moss or drift on its floor, a built room gets walls with a darker
    // course, a paved floor in two tones and a dark ceiling.
    void skin(const Theme &t) {
        static const int d[6][3] = {{0, 0, -1}, {0, 0, 1}, {1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}};
        for (int u = -R; u <= R; ++u) for (int v = -R; v <= R; ++v) for (int h = Lo; h <= Hi; ++h) {
            const unsigned cell = cells[at(u, v, h)];
            if ((cell >> 24) != Air) continue;
            const int style = int(cell & 255u);
            if (style == Raw) continue;
            for (int i = 0; i < 6; ++i) {
                const int a = u + d[i][0], b = v + d[i][1], k = h + d[i][2];
                if (!in(a, b, k) || type(a, b, k) != Keep || k > g(a, b)) continue;
                if (style == Cave) {
                    if (i == 0) {
                        const unsigned patch = hash(a / 4, b / 4, 0x33) % 100u;
                        stone(a, b, k, patch < 46 ? t.moss : mix(t.rock, t.moss, 30), patch < 46 && t.flora != Bare && t.flora != Frosty && t.flora != Ashen && t.flora != Dry ? Turf : Rock);
                    } else stone(a, b, k, i == 1 ? shade(t.rock, -16) : shade(t.rock, -4 - 3 * (std::min)(4, (std::max)(0, h - k + 2))), Rock);
                } else {
                    const Rgb wall = style == Fine ? t.pillar : t.wall;
                    if (i == 0) put(a, b, k, grain(((a + b) & 1) ? t.floorA : t.floorB, a, b, k, 3), Paving);
                    else if (i == 1) stone(a, b, k, t.wallDark);
                    else stone(a, b, k, ((k % 6) + 6) % 6 == 0 ? t.trim : ((k % 6) + 6) % 6 == 3 && (hash(a, b, k) % 7u) == 0 ? t.wallDark : wall);
                }
            }
        }
    }
    // Whoever was set down in mid air comes down to the floor under them, and whoever was set into
    // something rises clear of it, so a shape's later carving cannot leave them hanging or buried.
    void settle() {
        for (auto &f : features) {
            if (f.what != Foe && f.what != Boss && f.what != Chest) continue;
            const int need = f.what == Boss ? 4 : f.what == Foe ? 3 : 1;
            for (int tries = 0; tries < 6; ++tries) {
                bool free = true;
                for (int k = 0; k < need; ++k) free = free && open(f.u, f.v, f.h + k) && type(f.u, f.v, f.h + k) != Water;
                if (free) break;
                ++f.h;
            }
            for (int tries = 0; tries < 14 && open(f.u, f.v, f.h - 1) && type(f.u, f.v, f.h - 1) != Water; ++tries) --f.h;
        }
    }
    // What grows and glimmers in what was carved: plants on cave floors by the theme's flora, spars of
    // the theme's glow so no hollow is black, teeth of rock from floor and roof.
    void grow(const Theme &t, int every = 46) {
        // Nothing grows where someone or something is to stand.
        std::vector<unsigned char> kept(size_t(W) * W, 0);
        for (const auto &f : features) if (f.what == Foe || f.what == Boss || f.what == Chest) {
            const int r = f.what == Boss ? 2 : 1;
            for (int a = -r; a <= r; ++a) for (int b = -r; b <= r; ++b) if (in(f.u + a, f.v + b, 0)) kept[size_t(f.u + a + R) * W + size_t(f.v + b + R)] = 1;
        }
        for (int u = -R + 1; u < R; ++u) for (int v = -R + 1; v < R; ++v) for (int h = Lo + 1; h < Hi - 6; ++h) {
            const unsigned cell = cells[at(u, v, h)];
            if ((cell >> 24) != Air || (cell & 255u) != Cave || kept[size_t(u + R) * W + size_t(v + R)]) continue;
            const unsigned q = hash(u, v, h * 3 + 0x51);
            const int below = type(u, v, h - 1);
            const bool floor = below == Rock || below == Turf;
            if (floor) {
                if (q % unsigned(every) == 0 && type(u, v, h + 3) == Air) { crystal(u, v, h, 1 + int((q >> 8) % 3u), t.glow); continue; }
                if ((q >> 5) % 61u == 0 && type(u, v, h + 4) == Air) { for (int k = 0; k <= int((q >> 12) % 3u); ++k) stone(u, v, h + k, shade(t.rock, 6), Rock); continue; }
                if (t.flora == Bare) continue;
                const unsigned p = (q >> 9) % 100u;
                if (t.flora == Fungal && p < 9) feature(Plant, u, v, h, Shroom);
                else if (t.flora == Ferny && p < 14) feature(Plant, u, v, h, p < 5 ? Fern : Grass);
                else if (t.flora == Meadowy && p < 12) feature(Plant, u, v, h, p < 3 ? Flower : Grass);
                else if (t.flora == Reedy && p < 10) feature(Plant, u, v, h, Reed);
                else if (t.flora == Dry && p < 3) feature(Plant, u, v, h, Scrub);
            } else if (type(u, v, h + 1) == Rock && (q >> 7) % 37u == 0 && type(u, v, h - 4) == Air) {
                for (int k = 0; k <= int((q >> 14) % 3u); ++k) stone(u, v, h - k, shade(t.rock, -10), Rock);
            } else if (type(u, v, h + 1) == Rock && (t.flora == Ferny || t.flora == Reedy || t.flora == Fungal) && (q >> 11) % 53u == 0 && type(u, v, h - 3) == Air) {
                feature(Plant, u, v, h, Vine);
            }
        }
    }
};
} // namespace wildshape
