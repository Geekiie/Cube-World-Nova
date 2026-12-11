#pragma once
// Patch 746 (the player, of the wagon camp seen from the title screen: "it made this really weird flat area
// that intersects a river and it looks really ugly"): a river goes round a pilgrim court, never under it.
//
// The two courts of the pilgrim road (WollayPilgrims.h: Alder Fold and Glass Reach, a wagon camp at
// first) stand at the same columns of every living world, on a levelled terrace 101 blocks by 86. Alpha's
// river field knew nothing of them, so in a world whose river happened to run there the channel was dug
// through the terrace and the court's builder then filled it back in: a slab of lawn with sheer sides
// lying across the water.
//
// Here the river field itself is bent. Round a court whose ground a channel would cross, the field is
// read through a warp of the plane: every column within Keep blocks of the court's middle reads one dry
// spot (the anchor, the place near the court that lies farthest from any channel), and the ring from Keep
// out to Reach reads the whole of the country that used to lie inside Reach, drawn outward. The warp is
// continuous and leaves everything past Reach as it was, so the river still runs unbroken from one side
// to the other: it swings round the court in a bend instead. Every reader of the field (the terrain's
// banks, the water, the bank cuts, fish, bridges, the Crown survey) goes through World::riverDistance or
// crownsurvey::riverField, and both ask here, so they all see the same river.
//
// A court no channel comes near is not bent at all, and its country is exactly what it was.
// A pure function of the world's river noise offsets: the same on the host and on every guest.
#include "cube/Noise.h"
#include "cube/WollayLands.h"
#include <algorithm>
#include <cmath>

