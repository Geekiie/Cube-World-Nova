#pragma once
// Patch 738 (the player, of the Plains Plume once it hung on the chest: "the string that goes around the
// character isn't actually attached to the amulet, so it's just floating in front of the player").
//
// A pendant with a model of its own used to hang beside a fixed pair of cord ends copied from Alpha's
// chain frame. That frame was drawn for Alpha's four-wide pendants on Alpha's bare body: the ends stopped
// either side of a narrow pendant's top, half a voxel behind it, and under or in front of any other body
// or coat. The cord is now laid for the body that wears it and the piece that hangs from it:
//
//   collar    round the neck: back over both shoulders from the front edge and across the nape
//   strands   down the front from the two collar ends to a knot on the pendant's own top voxel
//
// Both lie on the model's real surface (the coat when one is worn), pulled straight over dents the way a
// cord under a weight is. The cord is half a body voxel thick, near the grain of the shrunken pendants.
// lay() is plain arithmetic on voxel arrays (tested alone, .nova-work/races/neckcord738); fitted() turns
// its pieces into models, once for each body and pendant that meet.
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <map>
#include <memory>
#include <tuple>
#include <utility>
#include <vector>
#include "plasma/Vector.h"
#ifndef NECK_CORD_LAYOUT_ONLY
#include "cube/Sprite.h"
#endif

