// Patch 731 (the player, 2026-12-09, of a grand capital: "there's no foliage at all in this city. There's no trees,
// plants, town squares, anything"; and "I don't think regular small towns or cities have any foliage in them
// either, like a couple trees or anything"): every revision-7 town grows things. Included by CityQuarters.inl
// inside namespace city_quarters, and run last in `furnish`, when every house, wall, square and work of the
// zone stands, so a tree is only ever planted on open ground with nothing built over it.
//
//   - trees along the streets: a wide capital's avenues carry a tree in a pit at their kerbs every dozen
//     blocks; every town's streets keep trees on the verge wherever the ground beside them is open;
//   - trees in the yards and gaps between the houses, and at the corners of a plain square;
//   - bushes and flowers against house walls and along the verges.
//
// What grows is the country's own (the same reading of the country as the streets' paving and the houses'
// materials): broadleaves in the meadows, pines in the snow and on the mountains, palms in the desert and the
// jungle, willows in the marsh, flat-topped thorn trees on the savanna, great mushrooms in spore country and
// bare black trees in the ash. A capital's stone wards add cypresses and trees in blossom.
//
// Patch 734: those are the town's small trees. Most spots with room now grow the open country's own tree
// instead (see "the country's own trees" below), with the small ones among them.

namespace greenery {
enum Style { Broadleaf, Blossom, Pine, SnowPine, Palm, Willow, Thorn, Mushroom, Bare, Cypress };

int country(const Ctx &c) {
    const float hum = c.w.terrainHumidity(c.t.cx, c.t.cy, nullptr), temp = c.w.terrainTemperature(c.t.cx, c.t.cy, nullptr);
    const Block native = c.w.terrainBlock(c.t.cx, c.t.cy, (std::max)(10, c.base), hum, temp, nullptr);
    const auto land = wollay::landAt(c.w.m_generationSeed, c.t.cx, c.t.cy, c.w.m_compactSettlements, true).biome;
    return int(roadsurf::classify(native.blockType(), temp, hum, c.w.blendedFirelands(c.t.cx, c.t.cy), land));
}

// A leaf is only ever hung in open air: a crown wraps round an eave, it never cuts into one.
void leaf(const Ctx &c, int x, int y, int z, Rgb col) {
    if (!c.owns(x, y)) return;
    if (c.w.getBlock(x, y, z, &c.z).blockType() != BlockAir) return;
    c.w.setBlock(x, y, z, Block(col, (unsigned char)BlockLeaves), &c.z);
}
void wood(const Ctx &c, int x, int y, int z, Rgb col) {
    if (c.owns(x, y)) c.w.setBlock(x, y, z, Block(col, (unsigned char)BlockTree), &c.z);
}
void ball(const Ctx &c, int x, int y, int z, int r, Rgb base, unsigned h, int squash = 2) {
    for (int dx = -r; dx <= r; ++dx) for (int dy = -r; dy <= r; ++dy) for (int dz = -1; dz <= r; ++dz) {
        const int d = dx * dx + dy * dy + dz * dz * squash;
        if (d > r * r + 1) continue;
        const unsigned n = wollay::landHash(h, x + dx * 3 + dz, y + dy * 3 - dz);
        if (d >= r * r && (n & 1u)) continue;
        const int s = int((n >> 3) % 5u) * 5 - 8;
        leaf(c, x + dx, y + dy, z + dz, grand::tint(base, s));
    }
}

void tree(const Ctx &c, int x, int y, int g, int style, unsigned h) {
    const Rgb bark(104, 76, 50);
    switch (style) {
    case Broadleaf: case Blossom: {
        const int height = 4 + int(h % 3u), r = 2 + int((h >> 4) % 2u);
        for (int i = 1; i <= height; ++i) wood(c, x, y, g + i, bark);
        static const Rgb greens[] = {Rgb(62, 128, 52), Rgb(74, 140, 58), Rgb(54, 116, 60), Rgb(92, 146, 54)};
        static const Rgb blooms[] = {Rgb(238, 160, 190), Rgb(244, 190, 208), Rgb(226, 132, 160)};
        ball(c, x, y, g + height + 1, r, style == Blossom ? blooms[(h >> 8) % 3u] : greens[(h >> 8) % 4u], h);
        break;
    }
    case Pine: case SnowPine: {
        const int height = 8 + int(h % 4u);
        for (int i = 1; i <= height - 2; ++i) wood(c, x, y, g + i, Rgb(86, 62, 46));
        for (int i = 3; i <= height + 1; ++i) {
            const int left = height + 1 - i, r = (std::min)(3, left / 2 + ((i & 1) ? 0 : 1));
            const bool tier = (i & 1) == 0;
            for (int dx = -r; dx <= r; ++dx) for (int dy = -r; dy <= r; ++dy) {
                if (dx * dx + dy * dy > r * r + (r > 1 ? 1 : 0)) continue;
                const int s = int(wollay::landHash(h, x + dx + i, y + dy) % 4u) * 4;
                const bool cap = style == SnowPine && (!tier || dx * dx + dy * dy >= r * r - 1);
                leaf(c, x + dx, y + dy, g + i, cap && (i & 1) ? Rgb(238, 242, 248) : Rgb(34 + s, 86 + s, 54 + s));
            }
        }
        if (style == SnowPine) leaf(c, x, y, g + height + 2, Rgb(238, 242, 248));
        break;
    }
    case Palm: {
        const int height = 7 + int(h % 4u), lean = (h >> 5) & 1u ? 1 : -1, axis = (h >> 6) & 1u;
        int px = x, py = y;
        for (int i = 1; i <= height; ++i) {
            if (i == height / 2 + 1) (axis ? px : py) += lean;
            wood(c, px, py, g + i, (i & 1) ? Rgb(156, 122, 80) : Rgb(140, 108, 70));
        }
        static const int d[8][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}, {1, 1}, {-1, 1}, {1, -1}, {-1, -1}};
        for (int k = 0; k < 8; ++k) for (int i = 1; i <= (k < 4 ? 4 : 3); ++i) {
            const int drop = i <= 1 ? -1 : i <= 2 ? 0 : i - 2;
            leaf(c, px + d[k][0] * i, py + d[k][1] * i, g + height - drop, (i & 1) ? Rgb(64, 146, 58) : Rgb(84, 162, 62));
        }
        leaf(c, px, py, g + height + 1, Rgb(84, 162, 62));
        break;
    }
    case Willow: {
        const int height = 4 + int(h % 2u);
        for (int i = 1; i <= height; ++i) wood(c, x, y, g + i, Rgb(92, 78, 56));
        ball(c, x, y, g + height + 1, 3, Rgb(98, 132, 70), h, 3);
        for (int dx = -3; dx <= 3; ++dx) for (int dy = -3; dy <= 3; ++dy) {
            const int d = dx * dx + dy * dy;
            if (d < 6 || d > 11) continue;
            const unsigned n = wollay::landHash(h ^ 0x77u, x + dx, y + dy);
            if (n % 3u == 0) continue;
            for (int i = 0; i < 2 + int((n >> 4) % 3u); ++i) leaf(c, x + dx, y + dy, g + height - i, Rgb(110, 142, 76));
        }
        break;
    }
    case Thorn: {
        const int height = 5 + int(h % 2u);
        for (int i = 1; i <= height; ++i) wood(c, x, y, g + i, Rgb(112, 90, 64));
        for (int dx = -4; dx <= 4; ++dx) for (int dy = -4; dy <= 4; ++dy) {
            const int d = dx * dx + dy * dy;
            const int s = int(wollay::landHash(h, x + dx, y + dy) % 4u) * 5;
            if (d <= 17) leaf(c, x + dx, y + dy, g + height + 1, Rgb(118 + s, 138 + s, 58));
            if (d <= 6) leaf(c, x + dx, y + dy, g + height + 2, Rgb(130 + s, 150 + s, 62));
            if (d > 2 && d <= 8 && ((dx == 0) != (dy == 0))) wood(c, x + dx / 2, y + dy / 2, g + height, Rgb(112, 90, 64));
        }
        break;
    }
    case Mushroom: {
        const int height = 4 + int(h % 4u), r = 2 + int((h >> 4) % 2u);
        static const Rgb caps[] = {Rgb(196, 70, 84), Rgb(124, 92, 180), Rgb(72, 150, 160), Rgb(222, 150, 70)};
        const Rgb cap = caps[(h >> 8) % 4u];
        for (int i = 1; i <= height; ++i) wood(c, x, y, g + i, Rgb(234, 226, 210));
        for (int dx = -r - 1; dx <= r + 1; ++dx) for (int dy = -r - 1; dy <= r + 1; ++dy) {
            const int d = dx * dx + dy * dy;
            const bool spot = wollay::landHash(h, x + dx * 2, y + dy * 2) % 6u == 0;
            if (d <= (r + 1) * (r + 1) && d > (r - 1) * (r - 1)) leaf(c, x + dx, y + dy, g + height, grand::tint(cap, -22));
            if (d <= r * r + 1) leaf(c, x + dx, y + dy, g + height + 1, spot ? Rgb(244, 238, 226) : cap);
            if (d <= (r - 1) * (r - 1)) leaf(c, x + dx, y + dy, g + height + 2, spot ? Rgb(244, 238, 226) : grand::tint(cap, 14));
        }
        break;
    }
    case Bare: {
        const int height = 5 + int(h % 3u);
        const Rgb dead(58, 50, 52);
        for (int i = 1; i <= height; ++i) wood(c, x, y, g + i, dead);
        static const int d[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
        for (int k = 0; k < 4; ++k) {
            if ((h >> (8 + k)) & 1u) continue;
            const int at = height - 1 - k % 2;
            wood(c, x + d[k][0], y + d[k][1], g + at, dead);
            wood(c, x + d[k][0] * 2, y + d[k][1] * 2, g + at + 1, dead);
        }
        break;
    }
    default: {   // Cypress
        const int height = 6 + int(h % 4u);
        wood(c, x, y, g + 1, bark);
        for (int i = 2; i <= height + 1; ++i) {
            const int s = int(wollay::landHash(h, x, y + i) % 4u) * 4;
            const Rgb col(34 + s, 92 + s, 48 + s);
            if (i <= height - 1) wood(c, x, y, g + i, bark); else leaf(c, x, y, g + i, col);
            if (i > 2 && i < height) { leaf(c, x + 1, y, g + i, col); leaf(c, x - 1, y, g + i, col); leaf(c, x, y + 1, g + i, col); leaf(c, x, y - 1, g + i, col); }
        }
        break;
    }
    }
}

// ---- Patch 734: the country's own trees ---------------------------------------------------------------
// The player, 2026-12-10, of a fortified town's street: "The trees in cities still feel pretty artificial. Use the
// game's actual tree designs. You can still use these small ones you made, but when it's just these, it
// doesn't feel natural." So most of a town's trees are now the trees of the open country about it, grown by
// the same builders (World::buildTree: the round crown with its branch crowns, the arching tree, the birch,
// the conifer, the vined jungle tree, the leaning palm; wollay::placeBiomeTree in swamp and savanna), picked
// by the same climate rule as in the wild (generateZone's tree grid) and sized from the small end of the
// wild's range so they stand in a street or a yard. The small trees above stay among them, and are all that
// grows where there is no room, at a zone's edge, in spore country and in the ash.
//
// The wild builders write wherever their shape falls. In a town a tree is grown, and then every column about
// it is put back as it stood up to a height: all of it under a roof or a wall top (a crown lies on a roof,
// it never cuts into a house), five blocks of headroom over paving, three over open ground, and clear of
// every lamp, stall and bench. Only the trunk's own foot keeps its roots.

// World::buildTree and its foliage draw from rand(). The zone's own stream must come out of the greenery as
// it went in (later passes place objects and people by it, and saved zones count those), and a tree must not
// depend on what was drawn before it. So the stream's state is read once (MSVC's rand: state = state *
// 214013 + 2531011, the value is bits 16..30; four draws name the state, bit 31 never shows and never
// matters), every tree is grown from a seed of its own place, and the stream is put back at the end.
struct Stream {
    bool held = false, known = false;
    unsigned before = 0;
    void hold() {
        if (held) return;
        held = true;
        const int d[4] = {rand(), rand(), rand(), rand()};
        for (unsigned low = 0; low < 0x10000u && !known; ++low) {
            const unsigned first = (unsigned(d[0]) << 16) | low;
            unsigned s = first;
            bool same = true;
            for (int i = 1; i < 4 && same; ++i) {
                s = s * 214013u + 2531011u;
                same = int((s >> 16) & 0x7fffu) == d[i];
            }
            if (!same) continue;
            unsigned inverse = 214013u;   // of the multiplier, modulo 2^32
            for (int i = 0; i < 5; ++i) inverse *= 2u - 214013u * inverse;
            before = (first - 2531011u) * inverse;
            known = true;
        }
    }
    ~Stream() { if (held && known) srand(before); }
};

// A zone's natural trees as they are planted, and each column's own top (ground, paving, water or building;
// never a trunk or foliage), read once.
struct Grove {
    Stream stream;
    std::vector<int> tops;
    struct Stand { int x, y; };
    std::vector<Stand> stood;
    int top(const Ctx &c, int x, int y) {
        if (!c.owns(x, y)) return 100000;
        if (tops.empty()) tops.assign(256 * 256, (std::numeric_limits<int>::min)());
        int &t = tops[std::size_t(x - c.bx) + std::size_t(y - c.by) * 256];
        if (t == (std::numeric_limits<int>::min)()) t = c.ground(x, y);
        return t;
    }
    bool beside(int x, int y, int reach) const {
        for (const auto &s : stood) if (magnitude(s.x - x) <= reach && magnitude(s.y - y) <= reach) return true;
        return false;
    }
};

// How far the ground about a spot runs with nothing standing over it (a house, a wall, a bank, the zone's
// edge), up to `most` blocks.
int room(const Ctx &c, Grove &G, int x, int y, int g, int most) {
    for (int r = 1; r <= most; ++r)
        for (int i = -r; i <= r; ++i) {
            const int px[4] = {x + i, x + i, x - r, x + r}, py[4] = {y - r, y + r, y + i, y + i};
            for (int k = 0; k < 4; ++k) if (G.top(c, px[k], py[k]) > g + 3) return r - 1;
        }
    return most;
}

// One natural tree: World::buildTree's kind (or -1: wollay::placeBiomeTree of `biome`) and its size, the zone
// edge it must keep, how far its shape can reach, its foot and how far below its ground it can hang.
struct Wild { int kind = 0, biome = 0, radius = 0, height = 0, edge = 0, reach = 0, foot = 1, drop = 8; };

// What the open country would grow at this spot (generateZone's tree grid, with the spot's own hash for its
// draws), in a size that the room about it holds. False where the country's trees are not Alpha's or the
// swamp's and savanna's (spore country, the ash) or nothing fits.
bool species(const Ctx &c, int x, int y, unsigned h, int space, Wild &t) {
    World &w = c.w;
    Field *f = w.getField(x, y, &c.z);
    if (!f || f->firelands > 0.4f || space < 3) return false;
    const auto land = wollay::landAt(w.m_generationSeed, x, y, w.m_compactSettlements, w.m_livingGeography);
    const wollay::Biome biome = wollay::scatterBiome(land, wollay::landHash(0x54524545u, x, y));
    if (biome == wollay::DeadLands || biome == wollay::Mushroom) return false;
    const float temp = w.terrainTemperature(x, y, &c.z), hum = w.terrainHumidity(x, y, &c.z);
    const unsigned k = wollay::landHash(h ^ 0x6b696e64u, x, y);
    int kind = (k & 1u) ? 5 : 0;
    if (biome == wollay::Savanna) kind = -1;
    else if (biome == wollay::Swamp) kind = (k >> 1) % 10u < 6u ? -1 : 4;
    else {
        const float variety = noise(w.m_treeKindNoiseOffsets[0] + x * 0.001, w.m_treeKindNoiseOffsets[1] + y * 0.001);
        if (variety > 0.3f) { if ((k >> 1) % 10u != 0) kind = 1; }
        else if ((k >> 1) % 10u == 0) kind = 1;
        if ((k >> 5) % 10u == 0) kind = 2;
        if (temp > 0.8f && hum > 0.7f) {
            kind = 4 + int((k >> 9) & 1u);
            if ((k >> 10) % 4u == 0) kind = 3;
        }
        const float birches = noise(x * 0.001 + 8473.0, y * 0.001 + 9438.0);
        if (temp < 0.3f) kind = temp > 0.2f && birches > 0.6f && (k >> 12) % 5u != 0 ? 2 : 1;
        else if (temp < 0.7f && birches > 0.8f && (k >> 12) % 5u != 0) kind = 2;
        if (temp > 0.8f && hum < 0.2f) kind = 3;
    }
    // A tree the spot cannot hold gives way to the round one, which stands anywhere a tree can.
    if (kind == 5 && space < 6) kind = 0;
    if (kind == 2 && space < 4) kind = 0;
    if (kind == -1 && space < 4) { if (biome == wollay::Savanna) return false; kind = 4; }
    const unsigned s = k >> 16;
    t.kind = kind;
    t.biome = int(biome);
    t.drop = 8;
    switch (kind) {
    case 0: case 4: {
        t.radius = space >= 5 ? 5 + int(s % 4u) : 4 + int(s % 2u);
        t.height = 7 + int((s >> 3) % 4u) + (t.radius >= 7 ? 2 : 0);
        const float foot = float(t.radius) * 0.25f;
        t.foot = foot > 1.5f ? 3 : foot >= 1.5f ? 2 : 1;
        t.edge = int(std::ceil(3.25f * foot)) + 3;
        t.reach = int(std::ceil(6.f * foot)) + 3;
        if (kind == 4) t.drop = 24;   // its vines
        break;
    }
    case 2:
        t.radius = 6;
        t.height = 9 + int(s % 5u);
        t.foot = 2; t.edge = 8; t.reach = 12;
        break;
    case 1:
        t.radius = space >= 4 ? 3 + int(s % 2u) : 3;
        t.height = 6 + int((s >> 3) % 4u);   // the builder doubles a conifer's height
        t.foot = 1;
        t.edge = t.reach = int(std::ceil(1.4f * float(t.radius))) + 3;
        break;
    case 5: {
        t.radius = 5 + int(s % 4u);
        t.height = 12 + int((s >> 3) % 5u);   // the builder keeps seven tenths of it
        const float foot = float(t.radius) * 0.25f;
        const int arm = (std::min)(3, int(float(t.radius) * 0.2f));
        const int tall = (std::max)(int(float(t.height) * 0.7f), arm * 8);
        t.foot = foot > 1.5f ? 3 : foot >= 1.5f ? 2 : 1;
        t.edge = int(std::ceil(foot + 4.2f * float(arm))) + 3;
        t.reach = int(std::ceil(foot + 4.2f * float(arm) + 1.25f * (0.625f * float(tall) + 2.f))) + 2;
        break;
    }
    case 3: {
        // The leaning palm: its top may stand half its height off its foot, with the leaf models round it.
        int leafSpan = 8;
        for (int id : {int(SpritePalmLeaf), int(SpritePalmLeafDiagonal)})
            if (Sprite *leafModel = w.m_spriteManager.sprite(id))
                leafSpan = (std::max)(leafSpan, (std::max)(leafModel->sizeX(), leafModel->sizeY()));
        t.height = 10 + int(s % 5u);
        if (space < t.height / 2 + 3) return false;
        t.radius = leafSpan + 1;   // the builder keeps the leaning top this far inside the zone
        t.foot = 2; t.edge = 4;
        t.reach = t.height / 2 + leafSpan + 5;
        break;
    }
    default:   // the swamp's and the savanna's own flat crowns
        t.radius = 6 + int(s % 2u);
        t.height = 10 + int((s >> 3) % 3u);
        t.foot = 1;
        t.edge = t.reach = t.radius + 2;
        break;
    }
    return true;
}

// Grows the country's tree at (x, y) on ground g, if one fits; `paved` for a tree in a street's or a
// square's paving, which gets a bed of earth.
bool wild(const Ctx &c, Grove &G, int x, int y, int g, unsigned h, bool paved) {
    constexpr std::size_t Most = 72;   // natural trees a zone
    if (G.stood.size() >= Most || G.beside(x, y, 8)) return false;
    Wild t;
    if (!species(c, x, y, h, room(c, G, x, y, g, 10), t)) return false;
    if ((std::min)((std::min)(x - c.bx, y - c.by), (std::min)(c.bx + 255 - x, c.by + 255 - y)) < t.edge) return false;
    // Its foot: level earth (or the paving of its bed) with nothing built or standing on it.
    const int T = t.foot;
    auto atFoot = [&](int px, int py) { return px >= x - T && px <= x + T + 1 && py >= y - T && py <= y + T + 1; };
    for (int px = x - T; px <= x + T + 1; ++px) for (int py = y - T; py <= y + T + 1; ++py) {
        const int top = G.top(c, px, py);
        if (magnitude(top - g) > 1) return false;
        const int type = c.w.getBlock(px, py, top, &c.z).blockType();
        if (type == BlockBuilding || type == BlockWater) return false;
        if (!paved && type == BlockRoad && px >= x && px <= x + 1 && py >= y && py <= y + 1) return false;
    }
    for (const auto &o : c.z.m_objects)
        if (magnitude(int(o.position[0]) - x) <= T + 2 && magnitude(int(o.position[1]) - y) <= T + 2 &&
            magnitude(int(o.position[2]) - g) <= 8) return false;
    for (const auto &p : c.z.m_plants)
        if ((p.flags & (1u << PlantFlagEmissive)) && magnitude(int(p.position[0]) - x) <= T + 2 &&
            magnitude(int(p.position[1]) - y) <= T + 2 && magnitude(int(p.position[2]) - g) <= 8) return false;

    // Every column the tree can reach, and the height up to which it is put back as it stood.
    const int R = t.reach;
    const int x0 = (std::max)(c.bx, x - R), x1 = (std::min)(c.bx + 255, x + R + 1);
    const int y0 = (std::max)(c.by, y - R), y1 = (std::min)(c.by + 255, y + R + 1);
    const int W = x1 - x0 + 1, D = y1 - y0 + 1, low = g - t.drop;
    std::vector<int> keep(std::size_t(W) * std::size_t(D));
    for (int py = y0; py <= y1; ++py) for (int px = x0; px <= x1; ++px) {
        const int top = G.top(c, px, py);
        int upTo = g + 1;
        if (!atFoot(px, py))
            upTo = top > g + 2 ? top : top + (c.w.getBlock(px, py, top, &c.z).blockType() == BlockRoad ? 5 : 3);
        keep[std::size_t(px - x0) + std::size_t(py - y0) * W] = (std::min)(upTo, low + 400);
    }
    auto shelter = [&](int ox, int oy, int half, int upTo) {
        for (int py = (std::max)(y0, oy - half); py <= (std::min)(y1, oy + half); ++py)
            for (int px = (std::max)(x0, ox - half); px <= (std::min)(x1, ox + half); ++px) {
                int &k = keep[std::size_t(px - x0) + std::size_t(py - y0) * W];
                if (!atFoot(px, py) && upTo > k) k = (std::min)(upTo, low + 400);
            }
    };
    for (const auto &o : c.z.m_objects)
        shelter(int(o.position[0]), int(o.position[1]), int(std::ceil((std::max)(o.size[0], o.size[1]) * .5f)) + 1,
                int(float(o.position[2]) + o.size[2]) + 1);
    for (const auto &p : c.z.m_plants)
        if (p.flags & (1u << PlantFlagEmissive)) shelter(int(p.position[0]), int(p.position[1]), 1, int(float(p.position[2])) + 3);
    std::vector<Block> stoodBlocks;
    std::vector<std::size_t> firstOf(keep.size());
    stoodBlocks.reserve(keep.size() * 14);
    for (int py = y0; py <= y1; ++py) for (int px = x0; px <= x1; ++px) {
        const std::size_t i = std::size_t(px - x0) + std::size_t(py - y0) * W;
        firstOf[i] = stoodBlocks.size();
        for (int zz = low; zz <= keep[i]; ++zz) stoodBlocks.push_back(c.w.getBlock(px, py, zz, &c.z));
    }

    const std::size_t plantsBefore = c.z.m_plants.size();
    G.stream.hold();
    srand(c.hash(x, y, 0x77696c64) & 0x7fffffffu);
    if (t.kind < 0) wollay::placeBiomeTree(c.w, c.z, wollay::Biome(t.biome), x, y, g + 1, t.radius, t.height);
    else c.w.buildTree(x, y, g + 1, t.radius, t.height, t.kind, &c.z);

    auto woody = [](int type) { return type == BlockTree || type == BlockLeaves; };
    for (int py = y0; py <= y1; ++py) for (int px = x0; px <= x1; ++px) {
        const std::size_t i = std::size_t(px - x0) + std::size_t(py - y0) * W;
        const bool foot = atFoot(px, py);
        std::size_t n = firstOf[i];
        for (int zz = low; zz <= keep[i]; ++zz, ++n) {
            const Block was = stoodBlocks[n];
            const Block &now = c.w.getBlock(px, py, zz, &c.z);
            if (now.type == was.type && now.color[0] == was.color[0] && now.color[1] == was.color[1] && now.color[2] == was.color[2]) continue;
            const int old = was.blockType();
            // The roots keep the earth they took; paving, stone and water come back even there.
            if (foot && (old == BlockAir || old == BlockGrass || old == BlockGround || old == BlockSnow || old == BlockSand || woody(old))) continue;
            if (old == BlockAir) c.w.setBlock(px, py, zz, Block(Rgb(0, 0, 0), BlockAir), &c.z);
            else c.w.setBlock(px, py, zz, was, &c.z);
        }
    }
    // A leaf fall or a bird perch whose crown was taken back goes with it.
    {
        auto it = c.z.m_plants.end();
        for (std::size_t n = c.z.m_plants.size(); n > plantsBefore; --n) --it;
        while (it != c.z.m_plants.end()) {
            const int px = int(it->position[0]), py = int(it->position[1]), pz = int(it->position[2]);
            bool held = false;
            for (int dz = -1; dz <= 1 && !held; ++dz) held = woody(c.w.getBlock(px, py, pz + dz, &c.z).blockType());
            it = held ? std::next(it) : c.z.m_plants.erase(it);
        }
    }
    // The savanna leaves two spots in three bare; a tree that did not come up is no tree.
    if (!woody(c.w.getBlock(x, y, g + 1, &c.z).blockType())) return false;
    if (paved)
        for (int px = x - 1; px <= x + 2; ++px) for (int py = y - 1; py <= y + 2; ++py)
            if (G.top(c, px, py) == g && c.w.getBlock(px, py, g, &c.z).blockType() == BlockRoad) c.put(px, py, g, Rgb(96, 150, 70), BlockGrass);
    G.stood.push_back({x, y});
    return true;
}

int styleFor(int country, int ward, unsigned h) {
    const unsigned r = (h >> 12) % 10u;
    if (wollay::organic::stoneWard(ward) && country != roadsurf::Snow && country != roadsurf::Desert && country != roadsurf::Spore &&
        country != roadsurf::Ash) {
        if (r < 4) return Cypress;
        if (r < 6) return Blossom;
    }
    switch (country) {
    case roadsurf::Forest: return r < 5 ? Pine : Broadleaf;
    case roadsurf::Snow: return SnowPine;
    case roadsurf::Desert: return Palm;
    case roadsurf::Swamp: return r < 7 ? Willow : Broadleaf;
    case roadsurf::Mountain: return r < 7 ? Pine : Broadleaf;
    case roadsurf::Ash: return Bare;
    case roadsurf::Savanna: return r < 7 ? Thorn : Palm;
    case roadsurf::Spore: return Mushroom;
    case roadsurf::Jungle: return r < 5 ? Palm : Broadleaf;
    default: return r == 0 ? Blossom : Broadleaf;
    }
}

void grow(const Ctx &c) {
    namespace og = wollay::organic;
    const auto &p = c.t;
    const auto &net = og::net(p);
    const auto &wall = og::outline(p);
    const auto &L = og::lots(p);
    const auto &sites = wollay::works::plan(p).sites;
    const int land = country(c);
    const bool seat = grandSeat(p);
    auto planU = [&](int x, int y) { return p.turn ? y - p.cy : x - p.cx; };
    auto planV = [&](int x, int y) { return p.turn ? x - p.cx : y - p.cy; };
    auto typeAt = [&](int x, int y, int &top) {
        top = c.ground(x, y);
        return top < -1000 ? -1 : int(c.w.getBlock(x, y, top, &c.z).blockType());
    };
    auto soil = [](int type) { return type == BlockGrass || type == BlockGround || type == BlockSnow || type == BlockSand; };
    auto within = [&](int u, int v) { return std::hypot(float(u), float(v)) < wall.radiusAt(float(u), float(v)) - 7.f; };
    // The squares, wonders, works and civic ground are dressed by their own builders.
    std::vector<const og::Piece *> nearPieces;
    for (const auto &q : L.pieces) {
        const int x = c.wx(q.u, q.v), y = c.wy(q.u, q.v);
        if (x + q.r + 8 >= c.bx && y + q.r + 8 >= c.by && x - q.r - 8 < c.bx + 256 && y - q.r - 8 < c.by + 256) nearPieces.push_back(&q);
    }
    auto reserved = [&](int u, int v, int pad) {
        for (const auto *q : nearPieces) if (magnitude(u - q->u) <= q->r + pad && magnitude(v - q->v) <= q->r + pad) return true;
        for (const auto &s : sites) if (magnitude(u - s.u) <= s.halfU() + pad && magnitude(v - s.v) <= s.halfV() + pad) return true;
        return og::civicLot(p, u, v, pad);
    };
    // Open, level ground with nothing built within `reach` of it.
    auto open = [&](int x, int y, int top, int reach, bool paved) {
        for (int dx = -reach; dx <= reach; ++dx) for (int dy = -reach; dy <= reach; ++dy) {
            if (!dx && !dy) continue;
            if (!c.owns(x + dx, y + dy)) return false;
            int t = 0;
            const int type = typeAt(x + dx, y + dy, t);
            if (type < 0 || type == BlockBuilding || type == BlockWater || type == BlockTree || magnitude(t - top) > 1) return false;
            if (!paved && magnitude(dx) <= 1 && magnitude(dy) <= 1 && type == BlockRoad) return false;
        }
        return true;
    };
    // No trunk on a doorstep: the ends of the door paths of the lots about.
    std::vector<wollay::WardPoint> doors;
    if (seat) for (const auto &l : L.lots) {
        const int x = c.wx(l.street.u, l.street.v), y = c.wy(l.street.u, l.street.v);
        if (x >= c.bx - 6 && y >= c.by - 6 && x < c.bx + 262 && y < c.by + 262) doors.push_back(l.street);
    }
    auto doorway = [&](int u, int v) {
        for (const auto &d : doors) if (magnitude(d.u - u) <= 3 && magnitude(d.v - v) <= 3) return true;
        return false;
    };
    // Patch 734: the country's own tree where one fits (`share` spots in a hundred), else one of the town's small
    // ones; a spot already under a natural tree's crown stays as it is.
    Grove G;
    auto plant = [&](int x, int y, int top, int u, int v, unsigned h, unsigned pick, unsigned share, bool paved) {
        if (G.beside(x, y, 4)) return;
        const int ward = seat ? og::wardAt(p, u, v) : 0;
        if (c.hash(x, y, 0x6e6174) % 100u < share && wild(c, G, x, y, top, pick, paved)) return;
        if (paved) c.put(x, y, top, Rgb(96, 150, 70), BlockGrass);
        tree(c, x, y, top, styleFor(land, ward, h), pick);
    };

    // 1. The avenues and streets.
    for (std::size_t wi = 0; wi < net.ways.size(); ++wi) {
        const auto &way = net.ways[wi];
        const float step = seat ? 12.f : 17.f;
        float next = 4.f + float(c.hash(int(wi), 3, 0x6176) % 9u);   // along this segment to its next tree
        for (std::size_t s = 0; s + 1 < way.pts.size(); ++s) {
            const auto &a = way.pts[s], &b = way.pts[s + 1];
            const float du = float(b.u - a.u), dv = float(b.v - a.v), len = std::hypot(du, dv);
            if (len <= 0.f) continue;
            const int ax = c.wx(int(a.u), int(a.v)), ay = c.wy(int(a.u), int(a.v)), bx2 = c.wx(int(b.u), int(b.v)), by2 = c.wy(int(b.u), int(b.v));
            const bool away = (std::max)(ax, bx2) < c.bx - 16 || (std::max)(ay, by2) < c.by - 16 || (std::min)(ax, bx2) > c.bx + 272 ||
                             (std::min)(ay, by2) > c.by + 272;
            float t = next;
            if (away && t < len) t += step * (std::floor((len - t) / step) + 1.f);
            for (; t < len; t += step) {
                const float f = t / len, half = float(a.half) + f * float(b.half - a.half);
                for (int side = -1; side <= 1; side += 2) {
                    const bool pit = seat && half >= 5.f && way.kind <= 1;
                    const float off = pit ? half - 1.f : half + 2.f;
                    const int u = int(std::lround(float(a.u) + du * f - dv / len * off * float(side)));
                    const int v = int(std::lround(float(a.v) + dv * f + du / len * off * float(side)));
                    const int x = c.wx(u, v), y = c.wy(u, v);
                    if (!c.owns(x, y) || !within(u, v) || reserved(u, v, 2)) continue;
                    const unsigned h = c.hash(u, v, 0x7374);
                    if (!pit && h % 3u == 0) continue;
                    int top = 0;
                    const int type = typeAt(x, y, top);
                    if (pit) {
                        if (type != BlockRoad || doorway(u, v) || !open(x, y, top, 1, true)) continue;
                        if (net.nearest(u, v) > -.5f) continue;
                    } else if (!soil(type) || !open(x, y, top, 2, false)) continue;
                    plant(x, y, top, u, v, h, h, pit ? 55u : 70u, pit);
                }
            }
            next = t - len;
        }
    }

    // 2. The yards and gaps between the houses; 3. bushes and flowers on the verges and under the walls.
    static const Rgb petals[] = {Rgb(236, 96, 110), Rgb(250, 214, 80), Rgb(246, 240, 232), Rgb(150, 110, 220), Rgb(240, 150, 60), Rgb(110, 160, 240)};
    for (int gx = (c.bx >> 3); gx <= ((c.bx + 255) >> 3); ++gx) for (int gy = (c.by >> 3); gy <= ((c.by + 255) >> 3); ++gy) {
        const unsigned h = c.hash(gx, gy, 0x7472);
        {
            const int x = gx * 8 + int(h % 8u), y = gy * 8 + int((h >> 3) % 8u);
            const int u = planU(x, y), v = planV(x, y);
            int top = 0;
            if (c.owns(x, y) && (h >> 8) % 100u < (seat ? 62u : 50u) && within(u, v) && net.nearest(u, v) >= 1.5f && soil(typeAt(x, y, top)) &&
                open(x, y, top, 2, false) && !reserved(u, v, 2))
                plant(x, y, top, u, v, h >> 3, h >> 5, 70u, false);
        }
        for (int n = 0; n < 3; ++n) {
            const unsigned k = c.hash(gx * 4 + n, gy, 0x6275);
            const int x = gx * 8 + int(k % 8u), y = gy * 8 + int((k >> 3) % 8u);
            const int u = planU(x, y), v = planV(x, y);
            int top = 0;
            if (!c.owns(x, y) || !within(u, v) || !soil(typeAt(x, y, top)) || reserved(u, v, 1)) continue;
            if (c.w.getBlock(x, y, top + 1, &c.z).blockType() != BlockAir) continue;
            // Against a wall or beside a street, never out in the middle of a yard.
            bool edge = false, roofed = false;
            static const int d[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
            for (const auto &o : d) {
                int t = 0;
                const int type = c.owns(x + o[0], y + o[1]) ? typeAt(x + o[0], y + o[1], t) : -1;
                edge = edge || type == BlockBuilding || type == BlockRoad;
            }
            for (int up = 2; up <= 14 && !roofed; ++up) roofed = c.w.getBlock(x, y, top + up, &c.z).blockType() != BlockAir;
            if (!edge || roofed) continue;
            const unsigned kind = (k >> 8) % 6u;
            if (land == roadsurf::Desert) {
                for (int i = 1; i <= 2 + int(kind % 2u); ++i) leaf(c, x, y, top + i, Rgb(70, 146, 78));
                if (kind == 0) leaf(c, x, y, top + 4, Rgb(240, 110, 150));
            } else if (land == roadsurf::Spore) {
                c.put(x, y, top + 1, Rgb(234, 226, 210), BlockTree);
                leaf(c, x, y, top + 2, kind % 2u ? Rgb(196, 70, 84) : Rgb(124, 92, 180));
            } else if (land == roadsurf::Ash) {
                leaf(c, x, y, top + 1, Rgb(96, 88, 84));
            } else {
                const Rgb green = land == roadsurf::Snow ? Rgb(52, 104, 70) : land == roadsurf::Savanna ? Rgb(128, 146, 64) : Rgb(58, 126, 54);
                leaf(c, x, y, top + 1, grand::tint(green, int((k >> 12) % 5u) * 4 - 8));
                if (kind < 3) leaf(c, x, y, top + 2, land == roadsurf::Snow ? Rgb(238, 242, 248) : petals[(k >> 16) % 6u]);
                else if (kind == 3) leaf(c, x, y, top + 2, grand::tint(green, 10));
            }
        }
    }

    // 4. A plain square's four trees.
    for (const auto *q : nearPieces) {
        if (q->kind != og::PiecePlaza || q->r < 8) continue;
        for (int k = 0; k < 4; ++k) {
            const int off = q->r * 7 / 10, u = q->u + (k & 1 ? off : -off), v = q->v + (k & 2 ? off : -off);
            const int x = c.wx(u, v), y = c.wy(u, v);
            int top = 0;
            if (!c.owns(x, y)) continue;
            const int type = typeAt(x, y, top);
            if ((type != BlockRoad && !soil(type)) || !open(x, y, top, 1, true)) continue;
            if (c.w.getBlock(x, y, top + 1, &c.z).blockType() != BlockAir) continue;
            const unsigned h = c.hash(u, v, 0x706c);
            plant(x, y, top, u, v, h, h, 50u, true);
        }
    }
}
} // namespace greenery