namespace cube { namespace wollay { namespace courtbend {

// The courts' ground in a living world (the Crown plan there is fixed: WollayCrown.h crownPlan, and
// WollayPilgrims.h siteU, townPos and the Port* box; WollayPilgrims.cpp asserts that these agree).
constexpr int Courts = 2;
constexpr int FirstAlong = 288, Apart = 1024, Across = 40;
constexpr int West = -25, East = 75, Front = -17, Back = 68;
struct Court { int x0, y0, x1, y1; double cx, cy; };
inline Court court(int i)
{
    const int ox = WorldMidpoint - CrownApproach + FirstAlong + Apart * i, oy = WorldMidpoint + Across;
    return {ox + West, oy + Front, ox + East, oy + Back, ox + (West + East) * .5, oy + (Front + Back) * .5};
}

constexpr float Keep = 104.f;   // every column this near a bent court's middle is dry (its corners lie 66 out)
constexpr float Reach = 360.f;  // where the bend ends and the country is its own again
constexpr int Margin = 30;      // a channel this near the terrace is one that would cut it
constexpr float Channel = .045f; // Alpha digs under .02; marsh country widens that, and the banks reach on
constexpr float DryLift = .06f; // the terrace itself is lifted dry whatever the bend left
constexpr int DryReach = 28;

// Alpha's own river term at a point (World::riverDistance's first lines, for a point between columns).
inline float alpha(const int off[4], double x, double y)
{
    float river = float(std::fabs(noise(off[2] + x * 0.01, off[3] + y * 0.01) * 0.1f +
                                  noise(off[0] + x * 0.001, off[1] + y * 0.001)));
    river *= (noise(x * 0.001, y * 0.001) + 1.0f) * 0.1f + 0.8f;
    return river;
}

struct Bend { bool active = false; double ax = 0., ay = 0.; }; // the anchor: the dry spot the court reads
struct Plan { Bend court[Courts]; };

// One world's bends. The field is read on an eight-block grid about each court: a channel within Margin
// of the terrace makes the bend, and the anchor is the grid point within 72 blocks of the middle whose
// surroundings (40 blocks round it) lie highest in the field, which is to say farthest from water.
inline Plan survey(const int off[4])
{
    constexpr int Step = 8, Half = 14, Side = 2 * Half + 1, Seek = 9, Round = 5;
    Plan plan;
    for (int i = 0; i < Courts; ++i) {
        const Court c = court(i);
        float grid[Side * Side];
        bool threat = false;
        for (int gy = -Half; gy <= Half; ++gy)
            for (int gx = -Half; gx <= Half; ++gx) {
                const double x = c.cx + gx * Step, y = c.cy + gy * Step;
                const float f = alpha(off, x, y);
                grid[(gy + Half) * Side + gx + Half] = f;
                if (f < Channel && x >= c.x0 - Margin && x <= c.x1 + Margin && y >= c.y0 - Margin && y <= c.y1 + Margin)
                    threat = true;
            }
        if (!threat) continue;
        float best = -1.f;
        int bx = 0, by = 0;
        for (int gy = -Seek; gy <= Seek; ++gy)
            for (int gx = -Seek; gx <= Seek; ++gx) {
                if (gx * gx + gy * gy > Seek * Seek) continue;
                float least = 1.e9f;
                for (int oy = -Round; oy <= Round; ++oy)
                    for (int ox = -Round; ox <= Round; ++ox)
                        if (ox * ox + oy * oy <= Round * Round)
                            least = (std::min)(least, grid[(gy + oy + Half) * Side + gx + ox + Half]);
                if (least > best) { best = least; bx = gx; by = gy; }
            }
        plan.court[i].active = true;
        plan.court[i].ax = c.cx + bx * Step;
        plan.court[i].ay = c.cy + by * Step;
    }
    return plan;
}

// The running world's bends (each thread keeps the last world's; a few thousand noise reads to make).
inline const Plan &plan(const int off[4])
{
    struct Memo { bool known = false; int off[4]{}; Plan plan; };
    thread_local Memo memo;
    if (!memo.known || memo.off[0] != off[0] || memo.off[1] != off[1] || memo.off[2] != off[2] || memo.off[3] != off[3]) {
        memo.plan = survey(off);
        for (int i = 0; i < 4; ++i) memo.off[i] = off[i];
        memo.known = true;
    }
    return memo.plan;
}

// Where a column of a bent court's country reads the field, and how much the warp draws the country out
// there (sampled blocks for each block walked outward).
inline void warp(const Court &c, const Bend &b, double dx, double dy, double r, double &sx, double &sy, float &stretch, float &out)
{
    const double k = Keep / Reach;
    const double s = r <= Keep ? 0. : (r - Keep) / (Reach - Keep);
    out = float(s);
    const double tau = (1. + k) * s - k * s * s; // 0 at Keep, 1 at Reach, and there as steep as the open country
    // The rim point this column looks out to (straight out from the middle; due east from the middle itself).
    const double ex = r > 1.e-6 ? c.cx + dx * (Reach / r) : c.cx + Reach, ey = r > 1.e-6 ? c.cy + dy * (Reach / r) : c.cy;
    sx = b.ax + (ex - b.ax) * tau;
    sy = b.ay + (ey - b.ay) * tau;
    stretch = float(std::hypot(ex - b.ax, ey - b.ay) * ((1. + k) - 2. * k * s) / (Reach - Keep));
}

// Alpha's river term for a column that a court's bend moves, and the lift that keeps the terrace itself
// dry. False for every other column (and for every column of a world whose courts no channel comes near):
// the caller then reads the field as it always did.
inline bool bent(const int off[4], int x, int y, float &river, float &lift)
{
    for (int i = 0; i < Courts; ++i) {
        const Court c = court(i);
        const double dx = x - c.cx, dy = y - c.cy;
        if (std::fabs(dx) >= Reach || std::fabs(dy) >= Reach) continue;
        const double r = std::sqrt(dx * dx + dy * dy);
        if (r >= Reach) return false;
        const Bend &b = plan(off).court[i];
        if (!b.active) return false;
        double sx, sy;
        float stretch, out;
        warp(c, b, dx, dy, r, sx, sy, stretch, out);
        // The warp draws the country out, which would narrow a channel that runs round the court; the
        // field is eased by the root of that so the river keeps most of its width in the bend. The easing
        // fades to nothing at the rim, where the field is Alpha's own again.
        river = alpha(off, sx, sy) / (1.f + (std::sqrt((std::max)(1.f, stretch)) - 1.f) * (1.f - out));
        const int d = (std::max)({0, c.x0 - x, x - c.x1, c.y0 - y, y - c.y1});
        lift = d < DryReach ? DryLift * (1.f - float(d) / float(DryReach)) : 0.f;
        return true;
    }
    return false;
}

} } } // namespace cube::wollay::courtbend