namespace cube { namespace neckwear {
using Colour = plasma::Vector<3, unsigned char>;
constexpr int Fine = 2; // cord cells along one body voxel

// A model's voxels as they are drawn.
struct Solid {
    int nx = 0, ny = 0, nz = 0;
    const Colour *cells = nullptr;
    bool markers = false; // pure red, green and blue voxels are drawn too
    bool at(int x, int y, int z) const
    {
        if (!cells || x < 0 || y < 0 || z < 0 || x >= nx || y >= ny || z >= nz) return false;
        const Colour &c = cells[(z * ny + y) * nx + x];
        const int r = c[0], g = c[1], b = c[2];
        if (!(r | g | b)) return false;
        return markers || !((r == 255 && !g && !b) || (!r && g == 255 && !b) || (!r && !g && b == 255));
    }
};

struct Cell {
    int x, y, z;
};

// A piece of cord: size cells from origin, in cells of 1/Fine body voxel on the body model's own frame.
struct Piece {
    int origin[3] = {0, 0, 0}, size[3] = {0, 0, 0};
    std::vector<Colour> cells;
    int count = 0;
};

struct Layout {
    bool made = false;
    Piece collar, strands;
    float scale = 1.f;      // the pendant's size against the body's voxels
    float pendant[3] = {};  // where the pendant model's own origin goes, in body voxels
    float pivot[2] = {};    // y and z of the front collar edge: the hanging part swings about it
};

namespace detail {
// The taut line over a row of surface heights (-1: nothing there): the least heights that are nowhere
// under the surface and never sag between two points of it.
inline std::vector<float> taut(const std::vector<int> &surface)
{
    const int n = int(surface.size());
    std::vector<int> hull;
    for (int t = 0; t < n; ++t) {
        if (surface[t] < 0) continue;
        while (hull.size() >= 2) {
            const int a = hull[hull.size() - 2], b = hull.back();
            // b stays only while it lies above the line from a to t.
            const long long cross = (long long)(b - a) * (surface[t] - surface[a]) -
                                    (long long)(surface[b] - surface[a]) * (t - a);
            if (cross >= 0) hull.pop_back(); else break;
        }
        hull.push_back(t);
    }
    std::vector<float> out(n, 0.f);
    if (hull.empty()) return out;
    for (int t = 0; t < hull.front(); ++t) out[t] = float(surface[hull.front()]);
    for (int t = hull.back(); t < n; ++t) out[t] = float(surface[hull.back()]);
    for (size_t s = 0; s + 1 < hull.size(); ++s) {
        const int a = hull[s], b = hull[s + 1];
        for (int t = a; t < b; ++t)
            out[t] = surface[a] + float(surface[b] - surface[a]) * float(t - a) / float(b - a);
    }
    return out;
}
} // namespace detail

// Lays the cord over body for a pendant shown at most as large as Alpha's own pendants.
inline Layout lay(const Solid &body, const Solid &pendant)
{
    Layout out;
    const int NX = body.nx * Fine, NY = body.ny * Fine, NZ = body.nz * Fine;
    if (NX < 4 || NY < 2 || NZ < 4) return out;
    const auto solid = [&](int i, int j, int k) {
        return i >= 0 && j >= 0 && k >= 0 && body.at(i / Fine, j / Fine, k / Fine);
    };
    // The first free cell in front of (i, k), and above (i, j).
    const auto front = [&](int i, int k) {
        for (int j = NY - 1; j >= 0; --j) if (solid(i, j, k)) return j + 1;
        return -1;
    };
    const auto top = [&](int i, int j) {
        for (int k = NZ - 1; k >= 0; --k) if (solid(i, j, k)) return k + 1;
        return -1;
    };
    // The same with the cells beside it: a cord is not threaded into a one-voxel dent.
    const auto frontNear = [&](int i, int k) {
        int best = -1;
        for (int a = -1; a <= 1; ++a) for (int b = -1; b <= 1; ++b) best = (std::max)(best, front(i + a, k + b));
        return best;
    };
    const auto topNear = [&](int i, int j) {
        int best = -1;
        for (int a = -1; a <= 1; ++a) for (int b = -1; b <= 1; ++b) best = (std::max)(best, top(i + a, j + b));
        return best;
    };

    // --- The pendant: its filled box, and the middle of its topmost row, where the knot sits. ---
    int lo[3] = {1 << 20, 1 << 20, 1 << 20}, hi[3] = {-1, -1, -1};
    for (int z = 0; z < pendant.nz; ++z) for (int y = 0; y < pendant.ny; ++y) for (int x = 0; x < pendant.nx; ++x) {
        if (!pendant.at(x, y, z)) continue;
        const int p[3] = {x, y, z};
        for (int a = 0; a < 3; ++a) { lo[a] = (std::min)(lo[a], p[a]); hi[a] = (std::max)(hi[a], p[a]); }
    }
    if (hi[0] < 0) return out;
    int topLeft = 1 << 20, topRight = -1, topBack = 1 << 20;
    for (int y = lo[1]; y <= hi[1]; ++y) for (int x = lo[0]; x <= hi[0]; ++x) {
        if (!pendant.at(x, y, hi[2])) continue;
        topLeft = (std::min)(topLeft, x); topRight = (std::max)(topRight, x); topBack = (std::min)(topBack, y);
    }
    const float wide = float(hi[0] - lo[0] + 1), deep = float(hi[1] - lo[1] + 1), tall = float(hi[2] - lo[2] + 1);
    // Alpha's pendants are 4 wide and 5 tall, one voxel deep.
    const float fit = (std::min)({1.f, 4.4f / wide, 2.f / deep, 5.4f / tall});
    out.scale = fit;
    const float knotAt = .5f * float(topLeft + topRight + 1); // model x of the top row's middle

    // --- The collar ends: either side of the neck, on the front edge of the shoulders. ---
    const int middle = NX / 2;
    int column[2] = {(std::max)(0, middle - 2 * Fine), (std::min)(NX - 1, middle + 2 * Fine - 1)};
    int edgeY[2], edgeZ[2];
    for (int s = 0; s < 2; ++s) {
        int found = -1;
        for (;;) {
            // The shoulder's height is read over the front half: a high collar behind the neck is not it.
            for (int j = (std::max)(0, NY / 2 - Fine); j < NY; ++j) found = (std::max)(found, top(column[s], j));
            if (found > 0 || column[s] == (s ? middle : middle - 1)) break;
            column[s] += s ? -1 : 1;
        }
        if (found <= 0) return out;
        edgeZ[s] = found;
        edgeY[s] = front(column[s], found - 1);
    }
    out.pivot[0] = .5f * float(edgeY[0] + edgeY[1]) / Fine;
    out.pivot[1] = .5f * float(edgeZ[0] + edgeZ[1]) / Fine;

    // --- Where the pendant hangs: its top a voxel over the middle of the body, half a voxel under Alpha's,
    // so that some of the cord shows between it and the chin. ---
    const int knotZ = (std::max)(1, (std::min)(NZ / 2 + 2, (std::min)(edgeZ[0], edgeZ[1]) - 6));
    const float hangTop = float(knotZ) / Fine;
    const int knotX = middle + int(std::lround((knotAt - .5f * float(lo[0] + hi[0] + 1)) * fit * Fine));
    const float left = float(knotX) / Fine - knotAt * fit; // body x of the pendant model's x = 0
    // Its back lies on whatever stands out furthest behind it or just over it (a scarf, a collar, a rib):
    // it hangs plumb from the knot and is never tucked into a gap narrower than itself.
    int rest = (std::max)(frontNear(knotX - 1, knotZ), frontNear(knotX, knotZ));
    {
        const int i0 = int(std::floor((left + lo[0] * fit) * Fine + .01f));
        const int i1 = int(std::ceil((left + (hi[0] + 1) * fit) * Fine - .01f)) - 1;
        const int k0 = int(std::floor((hangTop - tall * fit) * Fine + .01f));
        for (int i = i0; i <= i1; ++i) for (int k = (std::max)(0, k0); k < knotZ; ++k) rest = (std::max)(rest, frontNear(i, k));
        if (rest < 0) rest = NY;
    }
    out.pendant[0] = left;
    out.pendant[1] = float(rest) / Fine - lo[1] * fit;
    out.pendant[2] = hangTop - float(hi[2] + 1) * fit;
    const int knotY = rest + int(std::floor((topBack - lo[1]) * fit * Fine + .01f));

    // --- The cells. A run of cells is joined face to face or edge to edge, never through the body. ---
    std::map<std::tuple<int, int, int>, int> cells[2]; // 0 collar, 1 strands; the value is the cell's place in its run
    const auto put = [&](int piece, const Cell &c, int order) {
        if (!solid(c.x, c.y, c.z)) cells[piece].emplace(std::make_tuple(c.x, c.y, c.z), order);
    };
    const auto joined = [](const Cell &a, const Cell &b) {
        const int dx = std::abs(a.x - b.x), dy = std::abs(a.y - b.y), dz = std::abs(a.z - b.z);
        return (std::max)({dx, dy, dz}) <= 1 && dx + dy + dz <= 2;
    };
    const auto link = [&](int piece, Cell from, const Cell &to, int order) {
        for (int guard = 0; guard < 256 && !joined(from, to); ++guard) {
            const int d[3] = {to.x - from.x, to.y - from.y, to.z - from.z};
            int axes[3] = {0, 1, 2};
            std::sort(axes, axes + 3, [&](int a, int b) { return std::abs(d[a]) > std::abs(d[b]); });
            Cell next = from;
            bool stepped = false;
            // One step along an axis that still has way to go, the longest first, into a free cell if one is.
            for (int pass = 0; pass < 2 && !stepped; ++pass) for (int n = 0; n < 3 && !stepped; ++n) {
                const int a = axes[n];
                if (!d[a]) continue;
                Cell c = from;
                (a == 0 ? c.x : a == 1 ? c.y : c.z) += d[a] > 0 ? 1 : -1;
                if (pass == 0 && solid(c.x, c.y, c.z)) continue;
                next = c; stepped = true;
            }
            if (!stepped) break;
            from = next;
            put(piece, from, order);
        }
    };
    const auto run = [&](int piece, const std::vector<Cell> &path, int order) {
        for (size_t n = 0; n < path.size(); ++n) {
            if (n) link(piece, path[n - 1], path[n], order + int(n));
            put(piece, path[n], order + int(n));
        }
    };

    // The strands: from the knot up and out to each collar end.
    Cell strandEnd[2];
    for (int s = 0; s < 2; ++s) {
        const int i0 = knotX - 1 + s, k0 = knotZ, i1 = column[s], k1 = edgeZ[s] - 1;
        const int steps = (std::max)({1, std::abs(i1 - i0), std::abs(k1 - k0)});
        std::vector<Cell> path(steps + 1);
        std::vector<int> surface(steps + 1);
        for (int t = 0; t <= steps; ++t) {
            path[t].x = i0 + int(std::lround(float(i1 - i0) * t / steps));
            path[t].z = k0 + int(std::lround(float(k1 - k0) * t / steps));
            surface[t] = frontNear(path[t].x, path[t].z);
        }
        surface[0] = knotY;
        surface[steps] = (std::max)(edgeY[s], 0);
        const auto line = detail::taut(surface);
        for (int t = 0; t <= steps; ++t) path[t].y = int(std::lround(line[t]));
        run(1, path, 0);
        strandEnd[s] = path[steps];
    }

    // The collar: from the left end back over the shoulder, across the nape and forward to the right end.
    {
        int back = 0;
        while (back < NY && top(middle, back) < 0 && top(middle - 1, back) < 0) ++back;
        int nape = (std::max)(NY / 2 - 5, back + 1);
        nape = (std::max)(0, (std::min)({nape, edgeY[0] - 1, edgeY[1] - 1}));
        std::vector<Cell> path;
        for (int j = edgeY[0] - 1; j >= nape; --j) path.push_back({column[0], j, 0});
        for (int i = column[0] + 1; i < column[1]; ++i) path.push_back({i, nape, 0});
        for (int j = nape; j <= edgeY[1] - 1; ++j) path.push_back({column[1], j, 0});
        if (!path.empty()) {
            std::vector<int> surface(path.size());
            for (size_t t = 0; t < path.size(); ++t) surface[t] = topNear(path[t].x, path[t].y);
            surface.front() = (std::max)(surface.front(), edgeZ[0]);
            surface.back() = (std::max)(surface.back(), edgeZ[1]);
            const auto line = detail::taut(surface);
            for (size_t t = 0; t < path.size(); ++t) path[t].z = int(std::lround(line[t]));
            link(0, path.front(), strandEnd[0], 0);
            run(0, path, 0);
            link(0, path.back(), strandEnd[1], int(path.size()));
        }
    }

    // --- The pieces as voxel boxes, in the keepsakes' leather. ---
    static const unsigned char leather[3][3] = {{87, 59, 37}, {104, 71, 43}, {125, 85, 52}};
    const auto pack = [&](int piece, Piece &made) {
        const auto &from = cells[piece];
        if (from.empty()) return;
        int a[3] = {1 << 20, 1 << 20, 1 << 20}, b[3] = {-(1 << 20), -(1 << 20), -(1 << 20)};
        for (const auto &entry : from) {
            const int p[3] = {std::get<0>(entry.first), std::get<1>(entry.first), std::get<2>(entry.first)};
            for (int n = 0; n < 3; ++n) { a[n] = (std::min)(a[n], p[n]); b[n] = (std::max)(b[n], p[n]); }
        }
        for (int n = 0; n < 3; ++n) { made.origin[n] = a[n]; made.size[n] = b[n] - a[n] + 1; }
        made.cells.assign(size_t(made.size[0]) * made.size[1] * made.size[2], Colour(0, 0, 0));
        for (const auto &entry : from) {
            const int x = std::get<0>(entry.first) - a[0], y = std::get<1>(entry.first) - a[1], z = std::get<2>(entry.first) - a[2];
            // A twist of three shades along the run, as Alpha's chains alternate theirs.
            const unsigned char *shade = leather[(entry.second % 5 == 0) ? 0 : (entry.second % 5 == 3) ? 2 : 1];
            made.cells[(size_t(z) * made.size[1] + y) * made.size[0] + x] = Colour(shade[0], shade[1], shade[2]);
        }
        made.count = int(from.size());
    };
    pack(0, out.collar);
    pack(1, out.strands);
    out.made = out.strands.count > 0;
    return out;
}

#ifndef NECK_CORD_LAYOUT_ONLY
// The cord's models for one body and one pendant. Kept for as long as the game runs: both are models of
// the sprite table, which is loaded once, and a traveler meets only a handful of pairs.
struct Fitted {
    Layout layout;
    std::unique_ptr<Sprite> collar, strands;
};
inline const Fitted *fitted(Sprite *body, Sprite *pendant)
{
    if (!body || !pendant || !body->m_voxels || !pendant->m_voxels || !body->m_device) return nullptr;
    // Never freed: its models' buffers belong to the device, which is gone before statics are.
    static auto *made = new std::map<std::pair<Sprite *, Sprite *>, Fitted>();
    const auto key = std::make_pair(body, pendant);
    auto found = made->find(key);
    if (found == made->end()) {
        Fitted fresh;
        const Solid on{body->sizeX(), body->sizeY(), body->sizeZ(), body->m_voxels, body->m_showMarkers};
        const Solid hung{pendant->sizeX(), pendant->sizeY(), pendant->sizeZ(), pendant->m_voxels, pendant->m_showMarkers};
        fresh.layout = lay(on, hung);
        const auto model = [&](const Piece &piece) -> std::unique_ptr<Sprite> {
            if (!piece.count) return nullptr;
            auto sprite = std::make_unique<Sprite>(body->m_device, false);
            sprite->setVoxels(piece.size[0], piece.size[1], piece.size[2], piece.cells.data(), true);
            return sprite;
        };
        fresh.collar = model(fresh.layout.collar);
        fresh.strands = model(fresh.layout.strands);
        found = made->emplace(key, std::move(fresh)).first;
    }
    return found->second.layout.made ? &found->second : nullptr;
}
#endif
} } // namespace cube::neckwear
