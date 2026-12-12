// Revision 7 open country (the player, 2026-12-12: "a lot of random blocks still just floating everywhere"):
// nothing generated on the surface hangs in the air by itself. Included by WorldGeneration.cpp inside
// namespace cube, after GroundSeat.inl (whose seatPlant it uses).
//
// A block is held when a chain of solid blocks, each touching the next at a face or along an edge (what
// the eye reads as joined; a palm frond climbs on edges), leads down to the bottom of a column. The zone's outer ring counts as
// held: what lies past it belongs to the next zone. Water holds nothing.
//  - joinTrees, right after the zone's trees are grown: a stock tree's branch crown that the grower set
//    apart from its branch (crowns kept inside the zone, branches too thin to draw, lifted crowns) gets
//    a bough from the crown to the trunk; bits of foliage of fewer than a dozen blocks are taken away.
//  - sweep, after the last generator and before saved edits: crumbs of turf, earth, rock, sand, snow and
//    stray foliage left in the air by any pass (relief noise, cliff rims, site levelling, cut trees) are
//    taken away. Building work is left alone (bridges hung on props, a builder's timber), and so is
//    anything inside a building or cave and any stone or earth in a zone of sky isles, ruins or landmarks.
//  - settle, straight after the column pass: cave roofs and rims cut free of every neighbour go.
// All three read only freshly generated blocks and draw no rand(), so host and guests agree.
//  - Take, around each tree the zone grows: a crown that runs past the zone's edge would stand sliced
//    flat along the zone line, since the next zone never grows the rest of it, so the tree is taken back
//    and grown again a few blocks further in (the tree loop's own draws, the same on every machine).

namespace loose_ground {

constexpr int Revision = 7;

struct Run { short z0, z1; int col; };

// The solid runs of a zone's columns, which are held, and the floating ones joined into clumps.
struct Survey {
    std::vector<Run> runs;
    std::vector<int> start;        // first run of column c (256*256+1 entries)
    std::vector<char> held;
    std::vector<int> clump;        // floating runs: clump index, else -1
    std::vector<std::vector<int>> clumps; // the runs of each floating clump

    template<class Each> void neighbours(int r, Each each) const
    {
        const Run &a = runs[r];
        const int lx = a.col % 256, ly = a.col / 256;
        for (int dy = -1; dy <= 1; ++dy)
            for (int dx = -1; dx <= 1; ++dx) {
                const int nx = lx + dx, ny = ly + dy;
                if ((!dx && !dy) || nx < 0 || ny < 0 || nx > 255 || ny > 255) continue;
                const int n = nx + ny * 256;
                // Beside: a face, or an edge one block up or down. Corner to corner: an edge, level only.
                const int reach = dx && dy ? 0 : 1;
                for (int b = start[n]; b < start[n + 1]; ++b)
                    if (runs[b].z0 <= a.z1 + reach && a.z0 <= runs[b].z1 + reach) each(b);
            }
    }

