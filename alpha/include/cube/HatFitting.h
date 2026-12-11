#pragma once
// Worn hats are fitted to the head they are drawn on (Animation.cpp, the head pass).
//
// The five Nova hats (LivingWorld tools/fitted_hats.py) each carry a fit box: the inner
// box of a crown, the inner ring of a band, or the lens plane of spectacles. The head
// and hair models are measured once (cached per model pair) in the head model's own
// voxel space, and the fit box is mapped onto them:
//   - the Wayfarer Hat's crown encloses the head and hair above the brow, so the hair
//     is inside the crown and the brim rests on the forehead;
//   - the bandanna rings the head at the brow; the crown and antlers ring its top two
//     layers;
//   - the spectacles sit on the face at the race's eye line.
// Only the head and hair voxels are read, never per frame once cached.
#include <map>
#include <utility>
#include <algorithm>
#include "cube/RaceIds.h"
#include "cube/NovaFolk.h"
#include "cube/Sprite.h"
#include "cube/WollayGoods.h"
#include "plasma/Matrix.h"

namespace cube { namespace wollay {

// Mirrors FIT in tools/fitted_hats.py: canvas, inner box [x0,x1) x [y0,y1), seat z, interior top z.
struct HatFit { int w, d, h, x0, x1, y0, y1, seat, top; };
inline const HatFit &hatFit(int style)
{
    static const HatFit fits[] = {
        {18, 18, 7, 3, 15, 3, 15, 0, 6},  // WayfarerHat (trail-hat.cub)
        {14, 18, 4, 1, 13, 5, 17, 0, 3},  // RiverBandanna
        {14, 6, 4, 0, 14, 0, 6, 0, 4},    // BrassSpectacles
        {14, 14, 4, 1, 13, 1, 13, 0, 2},  // FlowerCrown
        {24, 14, 12, 6, 18, 1, 13, 0, 1}, // StagAntlers
        {14, 14, 6, 1, 13, 1, 13, 0, 2},  // KingCrown (tools/royal_attire.py)
        {14, 14, 6, 1, 13, 1, 13, 0, 1},  // QueenCrown
    };
    return fits[std::max(0, std::min(style, (int)LastHat))];
}

// Brow line (first layer under the hat) and lowest eye layer, in Alpha's head canvases.
inline int hatBrow(int race, int skullBottom, int skullTop)
{
    switch (race) {
    case RaceHumanMale: case RaceHumanFemale: case RaceElfMale: case RaceElfFemale: return 8;
    case RaceDwarfMale: case RaceDwarfFemale: return 11;
    case RaceOrcMale: case RaceOrcFemale: case RaceUndeadMale: case RaceUndeadFemale: return 8;
    case RaceGoblinMale: case RaceGoblinFemale: return 11;
    case RaceLizardmanMale: case RaceLizardmanFemale: return 10;
    case RaceFrogmanMale: case RaceFrogmanFemale: return 4;
    default: return folk::hatBrow(race, skullBottom, skullBottom + (skullTop - skullBottom) * 2 / 3);
    }
}
inline int hatEye(int race, int skullBottom, int skullTop)
{
    switch (race) {
    case RaceHumanMale: case RaceHumanFemale: case RaceElfMale: case RaceElfFemale: return 4;
    case RaceDwarfMale: case RaceDwarfFemale: return 8;
    case RaceOrcMale: case RaceOrcFemale: return 6;
    case RaceUndeadMale: case RaceUndeadFemale: return 5;
    case RaceGoblinMale: case RaceGoblinFemale: case RaceLizardmanMale: case RaceLizardmanFemale: return 8;
    case RaceFrogmanMale: case RaceFrogmanFemale: return 1;
    // Patch 716: the Sylph and the five folk have heads of their own; the pack's table gives their eye line.
    default: return folk::hatEye(race, skullBottom, skullBottom + (skullTop - skullBottom) * 2 / 5);
    }
}

// Occupied bounds of a head and its hair, layer by layer, in head-canvas voxels.
struct HeadProfile {
    enum { Layers = 48 };
    bool valid = false;
    int size[3] = {0, 0, 0}, hairSize[3] = {0, 0, 0};
    int skull[3][2] = {{0, 0}, {0, 0}, {0, 0}}; // head model only, [lo, hi)
    int top = 0;                                // union, exclusive
    short layer[Layers][4];                     // union per z: x0, x1, y0, y1 ([lo, hi)); x0 > x1 when empty
    short face[Layers][2];                      // head model front (max y + 1) per z near the centre: eye columns
};

inline void measureHead(HeadProfile &p, Sprite *head, Sprite *hair)
{
    p = HeadProfile();
    for (int z = 0; z < HeadProfile::Layers; ++z) {
        p.layer[z][0] = p.layer[z][2] = 32767; p.layer[z][1] = p.layer[z][3] = -32767;
        p.face[z][0] = p.face[z][1] = -32767;
    }
    if (!head || !head->m_voxels) return;
    p.size[0] = head->sizeX(); p.size[1] = head->sizeY(); p.size[2] = head->sizeZ();
    int lo[3] = {1 << 20, 1 << 20, 1 << 20}, hi[3] = {-1, -1, -1};
    const float cx = head->sizeX() * .5f;
    auto add = [&](int x, int y, int z) {
        if (z < 0 || z >= HeadProfile::Layers) return;
        short *l = p.layer[z];
        l[0] = (short)std::min<int>(l[0], x); l[1] = (short)std::max<int>(l[1], x + 1);
        l[2] = (short)std::min<int>(l[2], y); l[3] = (short)std::max<int>(l[3], y + 1);
        p.top = std::max(p.top, z + 1);
    };
    for (int z = 0; z < head->sizeZ(); ++z)
        for (int y = 0; y < head->sizeY(); ++y)
            for (int x = 0; x < head->sizeX(); ++x) {
                const auto &c = head->voxel(x, y, z);
                if (head->isEmpty(&c, false)) continue;
                const int xyz[3] = {x, y, z};
                for (int i = 0; i < 3; ++i) { lo[i] = std::min(lo[i], xyz[i]); hi[i] = std::max(hi[i], xyz[i] + 1); }
                add(x, y, z);
                // The two eye columns either side of the nose give the face plane.
                const float off = x + .5f - cx;
                if (z < HeadProfile::Layers && off * off <= 12.25f) {
                    short &f = p.face[z][off < 0 ? 0 : 1];
                    f = (short)std::max<int>(f, y + 1);
                }
            }
    if (hi[0] < 0) return;
    for (int i = 0; i < 3; ++i) { p.skull[i][0] = lo[i]; p.skull[i][1] = hi[i]; }
    if (hair && hair->m_voxels) {
        p.hairSize[0] = hair->sizeX(); p.hairSize[1] = hair->sizeY(); p.hairSize[2] = hair->sizeZ();
        // Animation centres hair and head on the same point.
        const int ox = (head->sizeX() - hair->sizeX()) / 2, oy = (head->sizeY() - hair->sizeY()) / 2,
                  oz = (head->sizeZ() - hair->sizeZ()) / 2;
        for (int z = 0; z < hair->sizeZ(); ++z)
            for (int y = 0; y < hair->sizeY(); ++y)
                for (int x = 0; x < hair->sizeX(); ++x) {
                    const auto &c = hair->voxel(x, y, z);
                    if (!hair->isEmpty(&c, false)) add(x + ox, y + oy, z + oz);
                }
    }
    p.valid = true;
}

inline const HeadProfile &headProfile(Sprite *head, Sprite *hair)
{
    static std::map<std::pair<const Sprite *, const Sprite *>, HeadProfile> cache;
    HeadProfile &p = cache[std::make_pair((const Sprite *)head, (const Sprite *)hair)];
    const bool stale = !p.valid || p.size[0] != head->sizeX() || p.size[1] != head->sizeY() || p.size[2] != head->sizeZ() ||
                       (hair && (p.hairSize[0] != hair->sizeX() || p.hairSize[1] != hair->sizeY() || p.hairSize[2] != hair->sizeZ()));
    if (stale) measureHead(p, head, hair);
    return p;
}

// Places a worn hat model: `out` starts as the head model's matrix (origin at its canvas corner).
inline bool fitHat(int style, int race, Sprite *head, Sprite *hair, Sprite *model, plasma::Matrix<float> &out)
{
    if (!head || !model || style < WayfarerHat || style > LastHat || race == RaceDragon) return false;
    const HeadProfile &p = headProfile(head, hair);
    if (!p.valid) return false;
    const HatFit &f = hatFit(style);
    // A model on another canvas is fitted by the same box, measured in its own voxels.
    const float mx = model->sizeX() / (float)f.w, my = model->sizeY() / (float)f.d, mz = model->sizeZ() / (float)f.h;
    const int sb = p.skull[2][0], st = p.skull[2][1];
    if (style == BrassSpectacles) {
        const int eye = std::max(0, std::min(hatEye(race, sb, st), HeadProfile::Layers - 2));
        int front = -32767;
        for (int z = eye; z <= eye + 1; ++z) front = std::max<int>(front, std::max(p.face[z][0], p.face[z][1]));
        if (front < 0) front = p.skull[1][1];
        const float cx = (p.skull[0][0] + p.skull[0][1]) * .5f;
        out.translate(cx - model->sizeX() * .5f, front + 1.f - model->sizeY(), eye - 1.f);
        return true;
    }
    int seat, end;
    if (style == FlowerCrown || style == StagAntlers || style == KingCrown || style == QueenCrown) { seat = std::max(sb, p.top - 2); end = p.top; }
    else if (style == RiverBandanna) { seat = hatBrow(race, sb, st); end = seat + 3; }
    else { seat = hatBrow(race, sb, st); end = p.top; }
    seat = std::max(0, std::min(seat, HeadProfile::Layers - 1));
    end = std::max(seat + 1, std::min(end, (int)HeadProfile::Layers));
    int x0 = 32767, x1 = -32767, y0 = 32767, y1 = -32767;
    for (int z = seat; z < end; ++z) {
        if (p.layer[z][0] > p.layer[z][1]) continue;
        x0 = std::min<int>(x0, p.layer[z][0]); x1 = std::max<int>(x1, p.layer[z][1]);
        y0 = std::min<int>(y0, p.layer[z][2]); y1 = std::max<int>(y1, p.layer[z][3]);
    }
    if (x0 >= x1 || y0 >= y1) return false;
    // Wide haircuts may pass under the brim; the crown never grows past the skull by more than a voxel.
    x0 = std::max(x0, p.skull[0][0] - 1); x1 = std::min(x1, p.skull[0][1] + 1);
    y0 = std::max(y0, p.skull[1][0] - 1); y1 = std::min(y1, p.skull[1][1] + 2);
    const float pad = .25f;
    const float sx = (x1 - x0 + 2 * pad) / ((f.x1 - f.x0) * mx), sy = (y1 - y0 + 2 * pad) / ((f.y1 - f.y0) * my);
    const float s = (sx + sy) * .5f;
    float sz = s;
    if (style == WayfarerHat && f.top > f.seat)
        sz = std::max(.7f * s, std::min(1.3f * s, (p.top - seat + .5f) / ((f.top - f.seat) * mz)));
    out.translate(x0 - pad - f.x0 * mx * sx, y0 - pad - f.y0 * my * sy, seat - f.seat * mz * sz);
    out.scale(sx, sy, sz);
    return true;
}
}}
