#pragma once
// Patch 737 (the player, 2026-12-10, of patch 732's windows: "there's still some buildings that don't have the windows
// put in on all sides"): which runs of air in a wall are windows. Patch 732 asked for a tidy opening: a level sill,
// both faces of the wall clear over the whole height, a bare room floor right behind it. Real fronts are not tidy:
// a shop shows its bottles on the sill and stacks goods behind the glass, a window box hangs under a front
// window, an awning or a jetty hangs over it, a display window's sill is one block high. Those were left as holes.
//
// The rule now, for a run of air za..zb in one column with a wall block under it and over it:
//   - the wall goes on to both sides at the run's foot (a wall block within MaxWide columns each way);
//   - past one face is the outdoors: open sky within SkyReach blocks, under any awning, jetty or eave;
//   - past the other is a room: roofed, with a floor, within RoomReach blocks;
//   - it is no doorway: a doorway's foot is the room's own floor, level for two blocks inside (or a stair going
//     down), with the ground outside within a step of it;
//   - and it is a window by its sill: the room's floor lies lower than the run's foot somewhere in the first four
//     blocks inside (a counter or a display shelf behind the glass is not the floor), or the ground outside lies
//     two blocks or more below it.
// Only blocks are read (W::getBlock), so a headless test can run the same rule over every shell the builders make
// (and over the furnished ward inn, whose stair and gallery rail must stay open).
#include "cube/Block.h"

