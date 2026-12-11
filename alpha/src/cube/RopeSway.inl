// Swaying rope bridges (2.2.17b, the player after 2.2.16: "the wooden rope bridges ... it sags in the middle
// obviously like a regular bridge, and it can sway gently and stuff").
//
// Included by GameControllerRender.cpp inside namespace cube, after NovaShadows.inl. The terrain is
// static voxels and the walk must stay put, so only the drawing moves: each frame, set() hands the
// world vertex shader up to six rope spans near the camera (VS constants c84-c102, Zone::m_ropeSpans
// from OrdinaryRoads.h ropeSpans) and the shader swings every vertex standing on such a span (the
// planks, nets, hand lines, and the travellers and creatures on them) a little from side to side,
// rolling and bobbing, nothing at the anchors and the most at midspan (WorldVertexShader.hlsl
// ropeSway). The blocks, collision and the camera do not move: the sway is at most 0.42 of a block.
// set() runs before shadows::prepare, so the shadow casters sway with the bridge; off() ends it
// with the world pass, so the interface, previews and inventory models are untouched.

namespace rope_sway {
namespace {
enum { Slots = 6, FirstRegister = 84, Registers = 1 + 3 * Slots };
const double PeriodMs = 7000.0;   // one slow swing; the bob runs at twice the rate
const double Reach = 160.0;       // spans whose centre line passes this close to the camera
}

inline void off(IDirect3DDevice9 *device)
{
    const float none[Registers][4] = {};
    device->SetVertexShaderConstantF(FirstRegister, none[0], Registers);
}

inline void set(GameController &g)
{
    IDirect3DDevice9 *device = g.m_device;
    float c[Registers][4] = {};
    World &w = g.m_world;
    if (g.m_drawPlayerOnly || !g.m_player || !w.m_livingGeography) {
        off(device);
        return;
    }
    const double ex = double(g.m_cameraPosition[0].raw) / FixedUnitsPerBlock;
    const double ey = double(g.m_cameraPosition[1].raw) / FixedUnitsPerBlock;
    const double ox = double(g.m_drawOriginX.raw) / FixedUnitsPerBlock;
    const double oy = double(g.m_drawOriginY.raw) / FixedUnitsPerBlock;
    struct Pick { const bridge::RopeSpan *span; double distance; };
    Pick picks[Slots];
    int count = 0;
    const int zx = int(ex) / BlocksPerZone, zy = int(ey) / BlocksPerZone;
    for (int i = -1; i <= 1; ++i) for (int j = -1; j <= 1; ++j) {
        Zone *zone = w.zone(zx + i, zy + j);
        if (!zone) continue;
        for (const auto &rope : zone->m_ropeSpans) {
            // The distance from the camera to the span's centre line.
            const double abx = rope.bx - rope.ax, aby = rope.by - rope.ay;
            const double length2 = (std::max)(1.0, abx * abx + aby * aby);
            const double t = std::clamp(((ex - rope.ax) * abx + (ey - rope.ay) * aby) / length2, 0.0, 1.0);
            const double dx = rope.ax + t * abx - ex, dy = rope.ay + t * aby - ey;
            const double distance = std::sqrt(dx * dx + dy * dy);
            if (distance > Reach) continue;
            // A span crossing several zones is listed by each of them.
            bool known = false;
            for (int k = 0; k < count && !known; ++k)
                known = std::fabs(picks[k].span->ax - rope.ax) < .5 && std::fabs(picks[k].span->ay - rope.ay) < .5 &&
                        std::fabs(picks[k].span->bx - rope.bx) < .5 && std::fabs(picks[k].span->by - rope.by) < .5;
            if (known) continue;
            if (count < Slots) picks[count++] = {&rope, distance};
            else {
                int farthest = 0;
                for (int k = 1; k < count; ++k) if (picks[k].distance > picks[farthest].distance) farthest = k;
                if (distance < picks[farthest].distance) picks[farthest] = {&rope, distance};
            }
        }
    }
    if (!count) {
        off(device);
        return;
    }
    const unsigned long long now = GetTickCount64();
    const double turn = double(now % (unsigned long long)PeriodMs) / PeriodMs;
    c[0][0] = float(turn * 6.283185307179586);
    c[0][1] = 1.f;
    for (int k = 0; k < count; ++k) {
        const bridge::RopeSpan &rope = *picks[k].span;
        const double length = std::hypot(rope.bx - rope.ax, rope.by - rope.ay);
        // Longer spans swing further: a tenth of a block on a short one, at most 0.42 on a long one.
        const float amplitude = float(std::clamp(.06 + length / 650.0, .10, .42));
        // Each span keeps its own phase, so two bridges in view never swing in step.
        const long long ka = static_cast<long long>(std::floor(rope.ax)), kb = static_cast<long long>(std::floor(rope.ay)),
                        kc = static_cast<long long>(std::floor(rope.bx));
        const unsigned key = unsigned((ka * 73856093LL) ^ (kb * 19349663LL) ^ (kc * 83492791LL));
        const float phase = float((key % 6283u) / 1000.0);
        float *a = c[1 + k], *b = c[1 + Slots + k], *s = c[1 + 2 * Slots + k];
        // Draw space; a road cell's centre is half a block in from its corner (OrdinaryRoads.h lay).
        a[0] = float(rope.ax + ox + .5); a[1] = float(rope.ay + oy + .5); a[2] = float(rope.az); a[3] = float(rope.bx + ox + .5);
        b[0] = float(rope.by + oy + .5); b[1] = float(rope.bz); b[2] = float(rope.sag); b[3] = float(rope.half);
        s[0] = amplitude; s[1] = phase;
    }
    device->SetVertexShaderConstantF(FirstRegister, c[0], Registers);
}
}
