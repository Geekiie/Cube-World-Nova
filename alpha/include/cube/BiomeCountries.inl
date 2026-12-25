// Biome countries (2.2.9), included by WollayLands.h inside namespace cube::wollay, before landAt.
//
// Revision 7 living worlds: the biome of a column is no longer the 2048-block square land it
// lies in (8 x 8 of them, each with its own biome and climate, inside every Alpha region), but
// a large country of irregular outline. Each Alpha region cell (16384 blocks, the map's region
// unit) seeds two or three country sites well inside it; a column belongs to the nearest site,
// measured on a domain-warped point (three octaves of value noise, 1500/360/60 blocks), so the
// outlines wind like coastlines instead of running along a grid. A country has one biome kind
// (the same 1/2 ordinary, 1/8 each savanna, dead lands, swamp, mushroom draw as the old lands)
// and one climate. Across a border the readers blend the nearest two or three countries by the
// distance past the bisector, over their own belt half-width (terrain and ground 120 blocks,
// climate 160, marsh 144, relief 150, sky 384), so transitions are 200-800 blocks wide.
// The first town's meadow: every country that comes within about 3.3 km of the first town is
// ordinary country (Native). Square lands still carry towns, power and the walk ledger.
// Pure functions of seed and position: identical on client and host. Sites are cached per
// thread for the 3 x 3 region cells around the last query, and the last few columns asked
// are memoised (one generated column asks several times).
namespace biome_country {
constexpr int CellSize = BlocksPerRegion;   // one Alpha region cell
constexpr int Margin = 2600;                // sites lie this far inside their cell
constexpr int Spacing = 6200;               // and this far apart within it
constexpr int Reach = 400;                  // widest belt half-width any reader blends over
constexpr int MeadowReach = 3300;           // countries this near the first town are ordinary

struct Site { int x, y; unsigned key; Biome biome; WildForm wild; };
struct Near { int count; Biome biome[3]; unsigned key[3]; int gap[3]; WildForm wild[3]; };

inline Biome kindOf(unsigned key) { const unsigned slot = (key >> 20) & 7u; return slot < 4 ? Biome(slot + 1) : Native; }

inline int sitesOf(unsigned seed, int cx, int cy, Site *out) {
    const unsigned h = landHash(seed ^ 0x42494f4du, cx, cy);
    const int want = 2 + int((h >> 5) & 1u);
    const unsigned span = unsigned(CellSize - 2 * Margin);
    int n = 0;
    for (int attempt = 0; attempt < 16 && n < want; ++attempt) {
        const unsigned k = landHash(h, attempt, 77 + n);
        const int x = cx * CellSize + Margin + int(k % span);
        const int y = cy * CellSize + Margin + int((k >> 12) % span);
        bool apart = true;
        for (int i = 0; i < n; ++i) {
            const long long dx = x - out[i].x, dy = y - out[i].y;
            if (dx * dx + dy * dy < (long long)Spacing * Spacing) { apart = false; break; }
        }
        if (!apart) continue;
        out[n].x = x; out[n].y = y;
        out[n].key = landHash(k ^ 0x434e5452u, cx, cy) | 1u;
        out[n].biome = kindOf(out[n].key);
        out[n].wild = out[n].biome==Native
            ? wildHabitat(out[n].key,x,y,landHash(out[n].key^0x7421cddbu,cx,cy)) : WildForm::None;
        // A country mixed into a column is at most sqrt(2)*(CellSize-Margin)
        // from its warped location, plus twice Reach. Allow 1920 per warp
        // axis and an extra zone. Suppress the *whole* country if its support
        // can reach a legacy region, avoiding rectangular seams in old saves.
        if(out[n].wild!=WildForm::None && !frontier::available(x,y,23200))
            out[n].wild=WildForm::None;
        ++n;
    }
    return n;
}

inline float lattice(unsigned seed, int i, int j) { return float(landHash(seed, i, j) & 65535u) / 32767.5f - 1.f; }
inline float valueNoise(unsigned seed, int x, int y, int scale) {
    const int i = floorLand(x, scale), j = floorLand(y, scale);
    float fx = float(x - i * scale) / float(scale), fy = float(y - j * scale) / float(scale);
    fx = fx * fx * (3.f - 2.f * fx); fy = fy * fy * (3.f - 2.f * fy);
    const float a = lattice(seed, i, j), b = lattice(seed, i + 1, j);
    const float c = lattice(seed, i, j + 1), d = lattice(seed, i + 1, j + 1);
    return (a + (b - a) * fx) + ((c + (d - c) * fx) - (a + (b - a) * fx)) * fy;
}
inline void warp(unsigned seed, int x, int y, int &wx, int &wy) {
    wx = x + int(1500.f * valueNoise(seed ^ 0x9a11u, x, y, 6144) + 360.f * valueNoise(seed ^ 0x3b07u, x, y, 1664) +
                 60.f * valueNoise(seed ^ 0x51c3u, x, y, 400));
    wy = y + int(1500.f * valueNoise(seed ^ 0x77e1u, x, y, 6144) + 360.f * valueNoise(seed ^ 0x0c5du, x, y, 1664) +
                 60.f * valueNoise(seed ^ 0x6ab9u, x, y, 400));
}

// The nearest three countries at a column, without the meadow.
inline Near nearestRaw(unsigned seed, int x, int y) {
    struct Block3 { bool used = false; unsigned seed = 0; int cx = 0, cy = 0, n = 0; Site site[27]; };
    thread_local Block3 cache;
    thread_local unsigned revision=0;
    const unsigned current=frontier::epoch();
    if(revision!=current){cache.used=false;revision=current;}
    int wx, wy;
    warp(seed, x, y, wx, wy);
    const int cx = floorLand(wx, CellSize), cy = floorLand(wy, CellSize);
    if (!cache.used || cache.seed != seed || cache.cx != cx || cache.cy != cy) {
        cache.used = true; cache.seed = seed; cache.cx = cx; cache.cy = cy; cache.n = 0;
        for (int i = -1; i <= 1; ++i) for (int j = -1; j <= 1; ++j)
            cache.n += sitesOf(seed, cx + i, cy + j, cache.site + cache.n);
    }
    long long best[3] = {-1, -1, -1};
    int index[3] = {-1, -1, -1};
    for (int s = 0; s < cache.n; ++s) {
        const long long dx = wx - cache.site[s].x, dy = wy - cache.site[s].y, d = dx * dx + dy * dy;
        for (int k = 0; k < 3; ++k) {
            if (index[k] < 0 || d < best[k]) {
                for (int m = 2; m > k; --m) { best[m] = best[m - 1]; index[m] = index[m - 1]; }
                best[k] = d; index[k] = s;
                break;
            }
        }
    }
    Near out{};
    if (index[0] < 0) { out.count = 1; out.biome[0] = Native; out.key[0] = 1u; out.gap[0] = 0; return out; }
    const double d0 = std::sqrt(double(best[0]));
    for (int k = 0; k < 3; ++k) {
        if (index[k] < 0) break;
        const int gap = k == 0 ? 0 : int((std::sqrt(double(best[k])) - d0) * .5);
        if (gap >= Reach) break;
        out.biome[out.count] = cache.site[index[k]].biome;
        out.key[out.count] = cache.site[index[k]].key;
        out.wild[out.count] = cache.site[index[k]].wild;
        out.gap[out.count++] = gap;
    }
    return out;
}

// The countries forced to ordinary country around the first town (revision 7 meadow): every
// country nearest to, or bordering within 200 blocks of, a point within MeadowReach of it.
inline bool meadow(unsigned seed, unsigned key) {
    struct Set { bool ready = false; unsigned seed = 0; int count = 0; unsigned keys[48]; };
    thread_local Set set;
    if (!set.ready || set.seed != seed) {
        set.ready = true; set.seed = seed; set.count = 0;
        static const int dir[16][2] = {{1000, 0}, {924, 383}, {707, 707}, {383, 924}, {0, 1000}, {-383, 924},
                                       {-707, 707}, {-924, 383}, {-1000, 0}, {-924, -383}, {-707, -707},
                                       {-383, -924}, {0, -1000}, {383, -924}, {707, -707}, {924, -383}};
        auto add = [&](unsigned k) {
            for (int i = 0; i < set.count; ++i) if (set.keys[i] == k) return;
            if (set.count < 48) set.keys[set.count++] = k;
        };
        for (int ring = 0; ring <= 4; ++ring) {
            const int r = ring * MeadowReach / 4;
            for (int a = 0; a < (ring ? 16 : 1); ++a) {
                const Near n = nearestRaw(seed, StarterX + dir[a][0] * r / 1000, StarterY + dir[a][1] * r / 1000);
                for (int i = 0; i < n.count; ++i) if (i == 0 || n.gap[i] < 200) add(n.key[i]);
            }
        }
    }
    for (int i = 0; i < set.count; ++i) if (set.keys[i] == key) return true;
    return false;
}

inline Near nearest(unsigned seed, int x, int y) {
    struct Memo { bool used = false; unsigned seed = 0; int x = 0, y = 0; Near n; };
    thread_local Memo memo[4];
    thread_local unsigned next = 0;
    thread_local unsigned revision=0;
    const unsigned current=frontier::epoch();
    if(revision!=current){for(auto &m:memo)m.used=false;revision=current;}
    for (const auto &m : memo) if (m.used && m.seed == seed && m.x == x && m.y == y) return m.n;
    Near n = nearestRaw(seed, x, y);
    for (int i = 0; i < n.count; ++i) {
        if (meadow(seed, n.key[i])) { n.biome[i] = Native; n.wild[i] = WildForm::None; }
    }
    Memo &slot = memo[next++ & 3u];
    slot.used = true; slot.seed = seed; slot.x = x; slot.y = y; slot.n = n;
    return n;
}

// The climate a country holds: ordinary country draws its own heat and wetness (0..1, as the
// old lands did); the Nova kinds keep their bands.
inline float climate(Biome biome, unsigned key, bool heat) {
    static const float heatBands[] = {0.f, .87f, .42f, .66f, .51f};
    static const float wetBands[] = {0.f, .13f, .21f, .93f, .78f};
    const unsigned pick = heat ? key >> 14 : key;
    return biome == Native ? float(pick % 101) / 100.f :
        (heat ? heatBands[biome] : wetBands[biome]) + (int(pick % 11) - 5) * .01f;
}
}