    void build(const Zone &zone)
    {
        runs.clear();
        start.assign(256 * 256 + 1, 0);
        for (int c = 0; c < 256 * 256; ++c) {
            start[c] = int(runs.size());
            const Field &f = zone.m_fields[c];
            if (!f.m_blocks || f.m_size < 1) continue;
            int z0 = -1;
            for (int i = 0; i <= f.m_size; ++i) {
                const bool solid = i < f.m_size && f.m_blocks[i].isSolid();
                if (solid && z0 < 0) z0 = i;
                if (!solid && z0 >= 0) { runs.push_back({short(f.m_baseZ + z0), short(f.m_baseZ + i - 1), c}); z0 = -1; }
            }
        }
        start[256 * 256] = int(runs.size());
        held.assign(runs.size(), 0);
        std::vector<int> queue;
        for (int c = 0; c < 256 * 256; ++c) {
            const int lx = c % 256, ly = c / 256;
            const bool edge = lx == 0 || ly == 0 || lx == 255 || ly == 255;
            for (int r = start[c]; r < start[c + 1]; ++r)
                if (edge || runs[r].z0 <= zone.m_fields[c].m_baseZ) { held[r] = 1; queue.push_back(r); }
        }
        for (size_t q = 0; q < queue.size(); ++q)
            neighbours(queue[q], [&](int b) { if (!held[b]) { held[b] = 1; queue.push_back(b); } });
        clump.assign(runs.size(), -1);
        clumps.clear();
        for (int r = 0; r < int(runs.size()); ++r) {
            if (held[r] || clump[r] >= 0) continue;
            const int id = int(clumps.size());
            clumps.emplace_back();
            auto &list = clumps.back();
            clump[r] = id;
            list.push_back(r);
            for (size_t q = 0; q < list.size(); ++q)
                neighbours(list[q], [&](int b) { if (!held[b] && clump[b] < 0) { clump[b] = id; list.push_back(b); } });
        }
    }
};

inline bool woody(int t) { return t == BlockTree || t == BlockLeaves; }
// Turf, earth, rock, sand and snow: what the country itself is made of.
inline bool natural(int t)
{
    return t == BlockGrass || t == BlockGround || t == BlockSand || t == BlockSnow || t == BlockRock || t == BlockWet;
}

struct Tree { int x, y, z, height; };

// What a floating clump is made of.
// wood: a grown tree's wood and foliage (the growers mark them destructible); a builder's timber is other.
struct Make { int voxels = 0, wood = 0, nature = 0, building = 0, other = 0, inside = 0; };
inline Make makeOf(const Zone &zone, const Survey &s, const std::vector<int> &list)
{
    Make m;
    for (int r : list) {
        const Run &run = s.runs[r];
        const Field &f = zone.m_fields[run.col];
        for (int z = run.z0; z <= run.z1; ++z) {
            const Block &b = f.m_blocks[z - f.m_baseZ];
            const int t = b.blockType();
            ++m.voxels;
            if (b.isInterior()) ++m.inside;
            if (woody(t) && b.isDestructible()) ++m.wood;
            else if (natural(t)) ++m.nature;
            else if (t == BlockBuilding) ++m.building;
            else ++m.other;
        }
    }
    return m;
}

inline void clear(World &w, Zone &zone, const Survey &s, const std::vector<int> &list)
{
    const int ox = zone.m_position[0] * 256, oy = zone.m_position[1] * 256;
    const Block air(plasma::Vector<3, unsigned char>(0, 0, 0), BlockAir);
    for (int r : list) {
        const Run &run = s.runs[r];
        for (int z = run.z0; z <= run.z1; ++z) w.setBlock(ox + run.col % 256, oy + run.col / 256, z, air, &zone);
    }
}

// A stock tree's crowns that hang apart from it get a bough to the trunk; small bits of foliage go.
inline void joinTrees(World &w, Zone &zone, const std::vector<Tree> &trees)
{
    if (trees.empty()) return;
    Survey s;
    s.build(zone);
    const int ox = zone.m_position[0] * 256, oy = zone.m_position[1] * 256;
    for (const auto &list : s.clumps) {
        const Make m = makeOf(zone, s, list);
        if (m.wood != m.voxels || m.inside) continue;
        // The nearest trunk, measured from the clump's middle.
        long long sx = 0, sy = 0, sz = 0;
        for (int r : list) {
            const Run &run = s.runs[r];
            const int n = run.z1 - run.z0 + 1;
            sx += (long long)(ox + run.col % 256) * n; sy += (long long)(oy + run.col / 256) * n;
            sz += (long long)(run.z0 + run.z1) * n / 2;
        }
        const int cx = int(sx / m.voxels), cy = int(sy / m.voxels), cz = int(sz / m.voxels);
        const Tree *best = nullptr;
        long long bestD = 0;
        for (const auto &t : trees) {
            const long long d = (long long)(t.x - cx) * (t.x - cx) + (long long)(t.y - cy) * (t.y - cy);
            if (!best || d < bestD) { best = &t; bestD = d; }
        }
        if (m.voxels < 12 || !best || bestD > 40 * 40) { clear(w, zone, s, list); continue; }
        // The trunk block the bough leaves from: on the tree's axis, at the clump's height, and trunk.
        int tz = (std::min)((std::max)(cz, best->z), best->z + best->height);
        while (tz > best->z && w.getBlock(best->x, best->y, tz, &zone).blockType() != BlockTree) --tz;
        const Block &trunk = w.getBlock(best->x, best->y, tz, &zone);
        if (trunk.blockType() != BlockTree) { clear(w, zone, s, list); continue; }
        // The clump's block nearest that trunk block.
        int bx = 0, by = 0, bz = 0;
        long long near2 = -1;
        for (int r : list) {
            const Run &run = s.runs[r];
            const int x = ox + run.col % 256, y = oy + run.col / 256;
            for (int z = run.z0; z <= run.z1; ++z) {
                const long long d = (long long)(x - best->x) * (x - best->x) + (long long)(y - best->y) * (y - best->y) +
                                    (long long)(z - tz) * (z - tz);
                if (near2 < 0 || d < near2) { near2 = d; bx = x; by = y; bz = z; }
            }
        }
        // A bough of the trunk's own wood, one block thick, from the trunk to the crown: a straight line
        // with each step to a face neighbour, so it reads as a solid limb.
        const Block wood(trunk.color, BlockTree | (1 << BlockFlagDestructible));
        int x = best->x, y = best->y, z = tz;
        const int ex = bx - x, ey = by - y, ez = bz - z;
        const int steps = std::abs(ex) + std::abs(ey) + std::abs(ez);
        int ax = 0, ay = 0, az = 0;
        for (int i = 0; i < steps; ++i) {
            // Move along the axis furthest behind the straight line.
            const float t = float(i + 1) / float(steps);
            const float lagX = std::abs(ex) * t - float(ax), lagY = std::abs(ey) * t - float(ay), lagZ = std::abs(ez) * t - float(az);
            if (lagX >= lagY && lagX >= lagZ && ax < std::abs(ex)) { ++ax; x += ex > 0 ? 1 : -1; }
            else if (lagY >= lagZ && ay < std::abs(ey)) { ++ay; y += ey > 0 ? 1 : -1; }
            else if (az < std::abs(ez)) { ++az; z += ez > 0 ? 1 : -1; }
            else if (ax < std::abs(ex)) { ++ax; x += ex > 0 ? 1 : -1; }
            else { ++ay; y += ey > 0 ? 1 : -1; }
            const Block &here = w.getBlock(x, y, z, &zone);
            if (here.isInterior()) break;
            if (!here.isSolid()) w.setBlock(x, y, z, wood, &zone);
        }
    }
}

// Straight after the column pass, before anything is built on the ground: rock and turf that the
// overworld cave carving (Alpha's ledges and overhangs, cut from below) left joined to nothing goes.
// At this point every solid block is the country's own ground, so no size or make is spared.
inline void settle(World &w, Zone &zone)
{
    Survey s;
    s.build(zone);
    for (const auto &list : s.clumps) {
        const Make m = makeOf(zone, s, list);
        if (m.inside || m.other || m.voxels > 4096) continue;
        clear(w, zone, s, list);
    }
}

// The last pass: crumbs of the open country left in the air go, and ground plants that stood on them.
inline void sweep(World &w, Zone &zone)
{
    Survey s;
    s.build(zone);
    // Built isles in the sky, ruins, landmarks and the Endless Tower keep every block of stone and earth
    // where their makers set it (stepping stones, broken stairs); only stray foliage goes there.
    const bool keepStone = zone.m_skyFloor || zone.m_landmark >= 0 || zone.m_ancientSite >= 0 || zone.m_towerFirstObject >= 0 ||
                           zone.m_reachFirstObject >= 0;
    std::vector<unsigned char> cleared(256 * 256, 0);
    bool any = false;
    for (const auto &list : s.clumps) {
        const Make m = makeOf(zone, s, list);
        if (m.inside || m.other) continue;
        const bool foliage = m.wood == m.voxels && m.voxels <= 6000;
        const bool crumbs = !keepStone && m.nature + m.wood == m.voxels && m.voxels <= 64;
        const bool rubble = !keepStone && m.nature + m.wood + m.building == m.voxels && m.voxels <= 2;
        if (!(foliage || crumbs || rubble)) continue;
        clear(w, zone, s, list);
        for (int r : list) cleared[s.runs[r].col] = 1;
        any = true;
    }
    if (!any) return;
    const int ox = zone.m_position[0] * 256, oy = zone.m_position[1] * 256;
    zone.m_plants.remove_if([&](Zone::Plant &plant) {
        const int x = int(plant.position[0]), y = int(plant.position[1]);
        if (x < ox || y < oy || x >= ox + 256 || y >= oy + 256 || !cleared[(x - ox) + (y - oy) * 256]) return false;
        if (!ground_seat::groundPlant(plant.type)) return false;
        const int z0 = int(std::floor(float(plant.position[2]) + .001f));
        const int z = ground_seat::seatPlant(w, zone, x, y, z0, ground_seat::waterPlant(plant.type));
        if (z == (std::numeric_limits<int>::min)()) return true;
        if (z != z0) plant.position[2] = plant.position[2] + Fixed(z - z0);
        return false;
    });
}

// While alive, every block a tree writes is logged (WorldBlocks.h writeLog) so the tree can be taken
// back whole: its blocks, and the plants and objects it added.
struct Take {
    Zone &zone;
    WriteLog log;
    WriteLog *outer;
    size_t plants, objects;
    explicit Take(Zone &z) : zone(z), outer(writeLog()), plants(z.m_plants.size()), objects(z.m_objects.size()) { writeLog() = &log; }
    ~Take() { writeLog() = outer; }
    Take(const Take &) = delete;
    Take &operator=(const Take &) = delete;
    bool clipped() const { return log.clipped; }
    // Which way the zone's edge cut the tree: -1, 0 or 1 on each axis.
    void side(int baseX, int baseY, int &sx, int &sy) const {
        sx = log.clipX < baseX ? -1 : log.clipX >= baseX + 256 ? 1 : 0;
        sy = log.clipY < baseY ? -1 : log.clipY >= baseY + 256 ? 1 : 0;
    }
    void undo(World &w) {
        for (auto e = log.entries.rbegin(); e != log.entries.rend(); ++e) {
            Field *f = w.getField(e->x, e->y, &zone);
            if (!f) continue;
            const int i = e->z - f->m_baseZ;
            if (i >= 0 && i < f->m_size) f->m_blocks[i] = e->old;
        }
        while (zone.m_plants.size() > plants) zone.m_plants.pop_back();
        if (zone.m_objects.size() > objects) zone.m_objects.erase(zone.m_objects.begin() + std::ptrdiff_t(objects), zone.m_objects.end());
        log.entries.clear();
        log.clipped = false;
    }
};

}
