// The entered regions' shape on a living chart, included by WorldMap.cpp inside namespace cube.
//
// The chart works as Alpha's does: a region is Alpha's landscape region, the country nearer
// one region record's column than any other (World::findNearestRegion, about 64 x 64 zones),
// and the region the traveler stands in is on the chart at once, whole; every region entered
// later is added and stays (LandscapeTile::m_discovered, set by GameController and saved per
// character in the personal map as "land<x>_<y>"). Regions never entered are not drawn.
//
// Country of a shown region that has no detailed zone model yet is drawn from the same wild
// surface the zone generator builds (World::wildSurfaceAt) in muted biome colours:
//  - fine pieces, one sample per 32 blocks (8 x 8 per zone), for the zones within NearRadius
//    of the traveler: the full map's zoomed-in view and the minimap;
//  - wide pieces, one sample per 128 blocks (16 x 16 per 8 x 8 zones), for the whole of each
//    shown region around the traveler: the zoomed-out view.
// Every column is skirted down to its lowest neighbour (a one-sample ring around each piece is
// sampled for that), so pieces at different heights close up without steps or slits.
// Work runs on the map thread in slices of about PassBudgetMs: the country around the traveler
// first, then the current region's wide pieces nearest first, then the rest. Each height sample
// holds only the world's region lock, for that one sample; the zone lock is never taken. Render
// reads an immutable snapshot (one shared_ptr copy per frame). Nothing here is saved.
namespace land_shape {

constexpr int FineStep = 32, FinePer = BlocksPerZone / FineStep;          // 8 samples across a zone
constexpr int WideZones = 8, WideStep = 128, WidePer = WideZones * BlocksPerZone / WideStep; // 16 across 8 zones
constexpr int NearRadius = 16;   // fine pieces around the traveler (the full map's widest zone radius)
constexpr int PromptRadius = 6;  // surveyed before any wide piece
constexpr int WideRegionReach = 1; // shown regions this close (in Alpha region cells) get wide pieces
constexpr double PassBudgetMs = 4.0;
constexpr int MaxFaces = 15000;  // Sprite meshes use 16-bit indices (65536 vertices, 4 per face)

using Key = std::pair<int, int>;
struct Piece {
    int zx = 0, zy = 0;      // zone of the piece's first column
    int base = 0;            // bottom of the model, in map units (8 blocks)
    float horizontal = 4.f;  // map units per column
    float vertical = 1.f;    // map units per voxel level
    std::unique_ptr<Sprite> sprite;
};
struct Snapshot {
    std::map<Key, std::shared_ptr<Piece>> fine; // by zone
    std::map<Key, std::shared_ptr<Piece>> wide; // by wide cell (8 x 8 zones)
    std::set<Key> outside;                      // zones surveyed with no shown country
};
struct Board {
    int seed = 0;
    std::string name;
    std::set<Key> shown;                                // Alpha regions on the chart
    unsigned version = 0;                               // bumped when shown changes
    std::map<Key, std::shared_ptr<Piece>> fine, wide;   // null: surveyed, nothing shown
    std::map<Key, size_t> wideCursor;                   // per shown region, into its cell order
    std::shared_ptr<const Snapshot> snapshot;
    bool dirty = false;
    std::chrono::steady_clock::time_point published{};
};
inline std::mutex &boardLock() { static std::mutex lock; return lock; }
inline std::map<const WorldMap *, Board> &boards() { static std::map<const WorldMap *, Board> all; return all; }

// The zone the open full map is centred on (the traveler plus the chart's pan), noted by
// render each frame it draws; the survey covers the country around it as well as around
// the traveler, so a panned chart has the coarse shape under every zone it shows.
struct ChartCentre {
    std::atomic<const WorldMap *> map{nullptr};
    std::atomic<int> zx{0}, zy{0};
    std::atomic<long long> at{0};
};
inline ChartCentre &chartCentre() { static ChartCentre centre; return centre; }
inline long long nowMs() {
    return std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
inline void noteChart(const WorldMap &map, int zx, int zy) {
    auto &c = chartCentre();
    c.zx = zx; c.zy = zy; c.map = &map; c.at = nowMs();
}
// The open chart's centre zone, if the full map drew within the last 1.5 s.
inline bool chartAt(const WorldMap &map, int &zx, int &zy) {
    auto &c = chartCentre();
    if (c.map.load() != &map || nowMs() - c.at.load() > 1500) return false;
    zx = c.zx; zy = c.zy;
    return true;
}

inline std::shared_ptr<const Snapshot> current(const WorldMap &map) {
    std::lock_guard<std::mutex> hold(boardLock());
    auto it = boards().find(&map);
    return it == boards().end() ? nullptr : it->second.snapshot;
}

inline void publish(Board &board) {
    auto next = std::make_shared<Snapshot>();
    for (const auto &entry : board.fine) {
        if (entry.second) next->fine.emplace(entry.first, entry.second);
        else next->outside.insert(entry.first);
    }
    for (const auto &entry : board.wide)
        if (entry.second) next->wide.emplace(entry.first, entry.second);
    board.snapshot = std::move(next);
    board.dirty = false;
    board.published = std::chrono::steady_clock::now();
}

// The zones Alpha's region builder considers for region (rx, ry) (WorldMap::loadLandscape).
inline bool inRegionBox(const Key &region, int zx, int zy) {
    return zx >= region.first * ZonesPerRegion - ZonesPerRegion && zx < (region.first + 2) * ZonesPerRegion &&
           zy >= region.second * ZonesPerRegion - ZonesPerRegion && zy < (region.second + 2) * ZonesPerRegion;
}

// The wide cells of a region's box, nearest its column first.
inline const std::vector<Key> &wideOrder(const Key &region, int columnX, int columnY) {
    static thread_local std::map<Key, std::vector<Key>> cache;
    auto &order = cache[region];
    if (order.empty()) {
        const int first = (region.first * ZonesPerRegion - ZonesPerRegion) / WideZones;
        const int firstY = (region.second * ZonesPerRegion - ZonesPerRegion) / WideZones;
        const int count = 3 * ZonesPerRegion / WideZones;
        for (int i = 0; i < count; ++i) for (int j = 0; j < count; ++j) order.push_back({first + i, firstY + j});
        const double cx = columnX / double(BlocksPerZone * WideZones), cy = columnY / double(BlocksPerZone * WideZones);
        std::stable_sort(order.begin(), order.end(), [&](const Key &a, const Key &b) {
            const double da = (a.first + .5 - cx) * (a.first + .5 - cx) + (a.second + .5 - cy) * (a.second + .5 - cy);
            const double db = (b.first + .5 - cx) * (b.first + .5 - cx) + (b.second + .5 - cy) * (b.second + .5 - cy);
            return da < db;
        });
        if (cache.size() > 64) { auto keep = std::move(order); cache.clear(); return cache[region] = std::move(keep); }
    }
    return order;
}

// Zone offsets within NearRadius, nearest first.
inline const std::vector<Key> &nearOrder() {
    static const std::vector<Key> order = [] {
        std::vector<Key> all;
        for (int i = -NearRadius; i <= NearRadius; ++i) for (int j = -NearRadius; j <= NearRadius; ++j) all.push_back({i, j});
        std::stable_sort(all.begin(), all.end(), [](const Key &a, const Key &b) {
            return a.first * a.first + a.second * a.second < b.first * b.first + b.second * b.second;
        });
        return all;
    }();
    return order;
}

// Colour of the open country at a column, from the same sources the zone generator uses
// (2.2.9): Alpha's soil, hot rock, desert sand, shore and snow by the column's own climate
// (World::blendedHumidity / blendedTemperature, which carry the biome countries), the fire-land
// rock, then wollay::tintSurface - the very function that colours generated ground, so savanna,
// swamp, mushroom and dead country, their border belts and their gradients match - and last the
// canopy the trees there will carry (mushroom lands' caps, autumn or green woods), by the
// column's vegetation. Everything here is pure; rockColor is left out (it reads zone fields)
// and replaced by its climate tint.
struct Climate { float humidity = .5f, temperature = .5f, fire = 0.f, wood = 0.f; };
inline plasma::Vector<3, unsigned char> ground(World &w, const wollay::Land &land, int x, int y, float h,
                                               const Climate &c, unsigned grain) {
    if (h <= 0.f) return {80, 100, 255};
    using V = plasma::Vector<3, float>;
    auto lerp = [](V a, const V &b, float t) { return a * (1.f - t) + b * t; };
    V color = w.soilColor(x, y);
    const float t = c.temperature, hum = c.humidity;
    if (t > .8f) color = lerp(color, V(190.f, 150.f, 110.f), (std::min)(1.f, (t - .8f) / .1f) * .45f);
    Block block;
    block.type = BlockGrass;
    if (hum < .2f && t > .75f) {
        const float sand = std::clamp((1.f - hum / .2f) * (t - .75f) * 40.f, 0.f, 1.f);
        if (sand >= .5f) block.type = BlockSand;
        color = lerp(color, w.sandColor(x, y), sand);
    }
    const int z = int(h);
    float shore = std::clamp((15 - z) / 10.f - .5f, 0.f, 1.f);
    shore = 1.f - (1.f - shore * shore) * (1.f - shore * shore);
    if (t < .2f) shore *= t / .2f;
    if (shore > 0.f) { color = lerp(color, w.beachColor(x, y), shore); block.type = BlockSand; }
    if (t < .3f) {
        block.type = BlockSnow;
        color = lerp(color, w.snowColor(x, y), std::clamp(1.f - (t - .29f) / .01f, 0.f, 1.f));
    }
    if (c.fire > 0.f) {
        color = lerp(color, V(120.f, 40.f, 12.f), c.fire);
        if (c.fire > .5f) block.type = BlockRock;
    }
    for (int k = 0; k < 3; ++k) block.color[k] = (unsigned char)std::clamp(color[k], 0.f, 255.f);
    wollay::tintSurface(block, land, x, y, z, c.fire);
    V out(block.color[0], block.color[1], block.color[2]);
    // The canopy: the trees this column's country grows.
    if (c.wood > 0.f && block.blockType() != BlockSand && c.fire < .4f) {
        V leaf(40.f, 128.f, 50.f);
        switch (land.biome) {
        case wollay::Mushroom: {
            // The mushroom country's favoured species (WollayLandGeneration.cpp mushroom_flora).
            static const float caps[9][3] = {{196,170,128},{176,112,60},{236,228,206},{214,148,72},{196,40,36},
                                             {60,190,196},{122,70,160},{150,118,170},{226,121,41}};
            const unsigned scheme = land.country * 2654435761u + 0x6d757368u;
            leaf = V(0.f, 0.f, 0.f);
            for (int f = 0; f < 3; ++f) {
                const float *cc = caps[(scheme >> (3 * f + 2)) % 9];
                leaf += V(cc[0], cc[1], cc[2]) * (1.f / 3.f);
            }
            break; }
        case wollay::Swamp: leaf = V(51.f, 108.f, 66.f); break;
        case wollay::Savanna: leaf = V(89.f, 141.f, 47.f); break;
        case wollay::DeadLands: leaf = V(96.f, 88.f, 96.f); break;
        default:
            // Alpha's leaves: green where warm, autumn red and orange in cool wet country,
            // pink or green in cool dry country, snowed under in the cold.
            if (t < .6f) leaf = lerp(leaf, hum > .5f ? V(227.f, 60.f, 25.f) : V(120.f, 85.f, 75.f), std::clamp((.6f - t) * 10.f, 0.f, 1.f));
            if (t < .2f) leaf = lerp(leaf, V(220.f, 232.f, 250.f), std::clamp((.2f - t) / .1f, 0.f, 1.f));
            break;
        }
        const auto &look=wollay::wildLook(land.mixWild[0]);
        if(look.kind!=wollay::NoWildBiome)
            for(int k=0;k<3;++k)leaf[k]=.55f*wollay::wildChannel(look.shade,k)+.45f*wollay::wildChannel(look.tips,k);
        const float share = land.biome == wollay::Savanna ? .15f : land.biome == wollay::DeadLands ? .1f : .5f;
        out = lerp(out, leaf, std::clamp(c.wood, 0.f, 1.f) * share);
    }
    const float rock = std::clamp((h - 150.f) / 80.f, 0.f, 1.f) * .5f;
    const float vary = float(int(grain % 13) - 6);
    plasma::Vector<3, unsigned char> result;
    for (int k = 0; k < 3; ++k) {
        const float v = out[k] + (130.f - out[k]) * rock;
        // Pure red, green or blue would be marker voxels (Sprite::isEmpty).
        result[k] = (unsigned char)std::clamp(v * .92f + vary, 8.f, 250.f);
    }
    return result;
}

// The world has the records every sample of region (rx, ry)'s box leans on: membership reads
// the 3 x 3 records around a sample, terrainProfile the regions around its column.
inline bool recordsReady(World &w, int rx, int ry) {
    for (int i = rx - 2; i <= rx + 2; ++i) for (int j = ry - 2; j <= ry + 2; ++j)
        if (!w.getRegionRecord(i, j)) return false;
    return true;
}

struct Built {
    bool done = false;              // false: the pass ran out of time
    std::shared_ptr<Piece> piece;   // null when nothing of the piece is shown
};

// An n x n piece at step blocks per column from block (ox, oy) (zone (zx, zy)).
inline Built build(WorldMap &map, World &w, const std::vector<Key> &shown, int zx, int zy, int n, int step,
                   std::chrono::steady_clock::time_point deadline) {
    Built out;
    const int ox = zx * BlocksPerZone, oy = zy * BlocksPerZone;
    const int side = n + 2;
    std::vector<char> inside(size_t(side) * side, 0), need(size_t(side) * side, 0);
    std::vector<float> height(size_t(side) * side, 0.f);
    std::vector<Climate> climate(size_t(side) * side);
    auto at = [side](int i, int j) { return size_t(j + 1) * side + size_t(i + 1); };
    auto column = [&](int i, int j, int &x, int &y) { x = ox + i * step + step / 2; y = oy + j * step + step / 2; };
    bool any = false;
    // Membership: the Alpha region of each sample, one row per brief region lock.
    for (int j = 0; j < n; ++j) {
        w.enterRegions();
        for (int i = 0; i < n; ++i) {
            int x, y;
            column(i, j, x, y);
            const auto region = w.findNearestRegion(x, y);
            for (const auto &s : shown)
                if (s.first == region[0] && s.second == region[1]) { inside[at(i, j)] = 1; any = true; break; }
        }
        w.leaveRegions();
    }
    if (!any) { out.done = true; return out; }
    for (int j = 0; j < n; ++j) for (int i = 0; i < n; ++i) {
        if (!inside[at(i, j)]) continue;
        need[at(i, j)] = need[at(i - 1, j)] = need[at(i + 1, j)] = need[at(i, j - 1)] = need[at(i, j + 1)] = 1;
    }
    // Heights, each sample under its own brief region lock.
    for (int j = -1; j <= n; ++j) {
        if (std::chrono::steady_clock::now() > deadline) return out;
        for (int i = -1; i <= n; ++i) {
            if (!need[at(i, j)]) continue;
            int x, y;
            column(i, j, x, y);
            if (x < 0 || y < 0 || x >= BlocksPerWorld || y >= BlocksPerWorld) { height[at(i, j)] = 0.f; continue; }
            w.enterRegions();
            height[at(i, j)] = w.wildSurfaceAt(x, y);
            if (inside[at(i, j)]) {
                Climate &c = climate[at(i, j)];
                c.humidity = w.blendedHumidity(x, y);
                c.temperature = w.blendedTemperature(x, y);
                c.fire = w.blendedFirelands(x, y);
                c.wood = w.vegetationDensity(x, y, nullptr);
            }
            w.leaveRegions();
        }
    }
    // Voxel levels of 8 blocks, coarser where a steep piece would exceed a mesh.
    float vertical = 1.f;
    std::vector<int> top(size_t(side) * side, 0), bottom(size_t(side) * side, 0);
    int low = 0, high = 0;
    for (;;) {
        const float unit = 8.f * vertical;
        for (int j = -1; j <= n; ++j) for (int i = -1; i <= n; ++i)
            if (need[at(i, j)]) top[at(i, j)] = int(std::floor((std::max)(height[at(i, j)], -1.f) / unit));
        low = 1 << 20; high = -(1 << 20);
        long faces = 0;
        for (int j = 0; j < n; ++j) for (int i = 0; i < n; ++i) {
            if (!inside[at(i, j)]) continue;
            const int t = top[at(i, j)];
            int b = t;
            for (const auto &d : {Key{-1, 0}, Key{1, 0}, Key{0, -1}, Key{0, 1}})
                b = (std::min)(b, top[at(i + d.first, j + d.second)]);
            bottom[at(i, j)] = b;
            low = (std::min)(low, b);
            high = (std::max)(high, t);
            faces += 2 + 4L * (t - b + 1);
        }
        if ((faces <= MaxFaces && high - low < 250) || vertical >= 16.f) break;
        vertical *= 2.f;
    }
    auto piece = std::make_shared<Piece>();
    piece->zx = zx; piece->zy = zy;
    piece->horizontal = float(step) / 8.f;
    piece->vertical = vertical;
    piece->base = int(std::lround(low * vertical));
    piece->sprite = std::make_unique<Sprite>(map.m_device, false);
    piece->sprite->resize(n, n, (std::min)(high - low + 1, 255));
    const int seed = w.m_generationSeed;
    for (int j = 0; j < n; ++j) for (int i = 0; i < n; ++i) {
        if (!inside[at(i, j)]) continue;
        int x, y;
        column(i, j, x, y);
        const auto land = wollay::landAt(seed, x, y, w.m_compactSettlements, true);
        const unsigned grain = wollay::landHash(unsigned(seed) ^ 0x4c414e44u, x / FineStep, y / FineStep);
        const auto color = ground(w, land, x, y, height[at(i, j)], climate[at(i, j)], grain);
        const int t = top[at(i, j)] - low;
        for (int k = (std::max)(0, bottom[at(i, j)] - low); k <= t && k < 255; ++k) {
            auto shade = color;
            if (k < t) for (int c = 0; c < 3; ++c) shade[c] = (unsigned char)(shade[c] * 3 / 4);
            piece->sprite->voxel(i, j, k) = shade;
        }
    }
    piece->sprite->updateMesh();
    out.done = true;
    out.piece = std::move(piece);
    return out;
}

// One map-thread pass: keep the shown regions in step with the traveler's discoveries, then
// survey pieces until the pass budget is spent.
inline void survey(WorldMap &map) {
    World &w = *map.m_world;
    if (!w.m_livingGeography || w.getName().empty() || !w.m_localPlayer) return;
    const auto start = std::chrono::steady_clock::now();
    const auto deadline = start + std::chrono::microseconds(int(PassBudgetMs * 1000));
    const int px = int(w.m_localPlayer->m_entityData.position[0]), py = int(w.m_localPlayer->m_entityData.position[1]);
    if (px < 0 || py < 0 || px >= BlocksPerWorld || py >= BlocksPerWorld) return;
    const int pzx = px / BlocksPerZone, pzy = py / BlocksPerZone;
    // The open chart's centre when it is panned away from the traveler's zone.
    int czx = pzx, czy = pzy;
    const bool panned = chartAt(map, czx, czy) && (czx != pzx || czy != pzy);
    const int cellX = px / BlocksPerRegion, cellY = py / BlocksPerRegion;

    // The region underfoot and the entered regions around it.
    w.enterRegions();
    const auto here = w.findNearestRegion(px, py);
    const bool hereReady = here[0] >= 0 && recordsReady(w, here[0], here[1]);
    std::map<Key, plasma::Vector<2, int>> columns;
    for (int i = cellX - WideRegionReach - 1; i <= cellX + WideRegionReach + 1; ++i)
        for (int j = cellY - WideRegionReach - 1; j <= cellY + WideRegionReach + 1; ++j)
            if (auto *record = w.getRegionRecord(i, j)) columns[{i, j}] = record->column;
    w.leaveRegions();
    if (here[0] < 0 || !hereReady) return;
    std::set<Key> shown{{here[0], here[1]}};
    map.enterRegions();
    for (int i = cellX - WideRegionReach - 1; i <= cellX + WideRegionReach + 1; ++i)
        for (int j = cellY - WideRegionReach - 1; j <= cellY + WideRegionReach + 1; ++j) {
            if (i < 0 || j < 0 || i >= RegionsPerWorld || j >= RegionsPerWorld) continue;
            const LandscapeTile *tile = map.m_landscape[i][j];
            if (tile && tile->m_discovered) shown.insert({i, j});
        }
    map.leaveRegions();

    std::vector<Key> shownList(shown.begin(), shown.end());
    std::vector<Key> fineWork, wideWork;
    unsigned version = 0;
    {
        std::lock_guard<std::mutex> hold(boardLock());
        auto &board = boards()[&map];
        if (board.seed != w.m_generationSeed || board.name != w.getName()) {
            board = Board{};
            board.seed = w.m_generationSeed;
            board.name = w.getName();
            board.snapshot = std::make_shared<Snapshot>();
        }
        if (shown != board.shown) {
            // Country along a region that joined or left the chart is surveyed again.
            std::vector<Key> changed;
            for (const auto &r : shown) if (!board.shown.count(r)) changed.push_back(r);
            for (const auto &r : board.shown) if (!shown.count(r)) changed.push_back(r);
            for (auto *pieces : {&board.fine, &board.wide}) {
                const int scale = pieces == &board.wide ? WideZones : 1;
                for (auto it = pieces->begin(); it != pieces->end();) {
                    bool drop = false;
                    for (const auto &r : changed)
                        drop = drop || inRegionBox(r, it->first.first * scale + scale / 2, it->first.second * scale + scale / 2) ||
                               inRegionBox(r, it->first.first * scale, it->first.second * scale);
                    it = drop ? pieces->erase(it) : std::next(it);
                }
            }
            board.shown = shown;
            board.wideCursor.clear();
            ++board.version;
            board.dirty = true;
        }
        version = board.version;
        // Fine pieces stay near the traveler (and the open chart's centre); wide pieces inside
        // the shown regions' boxes.
        auto remoteFrom = [](const Key &zone, int zx, int zy) {
            return std::abs(zone.first - zx) > NearRadius + 3 || std::abs(zone.second - zy) > NearRadius + 3;
        };
        for (auto it = board.fine.begin(); it != board.fine.end();) {
            const bool remote = remoteFrom(it->first, pzx, pzy) && (!panned || remoteFrom(it->first, czx, czy));
            if (remote) board.dirty = true;
            it = remote ? board.fine.erase(it) : std::next(it);
        }
        for (auto it = board.wide.begin(); it != board.wide.end();) {
            bool keep = false;
            for (const auto &r : shown)
                keep = keep || inRegionBox(r, it->first.first * WideZones + WideZones / 2, it->first.second * WideZones + WideZones / 2);
            if (!keep) board.dirty = true;
            it = keep ? std::next(it) : board.wide.erase(it);
        }
        // The work of this pass, in order: the country around the traveler (and the open
        // chart's centre), the current region's wide pieces, the other regions' wide pieces.
        const auto &ring = nearOrder();
        // Unsurveyed zones around (cx, cy) out to the squared distance limit, nearest first.
        auto queueFine = [&](int cx, int cy, int limit) {
            for (const auto &d : ring) {
                if (fineWork.size() >= 48 || d.first * d.first + d.second * d.second > limit) break;
                const Key zone{cx + d.first, cy + d.second};
                if (zone.first >= 0 && zone.second >= 0 && !board.fine.count(zone) &&
                    std::find(fineWork.begin(), fineWork.end(), zone) == fineWork.end())
                    fineWork.push_back(zone);
            }
        };
        // Every zone the zoomed-in chart or minimap can show (NearRadius) gets its fine piece
        // before any wide piece: a zone there without a built model has nothing else to draw,
        // so a delayed fine piece is a hole. The prompt ring goes first, then the rest.
        queueFine(pzx, pzy, PromptRadius * PromptRadius);
        if (panned) queueFine(czx, czy, PromptRadius * PromptRadius);
        if (fineWork.empty()) {
            queueFine(pzx, pzy, 1 << 30);
            if (panned) queueFine(czx, czy, 1 << 30);
        }
        auto queueWide = [&](const Key &region) {
            auto c = columns.find(region);
            if (c == columns.end()) return;
            const auto &order = wideOrder(region, c->second[0], c->second[1]);
            size_t &cursor = board.wideCursor[region];
            while (cursor < order.size() && board.wide.count(order[cursor])) ++cursor;
            for (size_t k = cursor; k < order.size() && wideWork.size() < 64; ++k)
                if (!board.wide.count(order[k]) &&
                    std::find(wideWork.begin(), wideWork.end(), order[k]) == wideWork.end()) wideWork.push_back(order[k]);
        };
        if (fineWork.empty()) queueWide({here[0], here[1]});
        if (fineWork.empty() && wideWork.empty())
            for (const auto &r : shownList)
                if (std::abs(r.first - cellX) <= WideRegionReach && std::abs(r.second - cellY) <= WideRegionReach) queueWide(r);
        if (fineWork.empty() && wideWork.empty()) {
            if (board.dirty) publish(board);
            return;
        }
    }
    // Wide pieces only for regions whose records (and their neighbours') are loaded.
    for (const auto &r : shownList) {
        w.enterRegions();
        const bool ready = recordsReady(w, r.first, r.second);
        w.leaveRegions();
        if (!ready)
            wideWork.erase(std::remove_if(wideWork.begin(), wideWork.end(), [&](const Key &cell) {
                return inRegionBox(r, cell.first * WideZones + WideZones / 2, cell.second * WideZones + WideZones / 2);
            }), wideWork.end());
    }
    std::vector<std::pair<Key, std::shared_ptr<Piece>>> fineDone, wideDone;
    // The first piece of a pass always completes, so a slow piece cannot stall the survey.
    bool first = true;
    auto until = [&]() { const auto limit = first ? start + std::chrono::milliseconds(60) : deadline; first = false; return limit; };
    for (const auto &zone : fineWork) {
        if (!first && std::chrono::steady_clock::now() > deadline) break;
        auto built = build(map, w, shownList, zone.first, zone.second, FinePer, FineStep, until());
        if (built.done) fineDone.emplace_back(zone, std::move(built.piece));
    }
    for (const auto &cell : wideWork) {
        if (!first && std::chrono::steady_clock::now() > deadline) break;
        auto built = build(map, w, shownList, cell.first * WideZones, cell.second * WideZones, WidePer, WideStep, until());
        if (built.done) wideDone.emplace_back(cell, std::move(built.piece));
    }
    std::lock_guard<std::mutex> hold(boardLock());
    auto &board = boards()[&map];
    if (board.seed != w.m_generationSeed || board.name != w.getName() || board.version != version) return;
    for (auto &entry : fineDone) { board.fine[entry.first] = std::move(entry.second); board.dirty = true; }
    for (auto &entry : wideDone) { board.wide[entry.first] = std::move(entry.second); board.dirty = true; }
    // Publish at most about six times a second while work goes on.
    if (board.dirty && std::chrono::steady_clock::now() - board.published > std::chrono::milliseconds(150)) publish(board);
}

inline void forget(const WorldMap &map) {
    std::lock_guard<std::mutex> hold(boardLock());
    boards().erase(&map);
}
}
