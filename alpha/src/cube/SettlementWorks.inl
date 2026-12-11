// Settlement works (SettlementWorks.h): the builders. Included by CityQuarters.inl inside namespace
// city_quarters, after its helpers; furnish() calls buildWorks() after every older object and spawn
// of the zone, so a zone saved before them still reads the others' states.
//
// Each work is drawn in its site's own frame (a across, b toward its front, k above its floor): the
// town's turn and the site's facing are applied once, in Yard. A work levels its own footprint to the
// town's ground at its centre (a pure function of the plan, so the two zones of a straddling work
// agree), takes down any tree standing in it and builds in blocks. No rand() draw.

namespace {
using wollay::works::Site;
const Rgb Thatch(198, 170, 98), ThatchDark(172, 144, 82), Slate(86, 92, 108), SlateDark(70, 76, 92), Tile(164, 78, 58),
    Glass(156, 196, 214), Earth(122, 102, 70), Mud(88, 72, 54), Hay(214, 184, 92), HayDark(190, 160, 76),
    White(236, 232, 220), DarkWood(84, 60, 40), Foot(112, 104, 94), Bark(96, 70, 46), Cut(196, 160, 104), Night(34, 36, 52),
    Steel(200, 204, 212), Gravel(160, 154, 142);

struct Yard {
    const Ctx &c; Site s; int g;
    Yard(const Ctx &ctx, const Site &site) : c(ctx), s(site), g(0) { g = grade(0, 0); }
    int x(int a, int b) const { return c.wx(s.pu(a, b), s.pv(a, b)); }
    int y(int a, int b) const { return c.wy(s.pu(a, b), s.pv(a, b)); }
    bool owns(int a, int b) const { return c.owns(x(a, b), y(a, b)); }
    // The town's ground (its top block) at a column of the site, by the plan alone.
    int grade(int a, int b) const { return wollay::townPublicFloor(c.t, c.base) + wollay::terraceAt(c.t, s.pu(a, b), s.pv(a, b)); }
    // The column's real top (trees aside) in this zone, or -100000.
    int top(int a, int b) const { return c.ground(x(a, b), y(a, b)); }
    bool wet(int a, int b) const {
        const int t = top(a, b);
        return t < -1000 || c.w.getBlock(x(a, b), y(a, b), t, &c.z).blockType() == BlockWater;
    }
    void put(int a, int b, int k, Rgb col, int type = BlockBuilding) const { c.put(x(a, b), y(a, b), g + k, col, type); }
    void at(int a, int b, int z, Rgb col, int type = BlockBuilding) const { c.put(x(a, b), y(a, b), z, col, type); }
    void air(int a, int b, int k) const { c.air(x(a, b), y(a, b), g + k); }
    void box(int a0, int b0, int k0, int a1, int b1, int k1, Rgb col, int type = BlockBuilding) const {
        for (int a = a0; a <= a1; ++a) for (int b = b0; b <= b1; ++b) for (int k = k0; k <= k1; ++k) put(a, b, k, col, type);
    }
    void clear(int a0, int b0, int k0, int a1, int b1, int k1) const {
        for (int a = a0; a <= a1; ++a) for (int b = b0; b <= b1; ++b) for (int k = k0; k <= k1; ++k) air(a, b, k);
    }
    // The four walls of a room, nothing inside.
    void walls(int a0, int b0, int a1, int b1, int k0, int k1, Rgb col, Rgb corner) const {
        for (int a = a0; a <= a1; ++a) for (int b = b0; b <= b1; ++b) {
            if (a != a0 && a != a1 && b != b0 && b != b1) continue;
            const bool post = (a == a0 || a == a1) && (b == b0 || b == b1);
            for (int k = k0; k <= k1; ++k) put(a, b, k, post ? corner : col);
        }
    }
    // Alpha furniture fronts -y at rotation 0, +x 1, +y 2, -x 3: the code for a local facing.
    int face(int da, int db) const {
        const int du = da * s.dirV + db * s.dirU, dv = -da * s.dirU + db * s.dirV;
        const int dx = c.t.turn ? dv : du, dy = c.t.turn ? du : dv;
        return dy < 0 ? 0 : dx > 0 ? 1 : dy > 0 ? 2 : 3;
    }
    void object(int type, int a, int b, int k, float sx, float sy, float sz, int da = 0, int db = 1) const {
        city_quarters::object(c, type, x(a, b), y(a, b), g + k, sx, sy, sz, face(da, db));
    }
    void lantern(int a, int b, int k, float scale = .11f) const {
        if (owns(a, b)) wollay::addTownLantern(c.z, x(a, b), y(a, b), g + k, scale, true);
    }
    void plant(int type, int a, int b, int k, float scale = .1f, unsigned flags = 1u << PlantFlagNeedsSupport) const {
        if (!owns(a, b)) return;
        Zone::Plant p;
        p.type = type; p.position = {Fixed(x(a, b)) + .5f, Fixed(y(a, b)) + .5f, Fixed(g + k)};
        p.scale = scale; p.rotation = float(c.hash(a, b, type) % 4u) * 90.f; p.daylight = 255.f; p.flags = flags;
        c.z.m_plants.push_back(p);
    }
    void flowers(int a, int b, int k) const {
        static const int kinds[] = {PlantFlowers, PlantTulipsColorful, PlantCornflower, PlantFlowers2, PlantEchinacea2};
        plant(kinds[c.hash(a, b, 0x66) % 5u], a, b, k);
    }
    // Someone who keeps the work, standing on the column's own ground where it lies within two blocks
    // of the floor asked for (a keeper beside the work stands outside the ground it levelled).
    Spawn *person(int race, int a, int b, int k, const char *name, bool still = false) const {
        const int here = owns(a, b) ? top(a, b) : -100000;
        const int feet = here > -1000 && magnitude(here + 1 - (g + k)) <= 2 ? here + 1 : g + k;
        Spawn *p = spawn(c, still ? Posted : Keeper, race, x(a, b), y(a, b), feet, 1, HostilityFriendlyNpc, name);
        if (p && still) p->m_behavior = new PostBehavior;
        return p;
    }
    // Tame stock standing on the column's own ground: a pet with no owner, as a cottage's yard animal.
    // Patch 723: given a pen, it keeps to it and beds down in its house at night (PenBehavior.h), under
    // the fighting behaviour every creature has (which is also what brings it to a traveler's feed).
    void animal(int race, int a, int b, const PenBehavior::Pen *pen = nullptr) const {
        if (!owns(a, b) || wet(a, b)) return;
        Spawn *p = spawn(c, Livestock, race, x(a, b), y(a, b), top(a, b) + 1, 1, HostilityPet, nullptr);
        if (!p) return;
        if (pen) {
            SequentialBehavior *own = new SequentialBehavior();
            own->m_behaviors.push_back(new CombatBehavior(20.0f));
            own->m_behaviors.push_back(new PenBehavior(*pen));
            p->m_behavior = own;
        }
        int low = 1, high = 1;
        raceLevelRange(race, low, high);
        p->level = low + int(c.hash(a, b, race) % unsigned((std::max)(1, high - low + 1)));
    }
    // Takes down every tree with trunk or foliage over the footprint (whole, as far as this zone holds
    // it), and takes up the ground plants standing in it.
    void fell(int a0, int b0, int a1, int b1) const {
        const int X0 = (std::min)(x(a0, b0), x(a1, b1)), X1 = (std::max)(x(a0, b0), x(a1, b1));
        const int Y0 = (std::min)(y(a0, b0), y(a1, b1)), Y1 = (std::max)(y(a0, b0), y(a1, b1));
        const int x0 = (std::max)(c.bx, X0 - 10), x1 = (std::min)(c.bx + 255, X1 + 10);
        const int y0 = (std::max)(c.by, Y0 - 10), y1 = (std::min)(c.by + 255, Y1 + 10);
        if (x0 > x1 || y0 > y1) return;
        const int z0 = g - 8, z1 = g + 70, W = x1 - x0 + 1, D = y1 - y0 + 1, H = z1 - z0 + 1;
        auto woody = [&](int px, int py, int pz) {
            const Block &b = c.w.getBlock(px, py, pz, &c.z);
            return (b.blockType() == BlockTree || b.blockType() == BlockLeaves) && !b.isInterior();
        };
        std::vector<unsigned char> seen(size_t(W) * size_t(D) * size_t(H), 0);
        std::vector<int> queue;
        auto cell = [&](int px, int py, int pz) { return (px - x0) + W * ((py - y0) + D * (pz - z0)); };
        for (int px = (std::max)(x0, X0 - 1); px <= (std::min)(x1, X1 + 1); ++px)
            for (int py = (std::max)(y0, Y0 - 1); py <= (std::min)(y1, Y1 + 1); ++py) {
                Field *f = c.w.getField(px, py, &c.z);
                if (!f || f->m_size <= 0) continue;
                for (int pz = (std::max)(z0, int(f->m_baseZ)); pz <= (std::min)(z1, int(f->m_baseZ + f->m_size - 1)); ++pz)
                    if (woody(px, py, pz)) { seen[size_t(cell(px, py, pz))] = 1; queue.push_back(cell(px, py, pz)); }
            }
        static const int step[6][3] = {{1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, -1, 0}, {0, 0, 1}, {0, 0, -1}};
        for (size_t q = 0; q < queue.size(); ++q) {
            const int i = queue[q], px = x0 + i % W, py = y0 + (i / W) % D, pz = z0 + i / (W * D);
            for (const auto &d : step) {
                const int nx = px + d[0], ny = py + d[1], nz = pz + d[2];
                if (nx < x0 || ny < y0 || nz < z0 || nx > x1 || ny > y1 || nz > z1) continue;
                auto &mark = seen[size_t(cell(nx, ny, nz))];
                if (mark || !woody(nx, ny, nz)) continue;
                mark = 1; queue.push_back(cell(nx, ny, nz));
            }
        }
        for (int i : queue) c.w.setBlock(x0 + i % W, y0 + (i / W) % D, z0 + i / (W * D), Block(Rgb(0, 0, 0), BlockAir), &c.z);
        auto &plants = c.z.m_plants;
        plants.erase(std::remove_if(plants.begin(), plants.end(), [&](const Zone::Plant &p) {
            const int px = int(p.position[0]), py = int(p.position[1]), pz = int(p.position[2]);
            return px >= X0 && px <= X1 && py >= Y0 && py <= Y1 && pz >= g - 6 && pz <= g + 24;
        }), plants.end());
    }
    // Levels the footprint at the floor: fills under it, cuts what stands over it, lays the surface.
    void seat(int a0, int b0, int a1, int b1, int headroom, Rgb surface, int type) const {
        fell(a0, b0, a1, b1);
        for (int a = a0; a <= a1; ++a) for (int b = b0; b <= b1; ++b) {
            if (!owns(a, b)) continue;
            const int here = top(a, b);
            if (here < -1000) continue;
            for (int z = here + 1; z < g; ++z) at(a, b, z, Foot);
            for (int z = g + 1; z <= (std::max)(here, g + headroom); ++z) c.air(x(a, b), y(a, b), z);
            put(a, b, 0, surface, type);
        }
    }
    Rgb grass(int a, int b) const { const int n = int(c.hash(a, b, 0x67) % 9u) - 4; return Rgb(82 + n, 148 + n, 58 + n); }
    // The same, keeping the town's own grass wherever the ground already lies at the floor.
    void turf(int a0, int b0, int a1, int b1, int headroom) const {
        fell(a0, b0, a1, b1);
        for (int a = a0; a <= a1; ++a) for (int b = b0; b <= b1; ++b) {
            if (!owns(a, b)) continue;
            const int here = top(a, b);
            if (here < -1000) continue;
            for (int z = here + 1; z < g; ++z) at(a, b, z, Foot);
            for (int z = g + 1; z <= (std::max)(here, g + headroom); ++z) c.air(x(a, b), y(a, b), z);
            if (here != g) put(a, b, 0, grass(a, b), BlockGrass);
        }
    }
};

// A pitched roof over the room a0..a1 x b0..b1 from height k, eaves a block out, its ridge along b
// (or along a), with the gable ends walled up under it.
void gable(const Yard &y, int a0, int b0, int a1, int b1, int k, Rgb tile, Rgb ridge, Rgb wall, bool alongB) {
    const int lo = alongB ? a0 : b0, hi = alongB ? a1 : b1, e0 = alongB ? b0 : a0, e1 = alongB ? b1 : a1;
    auto put = [&](int across, int along, int kk, Rgb col) { alongB ? y.put(across, along, kk, col) : y.put(along, across, kk, col); };
    for (int i = 0;; ++i) {
        const int L = lo - 1 + i, R = hi + 1 - i;
        if (L > R) break;
        const bool crest = L + 1 >= R;
        for (int e = e0 - 1; e <= e1 + 1; ++e) { put(L, e, k + i, crest ? ridge : tile); put(R, e, k + i, crest ? ridge : tile); }
        for (int m = L + 1; m < R; ++m) { put(m, e0, k + i, wall); put(m, e1, k + i, wall); }
        if (crest) break;
    }
}
// A stepped pyramid roof, solid.
void pyramid(const Yard &y, int a0, int b0, int a1, int b1, int k, Rgb tile, Rgb tip) {
    for (int i = 0; a0 + i <= a1 - i && b0 + i <= b1 - i; ++i) {
        const bool last = a0 + i + 1 > a1 - i - 1 || b0 + i + 1 > b1 - i - 1;
        y.box(a0 + i, b0 + i, k + i, a1 - i, b1 - i, k + i, last ? tip : tile);
    }
}
bool inRound(int da, int db, int r) { return da * da + db * db <= r * r + r; }
void plate(const Yard &y, int a, int b, int r, int k, Rgb col, int type = BlockBuilding) {
    for (int da = -r; da <= r; ++da) for (int db = -r; db <= r; ++db) if (inRound(da, db, r)) y.put(a + da, b + db, k, col, type);
}
// A round wall (the rim of the plate) from k0 to k1, hollow.
void drum(const Yard &y, int a, int b, int r, int k0, int k1, Rgb col) {
    for (int da = -r; da <= r; ++da) for (int db = -r; db <= r; ++db) {
        if (!inRound(da, db, r)) continue;
        const bool rim = !inRound(da + 1, db, r) || !inRound(da - 1, db, r) || !inRound(da, db + 1, r) || !inRound(da, db - 1, r);
        for (int k = k0; k <= k1; ++k) { if (rim) y.put(a + da, b + db, k, col); else y.air(a + da, b + db, k); }
    }
}
// A post-and-rail fence round a0..a1 x b0..b1, every post on its own ground; `gate` leaves the front's
// middle open between two taller posts.
void fence(const Yard &y, int a0, int b0, int a1, int b1, bool gate) {
    for (int a = a0; a <= a1; ++a) for (int b = b0; b <= b1; ++b) {
        if (a != a0 && a != a1 && b != b0 && b != b1) continue;
        if (!y.owns(a, b) || y.wet(a, b)) continue;
        const int t = y.top(a, b);
        const int mid = (a0 + a1) / 2;
        if (gate && b == b1 && (a == mid || a == mid + 1)) continue;
        const bool jamb = gate && b == b1 && (a == mid - 1 || a == mid + 2);
        const bool post = jamb || ((a == a0 || a == a1) && (b == b0 || b == b1)) || ((a + b + 300) % 3 == 0);
        for (int z = t + 1; z <= t + 3; ++z) y.c.air(y.x(a, b), y.y(a, b), z);
        y.at(a, b, t + 1, post ? DarkWood : Plank);
        if (post) y.at(a, b, t + 2, DarkWood);
        if (jamb) y.at(a, b, t + 3, DarkWood);
    }
}

// ---- the farm -----------------------------------------------------------------------------------
// A fenced pasture with a thatched byre, a trough and hay, and the stock itself: cattle, sheep, pigs with
// their wallow, a mixed yard or (towns and up) horses at a hitching rail.
// Patch 723 (the player: "you mixed the cows and the chickens in the same coop area, and they're outside the
// fencing. They're supposed to stay inside. And also have them go into the building when it's night
// time"): the hens have a fenced run of their own down the right of the yard, with a hen house they can
// walk into at its back (the old coop was a solid box on legs in the pasture's corner); the byre's door
// opens on the pasture; both gates are shut; and every animal keeps to its own pen and beds down in its
// own house at night (PenBehavior.h).
void stockFarm(const Yard &y, int tier) {
    using namespace wollay::works;
    const int A = y.s.across, D = y.s.deep;
    const int stock = y.s.stock;
    const bool hens = stock != Horses;
    // Patch 725: a larger yard (SettlementWorks.h) has a wider hen run and a byre with room for its herd.
    const int R = hens ? A - (A >= 16 ? 9 : A >= 12 ? 7 : 6) : A;   // the rail between the pasture and the hen run
    // The byre in the back left corner, its wide door on the pasture before it.
    const int a0 = -A + 1, a1 = a0 + (A >= 16 ? 10 : A >= 12 ? 8 : 6), b0 = -D + 1, b1 = b0 + (D >= 12 ? 8 : D >= 9 ? 7 : 6);
    const int d0 = (a0 + a1) / 2 - 1, d1 = d0 + 2;
    // The hen house across the back of the run.
    const int c0 = R + 1, c1 = A - 1, e0 = -D + 1, e1 = -D + 4, hatch = (c0 + c1) / 2;
    const int gate = (-A + R) / 2, henGate = (R + A) / 2;
    y.fell(-A, -D, A, D);
    // Trodden earth about the gate, the trough and the byre door, and scratched bare all over the hen
    // run; the rest stays the town's grass.
    for (int a = -A + 1; a <= A - 1; ++a) for (int b = -D + 1; b <= D - 1; ++b) {
        if (!y.owns(a, b) || y.wet(a, b)) continue;
        const bool worn = a > R ? y.c.hash(a, b, 0x6d) % 3u != 0
            : (magnitude(a - gate) <= 2 && b >= D - 4) || (a >= d0 - 1 && a <= d1 + 1 && b > b1 && b <= b1 + 3) ||
              y.c.hash(a, b, 0x6d) % 7u == 0;
        if (worn) y.at(a, b, y.top(a, b), ((a + b) & 1) ? Earth : Rgb(114, 96, 66), BlockGround);
    }
    fence(y, -A, -D, R, D, true);
    if (hens) fence(y, R, -D, A, D, true);
    // The gates stand shut: a leaf of pale boards between the jambs.
    for (int mid : {gate, henGate}) {
        if (mid == henGate && !hens) continue;
        for (int a = mid; a <= mid + 1; ++a) if (y.owns(a, D) && !y.wet(a, D)) y.at(a, D, y.top(a, D) + 1, Cut);
    }
    // The pens as their animals know them (world blocks).
    auto rect = [&](int la0, int lb0, int la1, int lb1, int &X0, int &Y0, int &X1, int &Y1) {
        X0 = (std::min)(y.x(la0, lb0), y.x(la1, lb1)); X1 = (std::max)(y.x(la0, lb0), y.x(la1, lb1));
        Y0 = (std::min)(y.y(la0, lb0), y.y(la1, lb1)); Y1 = (std::max)(y.y(la0, lb0), y.y(la1, lb1));
    };
    auto point = [&](int a, int b, int feet) -> plasma::Vector<3, Fixed> {
        return {Fixed(y.x(a, b)) + Fixed(.5f), Fixed(y.y(a, b)) + Fixed(.5f), Fixed(feet)};
    };
    const int byreFloor = y.grade((a0 + a1) / 2, (b0 + b1) / 2), henFloor = y.grade(hatch, (e0 + e1) / 2);
    PenBehavior::Pen pasture, run;
    rect(-A + 1, -D + 1, R - 1, D - 1, pasture.x0, pasture.y0, pasture.x1, pasture.y1);
    rect(a0, b0, a1, b1, pasture.hx0, pasture.hy0, pasture.hx1, pasture.hy1);
    pasture.door = point(d0 + 1, b1 + 2, byreFloor + 1);
    pasture.z = y.g + 1;
    if (hens) {
        rect(c0, -D + 1, c1, D - 1, run.x0, run.y0, run.x1, run.y1);
        rect(c0, e0, c1, e1, run.hx0, run.hy0, run.hx1, run.hy1);
        run.door = point(hatch, e1 + 2, henFloor + 1);
        run.z = y.g + 1;
    }
    {
        Yard h = y;
        h.g = y.grade((a0 + a1) / 2, (b0 + b1) / 2);
        h.seat(a0, b0, a1, b1, 9, Earth, BlockGround);
        h.walls(a0, b0, a1, b1, 1, 4, Plank, DarkWood);
        h.clear(a0 + 1, b0 + 1, 1, a1 - 1, b1 - 1, 4);
        for (int a = d0; a <= d1; ++a) for (int k = 1; k <= 3; ++k) h.air(a, b1, k);   // the door, on the pasture
        for (int k = 2; k <= 3; ++k) {   // shutters
            h.put(a0, (b0 + b1) / 2, k, Night); h.put((a0 + a1) / 2, b0, k, Night); h.put(a1, (b0 + b1) / 2, k, Night);
        }
        gable(h, a0, b0, a1, b1, 5, Thatch, ThatchDark, Plank, true);
        h.box(a0 + 1, b0 + 1, 1, a0 + 2, b0 + 2, 2, Hay);
        h.put(a0 + 1, b0 + 3, 1, HayDark);
        h.object(StaticObjectSack, a0 + 1, b1 - 1, 1, 1.4f, 1.4f, 1.4f);
        h.object(StaticObjectBarrel, a0 + 1, b1 - 2, 1, 1.3f, 1.3f, 1.6f);
        h.lantern(a1 - 1, b1 + 1, 6, .1f);   // under the gable's overhang, beside the door
    }
    // The trough along the rail and a hay rick in the pasture's far corner.
    for (int b = D - 5; b <= D - 3; ++b) if (y.owns(R - 1, b) && !y.wet(R - 1, b)) {
        const int t = y.top(R - 1, b);
        y.at(R - 1, b, t + 1, b == D - 4 ? Water : DarkWood, b == D - 4 ? BlockWater : BlockBuilding);
    }
    for (int a = R - 2; a <= R - 1; ++a) for (int b = -D + 1; b <= -D + 2; ++b) if (y.owns(a, b) && !y.wet(a, b)) {
        const int t = y.top(a, b);
        y.at(a, b, t + 1, Hay);
        if (a == R - 2) y.at(a, b, t + 2, HayDark);
    }
    const unsigned h = y.s.seed;
    int stalled = 0;
    // The pasture's stock, each with its own place in the byre.
    auto herd = [&](int race, int count, int salt) {
        for (int n = 0; n < count; ++n) {
            int a = 0, b = 0;
            for (int tries = 0; tries < 8; ++tries) {
                const unsigned r = y.c.hash(int(h & 0xffff), n + 97 * tries, salt);
                a = -A + 2 + int(r % unsigned((std::max)(1, R + A - 3)));
                b = -D + 2 + int((r >> 8) % unsigned((std::max)(1, 2 * D - 3)));
                const bool byre = a <= a1 + 1 && b <= b1 + 1, rick = a >= R - 3 && b <= -D + 3, trough = a >= R - 2 && b >= D - 6;
                if (!byre && !rick && !trough) break;
            }
            PenBehavior::Pen own = pasture;
            const int stalls = (std::max)(3, a1 - a0 - 3);   // a row of places clear of the hay and the feed
            own.bed = point(a0 + 3 + stalled % stalls, b0 + 1 + (stalled / stalls) % 4, byreFloor + 1);
            ++stalled;
            y.animal(race, a, b, &own);
        }
    };
    switch (stock) {
    case Cattle: herd(RaceCow, tier >= 2 ? 5 : 4, 1); break;
    case Sheepfold: herd(RaceSheep, tier >= 2 ? 6 : 5, 2); break;
    case Piggery: {
        herd(RacePig, 4, 3);
        // The wallow: a hollow of mud with a little standing water.
        for (int a = R - 5; a <= R - 2; ++a) for (int b = D - 4; b <= D - 2; ++b) if (y.owns(a, b) && !y.wet(a, b))
            y.at(a, b, y.top(a, b), (a + b) % 3 == 0 ? Rgb(70, 86, 96) : Mud, (a + b) % 3 == 0 ? BlockWet : BlockGround);
        break;
    }
    case Horses: {
        herd(RaceHorse, 3, 4);
        for (int a = -1; a <= 3; ++a) if (y.owns(a, -D + 3) && !y.wet(a, -D + 3)) {   // the hitching rail
            const int t = y.top(a, -D + 3);
            if (a == -1 || a == 3) { y.at(a, -D + 3, t + 1, DarkWood); y.at(a, -D + 3, t + 2, DarkWood); }
            else y.at(a, -D + 3, t + 2, Plank);
        }
        break;
    }
    default: herd(RaceCow, 2, 5); herd(RaceSheep, 2, 6); herd(RacePig, 2, 7); break;
    }
    if (hens) {
        // The hen house: a low thatched shed across the back of the run, its hatch on the run, a nest
        // of straw in each back corner; and the hens, in their own run.
        Yard k = y;
        k.g = henFloor;
        k.seat(c0, e0, c1, e1, 7, Earth, BlockGround);
        k.walls(c0, e0, c1, e1, 1, 3, Plank, DarkWood);
        k.clear(c0 + 1, e0 + 1, 1, c1 - 1, e1 - 1, 3);
        for (int kk = 1; kk <= 2; ++kk) k.air(hatch, e1, kk);
        gable(k, c0, e0, c1, e1, 3, Thatch, ThatchDark, Plank, false);
        k.put(c0 + 1, e0 + 1, 1, Hay);
        k.put(c1 - 1, e0 + 1, 1, Hay);
        // A feed pan by the gate.
        if (y.owns(c1, D - 2) && !y.wet(c1, D - 2)) y.at(c1, D - 2, y.top(c1, D - 2) + 1, DarkWood);
        static const int roost[3][2] = {{0, 1}, {-1, 2}, {1, 2}};   // from the hatch's column, from the back wall
        const int count = tier == 0 ? 2 : 3;
        for (int n = 0; n < count; ++n) {
            const unsigned r = y.c.hash(int(h & 0xffff), n, 8);
            const int a = c0 + int(r % unsigned((std::max)(1, c1 - c0 + 1)));
            const int b = e1 + 2 + int((r >> 8) % unsigned((std::max)(1, D - 2 - (e1 + 2) + 1)));
            PenBehavior::Pen own = run;
            own.bed = point(hatch + roost[n % 3][0], e0 + roost[n % 3][1], henFloor + 1);
            y.animal(RaceChicken, a, b, &own);
        }
    }
    static const char *hands[] = {"Herdsman", "Shepherd", "Swineherd", "Farmhand", "Stablehand"};
    static const int folk[] = {RaceHumanMale, RaceVulpinFemale, RaceDwarfMale, RaceHumanFemale, RaceElfMale};
    if (y.owns(-2, D + 1) && !y.wet(-2, D + 1)) {
        Yard k = y;
        k.g = y.top(-2, D + 1);
        k.person(folk[stock % 5], -2, D + 1, 1, hands[stock % 5]);
    }
}

// ---- hamlet and village works -------------------------------------------------------------------
void windmill(const Yard &y) {
    y.turf(-4, -4, 4, 4, 18);
    for (int a = -4; a <= 4; ++a) for (int b = -4; b <= 4; ++b) if (inRound(a, b, 4)) y.put(a, b, 0, ((a + b) & 1) ? Flag : FlagDark, BlockRoad);
    drum(y, 0, 0, 3, 1, 2, Stone);
    drum(y, 0, 0, 3, 3, 6, White);
    plate(y, 0, 0, 3, 7, Plank);
    drum(y, 0, 0, 2, 8, 11, White);
    plate(y, 0, 0, 3, 12, ThatchDark); plate(y, 0, 0, 2, 13, Thatch); plate(y, 0, 0, 1, 14, Thatch); y.put(0, 0, 15, ThatchDark);
    for (int k = 1; k <= 3; ++k) y.air(0, 3, k);                 // the door
    y.put(0, 3, 4, DarkWood);
    for (int side : {-1, 1}) { y.put(side * 3, 0, 4, Night); y.put(side * 2, 0, 10, Night); }
    y.put(0, -3, 5, Night);
    // The sails: a hub on the cap's front and four lattice arms across the face.
    y.put(0, 3, 10, DarkWood); y.put(0, 4, 10, DarkWood);
    for (int i = 1; i <= 5; ++i) for (int sa : {-1, 1}) for (int sk : {-1, 1}) {
        y.put(sa * i, 4, 10 + sk * i, DarkWood);
        if (i >= 2) y.put(sa * i, 4, 10 + sk * (i - 1), White);
    }
    y.object(StaticObjectSack, -1, 1, 1, 1.4f, 1.4f, 1.4f);
    y.object(StaticObjectSack, 1, -1, 1, 1.4f, 1.4f, 1.4f);
    y.object(StaticObjectBarrel, 1, 1, 1, 1.3f, 1.3f, 1.6f);
    y.put(2, 3, 4, DarkWood); y.put(2, 4, 4, DarkWood);
    y.lantern(2, 4, 3, .09f);
    y.person(RaceHumanMale, -2, 5, 1, "Miller");
}
void well(const Yard &y) {
    y.seat(-2, -2, 2, 2, 8, Flag, BlockRoad);
    for (int a = -2; a <= 2; ++a) for (int b = -2; b <= 2; ++b) y.put(a, b, 0, ((a + b) & 1) ? Flag : FlagDark, BlockRoad);
    for (int a = -1; a <= 1; ++a) for (int b = -1; b <= 1; ++b) y.put(a, b, 1, a || b ? Stone : Water, a || b ? BlockBuilding : BlockWater);
    y.put(0, 0, 0, Water, BlockWater); y.put(0, 0, -1, Water, BlockWater); y.put(0, 0, -2, StoneDark);
    for (int side : {-1, 1}) for (int k = 2; k <= 4; ++k) y.put(side, 0, k, DarkWood);
    for (int a = -1; a <= 1; ++a) y.put(a, 0, 4, Timber);
    for (int a = -2; a <= 2; ++a) for (int b = -1; b <= 1; ++b) y.put(a, b, 5, b ? Tile : Rgb(140, 64, 48));
    for (int a = -2; a <= 2; ++a) y.put(a, 0, 6, Rgb(140, 64, 48));
    y.put(0, 0, 3, Iron);                                         // the bucket on its rope
    y.object(StaticObjectBarrel, 2, 2, 1, 1.1f, 1.1f, 1.3f);
}
void waystone(const Yard &y) {
    y.seat(-2, -2, 2, 2, 8, Flag, BlockRoad);
    for (int a = -2; a <= 2; ++a) for (int b = -2; b <= 2; ++b) y.put(a, b, 0, ((a + b) & 1) ? Flag : FlagDark, BlockRoad);
    if (y.s.seed & 4u) {
        // A roofed milestone: four posts, a tiled roof, the carved stone under it.
        for (int sa : {-1, 1}) for (int sb : {-1, 1}) for (int k = 1; k <= 3; ++k) y.put(sa, sb, k, DarkWood);
        pyramid(y, -2, -2, 2, 2, 4, Tile, Gold);
        y.put(0, 0, 1, Stone); y.put(0, 0, 2, White);
    } else {
        // A standing stone on a stepped foot, a gilded cap.
        y.box(-1, -1, 1, 1, 1, 1, Stone);
        for (int k = 2; k <= 5; ++k) y.put(0, 0, k, k == 5 ? Gold : White);
    }
    for (int sa : {-2, 2}) for (int sb : {-2, 2}) y.flowers(sa, sb, 1);
    y.put(0, 2, 1, Stone);
    y.lantern(0, 2, 2, .08f);
}
// The schoolhouse (the player, 2026-12-07: "don't add religious stuff into the game"; a chapel stood here):
// one plastered classroom under a red tile roof, a porch, and on the ridge the bell that calls the
// children in.
void schoolhouse(const Yard &y) {
    const Rgb tileDark(140, 64, 48), board(46, 60, 54);
    y.turf(-5, -8, 5, 8, 24);
    for (int a = -4; a <= 4; ++a) for (int b = -7; b <= 3; ++b) y.put(a, b, 0, ((a + b) & 1) ? Plank : Cut);
    y.walls(-4, -7, 4, 3, 1, 5, Plaster, Timber);
    y.clear(-3, -6, 1, 3, 2, 10);
    gable(y, -4, -7, 4, 3, 6, Tile, tileDark, Plaster, true);
    for (int b : {-5, -2, 1}) for (int side : {-4, 4}) for (int k = 2; k <= 4; ++k) y.put(side, b, k, Glass);
    for (int a = -2; a <= 2; ++a) for (int k = 2; k <= 4; ++k) y.put(a, -7, k, a == -2 || a == 2 || k == 4 ? DarkWood : board);   // the slate board
    for (int k = 1; k <= 3; ++k) y.air(0, 3, k);                  // the door
    // The porch and the bell-cote over it.
    y.box(-2, 4, 0, 2, 5, 0, Flag, BlockRoad);
    for (int side : {-2, 2}) for (int k = 1; k <= 3; ++k) y.put(side, 5, k, DarkWood);
    for (int a = -2; a <= 2; ++a) for (int b = 4; b <= 5; ++b) y.put(a, b, 4, b == 5 ? tileDark : Tile);
    for (int side : {-1, 1}) for (int k = 11; k <= 13; ++k) y.put(side, 3, k, DarkWood);
    for (int a = -1; a <= 1; ++a) y.put(a, 3, 14, Tile);
    y.put(0, 3, 13, Gold);                                        // the bell
    // Benches either side of the aisle, the teacher's desk under the board.
    for (int b : {-3, -1, 1}) for (int side : {-2, 2}) y.object(StaticObjectBench, side, b, 1, 3.f, 1.f, 1.f, 0, -1);
    y.object(StaticObjectDesktop, 0, -5, 1, 3.f, 1.5f, 1.2f, 0, 1);
    y.lantern(-3, -6, 4, .1f); y.lantern(3, -6, 4, .1f);
    y.put(-3, 5, 4, DarkWood);
    y.lantern(-3, 5, 3, .09f);
    for (int a : {-4, -3, 3, 4}) y.flowers(a, 5, 1);
    y.person(RaceHumanFemale, 0, -6, 1, "Schoolmistress", true);
}
void hayBarn(const Yard &y) {
    y.seat(-4, -5, 4, 5, 12, Earth, BlockGround);
    for (int side : {-3, 3}) for (int b : {-4, 0, 4}) for (int k = 1; k <= 5; ++k) y.put(side, b, k, DarkWood);
    for (int b = -4; b <= 4; ++b) { y.put(-3, b, 5, Timber); y.put(3, b, 5, Timber); }
    gable(y, -3, -4, 3, 4, 6, Thatch, ThatchDark, Plank, true);
    y.box(-2, -3, 1, 2, -1, 2, Hay); y.box(-2, -3, 3, 0, -2, 3, HayDark);
    y.box(-2, 1, 1, -1, 3, 1, Hay); y.put(-2, 2, 2, HayDark);
    y.object(StaticObjectCrate, 2, 2, 1, 1.6f, 1.6f, 1.6f);
    y.object(StaticObjectSack, 1, 3, 1, 1.4f, 1.4f, 1.4f);
    y.object(StaticObjectBarrel, 2, 0, 1, 1.3f, 1.3f, 1.6f);
}
void granary(const Yard &y) {
    y.turf(-3, -3, 3, 4, 12);
    // Raised on staddle stones against rats and damp.
    for (int sa : {-2, 2}) for (int sb : {-2, 2}) { y.put(sa, sb, 1, Stone); y.put(sa, sb, 2, StoneDark); }
    y.put(0, 0, 1, Stone); y.put(0, 0, 2, StoneDark);
    y.box(-2, -2, 3, 2, 2, 3, Timber);
    y.walls(-2, -2, 2, 2, 4, 6, Plank, DarkWood);
    y.clear(-1, -1, 4, 1, 1, 6);
    for (int k = 4; k <= 6; ++k) y.air(0, 2, k);
    y.box(-3, -3, 7, 3, 3, 7, ThatchDark);
    pyramid(y, -2, -2, 2, 2, 8, Thatch, ThatchDark);
    y.put(0, 3, 1, Plank); y.put(0, 3, 2, Plank); y.put(0, 4, 1, Plank);   // the steps
    y.object(StaticObjectSack, -1, 0, 4, 1.4f, 1.4f, 1.4f);
    y.object(StaticObjectSack, 1, -1, 4, 1.4f, 1.4f, 1.4f);
    y.object(StaticObjectSack, 2, 4, 1, 1.4f, 1.4f, 1.4f);
}
void apiary(const Yard &y) {
    y.turf(-4, -3, 4, 3, 6);
    for (int a = -4; a <= 4; ++a) for (int b = -3; b <= 3; ++b)
        if (magnitude(a) == 4 || b == -3) y.put(a, b, 1, Hedge, BlockLeaves);
    // Straw skeps on their stands, flowers between the rows.
    for (int a : {-2, 0, 2}) for (int b : {-1, 1}) {
        y.put(a, b, 1, DarkWood); y.put(a, b, 2, Hay); y.put(a, b, 3, HayDark);
        y.flowers(a + 1, b, 1);
    }
    for (int a = -3; a <= 3; a += 2) y.flowers(a, 2, 1);
    y.person((y.s.seed >> 7) & 1u ? RaceBarkinFemale : RaceHumanFemale, 3, 3, 1, "Beekeeper");
}
void dovecote(const Yard &y) {
    y.turf(-2, -2, 2, 2, 14);
    drum(y, 0, 0, 2, 1, 2, Stone);
    drum(y, 0, 0, 2, 3, 7, White);
    for (int k = 1; k <= 3; ++k) y.air(0, 2, k);
    y.put(-1, -1, 1, Hay); y.put(1, -1, 1, HayDark); y.put(0, -1, 1, Hay);   // nesting straw along the back
    for (int side : {-2, 2}) { y.put(side, 0, 5, Night); y.put(0, side, 6, Night); y.put(side, 0, 7, Night); }
    plate(y, 0, 0, 3, 8, SlateDark); plate(y, 0, 0, 2, 9, Slate); plate(y, 0, 0, 1, 10, Slate);
    y.put(0, 0, 11, Timber); y.put(0, 0, 12, Slate);
}
void watchtower(const Yard &y, bool stone) {
    y.turf(-3, -3, 3, 3, 18);
    if (stone) {
        y.box(-2, -2, 0, 2, 2, 0, FlagDark);
        y.walls(-2, -2, 2, 2, 1, 10, Stone, StoneDark);
        y.clear(-1, -1, 1, 1, 1, 10);
        for (int k = 1; k <= 3; ++k) y.air(0, 2, k);
        for (int k : {5, 8}) { y.put(-2, 0, k, Night); y.put(2, 0, k, Night); y.put(0, -2, k, Night); }
        y.box(-3, -3, 11, 3, 3, 11, StoneDark);
        for (int a = -3; a <= 3; ++a) for (int b = -3; b <= 3; ++b)
            if ((magnitude(a) == 3 || magnitude(b) == 3) && ((a + b) & 1) == 0) y.put(a, b, 12, Stone);
        // A stair winds up round the inside from beside the door, and out through the deck.
        static const int turnA[8] = {-1, -1, -1, 0, 1, 1, 1, 0}, turnB[8] = {1, 0, -1, -1, -1, 0, 1, 1};
        for (int i = 0; i < 10; ++i) {
            const int a = turnA[i % 8], b = turnB[i % 8];
            if (i < 7) for (int k = 1; k <= i + 1; ++k) y.put(a, b, k, k == i + 1 ? StoneDark : Stone);
            else y.put(a, b, i + 1, Plank);
        }
        y.air(1, 1, 11); y.air(0, 1, 11); y.air(-1, 1, 11); y.air(-1, 0, 11);
        for (int k = 12; k <= 16; ++k) y.put(-3, -3, k, DarkWood);
        y.put(-2, -3, 16, Cloth); y.put(-1, -3, 16, Cloth); y.put(-2, -3, 15, Cloth);
        y.put(0, 3, 5, StoneDark);
        y.lantern(0, 3, 4, .09f);
    } else {
        for (int sa : {-2, 2}) for (int sb : {-2, 2}) for (int k = 1; k <= 13; ++k) y.put(sa, sb, k, DarkWood);
        for (int a = -2; a <= 2; ++a) for (int b = -2; b <= 2; ++b)
            if ((magnitude(a) == 2 || magnitude(b) == 2) && !(magnitude(a) == 2 && magnitude(b) == 2)) y.put(a, b, 5, Timber);
        y.box(-3, -3, 10, 3, 3, 10, Plank);
        for (int a = -3; a <= 3; ++a) for (int b = -3; b <= 3; ++b)
            if (magnitude(a) == 3 || magnitude(b) == 3) y.put(a, b, 11, Timber);
        // The ladder up the back, through a notch in the deck.
        for (int k = 1; k <= 9; ++k) y.put(0, -2, k, Plank);
        y.air(0, -3, 10); y.air(0, -3, 11); y.air(0, -2, 10);
        y.box(-3, -3, 14, 3, 3, 14, ThatchDark);
        pyramid(y, -2, -2, 2, 2, 15, Thatch, ThatchDark);
    }
    Spawn *p = spawn(y.c, Posted, (y.s.seed >> 7) & 1u ? RaceVulpinMale : RaceHumanMale, y.x(1, -1), y.y(1, -1), y.g + (stone ? 12 : 11), 1,
                     HostilityFriendlyNpc, "Lookout");
    if (p) {
        p->m_behavior = new PostBehavior;
        p->classType = ClassRanger;
        Item bow; bow.category = ItemCategoryWeapon; bow.id = (unsigned char)WeaponBow; bow.material = (unsigned char)ItemMaterialWood; bow.level = 1;
        p->equipment.weaponRight = bow;
    }
}
void lumberYard(const Yard &y) {
    y.seat(-5, -4, 5, 4, 8, Earth, BlockGround);
    // Felled logs stacked three, two, one; sawn planks; a lean-to over the bench and the saw.
    for (int a = -4; a <= 0; ++a) {
        const Rgb col = a == -4 || a == 0 ? Cut : Bark;
        for (int b = -3; b <= -1; ++b) y.put(a, b, 1, col);
        y.put(a, -3, 2, col); y.put(a, -2, 2, col); y.put(a, -2, 3, col);
    }
    y.box(2, -3, 1, 4, -2, 2, Plank); y.box(2, -3, 3, 3, -2, 3, Rgb(166, 130, 90));
    for (int sa : {-4, -1}) for (int sb : {1, 3}) for (int k = 1; k <= 3; ++k) y.put(sa, sb, k, DarkWood);
    y.box(-5, 0, 4, 0, 4, 4, ThatchDark);
    y.box(-4, 1, 5, -1, 3, 5, Thatch);
    y.object(StaticObjectWorkbench, -3, 2, 1, 3.f, 1.5f, 1.2f, 0, 1);
    y.object(StaticObjectSaw, 2, 2, 1, 2.f, 1.5f, 1.2f, 0, 1);
    y.put(4, 1, 1, Bark); y.put(4, 1, 2, Cut);                    // the chopping block
    y.object(StaticObjectCrate, 4, 3, 1, 1.6f, 1.6f, 1.6f);
    y.person(RaceDwarfMale, 1, 3, 1, "Sawyer");
}
// An oval pond, level with the ground: a pebble rim, lilies and reeds.
void pondWater(const Yard &y, int ra, int rb) {
    for (int a = -ra; a <= ra; ++a) for (int b = -rb; b <= rb; ++b) {
        const float d = float(a * a) / float(ra * ra) + float(b * b) / float(rb * rb);
        if (d > 1.f) continue;
        for (int k = 1; k <= 4; ++k) y.air(a, b, k);
        if (d > .72f) {
            y.put(a, b, 0, ((a + b) & 1) ? Sand : Gravel, BlockSand);
            if (y.c.hash(a, b, 0x72) % 4u == 0 && b < rb - 1) y.plant(PlantReed, a, b, 1);
            continue;
        }
        y.put(a, b, 0, Water, BlockWater); y.put(a, b, -1, Water, BlockWater); y.put(a, b, -2, Mud, BlockWet);
        if (y.c.hash(a, b, 0x6c) % 6u == 0) y.plant((y.c.hash(a, b, 0x6e) & 1u) ? PlantWaterLily01 : PlantWaterLily02, a, b, 1, .1f, 0);
    }
}
void pond(const Yard &y) {
    y.turf(-6, -5, 6, 5, 6);
    pondWater(y, 5, 4);
    for (int b = 2; b <= 4; ++b) { y.put(0, b, 0, Plank); y.put(1, b, 0, Rgb(128, 98, 64)); }   // the jetty
    y.put(0, 2, -1, Timber); y.put(1, 2, -1, Timber);
    y.object(StaticObjectBench, -3, 5, 1, 3.f, 1.f, 1.f, 0, -1);
    y.flowers(4, 5, 1); y.flowers(-6, 3, 1); y.flowers(6, -2, 1);
}

// ---- town and city works ------------------------------------------------------------------------
// ---- patch 711: fantasy works ---------------------------------------------------------------------
// (the player, 2026-12-07: "There needs to be more unique structures, not just buildings. The clock tower is
// weird when this is supposed to be a fantasy type rpg.")
const Rgb PaleStone(222, 214, 196), PaleShade(190, 182, 164), BoneWhite(234, 228, 208), BoneShade(204, 196, 172),
    RuneGlow(110, 226, 240), RuneDeep(70, 170, 220), FireGlow(255, 170, 60), FireDeep(232, 96, 34), FireTip(255, 222, 120),
    CragGrey(128, 122, 112), CragDark(100, 96, 90), MossGreen(88, 132, 66);
// A block that gives light of its own (World.cpp lights type 13 as a lamp): crystals, runes and fires.
constexpr int Glow = 13;
int cityLevel(const Ctx &c) { return (std::max)(1, wollay::encounterLevel(c.w.m_generationSeed, c.t.cx, c.t.cy, 0, true, true)); }
// The cells of the disc r that lie outside the disc `inner`.
void annulus(const Yard &y, int a, int b, int r, int inner, int k, Rgb col, int type = BlockBuilding) {
    for (int da = -r; da <= r; ++da) for (int db = -r; db <= r; ++db)
        if (inRound(da, db, r) && (inner < 0 || !inRound(da, db, inner))) y.put(a + da, b + db, k, col, type);
}
void checker(const Yard &y, int a0, int b0, int a1, int b1) {
    for (int a = a0; a <= a1; ++a) for (int b = b0; b <= b1; ++b) y.put(a, b, 0, ((a + b) & 1) ? Flag : FlagDark, BlockRoad);
}
// A beacon tower: a stone watch tower with a band of rune stones under its deck and a fire in an iron
// bowl on its open crown. It stands where the clock towers stood.
void beaconTower(const Yard &y) {
    y.seat(-3, -3, 3, 3, 24, Flag, BlockRoad);
    checker(y, -3, -3, 3, 3);
    y.walls(-2, -2, 2, 2, 1, 16, Stone, StoneDark);
    y.clear(-1, -1, 1, 1, 1, 16);
    for (int k = 1; k <= 3; ++k) y.air(0, 2, k);
    y.put(0, 2, 4, StoneDark);
    for (int k : {7, 11}) { y.put(-2, 0, k, Night); y.put(2, 0, k, Night); y.put(0, -2, k, Night); y.put(0, 2, k, Night); }
    for (int i = -1; i <= 1; ++i) {
        const Rgb col = i ? StoneDark : RuneGlow;
        y.put(i, 2, 14, col); y.put(i, -2, 14, col); y.put(2, i, 14, col); y.put(-2, i, 14, col);
    }
    y.box(-3, -3, 17, 3, 3, 17, StoneDark);
    for (int a = -3; a <= 3; ++a) for (int b = -3; b <= 3; ++b)
        if ((magnitude(a) == 3 || magnitude(b) == 3) && ((a + b) & 1) == 0) y.put(a, b, 18, Stone);
    y.box(-1, -1, 18, 1, 1, 18, Iron);
    y.put(0, 0, 18, FireDeep); y.put(0, 0, 19, FireGlow); y.put(0, 0, 20, FireTip);
    y.lantern(0, 0, 21, .16f);
    y.put(-1, 3, 4, StoneDark); y.put(1, 3, 4, StoneDark);
    y.lantern(-1, 3, 3, .09f); y.lantern(1, 3, 3, .09f);
}
// A ring of standing stones about an altar stone and the crystal that hangs over it. It stands where the
// bandstands stood.
void stoneCircle(const Yard &y) {
    y.turf(-4, -4, 4, 4, 10);
    static const int ring[7][2] = {{4, 0}, {3, 3}, {-3, 3}, {-4, 0}, {-3, -3}, {0, -4}, {3, -3}};   // open to the front
    for (int i = 0; i < 7; ++i) {
        const int a = ring[i][0], b = ring[i][1], h = 3 + int(y.c.hash(a, b, 0x73) % 3u);
        for (int k = 1; k <= h; ++k) y.put(a, b, k, k == 2 && (i & 1) ? RuneDeep : k == h ? StoneDark : Stone);
    }
    // The king stone at the back stands over the rest, with its rune lit.
    for (int k = 1; k <= 6; ++k) y.put(0, -4, k, k == 4 ? RuneGlow : k == 6 ? StoneDark : Stone);
    y.box(-1, -1, 1, 1, 1, 1, StoneDark);
    y.put(0, 0, 3, RuneDeep); y.put(0, 0, 4, RuneGlow); y.put(0, 0, 5, RuneDeep);
    y.lantern(0, 0, 2, .1f);
    y.flowers(2, 1, 1); y.flowers(-2, -1, 1); y.flowers(1, -2, 1);
}
// The mages' spire: three pale drums one upon another, each with its gallery, buttress fins about the
// foot, a tall cone, and the great crystal that hangs over its point with lesser stones adrift round it.
void mageSpire(const Yard &y) {
    const Rgb wall(228, 226, 238), band(186, 184, 208), tile(86, 80, 124), tileDark(66, 60, 98);
    y.seat(-9, -9, 9, 9, 92, Flag, BlockRoad);
    plate(y, 0, 0, 9, 0, FlagDark, BlockRoad);
    for (int a = -9; a <= 9; ++a) for (int b = -9; b <= 9; ++b)
        if (inRound(a, b, 9) && !inRound(a, b, 8) && ((a + b) & 3) == 0) y.put(a, b, 0, RuneDeep, BlockRoad);
    static const int tiers[3][3] = {{7, 1, 22}, {5, 24, 44}, {3, 46, 60}};
    for (int i = 0; i < 3; ++i) {
        const int r = tiers[i][0], k0 = tiers[i][1], k1 = tiers[i][2];
        drum(y, 0, 0, r, k0, k1, wall);
        for (int k = k0; k <= k1; k += 7) annulus(y, 0, 0, r, r - 1, k, band);
        annulus(y, 0, 0, r, r - 1, k1, band);
        // Lit windows to each quarter, two rows of them.
        for (int row : {k0 + (k1 - k0) / 3, k0 + 2 * (k1 - k0) / 3}) for (int kk = row; kk <= row + 2; ++kk) {
            y.put(r, 0, kk, RuneGlow, Glow); y.put(-r, 0, kk, RuneGlow, Glow); y.put(0, -r, kk, RuneGlow, Glow); y.put(0, r, kk, RuneGlow, Glow);
        }
        // The gallery at its head: a floor a block wider than the drum, and a parapet with gaps.
        plate(y, 0, 0, r + 1, k1 + 1, band);
        for (int a = -r - 1; a <= r + 1; ++a) for (int b = -r - 1; b <= r + 1; ++b)
            if (inRound(a, b, r + 1) && !inRound(a, b, r) && ((a + b) & 1) == 0) y.put(a, b, k1 + 2, wall);
    }
    // The door, and the fins at the four corners with a shard of crystal on each.
    for (int a = -1; a <= 1; ++a) for (int k = 1; k <= 4; ++k) y.air(a, 7, k);
    for (int a = -1; a <= 1; ++a) y.put(a, 7, 5, band);
    for (int sa : {-1, 1}) for (int sb : {-1, 1}) {
        for (int k = 1; k <= 16; ++k) y.put(sa * 6, sb * 6, k, k % 5 == 0 ? band : wall);
        for (int k = 1; k <= 9; ++k) y.put(sa * 7, sb * 7, k, k % 5 == 0 ? band : wall);
        y.put(sa * 7, sb * 7, 11, RuneDeep); y.put(sa * 7, sb * 7, 12, RuneGlow, Glow); y.put(sa * 7, sb * 7, 13, RuneDeep);
    }
    // The cone.
    plate(y, 0, 0, 4, 63, tileDark);
    for (int k = 64; k <= 66; ++k) plate(y, 0, 0, 3, k, k == 66 ? tileDark : tile);
    for (int k = 67; k <= 69; ++k) plate(y, 0, 0, 2, k, k == 69 ? tileDark : tile);
    for (int k = 70; k <= 72; ++k) plate(y, 0, 0, 1, k, tile);
    for (int k = 73; k <= 75; ++k) y.put(0, 0, k, tileDark);
    y.put(0, 0, 76, Gold);
    // The great crystal, hanging clear of the point.
    for (int i = -5; i <= 5; ++i) {
        const int half = (6 - magnitude(i)) / 2;
        for (int da = -half; da <= half; ++da) for (int db = -half; db <= half; ++db)
            if (magnitude(da) + magnitude(db) <= half) y.put(da, db, 84 + i, (magnitude(da) + magnitude(db) == half) ? RuneGlow : RuneDeep, Glow);
    }
    static const int drift[6][3] = {{8, 0, 52}, {4, 7, 57}, {-4, 7, 50}, {-8, 0, 55}, {-4, -7, 53}, {4, -7, 59}};
    for (const auto &d : drift) { y.put(d[0], d[1], d[2] - 1, PaleShade); y.put(d[0], d[1], d[2], RuneDeep); y.put(d[0], d[1], d[2] + 1, RuneGlow, Glow); y.put(d[0], d[1], d[2] + 2, RuneDeep); }
    y.lantern(0, 0, 78, .26f);
    y.lantern(0, 0, 14, .14f);
    y.lantern(0, 0, 36, .14f);
    y.object(StaticObjectDesktop, 0, -4, 1, 3.f, 1.5f, 1.2f, 0, 1);
    y.object(StaticObjectShelf1, -5, 0, 1, 3.f, .8f, 2.4f, 1, 0);
    y.object(StaticObjectShelf1, 5, 0, 1, 3.f, .8f, 2.4f, -1, 0);
    for (int s : {-3, 3}) { y.put(s, 8, 1, band); y.put(s, 8, 2, band); y.lantern(s, 8, 3, .09f); }
    y.person(RaceElfFemale, 2, 0, 1, "Spire Mage", true);
}
// A colossus: a hero of the old wars sixty blocks tall on a stone plinth, sword raised, shield at rest, a
// cloak down its back, in pale stone or green bronze. Its eyes are lit.
void colossus(const Yard &y) {
    const bool bronze = (y.s.seed >> 6) & 1u;
    const Rgb body = bronze ? Rgb(118, 152, 130) : PaleStone, shade = bronze ? Rgb(94, 126, 108) : PaleShade;
    const Rgb accent = wollay::civicRoof(y.c.t.key);
    constexpr int K = 7;                                         // the plinth's top
    y.seat(-12, -7, 12, 7, 74, Flag, BlockRoad);
    checker(y, -12, -7, 12, 7);
    y.box(-11, -6, 1, 10, 5, 4, Stone); y.box(-11, -6, 5, 10, 5, 5, StoneDark); y.box(-9, -5, 6, 8, 4, 6, Stone);
    for (int a = -2; a <= 1; ++a) y.put(a, 5, 3, Gold);
    // The figure is drawn two blocks to the cell.
    auto cell = [&](int a, int b, int k, Rgb col, bool plain) {
        for (int da = -1; da <= 0; ++da) for (int db = -1; db <= 0; ++db) for (int dk = 0; dk <= 1; ++dk) {
            const int ra = 2 * a + da, rb = 2 * b + db, rk = K + 2 * k + dk;
            y.put(ra, rb, rk, !plain && y.c.hash(ra * 7 + rk, rb * 5 + rk, 0x43) % 6u == 0 ? shade : col, col == RuneGlow ? Glow : BlockBuilding);
        }
    };
    auto fig = [&](int a0, int b0, int k0, int a1, int b1, int k1) {
        for (int a = a0; a <= a1; ++a) for (int b = b0; b <= b1; ++b) for (int k = k0; k <= k1; ++k) cell(a, b, k, body, false);
    };
    auto trim = [&](int a0, int b0, int k0, int a1, int b1, int k1, Rgb col) {
        for (int a = a0; a <= a1; ++a) for (int b = b0; b <= b1; ++b) for (int k = k0; k <= k1; ++k) cell(a, b, k, col, true);
    };
    fig(-2, -1, 0, -1, 0, 8); fig(1, -1, 0, 2, 0, 8);            // the legs
    fig(-2, 1, 0, -1, 1, 0); fig(1, 1, 0, 2, 1, 0);              // the feet
    fig(-2, -1, 9, 2, 1, 16);                                    // hips and chest
    trim(-2, 1, 9, 2, 1, 9, Gold);                               // the belt
    fig(-4, -1, 14, -3, 0, 16); fig(3, -1, 14, 4, 0, 16);        // the shoulders
    fig(-4, -1, 7, -4, 0, 13);                                   // the shield arm
    trim(-5, 1, 5, -3, 1, 11, accent); trim(-4, 1, 8, -4, 1, 8, Gold);   // the shield and its boss
    fig(3, -1, 17, 4, 0, 21);                                    // the sword arm, raised
    trim(3, 0, 22, 5, 0, 22, Gold);
    trim(4, 0, 23, 4, 0, 30, Steel);
    fig(-1, -1, 17, 1, 1, 19);                                   // the head
    trim(-1, 1, 18, -1, 1, 18, RuneGlow); trim(1, 1, 18, 1, 1, 18, RuneGlow);
    trim(0, -1, 20, 0, 1, 20, Gold);                             // the helm's crest
    // The cloak, a block behind the back, from the shoulders to the knees.
    for (int a = -5; a <= 4; ++a) for (int k = K + 10; k <= K + 33; ++k) y.put(a, -4, k, (a + 50) % 3 == 0 ? Rgb(accent[0] * 4 / 5, accent[1] * 4 / 5, accent[2] * 4 / 5) : accent);
    for (int sa : {-12, 12}) for (int sb : {-7, 7}) { y.put(sa, sb, 1, StoneDark); y.put(sa, sb, 2, Stone); y.lantern(sa, sb, 3, .09f); }
}
// A floating isle: a crag that rose out of the ground and hangs over the hollow it left, held by four
// chains. Grass, a tree, standing stones and a traveller's chest on its top; a spring there runs off the
// edge and falls to a pool below; crystals grow from its underside, and two lesser rocks hang beside it.
void skyIsle(const Yard &y) {
    constexpr int K = 20;                                        // its lowest stone
    y.turf(-12, -12, 12, 12, 62);
    for (int a = -8; a <= 8; ++a) for (int b = -8; b <= 8; ++b)
        if (inRound(a, b, 8) && y.c.hash(a, b, 0x51) % 4u) y.put(a, b, 0, (y.c.hash(a, b, 0x52) & 1u) ? Earth : Mud, BlockGround);
    y.put(3, 2, 1, RuneDeep); y.put(-4, 3, 1, RuneDeep); y.put(-2, -5, 1, RuneGlow); y.put(5, -2, 1, RuneGlow);
    static const int radius[14] = {1, 2, 2, 3, 4, 5, 6, 7, 8, 9, 10, 10, 11, 11};
    for (int i = 0; i < 14; ++i) {
        const int r = radius[i];
        for (int da = -r; da <= r; ++da) for (int db = -r; db <= r; ++db) {
            if (!inRound(da, db, r)) continue;
            const unsigned h = y.c.hash(da * 3 + i, db * 5 - i, 0x53);
            const bool rim = !inRound(da, db, r - 1);
            if (r >= 4 && i < 13 && rim && h % 3u == 0) continue;                    // a ragged edge
            if (i == 13) y.put(da, db, K + i, y.grass(da, db), BlockGrass);
            else if (i >= 11 && rim) y.put(da, db, K + i, h % 5u == 0 ? MossGreen : (h & 1u) ? Earth : Mud);
            else y.put(da, db, K + i, h % 4u == 0 ? CragDark : CragGrey);
        }
    }
    y.put(0, 0, K - 1, RuneGlow, Glow); y.put(0, 0, K - 2, RuneGlow, Glow); y.put(0, 0, K - 3, RuneDeep);
    static const int hang[5][3] = {{4, 0, 4}, {-3, 3, 5}, {0, -5, 5}, {-6, -2, 7}, {5, 5, 7}};
    for (const auto &c : hang) { y.put(c[0], c[1], K + c[2] - 1, RuneGlow, Glow); y.put(c[0], c[1], K + c[2] - 2, RuneDeep); }
    y.lantern(0, 0, K - 5, .2f);
    // The chains, each from its anchor stone to the rim.
    for (int sa : {-1, 1}) for (int sb : {-1, 1}) {
        y.put(sa * 11, sb * 11, 1, StoneDark); y.put(sa * 11, sb * 11, 2, Stone);
        for (int t = 0; t <= K + 7; ++t) {
            const int out = 11 - (4 * t + (K + 7) / 2) / (K + 7);
            y.put(sa * out, sb * out, 3 + t, Iron);
        }
    }
    // The lesser rocks.
    static const int rocks[2][3] = {{-10, 2, K + 2}, {10, -3, K + 7}};
    for (const auto &c : rocks) {
        y.put(c[0], c[1], c[2], CragDark); plate(y, c[0], c[1], 1, c[2] + 1, CragGrey);
        for (int da = -2; da <= 2; ++da) for (int db = -2; db <= 2; ++db)
            if (inRound(da, db, 2) && magnitude(c[0] + da) <= 12) y.put(c[0] + da, c[1] + db, c[2] + 2, y.grass(da, db), BlockGrass);
        y.put(c[0], c[1], c[2] - 1, RuneGlow);
    }
    // The top: the spring and its fall, a tree, the standing stones and the chest.
    constexpr int T = K + 14;                                    // the first block over the grass
    plate(y, 0, -4, 2, T - 1, Water, BlockWater);
    for (int b = -11; b <= -7; ++b) y.put(0, b, T - 1, Water, BlockWater);
    for (int k = 1; k <= T - 1; ++k) y.put(0, -12, k, Water, BlockWater);
    for (int a = -2; a <= 2; ++a) for (int b = -12; b <= -10; ++b) if (magnitude(a) + magnitude(b + 11) <= 2) { y.put(a, b, 0, Water, BlockWater); }
    for (int k = T; k <= T + 5; ++k) y.put(-5, 3, k, Bark);
    const Rgb leaf(66, 138, 58), leafDark(54, 118, 50);
    for (int da = -3; da <= 3; ++da) for (int db = -3; db <= 3; ++db) {
        if (inRound(da, db, 3)) { y.put(-5 + da, 3 + db, T + 5, (da + db) & 1 ? leaf : leafDark); y.put(-5 + da, 3 + db, T + 6, (da + db) & 1 ? leafDark : leaf); }
        if (inRound(da, db, 2)) y.put(-5 + da, 3 + db, T + 7, leaf);
        if (inRound(da, db, 1)) y.put(-5 + da, 3 + db, T + 8, leafDark);
    }
    static const int stones[5][2] = {{4, 2}, {6, -1}, {5, -5}, {2, 6}, {7, 4}};
    for (const auto &c : stones) { y.put(c[0], c[1], T, PaleShade); y.put(c[0], c[1], T + 1, PaleStone); y.put(c[0], c[1], T + 2, RuneGlow); y.put(c[0], c[1], T + 3, PaleStone); }
    y.lantern(5, 0, T + 3, .12f);
    chest(y.c, y.x(5, 1), y.y(5, 1), y.g + T, cityLevel(y.c) + 2, ItemRarityBlue, true);
    y.flowers(0, 4, T); y.flowers(3, -2, T); y.flowers(-3, -6, T); y.flowers(-7, -2, T);
}
// A rotunda: twelve great pale columns in a ring under a dome, open on every side, about a wellspring and
// its crystal or about a fire that is never let go out.
void rotunda(const Yard &y) {
    const bool flame = (y.s.seed >> 6) & 1u;
    const Rgb roof = flame ? Rgb(146, 104, 88) : Rgb(104, 146, 132), roofDark = flame ? Rgb(120, 84, 72) : Rgb(82, 120, 108);
    y.seat(-11, -11, 11, 11, 36, Flag, BlockRoad);
    for (int a = -11; a <= 11; ++a) for (int b = -11; b <= 11; ++b)
        if (inRound(a, b, 11)) y.put(a, b, 0, ((a + b) & 1) ? PaleStone : PaleShade, BlockRoad);
    for (int i = 0; i < 12; ++i) {
        const double t = (i + .5) * 6.283185307179586 / 12.;
        const int ca = int(std::lround(9. * std::cos(t))), cb = int(std::lround(9. * std::sin(t)));
        for (int k = 1; k <= 14; ++k) {
            const bool block = k == 1 || k >= 13;
            for (int da = -1; da <= 1; ++da) for (int db = -1; db <= 1; ++db)
                if (block || !(da && db)) y.put(ca + da, cb + db, k, block ? PaleShade : (da || db) ? PaleStone : White);
        }
    }
    annulus(y, 0, 0, 11, 7, 15, PaleStone); annulus(y, 0, 0, 11, 7, 16, PaleShade);
    for (int a = -11; a <= 11; ++a) for (int b = -11; b <= 11; ++b)
        if (inRound(a, b, 11) && !inRound(a, b, 10) && ((a + b) & 1) == 0) y.put(a, b, 16, Gold);
    // The dome: a shell two blocks thick, a rib to every third block, a lantern at its crown.
    for (int j = 0; j <= 9; ++j) {
        const int r = int(std::lround(std::sqrt(110. - j * j * 1.1)));
        for (int a = -r; a <= r; ++a) for (int b = -r; b <= r; ++b)
            if (inRound(a, b, r) && !inRound(a, b, r - 2)) y.put(a, b, 17 + j, (!a || !b || magnitude(a) == magnitude(b)) ? roofDark : roof);
    }
    plate(y, 0, 0, 3, 27, roofDark);
    for (int sa : {-1, 1}) for (int sb : {-1, 1}) for (int k = 28; k <= 29; ++k) y.put(sa, sb, k, PaleStone);
    plate(y, 0, 0, 1, 30, roofDark); y.put(0, 0, 31, Gold); y.put(0, 0, 32, Gold);
    if (flame) {
        plate(y, 0, 0, 3, 1, PaleShade); annulus(y, 0, 0, 2, 1, 2, Iron); y.put(0, 0, 2, StoneDark);
        plate(y, 0, 0, 1, 3, FireDeep);
        y.put(0, 0, 4, FireGlow, Glow); y.put(1, 0, 4, FireDeep); y.put(-1, 0, 4, FireDeep); y.put(0, 1, 4, FireDeep); y.put(0, -1, 4, FireDeep);
        y.put(0, 0, 5, FireGlow, Glow); y.put(0, 0, 6, FireTip, Glow);
        y.lantern(0, 0, 8, .24f);
    } else {
        annulus(y, 0, 0, 4, 3, 1, PaleShade);
        plate(y, 0, 0, 3, 0, StoneDark); plate(y, 0, 0, 3, 1, Water, BlockWater);
        for (int i = -3; i <= 3; ++i) {
            const int half = (4 - magnitude(i)) / 2;
            for (int da = -half; da <= half; ++da) for (int db = -half; db <= half; ++db)
                if (magnitude(da) + magnitude(db) <= half) y.put(da, db, 7 + i, magnitude(i) == 3 || (da || db) ? RuneGlow : RuneDeep, Glow);
        }
        y.lantern(0, 0, 11, .22f);
    }
    y.person(flame ? RaceDwarfFemale : RaceTidekinFemale, 5, 2, 1, flame ? "Flamekeeper" : "Wellwarden", true);
}
// A dragon's bones: the skull, spine, ribs and tail of something that died here before the city was built,
// left where they lie on a patch of bare earth. The ribs arch high enough to walk under, and the jaw has
// fallen open.
void dragonBones(const Yard &y) {
    y.turf(-14, -7, 14, 7, 16);
    for (int a = -13; a <= 13; ++a) for (int b = -5; b <= 5; ++b)
        if (y.c.hash(a, b, 0x64) % 3u) y.put(a, b, 0, (y.c.hash(a, b, 0x65) & 1u) ? Earth : Sand, BlockGround);
    // The spine and the tail.
    for (int a = -8; a <= 6; ++a) {
        const int h = a >= 5 ? 13 - a : a <= -6 ? 14 + a : 9;
        y.put(a, 0, h, BoneWhite);
        if ((a + 60) % 2 == 0) y.put(a, 0, h + 1, BoneShade);
        if ((a + 60) % 3 == 0) { y.put(a, 1, h, BoneShade); y.put(a, -1, h, BoneShade); }
    }
    static const int tail[6] = {5, 4, 3, 2, 1, 1};
    for (int i = 0; i < 6; ++i) { y.put(-9 - i, i >= 4 ? i - 3 : 0, tail[i], i & 1 ? BoneShade : BoneWhite); if (i < 3) y.put(-9 - i, 0, tail[i] - 1, BoneShade); }
    y.put(-13, 2, 1, BoneWhite);
    // Five pairs of ribs; one has broken and lies where it fell.
    static const int rib[11][2] = {{1, 9}, {2, 9}, {3, 8}, {4, 8}, {5, 7}, {5, 6}, {6, 5}, {6, 4}, {6, 3}, {5, 2}, {5, 1}};
    for (int a : {-5, -3, -1, 1, 3}) for (int s : {-1, 1}) {
        const bool broken = a == 1 && s < 0;
        const int n = broken ? 4 : (a == -5 || a == 3) ? 10 : 11;
        for (int i = 0; i < n; ++i) y.put(a, s * rib[i][0], rib[i][1] - (a == 3 ? 1 : 0), i == 0 ? BoneShade : BoneWhite);
        if (broken) { y.put(a + 1, -6, 1, BoneWhite); y.put(a + 1, -5, 1, BoneWhite); y.put(a + 2, -5, 1, BoneShade); }
    }
    // The fore claws.
    for (int s : {-1, 1}) { for (int k = 1; k <= 3; ++k) y.put(5, s * 5, k, BoneWhite); y.put(6, s * 5, 1, BoneWhite); y.put(7, s * 5, 1, BoneShade); y.put(6, s * 6, 1, BoneShade); }
    // The skull: the cranium and the snout over the fallen jaw, eye sockets with an ember still in them, horns.
    for (int k = 1; k <= 7; ++k) y.put(7, 0, k, BoneShade);
    y.box(7, -3, 4, 11, 3, 9, BoneWhite);
    y.box(12, -2, 4, 14, 2, 7, BoneWhite);
    y.box(8, -2, 9, 10, 2, 10, BoneShade);
    for (int s : {-3, 3}) { y.put(10, s, 7, Night); y.put(10, s, 8, Night); y.put(9, s, 8, Night); y.put(9, s, 7, RuneDeep, Glow); }
    for (int s : {-1, 1}) { y.put(14, s, 6, Night); }
    for (int s : {-1, 1}) { y.put(7, s * 2, 10, BoneWhite); y.put(6, s * 2, 11, BoneWhite); y.put(5, s * 3, 12, BoneWhite); y.put(4, s * 3, 13, BoneShade); y.put(3, s * 3, 13, BoneWhite); y.put(2, s * 3, 14, BoneShade); }
    for (int a = 8; a <= 14; ++a) for (int s : {-2, 2}) if (a & 1) y.put(a, s, 3, BoneWhite);
    for (int b = -1; b <= 1; b += 2) y.put(14, b, 3, BoneWhite);
    y.box(8, -2, 1, 14, 2, 1, BoneShade);
    for (int a = 8; a <= 14; ++a) for (int s : {-2, 2}) if (!(a & 1)) y.put(a, s, 2, BoneWhite);
    for (int s : {-2, 2}) { y.put(8, s, 2, BoneShade); y.put(8, s, 3, BoneShade); }
    y.lantern(9, 0, 6, .1f);
    y.put(0, 7, 1, Stone); y.put(0, 7, 2, StoneDark); y.put(0, 7, 3, RuneDeep);
    y.flowers(-4, 7, 1); y.flowers(4, -7, 1); y.flowers(11, 6, 1); y.flowers(-11, -6, 1);
}
// A ruined keep in the Warrens: the broken drum of an old tower, its yard a gang's camp by day and by
// night. Their chief is the hardest of them, and their takings are in the chest behind the fire.
void ruinedKeep(const Yard &y) {
    const int level = cityLevel(y.c);
    y.turf(-6, -6, 6, 6, 16);
    const double phase = double(y.s.seed % 628u) * .01;
    for (int a = -5; a <= 5; ++a) for (int b = -5; b <= 5; ++b) {
        if (!inRound(a, b, 5)) continue;
        const unsigned h = y.c.hash(a, b, 0x6b);
        y.put(a, b, 0, h % 4u == 0 ? Earth : (h & 1u) ? FlagDark : StoneDark, h % 4u == 0 ? BlockGround : BlockRoad);
        const bool rim = !inRound(a + 1, b, 5) || !inRound(a - 1, b, 5) || !inRound(a, b + 1, 5) || !inRound(a, b - 1, 5);
        if (!rim || (b >= 4 && magnitude(a) <= 1)) continue;                       // the breach at the front
        const int top = 3 + int((std::sin(std::atan2(double(b), double(a)) * 2. + phase) + 1.) * 4.5) + int(h % 2u);
        for (int k = 1; k <= top; ++k) y.put(a, b, k, y.c.hash(a + k, b - k, 0x6c) % 6u == 0 ? MossGreen : k % 4 == 0 ? StoneDark : Stone);
    }
    y.put(3, 2, 1, Stone); y.put(-3, -1, 1, StoneDark); y.put(-2, -3, 1, Stone); y.put(-2, -3, 2, Stone);
    y.put(0, 0, 1, FireDeep); y.put(1, 0, 1, Iron); y.put(-1, 0, 1, Iron); y.put(0, 1, 1, Iron); y.put(0, -1, 1, Iron);
    y.lantern(0, 0, 2, .12f);
    for (int k = 1; k <= 8; ++k) y.put(3, -3, k, DarkWood);
    y.put(2, -3, 8, Cloth); y.put(1, -3, 8, Cloth); y.put(2, -3, 7, Cloth);
    y.object(StaticObjectCrate, -3, 2, 1, 1.5f, 1.5f, 1.5f); y.object(StaticObjectBarrel, 2, -2, 1, 1.3f, 1.3f, 1.6f);
    spawn(y.c, Thug, RaceHumanMale, y.x(-2, 1), y.y(-2, 1), y.g + 1, level + 1, HostilityEnemy, "Warren Bruiser");
    spawn(y.c, Cutpurse, RaceBandit, y.x(2, 1), y.y(2, 1), y.g + 1, level + 1, HostilityEnemy, "Warren Knife");
    spawn(y.c, Cutpurse, RaceBandit, y.x(1, 3), y.y(1, 3), y.g + 1, level + 1, HostilityEnemy, "Warren Knife");
    if (Spawn *boss = spawn(y.c, Thug, RaceOrcMale, y.x(0, -2), y.y(0, -2), y.g + 1, level + 3, HostilityEnemy, "Gang Chief")) {
        boss->multipliers.hp = 3.f; boss->multipliers.damage = 1.4f; boss->rarity = 1;
    }
    chest(y.c, y.x(0, -4), y.y(0, -4), y.g + 1, level + 2, ItemRarityBlue, true);
}
// The Undercity (the player: "more dangerous parts of town and underground systems and such"): under the
// Warrens, thirty blocks down, the halls the first city was built over. A squat stone gatehouse stands
// over a square well; its stair winds down round a pier into the great hall, and passages lead off to
// the smugglers' vault, the drowned crypt and the court of whoever rules down there.
void undercity(const Yard &y) {
    constexpr int D = 30;
    const int level = cityLevel(y.c);
    const Rgb wall(122, 114, 118), wallDark(96, 90, 98), floorA(108, 102, 104), floorB(90, 84, 90);
    const Rgb old(172, 164, 146), oldDark(144, 136, 120), roof(128, 112, 98), roofDark(104, 90, 80);
    auto &stat = wollay::works::underStat();
    stat.calls.fetch_add(1); stat.g.store(y.g); if (y.owns(0, 10)) stat.top.store(y.top(0, 10));
    // The gatehouse: four heavy piers of old pale stone under a low roof, moss on its eaves.
    y.seat(-7, -7, 7, 7, 15, Flag, BlockRoad);
    for (int a = -7; a <= 7; ++a) for (int b = -7; b <= 7; ++b) y.put(a, b, 0, ((a + b) & 1) ? FlagDark : Flag, BlockRoad);
    for (int sa : {-1, 1}) for (int sb : {-1, 1}) for (int da = 6; da <= 7; ++da) for (int db = 6; db <= 7; ++db)
        for (int k = 1; k <= 6; ++k) y.put(sa * da, sb * db, k, k == 1 || k == 6 ? oldDark : old);
    for (int i = -7; i <= 7; ++i) for (int s : {-7, 7}) { y.put(i, s, 7, oldDark); y.put(s, i, 7, oldDark); }
    y.box(-8, -8, 8, 8, 8, 8, old);
    for (int i = -8; i <= 8; ++i) for (int s : {-8, 8}) {
        if (y.c.hash(i, s, 0x71) % 3u == 0) y.put(i, s, 8, MossGreen);
        if (y.c.hash(s, i, 0x72) % 3u == 0) y.put(s, i, 8, MossGreen);
    }
    pyramid(y, -7, -7, 7, 7, 9, roofDark, roof);
    y.put(0, 7, 6, RuneGlow); y.put(0, 8, 8, Gold);
    for (int s : {-3, 3}) { y.put(s, 8, 1, StoneDark); y.put(s, 8, 2, FireDeep); y.lantern(s, 8, 3, .1f); }
    y.person(RaceHumanMale, -4, 8, 1, "Gate Warden", true);
    if (y.g - D < 4) return;                                   // no depth to build in: the well is sealed
    // Rooms: floor at -D, `h` blocks of air over it. Shells first, then every room is cut out, so rooms
    // that touch are open to each other.
    struct Room { int a0, b0, a1, b1, h; };
    static const Room rooms[] = {
        {-14, -14, 14, 14, 7},                                  // the great hall
        {15, -1, 30, 1, 4}, {31, -6, 42, 6, 5},                 // the smugglers' vault
        {-30, -1, -15, 1, 4}, {-42, -6, -31, 6, 5},             // the drowned crypt
        {-1, -30, 1, -15, 4}, {-8, -44, 8, -31, 6}};            // the court
    auto deep = [&](int a, int b) { return y.owns(a, b) && y.top(a, b) > y.g - D + 12; };
    for (const auto &r : rooms)
        for (int a = r.a0 - 1; a <= r.a1 + 1; ++a) for (int b = r.b0 - 1; b <= r.b1 + 1; ++b) {
            if (!deep(a, b)) continue;
            for (int k = 0; k <= r.h + 1; ++k) y.put(a, b, k - D, k == 0 ? floorB : (k % 4 == 0 ? wallDark : wall));
        }
    for (const auto &r : rooms)
        for (int a = r.a0; a <= r.a1; ++a) for (int b = r.b0; b <= r.b1; ++b) {
            if (!deep(a, b)) { stat.skipped.fetch_add(1); continue; }
            stat.carved.fetch_add(1);
            y.put(a, b, -D, ((a + b) & 1) ? floorA : floorB);
            for (int k = 1; k <= r.h; ++k) y.air(a, b, k - D);
        }
    auto brazier = [&](int a, int b) { y.put(a, b, 1 - D, wallDark); y.put(a, b, 2 - D, FireGlow, Glow); y.lantern(a, b, 3 - D, .13f); };
    // Crystals grown through the vaults light every room from above.
    for (const auto &r : rooms) {
        const int stepA = r.a1 - r.a0 >= 12 ? 7 : 5, stepB = r.b1 - r.b0 >= 12 ? 7 : 5;
        for (int a = r.a0 + (r.a1 - r.a0 >= 4 ? 2 : 1); a <= r.a1 - 1; a += stepA) for (int b = r.b0 + (r.b1 - r.b0 >= 4 ? 2 : 1); b <= r.b1 - 1; b += stepB) {
            if (!deep(a, b) || (magnitude(a) <= 6 && magnitude(b) <= 6)) continue;
            y.put(a, b, r.h + 1 - D, RuneDeep, Glow); y.put(a, b, r.h - D, RuneGlow, Glow);
        }
    }
    auto foe = [&](int kind, int race, int a, int b, int lv, const char *name) { return spawn(y.c, kind, race, y.x(a, b), y.y(a, b), y.g - D + 1, lv, HostilityEnemy, name); };
    // The great hall: eight pillars with a rune stone at eye height, and fires along the walls.
    for (int a : {-10, 0, 10}) for (int b : {-10, 0, 10}) {
        if (!a && !b) continue;
        if (deep(a, b)) for (int k = 1; k <= 7; ++k) y.put(a, b, k - D, k == 3 ? RuneGlow : wallDark, k == 3 ? Glow : BlockBuilding);
    }
    for (int s : {-1, 1}) { brazier(s * 13, 6); brazier(s * 13, -6); brazier(6, s * 13); brazier(-6, s * 13); }
    foe(Cutpurse, RaceBandit, -9, 5, level + 2, "Undercity Cutthroat"); foe(Cutpurse, RaceBandit, 9, -5, level + 2, "Undercity Cutthroat");
    foe(Thug, RaceHumanMale, 8, 11, level + 2, "Undercity Brute"); foe(Thug, RaceOrcMale, -11, -8, level + 2, "Undercity Brute");
    for (int k = 0; k < 4; ++k) foe(Rat, RaceMole, (k & 1 ? 1 : -1) * (5 + k), (k & 2 ? 1 : -1) * 12, level + 1, "Deep Rat");
    // The smugglers' vault.
    for (int a = 18; a <= 28; a += 5) y.lantern(a, 0, 4 - D, .08f);
    for (int k = 0; k < 6; ++k) y.object(k & 1 ? StaticObjectCrate : StaticObjectBarrel, 33 + k * 2 - (k / 3) * 5, k < 3 ? -5 : 5, 1 - D, 1.6f, 1.6f, 1.6f);
    brazier(41, -5); brazier(41, 5);
    foe(Smuggler, RaceBandit, 35, -2, level + 3, "Undercity Smuggler"); foe(Smuggler, RaceBandit, 38, 2, level + 3, "Undercity Smuggler");
    foe(Smuggler, RaceBandit, 40, 0, level + 3, "Smuggler Captain");
    chest(y.c, y.x(41, 0), y.y(41, 0), y.g - D + 1, level + 3, ItemRarityBlue, true);
    // The drowned crypt: a block of water over its floor, stone coffers, and the wardens who never left.
    for (int a = -28; a <= -18; a += 5) y.lantern(a, 0, 4 - D, .08f);
    for (int a = -42; a <= -31; ++a) for (int b = -6; b <= 6; ++b) {
        if (!deep(a, b)) continue;
        if ((a == -39 || a == -35) && (b == -3 || b == 3)) { y.put(a, b, 1 - D, PaleShade); y.put(a, b, 2 - D, PaleStone); }
        else y.put(a, b, 1 - D, Water, BlockWater);
    }
    y.lantern(-37, 0, 5 - D, .1f);
    foe(Wight, RaceSkeleton, -34, -2, level + 4, "Drowned Warden"); foe(Wight, RaceSkeleton, -38, 2, level + 4, "Drowned Warden");
    foe(Wight, RaceUndeadMale, -41, 0, level + 4, "Drowned Warden");
    chest(y.c, y.x(-39, -3), y.y(-39, -3), y.g - D + 3, level + 4, ItemRarityBlue + 1, true);
    // The court: a dais, a stone seat and the one who sits in it.
    for (int b = -28; b <= -18; b += 5) y.lantern(0, b, 4 - D, .08f);
    for (int a = -4; a <= 4; ++a) for (int b = -44; b <= -41; ++b) if (deep(a, b)) y.put(a, b, 1 - D, wallDark);
    for (int k = 2; k <= 5; ++k) if (deep(0, -44)) { y.put(0, -44, k - D, k == 5 ? Gold : wall); if (k <= 3) { y.put(-1, -44, k - D, wall); y.put(1, -44, k - D, wall); } }
    brazier(-7, -32); brazier(7, -32); brazier(-7, -43); brazier(7, -43);
    for (int s : {-1, 1}) for (int b : {-40, -36}) if (deep(s * 6, b)) for (int k = 1; k <= 6; ++k) y.put(s * 6, b, k - D, k == 3 ? RuneGlow : wallDark, k == 3 ? Glow : BlockBuilding);
    if (Spawn *king = spawn(y.c, Thug, RaceOrcMale, y.x(0, -42), y.y(0, -42), y.g - D + 2, level + 6, HostilityEnemy, "The King Below")) {
        king->multipliers.hp = 7.f; king->multipliers.damage = 1.8f; king->rarity = 2;
    }
    foe(Smuggler, RaceBandit, -3, -38, level + 4, "King's Blade"); foe(Smuggler, RaceBandit, 3, -38, level + 4, "King's Blade");
    chest(y.c, y.x(-3, -43), y.y(-3, -43), y.g - D + 2, level + 6, 3, true);
    chest(y.c, y.x(3, -43), y.y(3, -43), y.g - D + 2, level + 5, ItemRarityBlue + 1, true);
    // The well and its stair: one turn round the pier, a block a step, thirty-two steps to the turn.
    for (int a = -6; a <= 6; ++a) for (int b = -6; b <= 6; ++b) {
        if (!y.owns(a, b)) continue;
        const int m = (std::max)(magnitude(a), magnitude(b));
        if (m == 6) {
            for (int k = 9 - D; k <= 0; ++k) y.put(a, b, k, k % 4 == 0 ? wallDark : wall);
            if (!(b == 6 && a >= 0 && a <= 2)) { y.put(a, b, 1, Stone); if (((a + b) & 1) == 0) y.put(a, b, 2, StoneDark); }
            continue;
        }
        if (m <= 2) {
            for (int k = -D; k <= 6; ++k) y.put(a, b, k, k == 3 || k == 4 - D ? RuneDeep : k % 4 == 0 ? wallDark : wall);
            continue;
        }
        const int pa = std::clamp(int(std::lround(a * 4. / m)), -4, 4), pb = std::clamp(int(std::lround(b * 4. / m)), -4, 4);
        const int s = pb == 4 && pa >= 0 ? pa : pa == 4 ? 8 - pb : pb == -4 ? 16 - pa : pa == -4 ? 24 + pb : 32 + pa;
        if (s == 31) {                                             // a pier beside the first step, so that nobody walks off it
            for (int k = -D; k <= 2; ++k) y.put(a, b, k, k % 4 == 0 ? wallDark : wall);
            continue;
        }
        const int tread = -(std::min)(s, D);
        for (int k = 1 - D; k < tread; ++k) y.put(a, b, k, wall);
        y.put(a, b, tread, s % 4 == 0 ? wallDark : StoneDark);
        for (int k = tread + 1; k <= 6; ++k) y.air(a, b, k);
    }
    for (int s : {-5, 5}) { y.lantern(s, s, -10, .09f); y.lantern(-s, s, -20, .09f); }
}
void monument(const Yard &y) {
    y.seat(-3, -3, 3, 3, 14, Flag, BlockRoad);
    for (int a = -3; a <= 3; ++a) for (int b = -3; b <= 3; ++b) y.put(a, b, 0, ((a + b) & 1) ? Flag : FlagDark, BlockRoad);
    switch ((y.s.seed >> 6) % 3u) {
    case 0:   // a column and its gilded orb
        y.box(-1, -1, 1, 1, 1, 1, Stone); y.box(-1, -1, 2, 1, 1, 2, StoneDark);
        for (int k = 3; k <= 8; ++k) y.put(0, 0, k, White);
        y.box(-1, -1, 9, 1, 1, 9, Stone); y.put(0, 0, 10, Gold); y.put(0, 0, 11, Gold);
        break;
    case 1:   // an obelisk
        y.box(-1, -1, 1, 1, 1, 2, StoneDark);
        for (int k = 3; k <= 9; ++k) y.put(0, 0, k, k % 3 == 0 ? Stone : White);
        y.put(0, 0, 10, Gold);
        break;
    default:  // the founder's sword, set in its stone
        y.box(-1, -1, 1, 1, 1, 1, StoneDark); y.box(-1, 0, 2, 0, 1, 2, Stone);
        for (int k = 3; k <= 5; ++k) y.put(0, 0, k, Steel);
        for (int a = -1; a <= 1; ++a) y.put(a, 0, 6, Gold);
        y.put(0, 0, 7, DarkWood); y.put(0, 0, 8, Gold);
        break;
    }
    for (int sa : {-3, 3}) for (int sb : {-3, 3}) { y.put(sa, sb, 1, StoneDark); y.put(sa, sb, 2, Iron); y.lantern(sa, sb, 3, .08f); }
    y.object(StaticObjectBench, 0, -3, 1, 3.f, 1.f, 1.f, 0, 1);
    y.flowers(-2, 3, 1); y.flowers(2, 3, 1);
}
void bathhouse(const Yard &y) {
    const Rgb mosaic(72, 140, 168), mosaicDark(54, 112, 150);
    y.turf(-6, -7, 6, 6, 12);
    for (int a = -5; a <= 5; ++a) for (int b = -6; b <= 5; ++b) y.put(a, b, 0, ((a + b) & 1) ? Flag : FlagDark);
    y.walls(-5, -6, 5, 5, 1, 5, Plaster, Stone);
    y.clear(-4, -5, 1, 4, 4, 5);
    for (int a = -5; a <= 5; ++a) for (int b = -6; b <= 5; ++b) {
        const bool edge = magnitude(a) == 5 || b == -6 || b == 5;
        const bool light = magnitude(a) <= 1 && b >= -3 && b <= 0;     // open to the sky over the pool
        if (!light) y.put(a, b, 6, edge ? Stone : StoneDark);
        if (edge && ((a + b) & 1)) y.put(a, b, 7, Stone);
    }
    for (int a = -1; a <= 1; ++a) for (int k = 1; k <= 3; ++k) y.air(a, 5, k);
    for (int b : {-4, -1, 2}) for (int side : {-5, 5}) for (int k = 3; k <= 4; ++k) y.put(side, b, k, Glass);
    // The pool, two deep, tiled blue, a column at each corner.
    for (int a = -2; a <= 2; ++a) for (int b = -3; b <= 1; ++b) {
        y.put(a, b, -2, ((a + b) & 1) ? mosaic : mosaicDark);
        y.put(a, b, -1, Water, BlockWater); y.put(a, b, 0, Water, BlockWater);
    }
    for (int sa : {-3, 3}) for (int sb : {-4, 2}) for (int k = 1; k <= 5; ++k) y.put(sa, sb, k, White);
    y.object(StaticObjectBench, -4, 3, 1, 3.f, 1.f, 1.f, 1, 0);
    y.object(StaticObjectBench, 4, 3, 1, 3.f, 1.f, 1.f, -1, 0);
    y.object(StaticObjectBeachTowel, 3, 3, 1, 2.f, 1.f, .2f);
    y.object(StaticObjectVase1 + int(y.s.seed % 9u), -3, 4, 1, 1.f, 1.f, 1.4f);
    y.lantern(-4, -2, 4, .1f); y.lantern(4, -2, 4, .1f);
    y.put(-2, 6, 4, Stone);
    y.lantern(-2, 6, 3, .09f);
    y.person(RaceTidekinFemale, 2, 3, 1, "Bath Keeper");
}
void greenhouse(const Yard &y, bool keeper) {
    y.seat(-3, -5, 3, 5, 10, Flag, BlockRoad);
    for (int a = -3; a <= 3; ++a) for (int b = -5; b <= 5; ++b) {
        const bool edge = magnitude(a) == 3 || magnitude(b) == 5;
        y.put(a, b, 0, edge ? StoneDark : a == 0 ? Flag : Rgb(84, 64, 44), edge || a == 0 ? BlockBuilding : BlockGround);
        if (!edge) { for (int k = 1; k <= 7; ++k) y.air(a, b, k); continue; }
        y.put(a, b, 1, Stone);
        const bool frame = (magnitude(a) == 3 && magnitude(b) == 5) || ((magnitude(a) == 3 ? b : a) & 1);
        for (int k = 2; k <= 4; ++k) y.put(a, b, k, frame ? White : Glass);
    }
    gable(y, -3, -5, 3, 5, 5, Glass, White, Glass, true);
    for (int k = 1; k <= 3; ++k) y.air(0, 5, k);
    static const int beds[] = {PlantTulipsColorful, PlantSunflower, PlantFlowers, PlantCornflower, PlantEchinacea2, PlantFlowers2};
    for (int b = -4; b <= 4; ++b) for (int side : {-2, -1, 1, 2})
        if ((b + side + 8) % 2 == 0) y.plant(beds[y.c.hash(side, b, 0x67) % 6u], side, b, 1, .09f);
    y.lantern(0, -4, 4, .1f);
    if (keeper) y.person(RaceBarkinFemale, 1, 6, 1, "Gardener");
}
void observatory(const Yard &y) {
    y.turf(-4, -4, 4, 4, 18);
    plate(y, 0, 0, 3, 0, FlagDark);
    drum(y, 0, 0, 3, 1, 9, Stone);
    for (int k = 1; k <= 3; ++k) y.air(0, 3, k);
    for (int k : {5, 7}) { y.put(-3, 0, k, Night); y.put(3, 0, k, Night); y.put(0, -3, k, Night); }
    plate(y, 0, 0, 3, 10, White); plate(y, 0, 0, 3, 11, White); plate(y, 0, 0, 2, 12, White); plate(y, 0, 0, 1, 13, White);
    for (int a = -2; a <= 2; ++a) for (int b = -2; b <= 2; ++b) if (inRound(a, b, 2)) { y.air(a, b, 10); y.air(a, b, 11); }
    // The slit and the brass glass looking out of it.
    y.put(0, 3, 11, Night); y.put(0, 2, 12, Night); y.put(0, 1, 13, Night);
    y.put(0, 3, 12, Iron); y.put(0, 4, 13, Iron); y.put(0, 5, 14, Gold);
    y.object(StaticObjectDesktop, 0, -1, 1, 3.f, 1.5f, 1.2f, 0, 1);
    y.object(StaticObjectShelf1, -2, 0, 1, 3.f, .8f, 2.4f, 1, 0);
    y.lantern(0, 0, 8, .12f);
    y.person(RacePlumekinMale, 1, 0, 1, "Stargazer", true);
}
void cemetery(const Yard &y) {
    y.turf(-8, -7, 8, 7, 8);
    for (int a = -7; a <= 7; ++a) for (int b = -6; b <= 6; ++b) {
        const bool rim = magnitude(a) == 7 || magnitude(b) == 6;
        const bool path = a == 0 || b == 0;
        if (rim) {
            if (b == 6 && a == 0) continue;                                   // the gate
            y.put(a, b, 1, Stone);
            if ((b == 6 && magnitude(a) == 1) || (magnitude(a) == 7 && magnitude(b) == 6)) { y.put(a, b, 2, StoneDark); y.put(a, b, 3, StoneDark); }
            else if ((a + b + 64) % 4 == 0) y.put(a, b, 2, Iron);
        } else if (path) y.put(a, b, 0, ((a + b) & 1) ? Gravel : Rgb(148, 142, 130), BlockRoad);
    }
    // Rows of headstones, each over its mound, some with flowers.
    for (int a : {-5, -3, 3, 5}) for (int b : {-4, -2, 2, 4}) {
        const unsigned h = y.c.hash(a, b, 0x72);
        if (h % 7u == 0) continue;
        y.put(a, b, 1, (h & 1u) ? White : Stone);
        if (h & 2u) y.put(a, b, 2, (h & 1u) ? White : Stone);
        y.put(a, b + 1, 0, Earth, BlockGround);
        if ((h >> 5) % 3u == 0) y.flowers(a, b + 1, 1);
    }
    // The vault at the back.
    y.box(-1, -5, 1, 1, -3, 3, Stone); y.box(-2, -5, 4, 2, -2, 4, StoneDark); y.put(0, -3, 1, Night); y.put(0, -3, 2, Night);
    y.lantern(-1, 6, 4, .09f); y.lantern(1, 6, 4, .09f);
    Spawn *p = y.person((y.s.seed >> 7) & 1u ? RaceHumanMale : RaceDwarfMale, 2, 3, 1, "Gravedigger");
    if (p) { p->activeFrom = 7 * 60 * 60000; p->activeUntil = 20 * 60 * 60000; }
}

void work(const Ctx &c, const Site &s, int tier) {
    using namespace wollay::works;
    const Yard y(c, s);
    switch (s.kind) {
    case Farm: stockFarm(y, tier); break;
    case Windmill: windmill(y); break;
    case Well: well(y); break;
    case Waystone: waystone(y); break;
    case Schoolhouse: schoolhouse(y); break;
    case HayBarn: hayBarn(y); break;
    case Granary: granary(y); break;
    case Apiary: apiary(y); break;
    case Dovecote: dovecote(y); break;
    case Watchtower: watchtower(y, tier >= 2); break;
    case LumberYard: lumberYard(y); break;
    case Pond: pond(y); break;
    case BeaconTower: beaconTower(y); break;
    case StoneCircle: stoneCircle(y); break;
    case Monument: monument(y); break;
    case Bathhouse: bathhouse(y); break;
    case Greenhouse: greenhouse(y, true); break;
    case Observatory: observatory(y); break;
    case Cemetery: cemetery(y); break;
    case MageSpire: mageSpire(y); break;
    case Colossus: colossus(y); break;
    case SkyIsle: skyIsle(y); break;
    case Rotunda: rotunda(y); break;
    case DragonBones: dragonBones(y); break;
    case RuinedKeep: ruinedKeep(y); break;
    case UndercityGate: undercity(y); break;
    default: break;
    }
}

// A grand city's plain squares and gardens take a centrepiece of their own by a fresh draw, so two
// plazas of one city differ: a beacon tower, a monument or a ring of standing stones in place of the fountain
// (patch 711: no clock tower and no bandstand); a pond or a glasshouse in a public garden. The piece itself
// (its place and kind) is unchanged.
int plazaCentre(const Ctx &c, const Piece &q) {
    if (q.r < 7) return 0;
    return int(c.hash(q.u, q.v, 0x5a) % 4u);   // 0 the fountain, 1 a beacon tower, 2 a monument, 3 standing stones
}
int gardenCentre(const Ctx &c, const Piece &q) {
    if (q.r < 9) return 0;
    return int(c.hash(q.u, q.v, 0x5c) % 3u);   // 0 the paths alone, 1 a pond, 2 a glasshouse
}
void centrepiece(const Ctx &c, const Piece &q, int kind) {
    Site s;
    s.kind = kind; s.u = q.u; s.v = q.v; s.dirU = 0; s.dirV = 1; s.seed = c.hash(q.u, q.v, 0x5b);
    wollay::works::footprint(kind, 4, s.across, s.deep);
    const Yard y(c, s);
    using namespace wollay::works;
    switch (kind) {
    case BeaconTower: beaconTower(y); break;
    case Monument: monument(y); break;
    case StoneCircle: stoneCircle(y); break;
    case Greenhouse: greenhouse(y, false); break;
    case Pond: y.turf(-5, -4, 5, 4, 4); pondWater(y, 5, 4); break;
    default: break;
    }
}

// Patch 725 (the player, 2026-12-09: "The stable is just completely empty for some reason. No anything"): two
// horses stand in the loose boxes of the ward stable and of the town's trading stable (TradeShells.h
// stallVoxel), each kept to its own box by the pen rule (PenBehavior.h, no house: it never leaves).
void stableHorses(const Ctx &c) {
    using namespace wollay;
    // Patch 735: the trading stable's +x side is its carriage bay (TradeShells.h carriageBay), so both its
    // horses stand on the -x side: the front and back boxes of a long stable, the one box of a short one.
    auto stock = [&](const WardHouse &h, int estimate, bool bay) {
        const int w = h.halfU, d = h.halfV;
        if (!shells::stalled(w, d)) return;
        auto wx = [&](int a, int b) { return wardX(c.t, houseSpot(h, {h.u + a, h.v + h.front * b})); };
        auto wy = [&](int a, int b) { return wardY(c.t, houseSpot(h, {h.u + a, h.v + h.front * b})); };
        const int boxes = shells::stallBoxes(d);
        const unsigned salt = c.hash(h.u, h.v, 0x73);
        for (int n = 0; n < 2; ++n) {
            // One horse a side: in the front box on one side (it looks out over the half door) and the
            // back box on the other.
            if (bay && boxes == 1 && n == 1) continue;
            const int side = bay ? -1 : ((n ^ int(salt & 1u)) & 1) ? -1 : 1, box = boxes == 2 ? 1 - n : 0;
            int b0 = 0, b1 = 0;
            shells::stallRows(d, box, b0, b1);
            const int a0 = side * 4, a1 = side * (std::max)(4, w - 2), a = side * 4, b = (b0 + b1) / 2;
            const int x = wx(a, b), y = wy(a, b);
            if (!c.owns(x, y)) continue;
            Field *f = c.w.getField(x, y, &c.z);
            if (!f || f->m_size <= 0) continue;
            // The box's floor: standing room under a roof, nearest the level the house was laid at.
            int floor = INT_MIN;
            for (int zz = estimate + 6; zz >= estimate - 6; --zz) {
                if (!c.w.getBlock(x, y, zz, &c.z).isSolid()) continue;
                bool room = true, roofed = false;
                for (int k = 1; k <= 3 && room; ++k) room = !c.w.getBlock(x, y, zz + k, &c.z).isSolid();
                for (int k = 4; k <= 24 && room && !roofed; ++k) roofed = c.w.getBlock(x, y, zz + k, &c.z).isSolid();
                if (room && roofed && (floor == INT_MIN || std::abs(zz - estimate) < std::abs(floor - estimate))) floor = zz;
            }
            if (floor == INT_MIN) continue;
            PenBehavior::Pen pen;
            pen.x0 = (std::min)((std::min)(wx(a0, b0), wx(a1, b1)), (std::min)(wx(a0, b1), wx(a1, b0)));
            pen.x1 = (std::max)((std::max)(wx(a0, b0), wx(a1, b1)), (std::max)(wx(a0, b1), wx(a1, b0)));
            pen.y0 = (std::min)((std::min)(wy(a0, b0), wy(a1, b1)), (std::min)(wy(a0, b1), wy(a1, b0)));
            pen.y1 = (std::max)((std::max)(wy(a0, b0), wy(a1, b1)), (std::max)(wy(a0, b1), wy(a1, b0)));
            pen.z = floor + 1;
            pen.door = pen.bed = {Fixed(x) + Fixed(.5f), Fixed(y) + Fixed(.5f), Fixed(floor + 1)};
            Spawn *p = spawn(c, Livestock, RaceHorse, x, y, floor + 1, 1, HostilityPet, nullptr);
            if (!p) continue;
            SequentialBehavior *own = new SequentialBehavior();
            own->m_behaviors.push_back(new CombatBehavior(20.0f));
            own->m_behaviors.push_back(new PenBehavior(pen));
            p->m_behavior = own;
            int low = 1, high = 1;
            raceLevelRange(RaceHorse, low, high);
            p->level = low + int(c.hash(a, b, RaceHorse) % unsigned((std::max)(1, high - low + 1)));
        }
    };
    const int street = townPublicFloor(c.t, c.base);
    for (const auto &h : wardBuildings(c.t))
        if (h.kind == WardBuilding::Stable && wardStands(c.t, h) && wardReserved(c.t, {h.u, h.v}))
            stock(h, wardFloor(c.t, c.base, {h.u, h.v}), false);
    for (const auto &lot : organic::lots(c.t).lots)
        if (lot.house.kind == WardBuilding::Stable && homeTradeLot(c.t, lot.house.u, lot.house.v))
            stock(lot.house, street + terraceAt(c.t, lot.street.u, lot.street.v), true);
}

// This zone's part of every work of the town.
void buildWorks(const Ctx &c) {
    const auto &plan = wollay::works::plan(c.t);
    const int tier = wollay::organic::tierIndex(c.t);
    for (const auto &s : plan.sites) {
        // (The Undercity's halls run sixty blocks from its gate.)
        const int x = c.wx(s.u, s.v), y = c.wy(s.u, s.v), reach = s.kind == wollay::works::UndercityGate ? 64 : (std::max)(s.across, s.deep) + 14;
        if (x + reach < c.bx || y + reach < c.by || x - reach >= c.bx + 256 || y - reach >= c.by + 256) continue;
        work(c, s, tier);
    }
}
} // namespace
