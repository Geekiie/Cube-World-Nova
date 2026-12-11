// Patch 732 (WindowPane.h): finds the window openings of a zone's buildings in its finished blocks, marks their
// cells and lists a frame for every column of each. Included by WorldUpdate.cpp inside namespace cube; World::update
// calls window_panes::tend once a step, on the host and on a guest alike (both read the same generated blocks).
//
// Patch 737: what counts as a window is WindowRule.h's (a run of air in a wall between the outdoors and a room,
// its sill above the room's floor, no doorway). A hung door's own place is left alone, and anything under the
// ground (a mine's blocks are interior). The search uses nothing but the blocks, so every kind of building gets
// its windows: the ward's inn, forge, bakery, cottage and stable, every trade family's shell and home, guild
// halls, farms, capitals. A column right behind a porch post or a planted window box joins the window beside it.
//
// A zone is searched a few columns a step, the zones round a traveler first. A column whose opening could run
// into a zone that is not loaded yet is left (Zone::m_windowPending) and searched again once that zone is there.
namespace window_panes {
constexpr int Reach = 16, RowsAStep = 12;
using window_rule::wallBlock;
inline bool airBlock(const Block &b) { return (b.type & BlockTypeMask) == BlockAir; }

// A hung door, a gate or one of Alpha's own windows at the place: theirs.
inline bool fitted(World &w, int x, int y, int za, int zb) {
    for (int cx = (x - 3) / 8; cx <= (x + 3) / 8; ++cx)
        for (int cy = (y - 3) / 8; cy <= (y + 3) / 8; ++cy) {
            auto *cell = w.getCellObjects(cx, cy);
            if (!cell) continue;
            for (const auto &record : *cell) {
                const auto *o = record.object;
                if (!o) continue;
                if (o->type != StaticObjectDoor && o->type != StaticObjectBigDoor && o->type != StaticObjectWindow &&
                    o->type != StaticObjectCastleWindow && o->type != StaticObjectGate && !house_doors::is(*o)) continue;
                if (std::fabs(float(o->position[0]) - (float(x) + .5f)) > 2.6f ||
                    std::fabs(float(o->position[1]) - (float(y) + .5f)) > 2.6f) continue;
                if (float(o->position[2]) > float(zb) + 1.5f || float(o->position[2]) + o->size[2] < float(za) - 1.5f) continue;
                return true;
            }
        }
    return false;
}

inline bool zonesAround(World &w, int x, int y) {
    const int x0 = (x - Reach) / 256, x1 = (x + Reach) / 256, y0 = (y - Reach) / 256, y1 = (y + Reach) / 256;
    if (x - Reach < 0 || y - Reach < 0) return false;
    for (int zx = x0; zx <= x1; ++zx) for (int zy = y0; zy <= y1; ++zy) if (!w.zone(zx, zy)) return false;
    return true;
}

// Marks the run za..zb of a column as a window in a wall of the axis and lists its frame with the column's zone.
inline bool glaze(World &w, int x, int y, int za, int zb, int axis) {
    Zone *zone = x < 0 || y < 0 ? nullptr : w.zone(x / 256, y / 256);
    Field *f = zone ? w.getField(x, y, zone) : nullptr;
    if (!f || !f->m_blocks || za < f->m_baseZ || zb >= f->m_baseZ + f->m_size) return false;
    if (za <= 1 || za < f->m_groundZ - 3 || pane(f->m_blocks[za - f->m_baseZ]) || fitted(w, x, y, za, zb)) return false;
    for (int z = za; z <= zb; ++z) {
        Block &b = f->m_blocks[z - f->m_baseZ];
        if (!airBlock(b)) return false;
        b.type |= PaneBit;
    }
    zone->m_windowFrames.push_back({x, y, za, static_cast<unsigned char>(zb - za + 1), static_cast<unsigned char>(axis)});
    return true;
}

// Searches one column; false when it must be searched again once more zones are loaded.
inline bool column(World &w, Zone &zone, int x, int y) {
    Field *f = w.getField(x, y, &zone);
    if (!f || f->m_size < 3 || !f->m_blocks) return true;
    const int n = f->m_size;
    bool complete = true, around = false, asked = false;
    for (int k = 1; k + 1 < n;) {
        if (!wallBlock(f->m_blocks[k - 1]) || !airBlock(f->m_blocks[k])) { ++k; continue; }
        const int a = k;
        int b = k;
        while (b + 1 < n && airBlock(f->m_blocks[b + 1])) ++b;
        k = b + 1;
        if (b + 1 >= n || !wallBlock(f->m_blocks[b + 1])) continue;
        if (b - a + 1 > window_rule::MaxTall || pane(f->m_blocks[a])) continue;
        const int za = f->m_baseZ + a, zb = f->m_baseZ + b;
        if (za <= 1 || za < f->m_groundZ - 3) continue;
        if (!asked) { around = zonesAround(w, x, y); asked = true; }
        if (!around) { complete = false; continue; }
        const window_rule::Probe<World> probe{w};
        int axis = probe.opening(x, y, za, zb);
        if (axis < 0) {
            // Beside a window already found (this column stands behind a post or a window box).
            for (int wallAxis = 0; wallAxis <= 1 && axis < 0; ++wallAxis) {
                const int lx = wallAxis ? 0 : 1, ly = wallAxis ? 1 : 0;
                bool beside = false;
                for (int z = za; z <= zb && !beside; ++z)
                    beside = pane(w.getBlock(x - lx, y - ly, z, nullptr)) || pane(w.getBlock(x + lx, y + ly, z, nullptr));
                if (beside && probe.joins(x, y, za, zb, wallAxis)) axis = wallAxis;
            }
        }
        if (axis < 0 || !glaze(w, x, y, za, zb, axis)) continue;
        probe.spread(x, y, za, zb, axis, [&](int cx, int cy, int ra, int rb) { return glaze(w, cx, cy, ra, rb, axis); });
    }
    return complete;
}

// One step of a zone's search: the next rows of its first pass, or its edge strips again.
inline bool work(World &w, Zone &zone) {
    const int x0 = zone.m_position[0] * 256, y0 = zone.m_position[1] * 256;
    enum { West = 1, East = 2, South = 4, North = 8 };
    auto note = [&](int lx, int ly) {
        if (lx < Reach) zone.m_windowPending |= West;
        if (lx >= 256 - Reach) zone.m_windowPending |= East;
        if (ly < Reach) zone.m_windowPending |= South;
        if (ly >= 256 - Reach) zone.m_windowPending |= North;
    };
    if (zone.m_windowRow < 256) {
        const int until = (std::min)(256, zone.m_windowRow + RowsAStep);
        for (int lx = zone.m_windowRow; lx < until; ++lx)
            for (int ly = 0; ly < 256; ++ly)
                if (!column(w, zone, x0 + lx, y0 + ly)) note(lx, ly);
        zone.m_windowRow = until;
        return true;
    }
    if (!zone.m_windowPending) return false;
    const unsigned now = unsigned(w.getClock());
    if (zone.m_windowRetry && unsigned(now - zone.m_windowRetry) < 1500u) return false;
    zone.m_windowRetry = now ? now : 1u;
    const int zx = zone.m_position[0], zy = zone.m_position[1];
    const unsigned pending = zone.m_windowPending;
    unsigned ready = 0;
    if ((pending & West) && w.zone(zx - 1, zy)) ready |= West;
    if ((pending & East) && w.zone(zx + 1, zy)) ready |= East;
    if ((pending & South) && w.zone(zx, zy - 1)) ready |= South;
    if ((pending & North) && w.zone(zx, zy + 1)) ready |= North;
    if (!ready) return false;
    zone.m_windowPending &= ~ready;
    for (int lx = 0; lx < 256; ++lx)
        for (int ly = 0; ly < 256; ++ly) {
            const bool strip = ((ready & West) && lx < Reach) || ((ready & East) && lx >= 256 - Reach) ||
                               ((ready & South) && ly < Reach) || ((ready & North) && ly >= 256 - Reach);
            if (strip && !column(w, zone, x0 + lx, y0 + ly)) note(lx, ly);
        }
    return true;
}

// Once a step: one zone's worth of work, the zones nearest a traveler first.
template <class Players> inline void tend(World &w, const Players &players) {
    for (int ring = 0; ring <= 2; ++ring)
        for (const Creature *p : players) {
            if (!p) continue;
            const int px = int(p->m_entityData.position[0]) / 256, py = int(p->m_entityData.position[1]) / 256;
            for (int zx = px - ring; zx <= px + ring; ++zx)
                for (int zy = py - ring; zy <= py + ring; ++zy) {
                    if ((std::max)(std::abs(zx - px), std::abs(zy - py)) != ring) continue;
                    Zone *zone = w.zone(zx, zy);
                    if (zone && work(w, *zone)) return;
                }
        }
}
}