namespace cube { namespace window_rule {
constexpr int MaxWide = 8, MaxTall = 8, SkyReach = 6, RoomReach = 3, Deep = 10;
inline bool wallBlock(const Block &b) { return b.blockType() == BlockBuilding && !b.isInterior(); }

template <class W> struct Probe {
    W &w;
    bool open(int x, int y, int z) const { return !w.getBlock(x, y, z, nullptr).isSolid(); }
    bool wall(int x, int y, int z) const { return wallBlock(w.getBlock(x, y, z, nullptr)); }
    // Something built within sixteen blocks over the cell.
    bool roofed(int x, int y, int z) const {
        for (int k = 1; k <= 16; ++k) if (!open(x, y, z + k)) return true;
        return false;
    }
    // Nothing built over the cell for thirty blocks (a tree's crown is no roof).
    bool sky(int x, int y, int z) const {
        for (int k = 1; k <= 30; ++k) {
            const Block &b = w.getBlock(x, y, z + k, nullptr);
            if (b.isSolid() && b.blockType() != BlockLeaves && b.blockType() != BlockTree) return false;
        }
        return true;
    }
    // How far the footing lies under the foot level za in a column (0: one stands level with the run's foot).
    int drop(int x, int y, int za) const {
        for (int k = 0; k <= Deep; ++k) if (!open(x, y, za - 1 - k)) return k;
        return Deep + 1;
    }
    // Whether the column is open anywhere over the run's height.
    bool gap(int x, int y, int za, int zb) const {
        for (int z = za; z <= zb; ++z) if (open(x, y, z)) return true;
        return false;
    }
    // The air of a column that joins lo..hi of the column before it, within za..zb (false: none). lo..hi becomes
    // the lowest stretch that does.
    bool pass(int x, int y, int za, int zb, int &lo, int &hi) const {
        for (int z = lo; z <= hi; ++z) {
            if (!open(x, y, z)) continue;
            int a = z, b = z;
            while (a > za && open(x, y, a - 1)) --a;
            while (b < zb && open(x, y, b + 1)) ++b;
            lo = a; hi = b;
            return true;
        }
        return false;
    }
    // Whether the column holds an opening of its own over the run's height: closed at the run's head (a lintel)
    // with air under that over something built (a sill). An eave or an awning that dips over the run has no sill;
    // a window box has no lintel.
    bool framed(int x, int y, int za, int zb) const {
        if (open(x, y, zb)) return false;
        bool sill = !open(x, y, za - 1);
        for (int z = za; z < zb; ++z) {
            if (!open(x, y, z)) sill = true;
            else if (sill) return true;
        }
        return false;
    }
    // The run as a window in a wall along x (axis 0) or y (axis 1), the outdoors toward side (-1 or 1) across it.
    // joined: the column beside it in the same wall is a window already, so the outer face is not asked again (a
    // porch post, a planted window box or a sign right in front of one column of a window).
    bool window(int x, int y, int za, int zb, int axis, int side, bool joined = false) const {
        const int ox = axis ? side : 0, oy = axis ? 0 : side;   // outward, across the wall
        const int lx = axis ? 0 : 1, ly = axis ? 1 : 0;         // along the wall
        int wide = 1;
        for (int s = -1; s <= 1; s += 2)
            for (int n = 1;; ++n) {
                const int cx = x + s * n * lx, cy = y + s * n * ly;
                if (!open(cx, cy, za)) { if (!wall(cx, cy, za)) return false; break; }
                if (++wide > MaxWide) return false;
            }
        // The outer face: open somewhere over the run, and open sky within reach (under an awning, a jetty, an eave).
        // The way out is followed through the air (lo..hi: what of the run's height it can still pass at), so the
        // sky over a roof's edge, past a wall with no way through, is not the outdoors.
        bool outdoors = joined;
        int lo = za, hi = zb;
        for (int d = 1; d <= SkyReach && !outdoors; ++d) {
            const int cx = x + d * ox, cy = y + d * oy;
            if (!pass(cx, cy, za, zb, lo, hi)) break;
            outdoors = sky(cx, cy, hi);
            // Another wall's own opening on the way: the run is indoors, a stair's or a gallery's side that looks
            // out through the house wall's window.
            if (!outdoors && framed(cx, cy, za, zb)) break;
        }
        if (!outdoors) return false;
        // The room behind the inner face, and how its floor lies under the run's foot.
        bool room = false;
        int fall[5] = {-2, -2, -2, -2, -2};   // per depth: the drop where one could stand at foot level; -1 raised; -2 closed
        for (int d = 1; d <= 4; ++d) {
            const int cx = x - d * ox, cy = y - d * oy;
            if (!gap(cx, cy, za, zb)) break;
            if (d <= RoomReach && !room && !sky(cx, cy, zb) && roofed(cx, cy, zb) && drop(cx, cy, zb + 1) <= Deep + (zb - za)) room = true;
            fall[d] = open(cx, cy, za) ? drop(cx, cy, za) : -1;
        }
        if (!room) return false;
        const int out = open(x + ox, y + oy, za) ? drop(x + ox, y + oy, za) : -1;
        if (out >= 0 && out <= 1 && fall[1] == 0) {
            if (fall[2] == 0 || fall[2] == -2) return false;                    // a doorway: the floor runs on
            if (fall[2] >= 1 && fall[3] > fall[2]) return false;                // a doorway onto a stair down
        }
        int lowest = 0;
        for (int d = 1; d <= 4; ++d) if (fall[d] > lowest) lowest = fall[d];
        return lowest >= 1 || out >= 2;
    }
    // The wall's axis when the run is a window, or -1.
    int opening(int x, int y, int za, int zb) const {
        for (int axis = 0; axis <= 1; ++axis)
            for (int side = -1; side <= 1; side += 2)
                if (window(x, y, za, zb, axis, side)) return axis;
        return -1;
    }
    // The same for a column beside a found window in a wall of that axis.
    bool joins(int x, int y, int za, int zb, int axis) const {
        return window(x, y, za, zb, axis, -1, true) || window(x, y, za, zb, axis, 1, true);
    }
    bool air(int x, int y, int z) const { return (w.getBlock(x, y, z, nullptr).type & BlockTypeMask) == BlockAir; }
    // The run of air through a cell, when a wall block lies under it and over it and it is no taller than MaxTall.
    bool run(int x, int y, int z, int &za, int &zb) const {
        if (!air(x, y, z)) return false;
        za = zb = z;
        while (z - za <= MaxTall && air(x, y, za - 1)) --za;
        while (zb - z <= MaxTall && air(x, y, zb + 1)) ++zb;
        return zb - za + 1 <= MaxTall && wall(x, y, za - 1) && wall(x, y, zb + 1);
    }
    // From a found window's column, the columns beside it along the wall that are part of it (joins): take(x, y,
    // za, zb) marks one and says whether to go on. Both ways, so the order the columns are searched in is no matter.
    template <class Take> void spread(int x, int y, int za, int zb, int axis, Take take) const {
        const int lx = axis ? 0 : 1, ly = axis ? 1 : 0;
        for (int s = -1; s <= 1; s += 2)
            for (int n = 1; n <= MaxWide; ++n) {
                const int cx = x + s * n * lx, cy = y + s * n * ly;
                int ra = 0, rb = 0;
                bool found = false;
                for (int z = za; z <= zb && !found; ++z) found = run(cx, cy, z, ra, rb);
                if (!found || !joins(cx, cy, ra, rb, axis) || !take(cx, cy, ra, rb)) break;
            }
    }
};
}}
