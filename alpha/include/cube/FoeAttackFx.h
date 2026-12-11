// Patch 701: enemy attacks as real things, client side (the player, 2026-12-06: "for EVERY SINGLE enemy special attack,
// you have this just transparent overlay thing to show where it is and to show the 'attack'. I hate that, if they
// have an attack, make it an actual effect, not just a transparent overlay. Like if it's a mud sink pit special
// attack or something where it slows you down, have it spit or throw a ball of mud to that spot, and then make that
// spot of the ground all muddy, not just a glowing overlay. Do it for every single attack." and "a lot of enemy
// attacks where they throw stuff aren't smooth animations. They're all choppy. Fix that for all attacks.").
//
// Included by FoeTelegraphFx.h (after its helpers; inside nothing). Every host packet names what the attack is made
// of (tell::Stuff), and this file builds it out of that stuff:
//   - stir():   the wind-up of a ground attack. The ground itself gives it away: pebbles hop and cracks open for a
//               stone blow, mud bubbles, embers and glowing cracks rise for fire, frost creeps, shadow seeps up.
//               Most of it happens along the rim of the danger, so the shape reads without any outline.
//   - burst():  the landing. The whole shape comes up in that stuff: stone spikes, mud gouts, flame tongues, ice
//               shards, roots that hold, shadow tendrils, lightning strokes (RisePart, drawn every frame).
//   - fly():    anything thrown, spat or shot (FlightPart). One packet at the release; the client flies it along its
//               whole arc every frame, tumbling or aligned to its path, with a trail of its own stuff.
//   - Patch:    what an attack leaves behind (a mud puddle, burning ground, a frost sheet, a web, a cloud) and every
//               prop the host moves (boulders, bombs, bubbles, drones, orbs). Kept between the host's refreshes and
//               moved smoothly to where the host last put it; drawn every frame as the stuff itself, never a tinted
//               overlay with an outline.
//   - spray():  a breath, a gust, a cry or a cough leaving the mouth.
//   - Cord:     a drain, a healing thread or a pull, drawn between the two bodies every frame.
// Client only; its own xorshift, no rand(). Attack effects are part of reading a fight, so they do not follow the
// Particle effects option (which scales the ambient effects of NovaFx.inl).
#pragma once
#include "cube/NovaFxIds.h"
#include <vector>

namespace cube {
namespace tell {
namespace afx {

typedef plasma::Vector<3, float> V3;
typedef plasma::Vector<4, float> V4;
// The client's own particle types of this file (after tell::DecalPart).
constexpr int FlightPart = 0x46540003, PatchPart = 0x46540004, RisePart = 0x46540005, CordPart = 0x46540006;
inline bool mine(int type) { return type >= FlightPart && type <= CordPart; }

struct Rng {
    unsigned s = 0x7f4a7c15u;
    unsigned next()
    {
        s ^= s << 13;
        s ^= s >> 17;
        s ^= s << 5;
        return s;
    }
    float unit() { return float(next() >> 8) * (1.f / 16777216.f); }
    float range(float a, float b) { return a + (b - a) * unit(); }
    float sign() { return (next() & 256) ? 1.f : -1.f; }
};
inline Rng &rng()
{
    static Rng r;
    return r;
}
// A stable 0..1 from a seed and an index (what a patch looks like must not change from frame to frame).
inline float fixed01(unsigned seed, int i)
{
    unsigned h = seed * 2654435761u ^ unsigned(i + 1) * 83492791u;
    h ^= h >> 13;
    h *= 0x5bd1e995u;
    h ^= h >> 15;
    return float(h & 0xffff) / 65535.f;
}
inline V3 blend(const V3 &a, const V3 &b, float w) { return a * (1.f - w) + b * w; }
inline float ease(float t)
{
    t = std::clamp(t, 0.f, 1.f);
    return t * t * (3.f - 2.f * t);
}
inline float fract(float v) { return v - std::floor(v); }
inline Pos moved(const Pos &c, float x, float y, float z)
{
    Pos p = c;
    p[0] += Fixed(x);
    p[1] += Fixed(y);
    p[2] += Fixed(z);
    return p;
}
inline Pos moved(const Pos &c, const V3 &d) { return moved(c, d[0], d[1], d[2]); }

// ---- what each stuff looks like --------------------------------------------------------------------------------
// body: its own colour; dark: its shade or its base; hot: its highlight or its tip; glow: it gives its own light.
struct Look {
    V3 body, dark, hot;
    bool glow;
};
inline Look lookOf(int stuff, const V3 &tint, const V3 &soil)
{
    const V3 white(1.f, 1.f, 1.f);
    Look k{tint, tint * .55f, blend(tint, white, .5f), false};
    // its natural colour, pulled `share` toward the attacker's own tint
    auto set = [&](float r, float g, float b, float share, float dark, float hot, bool glow) {
        k.body = blend(V3(r, g, b), tint, share);
        k.dark = k.body * dark;
        k.hot = blend(k.body, white, hot);
        k.glow = glow;
    };
    switch (stuff) {
    case Earth:
        k.body = soil;
        k.dark = soil * .5f;
        k.hot = blend(soil, white, .16f);
        break;
    case Stone: set(.52f, .5f, .47f, .18f, .58f, .2f, false); break;
    case Mud: set(.33f, .23f, .13f, .2f, .58f, .3f, false); break;
    case Slime: set(.45f, .78f, .25f, .75f, .55f, .45f, false); break;
    case Fire:
        set(1.f, .42f, .08f, .2f, 1.f, 0.f, true);
        k.dark = V3(.09f, .07f, .06f);
        k.hot = V3(1.f, .86f, .42f);
        break;
    case Frost: set(.76f, .9f, 1.f, .18f, .7f, .7f, false); break;
    case Water: set(.3f, .55f, .85f, .3f, .62f, .6f, false); break;
    case Web: set(.9f, .9f, .86f, .1f, .72f, .6f, false); break;
    case Spore: set(.6f, .74f, .3f, .6f, .6f, .4f, false); break;
    case Dust: set(.72f, .64f, .48f, .3f, .7f, .25f, false); break;
    case Smoke: set(.3f, .3f, .32f, .1f, .5f, .2f, false); break;
    case Ink:
        set(.06f, .05f, .1f, .05f, .4f, .0f, false);
        k.hot = V3(.2f, .16f, .3f);
        break;
    case Shadow:
        set(.38f, .14f, .55f, .35f, .3f, .0f, true);
        k.hot = blend(k.body, V3(.85f, .6f, 1.f), .7f);
        break;
    case Arcane: set(.6f, .4f, 1.f, .7f, .4f, .6f, true); break;
    case Spark: set(.6f, .82f, 1.f, .3f, .6f, .85f, true); break;
    case Wind: set(.85f, .88f, .85f, .1f, .8f, .5f, false); break;
    case Sound: set(.95f, .93f, .85f, .15f, .8f, .5f, false); break;
    case Thorn:
        set(.3f, .42f, .16f, .25f, 1.f, .0f, false);
        k.dark = V3(.24f, .17f, .1f);
        k.hot = blend(k.body, V3(.6f, .78f, .3f), .6f);
        break;
    case Crystal: set(.6f, .85f, .95f, .6f, .62f, .6f, false); break;
    case Bone: set(.88f, .84f, .72f, .1f, .68f, .4f, false); break;
    case Sting:
        set(.26f, .2f, .12f, .2f, .6f, .0f, false);
        k.hot = V3(.9f, .8f, .3f);
        break;
    default: break;
    }
    return k;
}
// The colour of the ground under a point (an earth blow throws the ground's own colour).
template <class G>
V3 soilAt(G &g, const Pos &p)
{
    const int x = int(p[0]), y = int(p[1]), z = int(std::floor(float(p[2])));
    for (int h = z + 1; h >= z - 4; --h) {
        const Block b = g.m_world.getBlock(x, y, h, nullptr);
        if (b.isSolid())
            return V3(float(b.color[0]) / 255.f, float(b.color[1]) / 255.f, float(b.color[2]) / 255.f);
    }
    return V3(.42f, .34f, .25f);
}
template <class G>
float lightAt(G &g, const Pos &p, float lift = 1.f)
{
    return std::clamp(g.m_world.cubeLight(int(p[0]), int(p[1]), int(std::floor(float(p[2]) + lift)), 0, 0) / 255.f, .22f, 1.f);
}
template <class G>
Pos grounded(G &g, const Pos &p, float lift = 0.f)
{
    Pos q = p;
    q[2] = Fixed(groundAt(g.m_world, p) - .035f + lift);
    return q;
}
template <class G>
void glowAt(G &g, const Pos &at, const V3 &color, float radius, int ms)
{
    if (g.m_lights.size() > 150)
        return;
    Light l;
    l.position = at;
    const float peak = (std::max)(color[0], (std::max)(color[1], color[2]));
    l.color = peak > .8f ? color * (.8f / peak) : color;
    l.radius = (std::min)(radius, 10.f);
    l.age = 0;
    l.duration = ms;
    g.m_lights.push_back(l);
}

// ---- loose particles (NovaFxIds.h kinds, drawn by fx::draw) -----------------------------------------------------
template <class G>
Particle *emit(G &g, int type, const Pos &at, const V3 &velocity, const V3 &rgb, bool glow, float size, int life,
               int delay = 0)
{
    if (g.m_particles.size() > 3600u)
        return nullptr;
    Rng &r = rng();
    Particle p;
    p.type = type;
    p.age = -delay;
    p.lifetime = life;
    p.position = p.startPosition = at;
    p.velocity = velocity;
    p.color = V4(rgb[0], rgb[1], rgb[2], glow ? 4.f : 1.f);
    // A puff of dust, smoke, breath or steam grows two to three times as it fades (NovaFx.inl) and is see-through:
    // it starts small here, so an attack never hangs a block-sized pale box in the air.
    p.size = type == fx::Dust || type == fx::Smoke || type == fx::Breath || type == fx::Steam ? (std::min)(size, .3f) : size;
    p.rotation = V3(r.range(0.f, 90.f), r.range(0.f, 90.f), r.range(0.f, 360.f));
    p.spin = V3(r.range(-60.f, 60.f), r.range(-60.f, 60.f), r.range(-90.f, 90.f));
    p.motionDisabled = 0;
    p.collidesWithBlocks = false;
    g.m_particles.push_front(p);
    return &g.m_particles.front();
}
// Laid flat where it was made (a crack, a ripple, a scorch).
inline void laid(Particle *p)
{
    if (!p)
        return;
    p->rotation[0] = p->rotation[1] = 0.f;
    p->spin = V3(0.f, 0.f, 0.f);
    p->motionDisabled = 1;
}
inline void lands(Particle *p)
{
    if (p)
        p->collidesWithBlocks = true;
}
inline V3 flung(float out, float up, float angle) { return V3(std::cos(angle) * out, std::sin(angle) * out, up); }

// ---- the shape of a danger -------------------------------------------------------------------------------------
struct Area {
    int shape = Circle;
    Pos c{0, 0, 0};
    float size = 1.f, extra = 0.f, heading = 0.f;
};
inline float areaOf(const Area &a)
{
    switch (a.shape) {
    case Ring: return 3.14159f * (a.size * a.size - a.extra * a.extra);
    case Arc: return a.extra * a.size * a.size;
    case Line: return 2.f * a.extra * a.size;
    default: return 3.14159f * a.size * a.size;
    }
}
// A random point of the shape: on its rim (where the danger stops) or anywhere inside. `out`: the direction away
// from the middle there (radians).
inline void pointIn(const Area &a, bool rim, float &x, float &y, float &out)
{
    Rng &r = rng();
    switch (a.shape) {
    case Line: {
        float along = r.unit() * a.size, side = r.range(-a.extra, a.extra);
        if (rim) {
            if (r.unit() < a.extra / (a.extra + a.size))
                along = r.unit() < .5f ? 0.f : a.size;
            else
                side = r.sign() * a.extra;
        }
        const float cx = std::cos(a.heading), cy = std::sin(a.heading);
        x = cx * along - cy * side;
        y = cy * along + cx * side;
        out = a.heading + (side >= 0.f ? 1.5708f : -1.5708f);
        return;
    }
    case Arc: {
        float d = a.size * std::sqrt(r.unit()), angle = a.heading + r.range(-a.extra, a.extra);
        if (rim) {
            if (r.unit() < .6f)
                d = a.size * r.range(.93f, 1.f);
            else
                angle = a.heading + r.sign() * a.extra;
        }
        x = std::cos(angle) * d;
        y = std::sin(angle) * d;
        out = angle;
        return;
    }
    case Ring: {
        const float inner = std::clamp(a.extra, 0.f, a.size - .2f);
        float d = std::sqrt(inner * inner + (a.size * a.size - inner * inner) * r.unit());
        if (rim)
            d = r.unit() < .65f || inner < .4f ? a.size * r.range(.94f, 1.f) : inner * r.range(1.f, 1.06f);
        out = r.unit() * 6.2831853f;
        x = std::cos(out) * d;
        y = std::sin(out) * d;
        return;
    }
    default: {
        const float d = rim ? a.size * r.range(.92f, 1.f) : a.size * std::sqrt(r.unit());
        out = r.unit() * 6.2831853f;
        x = std::cos(out) * d;
        y = std::sin(out) * d;
        return;
    }
    }
}
// The i-th of n points spread evenly over the shape (what bursts up fills it without clumps). `away`: 0 at the
// middle (or the start of a lane) .. 1 at the edge: the burst rolls outward.
inline void spreadIn(const Area &a, int i, int n, float turn, float &x, float &y, float &away)
{
    const float s = (float(i) + .5f) / float((std::max)(1, n));
    switch (a.shape) {
    case Line: {
        const float along = a.size * s, side = a.extra * (2.f * fract(float(i) * .618034f + turn) - 1.f) * .85f;
        const float cx = std::cos(a.heading), cy = std::sin(a.heading);
        x = cx * along - cy * side;
        y = cy * along + cx * side;
        away = s;
        return;
    }
    case Arc: {
        const float d = a.size * std::sqrt(s), angle = a.heading + a.extra * (2.f * fract(float(i) * .618034f + turn) - 1.f) * .92f;
        x = std::cos(angle) * d;
        y = std::sin(angle) * d;
        away = d / (std::max)(.1f, a.size);
        return;
    }
    case Ring: {
        const float inner = std::clamp(a.extra, 0.f, a.size - .2f);
        const float d = std::sqrt(inner * inner + (a.size * a.size - inner * inner) * s), angle = float(i) * 2.399963f + turn * 6.28f;
        x = std::cos(angle) * d;
        y = std::sin(angle) * d;
        away = (d - inner) / (std::max)(.1f, a.size - inner);
        return;
    }
    default: {
        const float d = a.size * std::sqrt(s) * .94f, angle = float(i) * 2.399963f + turn * 6.28f;
        x = std::cos(angle) * d;
        y = std::sin(angle) * d;
        away = d / (std::max)(.1f, a.size);
        return;
    }
    }
}

// ---- what comes up out of the ground (RisePart) -----------------------------------------------------------------
enum RiseForm { Spike, Facet, Gout, Flame, Tendril, Pillar, Root };
inline int formOf(int stuff)
{
    switch (stuff) {
    case Crystal: case Frost: return Facet;
    case Mud: case Slime: case Water: case Ink: case Spore: return Gout;
    case Fire: return Flame;
    case Shadow: return Tendril;
    case Arcane: case Spark: return Pillar;
    case Thorn: case Web: return Root;
    default: return Spike;
    }
}
inline int riseMs(int form) { return form == Root ? 190 : form == Flame ? 90 : form == Tendril ? 160 : 120; }
// One thing standing up at `base` (on the ground): `height` tall, staying `holdMs` before it goes back down.
template <class G>
void rise(G &g, const Pos &base, int stuff, const Look &k, float height, float width, int holdMs, int delay, float lean)
{
    const int form = formOf(stuff);
    Particle p;
    p.type = RisePart;
    p.age = -delay;
    p.motionDisabled = 1;
    p.position = p.startPosition = base;
    p.size = (std::max)(.3f, height);
    p.color = V4(k.body[0], k.body[1], k.body[2], k.glow ? 4.f : 1.f);
    p.velocity = k.hot; // (it never moves: the tip's colour rides here)
    p.spin = V3(float(stuff), width, float(holdMs));
    p.rotation = V3(lean, rng().range(0.f, 6.28f), rng().range(0.f, 360.f));
    p.lifetime = form == Gout ? 420 + holdMs : riseMs(form) + holdMs + (form == Flame ? 320 : form == Root ? 380 : 260);
    g.m_particles.push_front(p);
}

// ---- the pen of the things drawn every frame --------------------------------------------------------------------
// Everything is drawn relative to an anchor (the world is a long way from zero; offsets stay small and exact).
template <class G>
struct Pen {
    G &g;
    const plasma::Matrix<float> &view;
    const V4 &tint;
    float x, y, z;
    float light = 1.f;
    Pen(G &game, const plasma::Matrix<float> &v, const V4 &t, const Pos &anchor)
        : g(game), view(v), tint(t), x(float(anchor[0] + game.m_drawOriginX)), y(float(anchor[1] + game.m_drawOriginY)),
          z(float(anchor[2]))
    {}
    void ink(const V3 &rgb, bool glow = false, float alpha = 1.f)
    {
        g.m_shader->setAlpha(alpha);
        g.m_shader->setMaterialColor(V4(rgb[0] * tint[0], rgb[1] * tint[1], rgb[2] * tint[2], glow ? 14.f : light));
    }
    void put(plasma::Matrix<float> &m)
    {
        g.m_shader->setMatrices(m, view, g.m_projectionMatrix);
        g.m_cubeSprite->draw();
    }
    // A box centred at the offset.
    void box(float px, float py, float pz, float sx, float sy, float sz, float yaw = 0.f, float pitch = 0.f, float roll = 0.f)
    {
        plasma::Matrix<float> m;
        m.identity();
        m.translate(x + px, y + py, z + pz);
        if (yaw != 0.f)
            m.rotateZ(yaw);
        if (pitch != 0.f)
            m.rotateX(pitch);
        if (roll != 0.f)
            m.rotateY(roll);
        m.scale(sx, sy, sz);
        m.translate(-.5f, -.5f, -.5f);
        put(m);
    }
    // A box standing on the offset.
    void slab(float px, float py, float pz, float sx, float sy, float sz, float yaw = 0.f)
    {
        box(px, py, pz + sz * .5f, sx, sy, sz, yaw);
    }
    // A flat eight-sided plate lying on the offset (two squares, one turned).
    void plate(float px, float py, float pz, float across, float thick, float yaw)
    {
        slab(px, py, pz, across, across, thick, yaw);
        slab(px, py, pz, across, across, thick, yaw + 45.f);
    }
    // A bar between two offsets.
    void bar(const V3 &a, const V3 &b, float thick)
    {
        const V3 d = b - a;
        const float len = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
        if (len < .002f)
            return;
        plasma::Matrix<float> m;
        m.identity();
        m.translate(x + (a[0] + b[0]) * .5f, y + (a[1] + b[1]) * .5f, z + (a[2] + b[2]) * .5f);
        m.rotateTowards(V3(0.f, 1.f, 0.f), d * (1.f / len));
        m.scale(thick, len * 1.04f, thick);
        m.translate(-.5f, -.5f, -.5f);
        put(m);
    }
    // One of Alpha's models, `span` blocks across its longest side; `foot`: standing on the offset.
    void sprite(int slot, float px, float py, float pz, float span, float yaw, float pitch, float roll, bool foot, const V3 &rgb)
    {
        auto *model = g.m_world.m_spriteManager.sprite(slot);
        if (!model || model->sizeX() <= 0)
            return;
        const float k = span / float((std::max)({model->sizeX(), model->sizeY(), model->sizeZ()}));
        plasma::Matrix<float> m;
        m.identity();
        m.translate(x + px, y + py, z + pz);
        m.rotateZ(yaw);
        m.rotateX(pitch);
        if (roll != 0.f)
            m.rotateY(roll);
        m.scale(k, k, k);
        m.translate(-model->sizeX() * .5f, -model->sizeY() * .5f, foot ? 0.f : -model->sizeZ() * .5f);
        g.m_shader->setMatrices(m, view, g.m_projectionMatrix);
        g.m_shader->setAlpha(1.f);
        g.m_shader->setMaterialColor(V4(rgb[0] * tint[0], rgb[1] * tint[1], rgb[2] * tint[2], 1.f));
        model->draw();
    }
    void end()
    {
        g.m_shader->setAlpha(1.f);
        g.m_shader->setMaterialColor(V4(1.f, 1.f, 1.f, 1.f));
    }
};

template <class G>
void drawRise(G &g, const Particle &p, const plasma::Matrix<float> &view, const V4 &tint)
{
    const int stuff = int(p.spin[0]), form = formOf(stuff), hold = int(p.spin[2]);
    const float width = p.spin[1], age = float(p.age);
    const int up = riseMs(form);
    float env = 1.f, fade = 1.f;
    if (form == Gout) {
        env = std::pow(std::sin(3.14159f * std::clamp(age / float((std::max)(1, p.lifetime)), 0.f, 1.f)), .65f);
    } else if (p.age < up) {
        const float a = 1.f - age / float(up);
        env = 1.f - a * a;
    } else if (p.age > up + hold) {
        const float b = std::clamp((age - float(up + hold)) / float((std::max)(1, p.lifetime - up - hold)), 0.f, 1.f);
        env = 1.f - b * b;
        fade = 1.f - b;
    }
    const float h = p.size * env;
    if (h < .03f)
        return;
    Pen<G> pen(g, view, tint, p.position);
    pen.light = lightAt(g, p.position);
    const bool glow = p.color[3] > 1.f;
    const V3 body(p.color[0], p.color[1], p.color[2]), hot = p.velocity, dark = body * .6f;
    plasma::Matrix<float> base;
    base.identity();
    base.translate(pen.x, pen.y, pen.z);
    base.rotateZ(p.rotation[2]);
    base.rotateX(p.rotation[0]);
    // a piece of the column: from z0 up `len`, `w` across, turned and pushed aside
    auto seg = [&](float sx, float sy, float z0, float w, float len, float turn) {
        plasma::Matrix<float> m = base;
        m.translate(sx, sy, z0);
        if (turn != 0.f)
            m.rotateZ(turn);
        m.scale(w, w, len);
        m.translate(-.5f, -.5f, 0.f);
        pen.put(m);
    };
    const float phase = p.rotation[1];
    switch (form) {
    case Facet: {
        // a shard of ice or crystal: a shaft, a turned facet over it, a bright tip, and a smaller shard beside it
        pen.ink(body, glow, .95f);
        seg(0.f, 0.f, 0.f, width, h * .62f, 0.f);
        seg(0.f, 0.f, 0.f, width * .78f, h * .7f, 45.f);
        pen.ink(hot, glow, .95f);
        seg(0.f, 0.f, h * .62f, width * .5f, h * .26f, 45.f);
        seg(0.f, 0.f, h * .86f, width * .24f, h * .14f, 0.f);
        pen.ink(dark, glow, .95f);
        seg(width * .7f, width * .2f, 0.f, width * .5f, h * .4f, 30.f);
        break;
    }
    case Gout: {
        // a gout of mud, slime or water thrown up and falling back: three blobs and a head
        for (int k = 0; k < 3; ++k) {
            const float wob = 1.f + .16f * std::sin(age * .021f + phase + float(k) * 1.7f);
            pen.ink(k == 0 ? dark : body, glow);
            seg(0.f, 0.f, h * .3f * float(k), width * (1.f - .22f * float(k)) * wob, h * .34f, float(k) * 28.f);
        }
        pen.ink(blend(body, hot, .5f), glow);
        seg(0.f, 0.f, h * .9f, width * .62f, width * .55f, 45.f);
        break;
    }
    case Flame: {
        // a tongue of fire: red at the root, orange, a yellow tip that licks about
        const float lick = std::sin(age * .034f + phase), lick2 = std::sin(age * .052f + phase * 2.f);
        const float tall = h * (1.f + .16f * lick);
        pen.ink(V3(1.f, .32f, .07f), true, fade);
        seg(0.f, 0.f, 0.f, width, tall * .42f, 0.f);
        pen.ink(V3(1.f, .58f, .13f), true, fade);
        seg(lick * width * .12f, lick2 * width * .1f, tall * .3f, width * .66f, tall * .4f, 45.f);
        pen.ink(hot, true, fade);
        seg(lick * width * .26f, lick2 * width * .2f, tall * .62f, width * .34f, tall * .38f, 0.f);
        break;
    }
    case Tendril: {
        // a tendril of shadow swaying up out of the ground, a pale tip
        float sx = 0.f, sy = 0.f;
        for (int k = 0; k < 5; ++k) {
            const float sway = std::sin(age * .011f + phase + float(k) * .9f) * width * .55f * float(k);
            const float sway2 = std::cos(age * .008f + phase * 1.3f + float(k) * .7f) * width * .4f * float(k);
            pen.ink(k == 4 ? hot : blend(dark, body, float(k) * .25f), true, fade);
            seg(sx + sway * .3f, sy + sway2 * .3f, h * .2f * float(k), width * (1.f - .16f * float(k)), h * .23f, float(k) * 20.f);
            sx = sway * .3f;
            sy = sway2 * .3f;
        }
        break;
    }
    case Pillar: {
        // a thin stroke of light with sparks climbing round it
        const float flick = .8f + .2f * std::sin(age * .09f + phase);
        pen.ink(hot, true, fade);
        seg(0.f, 0.f, 0.f, width * .34f * flick, h, 0.f);
        pen.ink(body, true, fade);
        for (int k = 0; k < 4; ++k) {
            const float a = age * .012f + phase + float(k) * 1.5708f, climb = fract(age * .0021f + float(k) * .25f);
            seg(std::cos(a) * width * .7f, std::sin(a) * width * .7f, h * climb, width * .22f, width * .22f, a * 57.3f);
        }
        break;
    }
    case Root: {
        // a root or a bramble curling up: bark at the foot, green toward the tip, thorns along it
        plasma::Matrix<float> m = base;
        const float piece = h / 5.f;
        for (int k = 0; k < 5; ++k) {
            const float w = width * (1.f - .15f * float(k));
            pen.ink(k < 2 ? dark : blend(dark, body, float(k - 1) * .33f), glow);
            plasma::Matrix<float> s = m;
            s.scale(w, w, piece * 1.08f);
            s.translate(-.5f, -.5f, 0.f);
            pen.put(s);
            if (k > 0) {
                // a thorn
                pen.ink(hot, glow);
                plasma::Matrix<float> t = m;
                t.translate((k & 1) ? w * .7f : -w * .7f, 0.f, piece * .5f);
                t.rotateY((k & 1) ? 50.f : -50.f);
                t.scale(w * .9f, w * .3f, w * .3f);
                t.translate(-.5f, -.5f, -.5f);
                pen.put(t);
            }
            m.translate(0.f, 0.f, piece);
            m.rotateX(14.f + 5.f * std::sin(phase + float(k)));
            m.rotateZ(22.f);
        }
        break;
    }
    default: {
        // a spike of rock, earth or bone: three pieces narrowing to a point, a splinter beside it
        pen.ink(dark, glow);
        seg(0.f, 0.f, 0.f, width, h * .46f, 0.f);
        pen.ink(body, glow);
        seg(0.f, 0.f, h * .4f, width * .68f, h * .36f, 30.f);
        pen.ink(blend(body, hot, .6f), glow);
        seg(0.f, 0.f, h * .72f, width * .36f, h * .28f, 0.f);
        pen.ink(dark, glow);
        seg(width * .62f, -width * .3f, 0.f, width * .5f, h * .3f, 50.f);
        break;
    }
    }
    pen.end();
}

// ---- the wind-up: the ground gives the attack away --------------------------------------------------------------
// One sign of what is coming, at a point on the ground. `f`: how close the blow is (0..1).
template <class G>
void stirAt(G &g, const Pos &at, int stuff, const Look &k, float f, float out)
{
    Rng &r = rng();
    const float pick = r.unit();
    const Pos low = moved(at, 0.f, 0.f, .04f);
    switch (stuff) {
    case Mud: case Slime: case Ink:
        if (pick < .5f) { // a bubble swells and bursts: drops hop up
            for (int i = 0; i < 2; ++i)
                lands(emit(g, fx::Droplet, moved(low, 0.f, 0.f, .05f), flung(r.range(.2f, .9f), r.range(2.f, 3.6f) + f, r.unit() * 6.28f),
                           i ? k.body : k.hot, false, r.range(.09f, .16f), 480));
        } else {
            laid(emit(g, fx::Ripple, low, V3(0.f, 0.f, 0.f), pick < .8f ? k.body : k.dark, false, r.range(.3f, .6f) + .3f * f, 520));
        }
        break;
    case Water:
        if (pick < .55f)
            laid(emit(g, fx::Ripple, low, V3(0.f, 0.f, 0.f), k.hot, false, r.range(.4f, .8f) + .4f * f, 520));
        else
            emit(g, fx::Splash, moved(low, 0.f, 0.f, .1f), flung(r.range(.2f, .8f), r.range(2.2f, 3.8f), r.unit() * 6.28f), k.hot, false,
                 r.range(.07f, .12f), 420);
        break;
    case Fire:
        if (pick < .5f)
            emit(g, fx::Ember, moved(low, 0.f, 0.f, .1f), V3(r.range(-.3f, .3f), r.range(-.3f, .3f), r.range(1.4f, 3.f) + f), V3(1.f, .55f, .14f),
                 true, r.range(.07f, .11f), int(r.range(420.f, 760.f)));
        else if (pick < .82f)
            laid(emit(g, fx::Crack, low, V3(0.f, 0.f, 0.f), V3(1.f, .45f + .3f * f, .1f), true, r.range(.45f, .8f) + .5f * f, 420));
        else
            emit(g, fx::Smoke, moved(low, 0.f, 0.f, .3f), V3(0.f, 0.f, r.range(.7f, 1.2f)), V3(.2f, .18f, .17f), false, r.range(.25f, .4f), 700);
        break;
    case Frost: case Crystal:
        if (pick < .45f)
            emit(g, fx::Mote, moved(low, 0.f, 0.f, r.range(.1f, .5f)), V3(r.range(-.2f, .2f), r.range(-.2f, .2f), r.range(.2f, .7f)),
                 V3(.9f, .97f, 1.f), true, r.range(.05f, .08f), int(r.range(380.f, 620.f)));
        else if (pick < .8f)
            laid(emit(g, fx::Crack, low, V3(0.f, 0.f, 0.f), k.hot, false, r.range(.5f, .9f) + .5f * f, 520));
        else if (stuff == Frost)
            emit(g, fx::Breath, moved(low, 0.f, 0.f, .25f), V3(r.range(-.2f, .2f), r.range(-.2f, .2f), .35f), V3(.9f, .96f, 1.f), false,
                 r.range(.3f, .5f), 620);
        else
            rise(g, at, stuff, k, r.range(.18f, .34f) + .2f * f, .12f, 120, 0, r.range(-14.f, 14.f));
        break;
    case Shadow: case Arcane:
        if (pick < .55f)
            emit(g, fx::Mote, moved(low, 0.f, 0.f, .1f), V3(r.range(-.15f, .15f), r.range(-.15f, .15f), r.range(1.f, 2.2f) + f), k.hot, true,
                 r.range(.06f, .1f), int(r.range(420.f, 700.f)));
        else if (pick < .88f)
            laid(emit(g, fx::Crack, low, V3(0.f, 0.f, 0.f), stuff == Shadow ? k.body : k.hot, true, r.range(.5f, .9f) + .6f * f, 440));
        else
            emit(g, fx::Smoke, moved(low, 0.f, 0.f, .2f), V3(0.f, 0.f, r.range(.5f, .9f)), k.dark, false, r.range(.25f, .4f), 640);
        break;
    case Spark:
        if (pick < .7f)
            emit(g, fx::Arc, moved(low, 0.f, 0.f, r.range(.1f, .5f)), V3(0.f, 0.f, 0.f), k.hot, true, r.range(.35f, .7f), 150);
        else if (Particle *b = emit(g, fx::Bolt, moved(low, 0.f, 0.f, .12f), V3(0.f, 0.f, 0.f), k.body, true, .05f, 170)) {
            b->startPosition = moved(low, r.range(-1.3f, 1.3f), r.range(-1.3f, 1.3f), .12f);
            b->motionDisabled = 1;
        }
        break;
    case Wind: case Sound: case Dust: case Smoke: case Web: {
        // the air is already moving: dust slides along the edge
        const float along = out + 1.5708f * r.sign();
        emit(g, fx::Dust, moved(low, 0.f, 0.f, r.range(.1f, .6f)), V3(std::cos(along) * r.range(1.5f, 3.5f), std::sin(along) * r.range(1.5f, 3.5f), r.range(.1f, .5f)),
             k.body, false, r.range(.2f, .36f), int(r.range(360.f, 560.f)));
        break;
    }
    case Spore:
        if (pick < .6f)
            emit(g, fx::Mote, moved(low, 0.f, 0.f, .1f), V3(r.range(-.3f, .3f), r.range(-.3f, .3f), r.range(.4f, 1.1f)), k.hot, false,
                 r.range(.06f, .1f), int(r.range(520.f, 820.f)));
        else
            emit(g, fx::Breath, moved(low, 0.f, 0.f, .25f), V3(r.range(-.2f, .2f), r.range(-.2f, .2f), .3f), k.body, false, r.range(.3f, .5f), 660);
        break;
    case Thorn:
        if (pick < .45f) // a shoot breaks the ground
            rise(g, at, Thorn, k, r.range(.2f, .4f) + .25f * f, .09f, 160, 0, r.range(-20.f, 20.f));
        else if (pick < .75f)
            laid(emit(g, fx::Crack, low, V3(0.f, 0.f, 0.f), k.dark * .7f, false, r.range(.45f, .8f) + .4f * f, 520));
        else
            lands(emit(g, fx::Shard, moved(low, 0.f, 0.f, .08f), flung(r.range(.2f, .8f), r.range(2.f, 3.4f), r.unit() * 6.28f), k.dark, false,
                       r.range(.08f, .13f), 460));
        break;
    default: // earth, stone, bone: pebbles hop, dust lifts, the ground cracks
        if (pick < .5f)
            lands(emit(g, fx::Shard, moved(low, 0.f, 0.f, .08f), flung(r.range(.2f, .9f), r.range(2.2f, 3.6f) + 1.5f * f, r.unit() * 6.28f),
                       pick < .25f ? k.body : k.dark, false, r.range(.08f, .15f), 480));
        else if (pick < .74f)
            emit(g, fx::Dust, moved(low, 0.f, 0.f, .15f), V3(r.range(-.4f, .4f), r.range(-.4f, .4f), r.range(.3f, .8f)), blend(k.body, V3(.6f, .56f, .5f), .35f),
                 false, r.range(.22f, .36f), int(r.range(420.f, 640.f)));
        else
            laid(emit(g, fx::Crack, low, V3(0.f, 0.f, 0.f), k.dark * .7f, false, r.range(.5f, .9f) + .6f * f, 520));
        break;
    }
}
// A ground attack winding up (a mark packet every ~100 ms while it does): the ground stirs in the attack's own
// stuff, mostly along the rim, harder as the blow nears. `clear`: tell::clarity (a veteran's ground says less).
template <class G>
void stir(G &g, const Area &a, int stuff, const V3 &tint, float f, float clear)
{
    const float room = areaOf(a);
    // (a very large ground, a boss's quake across a hall, gets more so it still reads as one shape)
    const int most = 11 + (std::min)(10, int(room / 100.f));
    int n = std::clamp(int(room * .1f * (.55f + .8f * f) * (.55f + .45f * clear) + 1.5f), 3, most);
    if (f < .12f)
        n = (std::min)(most + 3, n * 2); // the first moment shows the whole shape at once
    for (int i = 0; i < n; ++i) {
        float x, y, out;
        pointIn(a, i * 5 < n * 3, x, y, out);
        const Pos at = grounded(g, moved(a.c, x, y, 0.f));
        stirAt(g, at, stuff, lookOf(stuff, tint, stuff == Earth ? soilAt(g, at) : tint), f, out);
    }
}

// ---- the landing ------------------------------------------------------------------------------------------------
// What one spot of a burst throws up besides its column.
template <class G>
void throwUp(G &g, const Pos &at, int stuff, const Look &k, float force, int delay)
{
    Rng &r = rng();
    const Pos low = moved(at, 0.f, 0.f, .12f);
    switch (stuff) {
    case Mud: case Slime: case Water: case Ink:
        for (int i = 0; i < 3; ++i)
            lands(emit(g, fx::Droplet, low, flung(r.range(.6f, 2.6f) * force, r.range(3.f, 6.5f) * force, r.unit() * 6.28f),
                       i == 0 ? k.hot : i == 1 ? k.body : k.dark, false, r.range(.1f, .2f), 760, delay));
        break;
    case Fire:
        for (int i = 0; i < 3; ++i)
            emit(g, fx::Ember, low, V3(r.range(-1.2f, 1.2f), r.range(-1.2f, 1.2f), r.range(2.f, 5.f) * force), V3(1.f, r.range(.45f, .75f), .14f), true,
                 r.range(.08f, .13f), int(r.range(520.f, 900.f)), delay);
        emit(g, fx::Smoke, moved(low, 0.f, 0.f, .5f), V3(r.range(-.3f, .3f), r.range(-.3f, .3f), r.range(1.f, 1.8f)), V3(.16f, .14f, .13f), false,
             r.range(.35f, .55f), 900, delay + 120);
        break;
    case Frost: case Crystal:
        for (int i = 0; i < 2; ++i)
            lands(emit(g, fx::Shard, low, flung(r.range(.8f, 2.8f) * force, r.range(3.f, 5.5f) * force, r.unit() * 6.28f), i ? k.hot : k.body, false,
                       r.range(.09f, .16f), 700, delay));
        emit(g, fx::Mote, moved(low, 0.f, 0.f, r.range(.3f, 1.2f)), V3(r.range(-.6f, .6f), r.range(-.6f, .6f), r.range(.3f, 1.f)), V3(.92f, .98f, 1.f), true,
             r.range(.05f, .09f), int(r.range(500.f, 800.f)), delay);
        if (stuff == Frost)
            emit(g, fx::Breath, moved(low, 0.f, 0.f, .3f), V3(r.range(-.5f, .5f), r.range(-.5f, .5f), .4f), V3(.9f, .96f, 1.f), false, r.range(.4f, .7f), 800, delay);
        break;
    case Shadow: case Arcane:
        for (int i = 0; i < 2; ++i)
            emit(g, fx::Mote, low, V3(r.range(-.8f, .8f), r.range(-.8f, .8f), r.range(1.5f, 3.6f) * force), i ? k.hot : k.body, true, r.range(.07f, .12f),
                 int(r.range(480.f, 820.f)), delay);
        if (stuff == Shadow)
            emit(g, fx::Smoke, moved(low, 0.f, 0.f, .3f), V3(r.range(-.3f, .3f), r.range(-.3f, .3f), r.range(.6f, 1.2f)), k.dark, false, r.range(.3f, .5f), 800, delay);
        break;
    case Spark: {
        // a stroke of lightning down into the spot, and sparks off it
        if (Particle *b = emit(g, fx::Bolt, moved(low, r.range(-.8f, .8f), r.range(-.8f, .8f), r.range(3.2f, 5.f)), V3(0.f, 0.f, 0.f), k.hot, true, .07f, 190, delay)) {
            b->startPosition = low;
            b->motionDisabled = 1;
        }
        for (int i = 0; i < 2; ++i)
            emit(g, fx::Spark, low, flung(r.range(1.f, 3.f), r.range(2.f, 4.f), r.unit() * 6.28f), k.hot, true, r.range(.06f, .1f), 380, delay);
        break;
    }
    case Wind: case Sound: {
        const float a = r.unit() * 6.28f;
        emit(g, fx::Dust, moved(low, 0.f, 0.f, r.range(.1f, .8f)), V3(std::cos(a) * r.range(4.f, 8.f), std::sin(a) * r.range(4.f, 8.f), r.range(.3f, 1.2f)), k.body, false,
             r.range(.25f, .42f), int(r.range(320.f, 520.f)), delay);
        break;
    }
    case Dust: case Smoke: case Spore: case Web:
        for (int i = 0; i < 2; ++i)
            emit(g, stuff == Smoke ? fx::Smoke : fx::Dust, moved(low, 0.f, 0.f, r.range(.2f, .9f)), V3(r.range(-1.1f, 1.1f), r.range(-1.1f, 1.1f), r.range(.4f, 1.2f)),
                 i ? k.body : k.dark, false, r.range(.4f, .7f), int(r.range(700.f, 1100.f)), delay);
        if (stuff == Spore)
            emit(g, fx::Mote, moved(low, 0.f, 0.f, r.range(.3f, 1.f)), V3(r.range(-.5f, .5f), r.range(-.5f, .5f), r.range(.3f, .9f)), k.hot, false, r.range(.06f, .1f), 900, delay);
        break;
    default:
        for (int i = 0; i < 2; ++i)
            lands(emit(g, fx::Shard, low, flung(r.range(.8f, 3.f) * force, r.range(3.f, 6.f) * force, r.unit() * 6.28f), i ? k.body : k.dark, false,
                       r.range(.1f, .2f), 760, delay));
        emit(g, fx::Dust, moved(low, 0.f, 0.f, .3f), V3(r.range(-.8f, .8f), r.range(-.8f, .8f), r.range(.5f, 1.2f)), blend(k.body, V3(.6f, .56f, .5f), .4f), false,
             r.range(.35f, .6f), int(r.range(600.f, 950.f)), delay);
        break;
    }
}
inline bool standsUp(int stuff)
{
    return stuff != Wind && stuff != Sound && stuff != Dust && stuff != Smoke && stuff != Spark && stuff != Web;
}
// The column of one spot.
template <class G>
void column(G &g, const Pos &at, int stuff, const Look &k, float scale, int holdMs, int delay)
{
    Rng &r = rng();
    if (!standsUp(stuff))
        return;
    const int form = formOf(stuff);
    float height = r.range(.8f, 1.5f), width = r.range(.26f, .4f);
    if (form == Flame) {
        height = r.range(1.1f, 2.1f);
        width = r.range(.32f, .5f);
    } else if (form == Tendril) {
        height = r.range(1.3f, 2.4f);
        width = r.range(.16f, .24f);
    } else if (form == Pillar) {
        height = r.range(1.8f, 3.2f);
        width = r.range(.2f, .3f);
    } else if (form == Root) {
        height = r.range(1.2f, 2.1f);
        width = r.range(.14f, .22f);
    } else if (form == Gout) {
        height = r.range(.7f, 1.5f);
        width = r.range(.3f, .5f);
    } else if (form == Facet) {
        height = r.range(.8f, 1.7f);
        width = r.range(.2f, .34f);
    }
    rise(g, at, stuff, k, height * scale, width * (.6f + .4f * scale), holdMs, delay, form == Flame || form == Pillar ? 0.f : r.range(-16.f, 16.f));
}
// What the middle of a burst does, once.
template <class G>
void heart(G &g, const Pos &centre, float across, int stuff, const Look &k)
{
    const Pos low = moved(centre, 0.f, 0.f, .05f);
    const float size = std::clamp(across, .8f, 6.f);
    switch (stuff) {
    case Fire:
        laid(emit(g, fx::Scorch, low, V3(0.f, 0.f, 0.f), V3(.07f, .05f, .04f), false, size * 1.3f, 5200));
        glowAt(g, moved(centre, 0.f, 0.f, 1.f), V3(1.f, .55f, .2f), size * 1.5f + 4.f, 260);
        break;
    case Mud: case Slime: case Ink:
        laid(emit(g, fx::Crown, low, V3(0.f, 0.f, 0.f), k.body, false, size * .55f, 520));
        break;
    case Water:
        laid(emit(g, fx::Crown, low, V3(0.f, 0.f, 0.f), k.hot, false, size * .6f, 520));
        laid(emit(g, fx::Ripple, low, V3(0.f, 0.f, 0.f), k.hot, false, size, 700));
        break;
    case Arcane:
        emit(g, fx::Flash, moved(centre, 0.f, 0.f, .8f), V3(0.f, 0.f, 0.f), k.hot, true, (std::min)(1.2f, size * .4f), 220);
        glowAt(g, moved(centre, 0.f, 0.f, 1.f), k.body, size + 4.f, 240);
        break;
    case Spark:
        glowAt(g, moved(centre, 0.f, 0.f, 1.f), V3(.7f, .85f, 1.f), size + 5.f, 150);
        break;
    case Shadow:
        laid(emit(g, fx::Crack, low, V3(0.f, 0.f, 0.f), k.body, true, size * .9f, 900));
        break;
    case Frost: case Crystal:
        laid(emit(g, fx::Crack, low, V3(0.f, 0.f, 0.f), k.hot, false, size * .9f, 1600));
        break;
    case Sound:
        // a cry is a wave in the air: one pale ring rolling out
        laid(emit(g, fx::Shock, moved(centre, 0.f, 0.f, .4f), V3(0.f, 0.f, 0.f), V3(.5f, .5f, .46f), true, size, 260));
        break;
    case Wind: case Dust: case Smoke: case Spore: case Web:
        break;
    default:
        laid(emit(g, fx::Crack, low, V3(0.f, 0.f, 0.f), k.dark * .6f, false, size * .9f, 2400));
        break;
    }
}
// A ground attack lands: the shape comes up in its stuff, rolling out from the middle. holdMs: how long what came
// up stays (roots that hold someone, crystal that stands). surface: nothing stands up out of the
// ground (a breath, a spray or a sweep passed over it): only what it throws about.
template <class G>
void burst(G &g, const Area &a, int stuff, const V3 &tint, int holdMs, bool surface)
{
    const float room = areaOf(a);
    const int n = std::clamp(int(room * .36f + 2.5f), 4, 26 + (std::min)(30, int(room / 40.f)));
    const float scale = std::clamp(.55f + .09f * std::sqrt(room), .6f, 1.25f);
    const float turn = rng().unit();
    const int roll = a.shape == Line ? 150 : 110;
    Pos mid = a.c;
    if (a.shape == Line)
        mid = moved(a.c, std::cos(a.heading) * a.size * .5f, std::sin(a.heading) * a.size * .5f, 0.f);
    else if (a.shape == Arc)
        mid = moved(a.c, std::cos(a.heading) * a.size * .55f, std::sin(a.heading) * a.size * .55f, 0.f);
    mid = grounded(g, mid);
    const Look centre = lookOf(stuff, tint, stuff == Earth ? soilAt(g, mid) : tint);
    if (a.shape != Ring)
        heart(g, mid, a.shape == Line ? (std::max)(1.f, a.extra * 2.f) : a.size, stuff, centre);
    for (int i = 0; i < n; ++i) {
        float x, y, away;
        spreadIn(a, i, n, turn, x, y, away);
        const Pos at = grounded(g, moved(a.c, x + rng().range(-.25f, .25f), y + rng().range(-.25f, .25f), 0.f));
        const Look k = stuff == Earth ? lookOf(stuff, tint, soilAt(g, at)) : centre;
        const int delay = int(away * float(roll));
        if (!surface)
            column(g, at, stuff, k, scale, holdMs, delay);
        if (i % 2 == 0 || n < 10 || surface)
            throwUp(g, at, stuff, k, .8f + .3f * scale, delay);
    }
}
// The cells of a keeper's ground stroke (FoeTelegraphFx.h rebuilds its pattern): each cell is `tile` across.
template <class G>
void stirCells(G &g, const Pos &c, const std::vector<std::pair<float, float>> &cells, int stuff, const V3 &tint, float f)
{
    if (cells.empty())
        return;
    const int n = std::clamp(int(cells.size() / 5) + 3, 3, 14);
    for (int i = 0; i < n; ++i) {
        const auto &cell = cells[rng().next() % cells.size()];
        const Pos at = grounded(g, moved(c, cell.first + rng().range(-.9f, .9f), cell.second + rng().range(-.9f, .9f), 0.f));
        stirAt(g, at, stuff, lookOf(stuff, tint, stuff == Earth ? soilAt(g, at) : tint), f, rng().unit() * 6.28f);
    }
}
template <class G>
void burstCells(G &g, const Pos &c, const std::vector<std::pair<float, float>> &cells, int stuff, const V3 &tint,
                bool surface = false)
{
    if (cells.empty())
        return;
    const int stride = int(cells.size()) > 44 ? 1 + int(cells.size()) / 44 : 1;
    int k = 0;
    for (std::size_t i = rng().next() % stride; i < cells.size(); i += stride, ++k) {
        const Pos at = grounded(g, moved(c, cells[i].first + rng().range(-.5f, .5f), cells[i].second + rng().range(-.5f, .5f), 0.f));
        const Look look = lookOf(stuff, tint, stuff == Earth ? soilAt(g, at) : tint);
        const float away = std::sqrt(cells[i].first * cells[i].first + cells[i].second * cells[i].second);
        const int delay = int((std::min)(away, 16.f) * 9.f);
        if (!surface)
            column(g, at, stuff, look, 1.f, 0, delay);
        if (k % 2 == 0 || surface)
            throwUp(g, at, stuff, look, surface ? .8f : 1.f, delay);
        if (k % 6 == 0)
            heart(g, at, 1.6f, stuff, look);
    }
}

// ---- thrown, spat and shot things (FlightPart) -------------------------------------------------------------------
// The particle: startPosition = where it left, velocity = the whole way to its mark, spin = (arc, body | stuff << 8,
// a phase), color = (tint, its own size), rotation = (trail clock, out time of a lash, landed).
inline bool spans(int body) { return body == BodyLash || body == BodyBeam; }
inline bool retracts(int stuff) { return stuff != Web && stuff != Slime; } // a tongue or a chain comes back; a thread stays
template <class G>
void flyOne(G &g, int body, int stuff, const Pos &from, const V3 &delta, int ms, float size, float arc, const V3 &tint, int delay)
{
    Particle p;
    p.type = FlightPart;
    p.age = -delay;
    p.motionDisabled = 1;
    p.startPosition = from;
    p.position = spans(body) ? moved(from, delta * .5f) : from;
    p.velocity = delta;
    p.spin = V3(arc, float(body | (stuff << 8)), rng().range(0.f, 6.28f));
    p.color = V4(tint[0], tint[1], tint[2], size);
    const float length = std::sqrt(delta[0] * delta[0] + delta[1] * delta[1] + delta[2] * delta[2]);
    p.size = spans(body) ? length * .5f + 1.5f : (std::max)(.6f, size * 1.6f);
    p.rotation = V3(0.f, float(ms), 0.f);
    p.lifetime = body == BodyLash ? (retracts(stuff) ? int(float(ms) * 1.9f) + 120 : ms + 380) : body == BodyBeam ? ms + 170 : ms;
    g.m_particles.push_front(p);
}
template <class G>
void fly(G &g, int body, int stuff, const Pos &from, const V3 &delta, int ms, float size, float arc, const V3 &tint)
{
    if (body == BodyStream) {
        // a jet: a run of drops one behind another
        const int n = std::clamp(ms / 40 + 3, 5, 9);
        for (int i = 0; i < n; ++i)
            flyOne(g, BodyGlob, stuff, from, delta + V3(rng().range(-.25f, .25f), rng().range(-.25f, .25f), 0.f), ms, size * rng().range(.7f, 1.f), arc, tint, i * 36);
        return;
    }
    flyOne(g, body, stuff, from, delta, ms, size, arc, tint, 0);
}
// Where a flight is along its way (an offset from where it left) and which way it is heading.
inline V3 pathAt(const Particle &p, float u, V3 *heading = nullptr)
{
    const float arc = p.spin[0];
    V3 at = p.velocity * u;
    at[2] += arc * 4.f * u * (1.f - u);
    if (heading) {
        V3 d = p.velocity;
        d[2] += arc * 4.f * (1.f - 2.f * u);
        const float l = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
        *heading = l > .001f ? d * (1.f / l) : V3(0.f, 1.f, 0.f);
    }
    return at;
}
// How much of its lane the end of a lash is (0..1): out, a moment's hold, and back (or out and stay).
inline float lashReach(const Particle &p, int stuff)
{
    const float out = (std::max)(1.f, p.rotation[1]), age = float(p.age);
    if (age < out) {
        const float a = 1.f - age / out;
        return 1.f - a * a;
    }
    if (!retracts(stuff) || age < out + 120.f)
        return 1.f;
    return std::clamp(1.f - (age - out - 120.f) / (float(p.lifetime) - out - 120.f), 0.f, 1.f);
}
// The small splash where a flight ends (the host's own burst, puddle or blow follows it).
template <class G>
void splash(G &g, const Pos &at, int body, int stuff, const Look &k, float size)
{
    Rng &r = rng();
    if (body == BodyArrow || body == BodyStinger || body == BodyBone || body == BodyShard || body == BodyCaltrop) {
        emit(g, fx::Dust, moved(at, 0.f, 0.f, .15f), V3(0.f, 0.f, .5f), V3(.6f, .56f, .5f), false, .25f, 420);
        return;
    }
    const int n = std::clamp(int(size * 9.f), 4, 9);
    for (int i = 0; i < n; ++i) {
        const V3 out = flung(r.range(.8f, 3.f), r.range(2.f, 4.6f), r.unit() * 6.28f);
        switch (stuff) {
        case Fire: emit(g, fx::Ember, at, out * .7f, V3(1.f, r.range(.45f, .75f), .14f), true, r.range(.07f, .12f), int(r.range(420.f, 760.f))); break;
        case Frost: case Crystal: case Stone: case Earth: case Bone:
            lands(emit(g, fx::Shard, at, out, i & 1 ? k.body : k.dark, false, r.range(.08f, .15f) * (.6f + size), 620));
            break;
        case Shadow: case Arcane: emit(g, fx::Mote, at, out * .5f, i & 1 ? k.hot : k.body, true, r.range(.07f, .11f), int(r.range(380.f, 640.f))); break;
        case Spark: emit(g, fx::Spark, at, out, k.hot, true, r.range(.06f, .09f), 340); break;
        case Spore: case Dust: case Smoke: case Web: case Wind:
            emit(g, stuff == Smoke ? fx::Smoke : fx::Dust, at, out * .3f, i & 1 ? k.body : k.dark, false, r.range(.3f, .5f), int(r.range(520.f, 820.f)));
            break;
        default: lands(emit(g, fx::Droplet, at, out, i % 3 == 0 ? k.hot : i & 1 ? k.body : k.dark, false, r.range(.09f, .17f), 640)); break;
        }
    }
    if (stuff == Fire)
        glowAt(g, moved(at, 0.f, 0.f, .6f), V3(1.f, .55f, .2f), 5.f, 200);
}
// A frame of a flight (the particle loop): moves it along its path and leaves its trail. True when it is over.
template <class G>
bool stepFlight(G &g, Particle &p, int ms)
{
    if (p.age < 0)
        return false;
    const int packed = int(p.spin[1]), body = packed & 255, stuff = (packed >> 8) & 255;
    const V3 tint(p.color[0], p.color[1], p.color[2]);
    const float size = p.color[3];
    if (spans(body)) {
        if (body == BodyBeam && p.rotation[2] < .5f && float(p.age) >= p.rotation[1]) {
            // the beam lets go: sparks all along its lane
            p.rotation[2] = 1.f;
            const Look k = lookOf(stuff, tint, tint);
            for (int i = 0; i < 10; ++i) {
                const float u = rng().unit();
                emit(g, fx::Mote, moved(p.startPosition, p.velocity * u), V3(rng().range(-.8f, .8f), rng().range(-.8f, .8f), rng().range(.2f, 1.4f)), k.hot, true,
                     rng().range(.06f, .1f), int(rng().range(260.f, 480.f)));
            }
            glowAt(g, moved(p.startPosition, p.velocity * .5f), k.body, 7.f, 180);
        }
        return p.age >= p.lifetime;
    }
    const float u = std::clamp(float(p.age) / float((std::max)(1, p.lifetime)), 0.f, 1.f);
    p.position = moved(p.startPosition, pathAt(p, u));
    // its trail
    int period = 0;
    switch (stuff) {
    case Mud: case Slime: case Water: case Ink: period = 34; break;
    case Fire: period = 26; break;
    case Frost: case Crystal: case Shadow: case Arcane: case Spore: case Spark: period = 40; break;
    case Stone: case Earth: period = body == BodyBoulder ? 90 : 0; break;
    default: break;
    }
    if (body == BodyArrow || body == BodyStinger || body == BodyNet || body == BodyBone || body == BodyCaltrop)
        period = 0;
    if (period) {
        p.rotation[0] += float(ms);
        if (p.rotation[0] >= float(period)) {
            p.rotation[0] = 0.f;
            Rng &r = rng();
            const Look k = lookOf(stuff, tint, tint);
            const V3 drift(r.range(-.4f, .4f), r.range(-.4f, .4f), r.range(-.2f, .5f));
            const Pos at = moved(p.position, r.range(-.12f, .12f) * size, r.range(-.12f, .12f) * size, r.range(-.1f, .1f));
            switch (stuff) {
            case Fire:
                emit(g, fx::Ember, at, drift + V3(0.f, 0.f, .6f), V3(1.f, r.range(.45f, .8f), .14f), true, size * r.range(.18f, .3f), int(r.range(260.f, 480.f)));
                if (r.unit() < .3f)
                    emit(g, fx::Smoke, at, V3(0.f, 0.f, .7f), V3(.18f, .16f, .15f), false, size * .5f, 620);
                break;
            case Frost: case Crystal: emit(g, fx::Mote, at, drift * .5f, V3(.92f, .98f, 1.f), true, size * r.range(.12f, .2f), int(r.range(280.f, 460.f))); break;
            case Shadow: case Arcane: emit(g, fx::Mote, at, drift * .5f, r.unit() < .5f ? k.hot : k.body, true, size * r.range(.16f, .26f), int(r.range(280.f, 460.f))); break;
            case Spark: emit(g, fx::Arc, at, V3(0.f, 0.f, 0.f), k.hot, true, size * r.range(.6f, 1.f), 120); break;
            case Spore: emit(g, fx::Mote, at, drift * .4f, k.hot, false, size * r.range(.16f, .24f), int(r.range(420.f, 700.f))); break;
            case Stone: case Earth: emit(g, fx::Dust, at, drift * .3f, V3(.6f, .56f, .5f), false, size * .3f, 420); break;
            default: emit(g, fx::Droplet, at, drift, r.unit() < .5f ? k.body : k.dark, false, size * r.range(.18f, .3f), 420); break;
            }
        }
    }
    if (p.age >= p.lifetime) {
        if (p.rotation[2] < .5f) {
            p.rotation[2] = 1.f;
            const Pos end = moved(p.startPosition, p.velocity);
            splash(g, end, body, stuff, lookOf(stuff, tint, stuff == Earth ? soilAt(g, end) : tint), size);
        }
        return true;
    }
    return false;
}
template <class G>
void drawFlight(G &g, const Particle &p, const plasma::Matrix<float> &view, const V4 &tint)
{
    const int packed = int(p.spin[1]), body = packed & 255, stuff = (packed >> 8) & 255;
    const V3 own(p.color[0], p.color[1], p.color[2]);
    const float size = p.color[3], age = float(p.age), phase = p.spin[2];
    const Look k = lookOf(stuff, own, own);
    Pen<G> pen(g, view, tint, p.startPosition);
    if (body == BodyBeam) {
        // gathering as a thin line down its lane, then let go: wide and white for a moment
        const float out = (std::max)(1.f, p.rotation[1]);
        const float after = (age - out) / (std::max)(1.f, float(p.lifetime) - out);
        const float w = age < out ? size * (.1f + .12f * age / out) : size * (1.f - after * after);
        if (w > .005f) {
            const V3 zero(0.f, 0.f, 0.f);
            pen.ink(k.body, true, age < out ? .5f : .55f * (1.f - after));
            pen.bar(zero, p.velocity, w * 1.7f);
            pen.ink(blend(k.hot, V3(1.f, 1.f, 1.f), .5f), true, 1.f);
            pen.bar(zero, p.velocity, w * .7f);
        }
        pen.end();
        return;
    }
    if (body == BodyLash) {
        // a tongue, a chain or a thread: run out from the body to its end in pieces, with a little life in it
        const float reach = lashReach(p, stuff);
        const V3 end = p.velocity * reach;
        const float len = std::sqrt(end[0] * end[0] + end[1] * end[1] + end[2] * end[2]);
        if (len > .05f) {
            pen.light = lightAt(g, p.startPosition, 0.f);
            const V3 along = end * (1.f / len);
            V3 side(-along[1], along[0], 0.f);
            const float sl = std::sqrt(side[0] * side[0] + side[1] * side[1]);
            side = sl > .01f ? side * (1.f / sl) : V3(1.f, 0.f, 0.f);
            const bool chain = stuff == Stone;
            const int n = chain ? std::clamp(int(len / .42f), 2, 40) : std::clamp(int(len / .7f) + 2, 3, 14);
            const float fade = !retracts(stuff) && age > p.rotation[1] + 200.f ? std::clamp(1.f - (age - p.rotation[1] - 200.f) / 180.f, 0.f, 1.f) : 1.f;
            V3 last(0.f, 0.f, 0.f);
            for (int i = 1; i <= n; ++i) {
                const float f = float(i) / float(n);
                const float wave = std::sin(f * 3.14159f) * std::sin(age * .02f + phase + f * 5.f) * (chain ? .06f : .14f) * (1.f - .6f * reach + .4f);
                V3 pt = end * f + side * wave;
                pt[2] -= std::sin(f * 3.14159f) * (chain ? .25f : .08f) * len * .12f;
                if (chain) {
                    pen.ink(i & 1 ? k.body : k.dark, false);
                    const V3 mid = (last + pt) * .5f;
                    pen.box(mid[0], mid[1], mid[2], size * (i & 1 ? 1.5f : .7f), len / float(n) * 1.15f, size * (i & 1 ? .7f : 1.5f),
                            std::atan2(-along[0], along[1]) * 57.29578f, std::asin(std::clamp(along[2], -1.f, 1.f)) * 57.29578f);
                } else {
                    pen.ink(blend(k.dark, k.body, f), k.glow, fade);
                    pen.bar(last, pt, size * (1.f - .35f * f) * (.4f + .6f * fade));
                }
                last = pt;
            }
            // its end: the tongue's pad, the chain's hook, the thread's blob
            pen.ink(k.hot, k.glow, fade);
            pen.box(end[0], end[1], end[2], size * 1.9f, size * 1.9f, size * 1.5f, std::atan2(-along[0], along[1]) * 57.29578f + 45.f);
        }
        pen.end();
        return;
    }
    V3 heading;
    const float u = std::clamp(age / float((std::max)(1, p.lifetime)), 0.f, 1.f);
    const V3 at = pathAt(p, u, &heading);
    const float yaw = std::atan2(-heading[0], heading[1]) * 57.29578f, pitch = std::asin(std::clamp(heading[2], -1.f, 1.f)) * 57.29578f;
    pen.light = lightAt(g, p.position, 0.f);
    switch (body) {
    case BodyBoulder: pen.sprite(SpriteStone2, at[0], at[1], at[2], size * 1.8f, yaw, age * .55f, 0.f, false, blend(own, V3(1.f, 1.f, 1.f), .62f)); break;
    case BodyBomb: pen.sprite(SpriteBomb1, at[0], at[1], at[2], size * 1.7f, yaw + age * .2f, age * .35f, 0.f, false, V3(1.f, 1.f, 1.f)); break;
    case BodyEgg: pen.sprite(SpriteEgg1, at[0], at[1], at[2], size * 1.6f, yaw, age * .5f, 0.f, false, blend(own, V3(1.f, 1.f, 1.f), .7f)); break;
    case BodyPod: pen.sprite(SpriteMushroom, at[0], at[1], at[2], size * 1.5f, yaw, age * .45f, 0.f, false, blend(own, V3(1.f, 1.f, 1.f), .8f)); break;
    case BodySeed: pen.sprite(SpriteMushroomSpit, at[0], at[1], at[2], size * 1.2f, yaw, pitch + age * .4f, 0.f, false, blend(own, V3(1.f, 1.f, 1.f), .7f)); break;
    case BodyArrow: pen.sprite(SpriteArrow, at[0], at[1], at[2], size, yaw, pitch, 0.f, false, V3(1.f, 1.f, 1.f)); break;
    case BodyStinger: pen.sprite(SpriteArrow, at[0], at[1], at[2], size * .72f, yaw, pitch, 0.f, false, blend(own, V3(.3f, .24f, .14f), .6f)); break;
    case BodyNet: {
        // a net spinning open as it flies: a grid of cords with a weight at each corner
        const float open = size * (.35f + .65f * ease(u * 1.6f)), spin = age * .7f + phase * 57.3f;
        plasma::Matrix<float> base;
        base.identity();
        base.translate(pen.x + at[0], pen.y + at[1], pen.z + at[2]);
        base.rotateZ(yaw);
        base.rotateX(pitch * .5f + 20.f);
        base.rotateZ(spin);
        for (int axis = 0; axis < 2; ++axis)
            for (int i = 0; i < 4; ++i) {
                const float off = (float(i) / 3.f - .5f) * 2.f * open;
                plasma::Matrix<float> m = base;
                m.translate(axis ? off : 0.f, axis ? 0.f : off, 0.f);
                m.scale(axis ? .05f : open * 2.f, axis ? open * 2.f : .05f, .05f);
                m.translate(-.5f, -.5f, -.5f);
                pen.ink(i == 0 || i == 3 ? k.dark : k.body, false);
                pen.put(m);
            }
        pen.ink(V3(.3f, .29f, .28f), false);
        for (int i = 0; i < 4; ++i) {
            plasma::Matrix<float> m = base;
            m.translate((i & 1 ? open : -open), (i & 2 ? open : -open), 0.f);
            m.scale(.16f, .16f, .16f);
            m.translate(-.5f, -.5f, -.5f);
            pen.put(m);
        }
        break;
    }
    case BodyShard:
        // a splinter of crystal or ice flying point first
        pen.ink(k.body, k.glow, .95f);
        pen.box(at[0], at[1], at[2], size * .32f, size * 1.2f, size * .32f, yaw, pitch, age * .6f);
        pen.ink(k.hot, k.glow, .95f);
        pen.box(at[0] + heading[0] * size * .5f, at[1] + heading[1] * size * .5f, at[2] + heading[2] * size * .5f, size * .18f, size * .5f, size * .18f, yaw, pitch,
                age * .6f + 45.f);
        break;
    case BodyBone:
        // a bone or a quill end over end
        pen.ink(k.body, false);
        pen.box(at[0], at[1], at[2], size * .2f, size * 1.1f, size * .2f, yaw, pitch + age * .9f);
        pen.ink(k.hot, false);
        pen.box(at[0], at[1], at[2], size * .34f, size * .3f, size * .34f, yaw, pitch + age * .9f);
        break;
    case BodyCaltrop:
        pen.ink(V3(.28f, .27f, .27f), false);
        pen.box(at[0], at[1], at[2], size, size * .22f, size * .22f, age * .5f, age * .7f);
        pen.box(at[0], at[1], at[2], size * .22f, size, size * .22f, age * .5f, age * .7f);
        pen.box(at[0], at[1], at[2], size * .22f, size * .22f, size, age * .5f, age * .7f);
        break;
    default: {
        // a glob: a wobbling lump drawn out along its way, a smaller one behind it, its wet or hot side toward the eye
        const float wob = 1.f + .12f * std::sin(age * .03f + phase);
        if (stuff == Fire) {
            pen.ink(V3(1.f, .4f, .08f), true);
            pen.box(at[0], at[1], at[2], size * wob, size * 1.25f, size / wob, yaw, pitch, age * .5f);
            pen.ink(k.hot, true);
            pen.box(at[0], at[1], at[2], size * .6f, size * .8f, size * .6f, yaw + 45.f, pitch, age * .7f);
        } else {
            pen.ink(k.body, k.glow);
            pen.box(at[0], at[1], at[2], size * wob, size * 1.3f, size / wob, yaw, pitch, age * .4f);
            pen.ink(k.dark, k.glow);
            pen.box(at[0] - heading[0] * size * .7f, at[1] - heading[1] * size * .7f, at[2] - heading[2] * size * .7f, size * .62f, size * .7f, size * .62f, yaw + 30.f,
                    pitch, age * .5f);
            pen.ink(k.hot, k.glow);
            pen.box(at[0] + heading[0] * size * .2f, at[1] + heading[1] * size * .2f, at[2] + heading[2] * size * .2f + size * .34f, size * .4f, size * .4f, size * .3f, yaw,
                    pitch);
            if (stuff == Web) {
                // strands trailing off a ball of silk
                pen.ink(k.body, false);
                for (int i = 0; i < 3; ++i) {
                    const V3 back = at - heading * (size * (1.2f + .5f * float(i)));
                    pen.bar(at, back + V3(std::sin(age * .02f + float(i) * 2.f) * size * .5f, std::cos(age * .017f + float(i)) * size * .5f, 0.f), .04f);
                }
            }
        }
        break;
    }
    }
    pen.end();
}

// ---- what lies and stands about (Patch) ---------------------------------------------------------------------------
// The host refreshes every prop and zone about ten times a second. A patch is the client's memory of one of them:
// where it is shown now, where the host last put it, what it is made of; drawn every frame (one PatchPart particle
// carries it through the particle pass).
struct Patch {
    int id = 0, kind = 0, stuff = 0;
    Pos target{0, 0, 0}; // where the host last put it
    V3 lag{0.f, 0.f, 0.f}; // the shown place minus the target when that came
    long long born = 0, last = 0, dying = 0, stepped = 0, lit = 0;
    int interval = 100;
    float size = 1.f, shown = 0.f, fill = 0.f, heading = 0.f, alpha = 1.f, light = 1.f;
    V3 tint{1.f, 1.f, 1.f}, travel{0.f, 0.f, 0.f};
    unsigned seed = 1;
    float roll = 0.f, emitMs = 0.f;
    float h[13]{};
    bool heights = false;
};
inline std::vector<Patch> &patches()
{
    static std::vector<Patch> list;
    return list;
}
inline bool zone(int kind) { return (kind >= ZoneSticky && kind <= ZoneWeb) || kind == ZoneAcid || kind == PropWeb; }
inline bool roams(int kind)
{
    switch (kind) {
    case PropBubble: case PropDrone: case PropBoulder: case PropBomb: case PropOrb: case PropLure: case PropFallingStone:
    case PropArrowFlight: case PropChain: case PropSeedFlight: case PropStingFlight: case PropGlobFlight:
        return true;
    default:
        return false;
    }
}
inline int stuffOfKind(int kind, int stuff)
{
    if (stuff != NoStuff)
        return stuff;
    switch (kind) {
    case ZoneSticky: return Mud;
    case ZoneAcid: return Slime;
    case ZoneBurn: case PropFlame: case PropBomb: return Fire;
    case ZoneFrost: return Frost;
    case ZoneSmoke: return Smoke;
    case ZoneSpore: case PropSporeCap: case PropSporePod: return Spore;
    case ZoneInk: return Ink;
    case ZoneDust: return Dust;
    case ZoneStatic: return Spark;
    case ZoneWeb: case PropWeb: return Web;
    case PropThorn: return Thorn;
    case PropCrystal: return Crystal;
    case PropBubble: return Water;
    case PropOrb: case PropLure: case PropMine: return Arcane;
    default: return NoStuff; // a made thing (totem, drone, egg): the colour its maker gave it
    }
}
// Where a patch is shown at `now`: gliding from where it was shown to where the host last put it, and a little on.
inline V3 slip(const Patch &p, long long now)
{
    const float u = std::clamp(float(now - p.last) / float((std::max)(40, p.interval)), 0.f, 1.3f);
    return p.lag * (1.f - u);
}
// A prop packet: the patch it refreshes (the nearest of its kind), or a new one. alpha 0 takes it away.
template <class G>
void notePatch(G &g, int kind, int stuff, const Pos &c, float size, float fill, float heading, const V3 &tint, float alpha)
{
    auto &list = patches();
    const long long now = tellNowMs();
    const float reach = roams(kind) ? 2.6f + size : zone(kind) ? 1.1f : .8f;
    Patch *best = nullptr, *twin = nullptr;
    float bestD = reach * reach;
    for (auto &p : list) {
        if (p.kind != kind || p.dying)
            continue;
        const float d = V3(p.target - c).squaredLength();
        if (now - p.last < 30) { // already refreshed by this tick's packets: another of its kind stands here too
            if (d < .06f)
                twin = &p;
            continue;
        }
        if (d < bestD) {
            bestD = d;
            best = &p;
        }
    }
    if (!best)
        best = twin;
    if (alpha <= 0.f) {
        if (!best)
            return;
        if (zone(kind))
            best->dying = now; // it soaks away or burns out
        else
            best->dying = now - 100000; // a thing: gone at once (the host bursts it)
        return;
    }
    if (best) {
        Patch &p = *best;
        const V3 shown = slip(p, now);
        V3 lag = V3(p.target - c) + shown;
        if (lag.squaredLength() > 49.f)
            lag = V3(0.f, 0.f, 0.f); // it was put somewhere else outright
        if (now > p.last) {
            const int gap = std::clamp(int(now - p.last), 50, 240);
            p.interval = (p.interval * 2 + gap) / 3;
            p.travel = V3(c - p.target) * (1000.f / float(gap));
        }
        p.lag = lag;
        p.target = c;
        p.last = now;
        p.size = size;
        p.fill = fill;
        p.heading = heading;
        p.alpha = alpha;
        p.tint = tint;
        if (stuff != NoStuff)
            p.stuff = stuff;
        if (now - p.stepped < 600)
            return;
        // its particle was dropped (the list was full): give it a new one below
    } else {
        if (list.size() >= 96)
            return;
        static int ids = 0;
        Patch p;
        p.id = ids = ids % 60000 + 1;
        p.kind = kind;
        p.stuff = stuffOfKind(kind, stuff);
        p.target = c;
        p.born = p.last = now;
        p.size = size;
        p.shown = zone(kind) ? size * .12f : size;
        p.fill = fill;
        p.heading = heading;
        p.alpha = alpha;
        p.tint = tint;
        p.seed = rng().next() | 1u;
        list.push_back(p);
        best = &list.back();
    }
    best->stepped = now;
    Particle part;
    part.type = PatchPart;
    part.age = 0;
    part.lifetime = 1 << 29;
    part.motionDisabled = 1;
    part.position = part.startPosition = best->target;
    part.size = size + 2.f;
    part.spin = V3(float(best->id), 0.f, 0.f);
    part.color = V4(1.f, 1.f, 1.f, 1.f);
    g.m_particles.push_front(part);
}
inline Patch *patchOf(int id)
{
    for (auto &p : patches())
        if (p.id == id)
            return &p;
    return nullptr;
}
inline void dropPatch(int id)
{
    auto &list = patches();
    for (std::size_t i = 0; i < list.size(); ++i)
        if (list[i].id == id) {
            list[i] = list.back();
            list.pop_back();
            return;
        }
}
// The ground under the lobes of a zone (found once; a zone does not move).
template <class G>
void heightsOf(G &g, Patch &p)
{
    p.heights = true;
    const float base = float(p.target[2]);
    for (int i = 0; i < 13; ++i) {
        const float a = fixed01(p.seed, i) * 6.2831853f, d = i == 0 ? 0.f : p.size * (.3f + .55f * fixed01(p.seed, i + 20));
        float top = groundAt(g.m_world, moved(p.target, std::cos(a) * d, std::sin(a) * d, .3f)) - .035f;
        if (std::fabs(top - base) > 1.6f)
            top = base; // a wall or a drop: it does not climb or hang there
        p.h[i] = top - base;
    }
}
// A frame of a patch: its place, its size, and the loose bits it gives off. True when it is over.
template <class G>
bool stepPatch(G &g, Particle &part, int ms)
{
    Patch *found = patchOf(int(part.spin[0]));
    if (!found)
        return true;
    Patch &p = *found;
    const long long now = tellNowMs();
    if (!p.dying && now - p.last > 340)
        p.dying = zone(p.kind) ? now : now - 100000; // the host stopped refreshing it
    if (p.dying && now - p.dying > 280) {
        dropPatch(p.id);
        return true;
    }
    p.stepped = now;
    const V3 off = slip(p, now);
    part.position = moved(p.target, off);
    part.size = p.size + 2.f;
    const float fading = p.dying ? 1.f - float(now - p.dying) / 280.f : 1.f;
    const float want = p.size * (zone(p.kind) ? (.55f + .45f * std::clamp(p.alpha, 0.f, 1.f)) * fading : 1.f);
    p.shown += (want - p.shown) * (std::min)(1.f, float(ms) * (zone(p.kind) ? .009f : .02f));
    if (now - p.lit > 240) {
        p.lit = now;
        p.light = lightAt(g, part.position, zone(p.kind) ? 1.f : 0.f);
    }
    if (p.kind == PropBoulder)
        p.roll += std::sqrt(p.travel[0] * p.travel[0] + p.travel[1] * p.travel[1]) * float(ms) * .001f / (std::max)(.3f, p.size) * 57.3f;
    if (zone(p.kind) && !p.heights)
        heightsOf(g, p);
    // the loose bits
    Rng &r = rng();
    const Look k = lookOf(p.stuff, p.tint, p.tint);
    float rate = 0.f; // a second
    switch (p.kind) {
    case ZoneBurn: rate = 5.f + 2.2f * p.size * p.size; break;
    case PropFlame: rate = 5.f; break;
    case ZoneSticky: case ZoneAcid: rate = .8f + .35f * p.size * p.size; break;
    case ZoneFrost: rate = .9f + .4f * p.size * p.size; break;
    case ZoneSmoke: case ZoneInk: case ZoneDust: case ZoneSpore: rate = 1.2f + .5f * p.size * p.size; break;
    case ZoneStatic: rate = 3.f + p.size * p.size; break;
    case PropBomb: rate = 14.f; break;
    case PropOrb: case PropLure: rate = 9.f; break;
    case PropTotem: case PropSporeCap: rate = 3.f; break;
    case PropMine: rate = p.fill > 0.f ? 12.f : 1.2f; break;
    case PropBoulder: rate = 7.f; break;
    case PropFallingStone: rate = 5.f; break;
    default: break;
    }
    rate = (std::min)(rate, 26.f) * fading;
    p.emitMs += rate * float(ms) * .001f;
    int n = int(p.emitMs);
    p.emitMs -= float(n);
    for (; n > 0; --n) {
        const float a = r.unit() * 6.2831853f, d = std::sqrt(r.unit()) * p.shown * .9f;
        const Pos in = moved(part.position, std::cos(a) * d, std::sin(a) * d, .1f);
        switch (p.kind) {
        case ZoneBurn: case PropFlame:
            if (r.unit() < .72f)
                emit(g, fx::Ember, moved(in, 0.f, 0.f, r.range(.1f, .6f)), V3(r.range(-.3f, .3f), r.range(-.3f, .3f), r.range(1.2f, 2.8f)), V3(1.f, r.range(.42f, .8f), .13f), true,
                     r.range(.06f, .11f), int(r.range(520.f, 980.f)));
            else
                emit(g, fx::Smoke, moved(in, 0.f, 0.f, r.range(.8f, 1.4f)), V3(r.range(-.2f, .2f), r.range(-.2f, .2f), r.range(.8f, 1.4f)), V3(.15f, .13f, .12f), false,
                     r.range(.3f, .5f), int(r.range(900.f, 1400.f)));
            break;
        case ZoneSticky: case ZoneAcid:
            // a bubble bursts: a drop or two, and the surface rings
            lands(emit(g, fx::Droplet, moved(in, 0.f, 0.f, .1f), flung(r.range(.1f, .6f), r.range(1.6f, 2.8f), r.unit() * 6.28f), r.unit() < .5f ? k.hot : k.body, false,
                       r.range(.07f, .12f), 520));
            if (p.kind == ZoneAcid && r.unit() < .6f) // it fumes
                emit(g, fx::Breath, moved(in, 0.f, 0.f, .3f), V3(r.range(-.1f, .1f), r.range(-.1f, .1f), r.range(.4f, .8f)), blend(k.body, V3(1.f, 1.f, 1.f), .4f), false,
                     r.range(.25f, .4f), 900);
            break;
        case ZoneFrost:
            emit(g, fx::Mote, moved(in, 0.f, 0.f, r.range(.05f, .5f)), V3(r.range(-.1f, .1f), r.range(-.1f, .1f), r.range(.05f, .35f)), V3(.92f, .98f, 1.f), true,
                 r.range(.04f, .07f), int(r.range(500.f, 900.f)));
            break;
        case ZoneSpore:
            emit(g, fx::Mote, moved(in, 0.f, 0.f, r.range(.3f, 1.6f)), V3(r.range(-.3f, .3f), r.range(-.3f, .3f), r.range(-.1f, .3f)), k.hot, false, r.range(.05f, .09f),
                 int(r.range(700.f, 1200.f)));
            break;
        case ZoneSmoke: case ZoneInk: case ZoneDust: {
            // wisps peeling off the edge of the cloud
            const Pos edge = moved(part.position, std::cos(a) * p.shown, std::sin(a) * p.shown, r.range(.4f, 1.8f));
            emit(g, p.kind == ZoneDust ? fx::Dust : fx::Smoke, edge, V3(std::cos(a) * .5f, std::sin(a) * .5f, r.range(.1f, .5f)), k.body, false, r.range(.4f, .7f),
                 int(r.range(800.f, 1300.f)));
            break;
        }
        case ZoneStatic:
            if (r.unit() < .6f)
                emit(g, fx::Arc, moved(in, 0.f, 0.f, r.range(.1f, .7f)), V3(0.f, 0.f, 0.f), k.hot, true, r.range(.35f, .7f), 140);
            else if (Particle *b = emit(g, fx::Bolt, moved(in, 0.f, 0.f, .15f), V3(0.f, 0.f, 0.f), k.body, true, .05f, 170)) {
                b->startPosition = moved(in, r.range(-1.6f, 1.6f), r.range(-1.6f, 1.6f), r.range(.1f, .9f));
                b->motionDisabled = 1;
            }
            break;
        case PropBomb: // its fuse spits
            emit(g, fx::Spark, moved(part.position, 0.f, 0.f, p.size * .9f), V3(r.range(-1.f, 1.f), r.range(-1.f, 1.f), r.range(1.f, 2.6f)), V3(1.f, .8f, .35f), true,
                 r.range(.05f, .08f), 260);
            break;
        case PropOrb: case PropLure:
            emit(g, fx::Mote, moved(part.position, r.range(-.3f, .3f) * p.size, r.range(-.3f, .3f) * p.size, r.range(-.3f, .3f) * p.size), p.travel * -.15f, r.unit() < .5f ? k.hot : k.body,
                 true, r.range(.06f, .1f), int(r.range(320.f, 560.f)));
            break;
        case PropTotem: case PropSporeCap: {
            // what it gives off drifts out to the edge of its reach
            const float out = p.size / 1.6f;
            emit(g, fx::Mote, moved(part.position, std::cos(a) * .4f, std::sin(a) * .4f, r.range(1.2f, 2.2f)), V3(std::cos(a) * out, std::sin(a) * out, r.range(-.5f, .1f)), k.hot,
                 p.kind == PropTotem, r.range(.06f, .1f), 1600);
            break;
        }
        case PropMine:
            emit(g, fx::Mote, moved(part.position, r.range(-.2f, .2f), r.range(-.2f, .2f), .2f), V3(0.f, 0.f, r.range(.5f, 1.4f)), k.hot, k.glow, r.range(.05f, .08f), 420);
            break;
        case PropBoulder:
            emit(g, fx::Dust, moved(part.position, r.range(-.3f, .3f), r.range(-.3f, .3f), -p.size * .8f), V3(r.range(-.5f, .5f), r.range(-.5f, .5f), r.range(.3f, .9f)),
                 V3(.6f, .56f, .5f), false, r.range(.25f, .4f), 520);
            break;
        case PropFallingStone:
            emit(g, fx::Dust, moved(part.position, 0.f, 0.f, .4f), V3(0.f, 0.f, .2f), V3(.6f, .56f, .5f), false, r.range(.15f, .25f), 380);
            break;
        default:
            break;
        }
    }
    // burning ground and glowing things light what is round them
    if ((p.kind == ZoneBurn || p.kind == PropFlame || p.kind == PropOrb) && now / 180 != (now - ms) / 180)
        glowAt(g, moved(part.position, 0.f, 0.f, .8f), p.kind == PropOrb ? k.body * .6f : V3(1.f, .5f, .18f) * (.45f + .1f * std::sin(float(now % 6283) * .011f)),
               (std::min)(9.f, p.shown * 1.6f + 3.5f), 230);
    return false;
}

template <class G>
void drawPatch(G &g, const Particle &part, const plasma::Matrix<float> &view, const V4 &tint)
{
    Patch *found = patchOf(int(part.spin[0]));
    if (!found)
        return;
    Patch &p = *found;
    const long long now = tellNowMs();
    if (p.dying && now - p.dying > 280)
        return;
    const float t = float(now - p.born), clock = float(now % 1000000), size = p.shown, yaw = p.heading * 57.29578f;
    const Look k = lookOf(p.stuff, p.tint, p.tint);
    Pen<G> pen(g, view, tint, part.position);
    pen.light = p.light;
    const V3 white(1.f, 1.f, 1.f);
    auto rnd = [&](int i) { return fixed01(p.seed, i); };
    // the place of lobe i of a zone (its offset and the ground there)
    auto lobe = [&](int i, float &x, float &y, float &z) {
        const float a = rnd(i) * 6.2831853f, d = i == 0 ? 0.f : size * (.3f + .55f * rnd(i + 20));
        x = std::cos(a) * d;
        y = std::sin(a) * d;
        z = p.h[i % 13] + .012f + .004f * float(i);
    };
    const float born = ease(t / 300.f);
    switch (p.kind) {
    case ZoneSticky: case ZoneAcid: {
        // a puddle: lapping lobes of the stuff itself lying on the ground, darker lumps in it, wet lights on it,
        // bubbles that swell and burst
        for (int i = 0; i < 11; ++i) {
            float x, y, z;
            lobe(i, x, y, z);
            const float across = i == 0 ? size * 1.25f : size * (.5f + .45f * rnd(i + 40));
            pen.ink(k.body * (.86f + .28f * rnd(i + 60)), false);
            if (i < 4)
                pen.plate(x, y, z, across, .05f, rnd(i + 80) * 90.f);
            else
                pen.slab(x, y, z, across, across * (.6f + .3f * rnd(i + 90)), .05f, rnd(i + 80) * 180.f);
        }
        for (int i = 0; i < 5; ++i) {
            float x, y, z;
            lobe(i + 3, x, y, z);
            const float lump = (.14f + .16f * rnd(i + 100)) * (std::min)(1.f, size);
            pen.ink(k.dark, false);
            pen.slab(x * .7f, y * .7f, z + .04f, lump * 1.6f, lump * 1.2f, lump * .55f, rnd(i + 110) * 180.f);
        }
        for (int i = 0; i < 5; ++i) {
            float x, y, z;
            lobe(i + 6, x, y, z);
            const float glint = .5f + .5f * std::sin(clock * .0031f + rnd(i + 120) * 6.28f);
            pen.ink(blend(k.body, k.hot, .35f + .5f * glint), false);
            pen.slab(x * .6f, y * .6f, z + .055f, .22f * (std::min)(1.f, size), .08f, .012f, rnd(i + 130) * 180.f);
        }
        for (int i = 0; i < 3; ++i) {
            float x, y, z;
            lobe(i + 1, x, y, z);
            const float beat = fract(clock * (.0007f + .0003f * rnd(i + 140)) + rnd(i + 150));
            if (beat > .82f)
                continue; // burst; it swells again
            const float b = (.07f + .15f * beat) * (std::min)(1.f, size);
            pen.ink(blend(k.body, k.hot, .5f), false);
            pen.slab(x * .5f, y * .5f, z + .05f, b * 2.f, b * 2.f, b * 1.1f, 45.f);
        }
        break;
    }
    case ZoneBurn: case PropFlame: {
        // burning ground: a charred bed, live embers in it, tongues of flame standing over it
        const bool single = p.kind == PropFlame;
        if (!single) {
            for (int i = 0; i < 6; ++i) {
                float x, y, z;
                lobe(i, x, y, z);
                pen.ink(k.dark * (.8f + .5f * rnd(i + 60)), false);
                pen.plate(x * .8f, y * .8f, z, i == 0 ? size * 1.2f : size * (.45f + .4f * rnd(i + 40)), .03f, rnd(i + 80) * 90.f);
            }
            for (int i = 0; i < 8; ++i) {
                float x, y, z;
                lobe(i + 2, x, y, z);
                const float heat = .55f + .45f * std::sin(clock * .006f + rnd(i + 100) * 6.28f);
                pen.ink(V3(1.f, .28f + .3f * heat, .06f) * (.5f + .5f * heat), true);
                pen.slab(x * .85f, y * .85f, z + .03f, .14f + .12f * rnd(i + 110), .1f + .1f * rnd(i + 115), .05f, rnd(i + 120) * 180.f);
            }
        }
        const int tongues = single ? 3 : std::clamp(int(size * size * 1.6f), 4, 12);
        for (int i = 0; i < tongues; ++i) {
            float x = 0.f, y = 0.f, z = 0.f;
            if (single) {
                x = (rnd(i + 200) - .5f) * size * .5f;
                y = (rnd(i + 210) - .5f) * size * .5f;
            } else {
                lobe(i % 12 + 1, x, y, z);
                x *= .9f;
                y *= .9f;
            }
            const float ph = rnd(i + 220) * 6.28f;
            const float lick = std::sin(clock * .011f + ph), lick2 = std::sin(clock * .017f + ph * 2.f), lick3 = std::sin(clock * .029f + ph * 3.f);
            const float w = (single ? size * .55f : .34f + .2f * rnd(i + 230)) * born;
            const float tall = (single ? size * 1.5f : .9f + .9f * rnd(i + 240)) * (1.f + .22f * lick + .1f * lick3) * born;
            pen.ink(V3(1.f, .3f, .07f), true);
            pen.slab(x, y, z, w, w, tall * .45f, rnd(i + 250) * 90.f);
            pen.ink(V3(1.f, .58f, .13f), true);
            pen.slab(x + lick2 * w * .14f, y + lick * w * .12f, z + tall * .32f, w * .66f, w * .66f, tall * .42f, 45.f);
            pen.ink(V3(1.f, .88f, .45f), true);
            pen.slab(x + lick2 * w * .3f, y + lick * w * .24f, z + tall * .66f, w * .32f, w * .32f, tall * .36f, 0.f);
        }
        break;
    }
    case ZoneFrost: {
        // a sheet of frost: pale plates grown over the ground, small crystals standing on it, glints of light
        for (int i = 0; i < 9; ++i) {
            float x, y, z;
            lobe(i, x, y, z);
            pen.ink(blend(k.body, k.hot, rnd(i + 60) * .6f), false, .94f);
            pen.plate(x, y, z, i == 0 ? size * 1.2f : size * (.42f + .45f * rnd(i + 40)), .035f, rnd(i + 80) * 90.f);
        }
        for (int i = 0; i < 7; ++i) {
            float x, y, z;
            lobe(i + 4, x, y, z);
            const float tall = (.18f + .34f * rnd(i + 100)) * born;
            pen.ink(i & 1 ? k.hot : k.body, false, .94f);
            pen.slab(x * .9f, y * .9f, z + .03f, .09f, .09f, tall, 45.f + rnd(i + 110) * 40.f);
            pen.slab(x * .9f + .07f, y * .9f, z + .03f, .06f, .06f, tall * .6f, rnd(i + 120) * 90.f);
        }
        for (int i = 0; i < 5; ++i) {
            float x, y, z;
            lobe(i + 7, x, y, z);
            const float glint = std::sin(clock * .004f + rnd(i + 130) * 6.28f);
            if (glint < .55f)
                continue;
            pen.ink(V3(.95f, .99f, 1.f), true);
            pen.slab(x * .7f, y * .7f, z + .05f, .06f, .06f, .06f, 45.f);
        }
        break;
    }
    case PropWeb: case ZoneWeb: {
        // a web: threads from the middle out to its anchors and rounds strung between them, lying on the ground
        const int spokes = 8;
        V3 inner[8], outer[8];
        for (int i = 0; i < spokes; ++i) {
            const float a = p.heading + 6.2831853f * (float(i) + (rnd(i + 30) - .5f) * .5f) / float(spokes);
            const float away = size * (.85f + .25f * rnd(i + 40)) * born;
            const float lift = p.h[i % 13] + .05f;
            outer[i] = V3(std::cos(a) * away, std::sin(a) * away, lift);
            inner[i] = V3(std::cos(a) * away * .5f, std::sin(a) * away * .5f, (lift + p.h[0] + .05f) * .5f + .02f);
        }
        const V3 hub(0.f, 0.f, p.h[0] + .07f);
        pen.ink(k.body, false);
        for (int i = 0; i < spokes; ++i)
            pen.bar(hub, outer[i], .045f);
        pen.ink(k.hot * .96f, false);
        for (int i = 0; i < spokes; ++i) {
            const int j = (i + 1) % spokes;
            pen.bar(inner[i], inner[j], .035f);
            pen.bar(blend(inner[i], outer[i], .85f), blend(inner[j], outer[j], .85f), .035f);
        }
        pen.ink(k.dark, false);
        pen.box(hub[0], hub[1], hub[2], .16f, .16f, .05f, 45.f);
        break;
    }
    case ZoneSmoke: case ZoneInk: case ZoneDust: case ZoneSpore: {
        // a cloud: many small puffs of its stuff drifting round and turning over inside it, most of them low,
        // thick in the middle and thin at the edge. (It was six to sixteen see-through boxes one to two blocks
        // across: seen in a hidden walk, a pale box standing over the fight, which is the overlay the player wants gone.)
        const int n = std::clamp(int(size * size * 5.f) + 14, 18, 56);
        const float thick = (p.kind == ZoneInk ? .95f : p.kind == ZoneSmoke ? .8f : .72f) * std::clamp(p.alpha, .35f, 1.f) * (p.dying ? 1.f - float(now - p.dying) / 280.f : 1.f);
        const float tall = p.kind == ZoneSmoke ? 2.4f : p.kind == ZoneInk ? 1.9f : 1.6f;
        const float grain = p.kind == ZoneSmoke ? .3f : p.kind == ZoneInk ? .26f : .2f;
        for (int i = 0; i < n; ++i) {
            const float a = rnd(i) * 6.2831853f + clock * .0005f * (rnd(i + 20) - .5f) * 2.f, d = std::sqrt(rnd(i + 30)) * size * .88f;
            const float bob = std::sin(clock * .0016f + rnd(i + 40) * 6.28f);
            const float s = grain * (.6f + .8f * rnd(i + 50)) * (1.f + .12f * bob) * born;
            const float up = rnd(i + 60);
            const float z = p.h[i % 13] + .2f + up * up * tall + .22f * bob;
            pen.ink(blend(k.dark, k.body, rnd(i + 70)), false, thick * (1.f - .4f * d / (std::max)(.2f, size)) * (1.f - .35f * up));
            pen.box(std::cos(a) * d, std::sin(a) * d, z, s, s, s, a * 57.3f + clock * .03f * (rnd(i + 80) - .5f), clock * .02f * (rnd(i + 85) - .5f));
        }
        if (p.kind == ZoneSpore) {
            pen.ink(k.hot, false);
            for (int i = 0; i < 6; ++i) {
                const float a = rnd(i + 90) * 6.28f + clock * .0006f, d = rnd(i + 100) * size * .8f;
                pen.box(std::cos(a) * d, std::sin(a) * d, .4f + rnd(i + 110) * 1.4f + .1f * std::sin(clock * .002f + float(i)), .07f, .07f, .07f, 45.f);
            }
        }
        break;
    }
    case ZoneStatic: {
        // charged ground: bright nodes that jump about (the sparks between them are loose particles)
        for (int i = 0; i < 6; ++i) {
            const int beat = int(clock / 130.f) + i * 7;
            const float a = fixed01(p.seed + unsigned(beat), i) * 6.2831853f, d = std::sqrt(fixed01(p.seed + unsigned(beat), i + 9)) * size * .85f;
            pen.ink(i & 1 ? k.hot : k.body, true);
            pen.box(std::cos(a) * d, std::sin(a) * d, p.h[i % 13] + .08f, .1f, .1f, .1f, 45.f);
        }
        break;
    }
    case ZoneCaltrop: {
        // caltrops: iron spikes lying where they were thrown, one point of each up
        const int n = std::clamp(int(size * size * 1.3f), 5, 16);
        for (int i = 0; i < n; ++i) {
            const float a = rnd(i) * 6.2831853f, d = std::sqrt(rnd(i + 31)) * size * .92f, turn = rnd(i + 50) * 360.f;
            const float x = std::cos(a) * d, y = std::sin(a) * d, z = p.h[i % 13] + .09f;
            pen.ink(V3(.27f, .26f, .27f), false);
            pen.box(x, y, z, .3f, .05f, .05f, turn, 0.f, 20.f);
            pen.box(x, y, z, .05f, .3f, .05f, turn, 20.f);
            pen.ink(V3(.5f, .5f, .52f), false);
            pen.box(x, y, z + .08f, .05f, .05f, .26f, turn);
        }
        break;
    }
    case PropBubble: {
        // (2.2.20, the player: "They should look thin walled and clear with just the outline or something being more
        // visible and blue"): a blue rim where its wall is seen edge-on, a fainter one inside, a small highlight.
        const float r = size * (1.f + .04f * std::sin(clock * .004f + rnd(1) * 6.28f));
        const V3 rim(.34f, .62f, .95f), wall(.5f, .72f, .95f), shine(.72f, .86f, 1.f);
        V3 eye(part.position - g.m_cameraPosition);
        float el = std::sqrt(eye.squaredLength());
        if (!(el > .5f)) {
            eye = V3(0.f, 1.f, 0.f);
            el = 1.f;
        }
        eye = eye * (1.f / el);
        V3 u(-eye[1], eye[0], 0.f);
        const float ul = std::sqrt(u.squaredLength());
        u = ul < .05f ? V3(1.f, 0.f, 0.f) : u * (1.f / ul);
        const V3 v(eye[1] * u[2] - eye[2] * u[1], eye[2] * u[0] - eye[0] * u[2], eye[0] * u[1] - eye[1] * u[0]);
        const int beads = std::clamp(int(r * 26.f), 16, 40);
        for (int ring = 0; ring < 2; ++ring) {
            const float radius = ring ? r * .9f : r, bead = ring ? .05f + .015f * r : .075f + .02f * r;
            pen.ink(ring ? wall : rim, true, ring ? .2f : .62f);
            for (int i = 0; i < beads; ++i) {
                const float a = 6.2831853f * (float(i) + (ring ? .5f : 0.f)) / float(beads), ca = std::cos(a) * radius, sa = std::sin(a) * radius;
                pen.box(u[0] * ca + v[0] * sa, u[1] * ca + v[1] * sa, u[2] * ca + v[2] * sa, bead, bead, bead, a * 57.29578f);
            }
        }
        pen.ink(shine, true, .34f);
        pen.box((u[0] - v[0]) * r * .45f, (u[1] - v[1]) * r * .45f, (u[2] - v[2]) * r * .45f + r * .1f, r * .16f, r * .16f, r * .16f);
        break;
    }
    case PropRubble:
        for (int i = 0; i < 6; ++i) {
            const float a = rnd(i) * 6.2831853f, d = rnd(i + 9) * size * .7f, s = size * (.35f + .35f * rnd(i + 17)) * (i == 0 ? 1.5f : 1.f);
            pen.ink(blend(V3(.5f, .48f, .45f), p.tint, .35f) * (.8f + .3f * rnd(i + 3)), false);
            pen.slab(std::cos(a) * d, std::sin(a) * d, -.1f, s, s * .9f, s * .8f * born, a * 57.3f);
        }
        break;
    case PropTotem: {
        // a carved post with a lit eye (what it does drifts out from it as motes)
        const V3 wood(.42f, .3f, .2f);
        const float pulse = .55f + .45f * std::sin(clock * .006f);
        pen.ink(wood, false);
        pen.slab(0.f, 0.f, 0.f, .7f, .7f, 1.1f * born, yaw);
        pen.ink(wood * .82f, false);
        pen.slab(0.f, 0.f, 1.1f * born, .55f, .55f, .9f * born, yaw + 45.f);
        pen.ink(wood * 1.12f, false);
        pen.slab(0.f, 0.f, 1.6f * born, .9f, .3f, .3f, yaw);
        pen.ink(blend(k.body, white, .25f + .3f * pulse), true);
        pen.slab(0.f, 0.f, 2.05f * born, .36f, .36f, .36f, yaw + clock * .09f);
        break;
    }
    case PropDrone: {
        const float bob = .08f * std::sin(clock * .006f + rnd(1) * 6.28f);
        pen.ink(V3(.5f, .52f, .56f), false);
        pen.box(0.f, 0.f, bob, .5f, .5f, .4f, yaw);
        pen.ink(V3(.34f, .35f, .38f), false);
        pen.box(0.f, 0.f, bob + .3f, .62f, .1f, .05f, clock * .9f);
        pen.box(0.f, 0.f, bob + .3f, .1f, .62f, .05f, clock * .9f);
        pen.ink(k.hot, true);
        pen.box(0.f, 0.f, bob - .05f, .3f, .56f, .12f, yaw + 90.f);
        break;
    }
    case PropMine: {
        // a rune laid on the ground: a dark plate, and its sign glowing (hard and fast once it is set off)
        const float pulse = p.fill > 0.f ? .5f + .5f * std::sin(clock * .045f) : .3f + .2f * std::sin(clock * .004f);
        pen.ink(k.dark * .6f, false);
        pen.plate(0.f, 0.f, 0.f, size * 1.1f * born, .06f, yaw);
        pen.ink(blend(k.body, k.hot, pulse), true);
        pen.slab(0.f, 0.f, .06f, size * .8f * born, .08f, .03f, yaw + clock * .03f);
        pen.slab(0.f, 0.f, .06f, .08f, size * .8f * born, .03f, yaw + clock * .03f);
        pen.slab(0.f, 0.f, .07f, size * .28f, size * .28f, .05f + .1f * pulse, 45.f);
        break;
    }
    case PropOrb: case PropLure: {
        // a ball of the stuff, turning, with three sparks circling it
        const float pulse = .9f + .1f * std::sin(clock * .012f);
        pen.ink(k.body, true);
        pen.box(0.f, 0.f, 0.f, size * 1.05f * pulse, size * 1.05f * pulse, size * 1.05f * pulse, clock * .12f, clock * .09f);
        pen.ink(k.hot, true);
        pen.box(0.f, 0.f, 0.f, size * .66f, size * .66f, size * .66f, -clock * .2f, 45.f, 45.f);
        for (int i = 0; i < 3; ++i) {
            const float a = clock * .006f + float(i) * 2.094f;
            pen.box(std::cos(a) * size * 1.1f, std::sin(a) * size * 1.1f, std::sin(a * 1.3f + float(i)) * size * .6f, size * .2f, size * .2f, size * .2f, a * 57.3f);
        }
        break;
    }
    case PropBoulder: pen.sprite(SpriteStone2, 0.f, 0.f, 0.f, size * 1.8f, std::atan2(-p.travel[0], p.travel[1]) * 57.29578f, -p.roll, 0.f, false, blend(p.tint, white, .62f)); break;
    case PropFallingStone: pen.sprite(SpriteStone2, 0.f, 0.f, 0.f, size, yaw + clock * .2f, clock * .33f, 0.f, false, blend(p.tint, white, .62f)); break;
    case PropBomb: pen.sprite(SpriteBomb1, 0.f, 0.f, 0.f, size * 1.7f, yaw, 0.f, 0.f, false, white); break;
    case PropEgg: pen.sprite(SpriteEgg1, 0.f, 0.f, 0.f, size * 1.65f * (.4f + .6f * born) * (1.f + .04f * std::sin(clock * .008f) * p.fill), yaw, 0.f, 0.f, true, blend(p.tint, white, .73f)); break;
    case PropSporePod: pen.sprite(SpriteMushroom, 0.f, 0.f, 0.f, (.3f + .7f * born) * (1.f + (p.fill > 0.f ? .12f * std::sin(clock * .04f) : 0.f)), yaw, 0.f, 0.f, true, blend(p.tint, white, .8f)); break;
    case PropSporeCap: pen.sprite(SpriteShimmerMushroom, 0.f, 0.f, 0.f, 2.f * (.3f + .7f * born), yaw, 0.f, 0.f, true, blend(p.tint, white, .8f)); break;
    case PropCrystal:
        pen.sprite(SpriteIceCrystalDeposit, 0.f, 0.f, 0.f, size * 1.8f * (.2f + .8f * born), yaw, 0.f, 0.f, true, blend(p.tint, white, .45f));
        break;
    case PropThorn:
        // a bramble: the plant, and smaller ones crowding round it
        pen.sprite(SpriteThornPlant, 0.f, 0.f, 0.f, size * 1.4f * (.2f + .8f * born), yaw, 0.f, 0.f, true, blend(p.tint, white, .75f));
        for (int i = 0; i < 3; ++i) {
            const float a = rnd(i) * 6.28f, d = size * (.45f + .3f * rnd(i + 5));
            pen.sprite(SpriteThornPlant, std::cos(a) * d, std::sin(a) * d, 0.f, size * .8f * (.2f + .8f * born), rnd(i + 9) * 360.f, 0.f, 0.f, true, blend(p.tint, white, .7f));
        }
        break;
    case PropChain: pen.sprite(SpriteCastleChain, 0.f, 0.f, 0.f, size * 1.4f, yaw, 78.f, 0.f, false, white); break;
    case PropArrowFlight: pen.sprite(SpriteArrow, 0.f, 0.f, 0.f, size, yaw, -85.f, 0.f, false, white); break;
    case PropStingFlight: pen.sprite(SpriteArrow, 0.f, 0.f, 0.f, size * .72f, yaw, -85.f, 0.f, false, blend(p.tint, white, .28f)); break;
    case PropSeedFlight: pen.sprite(SpriteMushroomSpit, 0.f, 0.f, 0.f, size * .48f, yaw, clock * .4f, 0.f, false, blend(p.tint, white, .28f)); break;
    case PropGlobFlight:
        pen.ink(k.body, k.glow);
        pen.box(0.f, 0.f, 0.f, size * .4f, size * .5f, size * .4f, clock * .3f, clock * .2f);
        break;
    default:
        break;
    }
    pen.end();
}

// ---- breaths, gusts and cries ------------------------------------------------------------------------------------
// Out of a mouth at `from`, across a wedge (half-angle `half` round `heading`; all round from 3.1), reaching `reach`
// blocks in `ms`.
template <class G>
void spray(G &g, int stuff, const Pos &from, float reach, float half, float heading, int ms, const V3 &tint)
{
    Rng &r = rng();
    const Look k = lookOf(stuff, tint, tint);
    const bool round = half >= 3.1f;
    const float speed = reach / ((std::max)(60, ms) * .001f);
    const int n = std::clamp(int(reach * (round ? 2.4f : 1.6f) * (.6f + half)) + 6, 10, 36);
    for (int i = 0; i < n; ++i) {
        const float a = round ? 6.2831853f * (float(i) + r.unit()) / float(n) : heading + half * (2.f * (float(i) + r.unit()) / float(n) - 1.f);
        const float v = speed * r.range(.55f, 1.f);
        const int delay = i & 1 ? int(r.range(40.f, 140.f)) : 0;
        const int life = int(float(ms) * r.range(.75f, 1.05f));
        const V3 vel(std::cos(a) * v, std::sin(a) * v, r.range(-.3f, .5f));
        const Pos at = moved(from, std::cos(a) * .3f, std::sin(a) * .3f, r.range(-.15f, .15f));
        switch (stuff) {
        case Frost:
            if (i % 3 == 0)
                emit(g, fx::Mote, at, vel, V3(.92f, .98f, 1.f), true, r.range(.06f, .1f), life, delay);
            else
                emit(g, fx::Breath, at, vel * .85f, V3(.88f, .95f, 1.f), false, r.range(.35f, .6f), life, delay);
            break;
        case Fire:
            if (i % 3 == 2)
                emit(g, fx::Smoke, at, vel * .6f + V3(0.f, 0.f, .8f), V3(.17f, .15f, .14f), false, r.range(.3f, .5f), life + 300, delay + 60);
            else
                emit(g, fx::Ember, at, vel, V3(1.f, r.range(.4f, .8f), .13f), true, r.range(.1f, .2f), life, delay);
            break;
        case Water: case Mud: case Slime: case Ink:
            emit(g, i % 3 ? fx::Splash : fx::Droplet, at, vel + V3(0.f, 0.f, 1.6f), i & 1 ? k.body : k.hot, false, r.range(.09f, .16f), life + 120, delay);
            break;
        case Sound:
            emit(g, fx::Mote, at, vel * 1.1f, k.body, false, r.range(.05f, .08f), int(float(life) * .8f), delay);
            break;
        case Shadow: case Arcane: case Spark:
            emit(g, stuff == Spark && i % 3 == 0 ? fx::Arc : fx::Mote, at, vel, i & 1 ? k.hot : k.body, true, r.range(.07f, .13f), life, delay);
            break;
        case Spore:
            if (i & 1)
                emit(g, fx::Mote, at, vel, k.hot, false, r.range(.06f, .1f), life + 200, delay);
            else
                emit(g, fx::Breath, at, vel * .8f, k.body, false, r.range(.35f, .55f), life + 200, delay);
            break;
        default: // wind, dust, smoke: streaks of dust carried along
            emit(g, stuff == Smoke ? fx::Smoke : fx::Dust, at, vel, i & 1 ? k.body : k.dark, false, r.range(.22f, .4f), life, delay);
            break;
        }
    }
    if (stuff == Sound) {
        // a cry is a wave: rings rolling out through the air
        for (int i = 0; i < (round ? 3 : 2); ++i)
            laid(emit(g, fx::Shock, moved(from, std::cos(heading) * (round ? 0.f : reach * .3f), std::sin(heading) * (round ? 0.f : reach * .3f), 0.f), V3(0.f, 0.f, 0.f),
                      V3(.42f, .42f, .38f), true, round ? reach : reach * .5f, (std::max)(180, ms), i * 110));
    }
}

// ---- cords between two bodies (CordPart) -------------------------------------------------------------------------
struct Cord {
    int id = 0, stuff = 0;
    long long caster = 0, held = 0, last = 0, stepped = 0;
    Pos from{0, 0, 0}, to{0, 0, 0};
    V3 rgb{1.f, 1.f, 1.f};
};
inline std::vector<Cord> &cords()
{
    static std::vector<Cord> list;
    return list;
}
inline Cord *cordOf(int id)
{
    for (auto &c : cords())
        if (c.id == id)
            return &c;
    return nullptr;
}
template <class G>
void noteCord(G &g, long long caster, int stuff, const Pos &from, const Pos &to, const V3 &rgb)
{
    auto &list = cords();
    const long long now = tellNowMs();
    Cord *cord = nullptr;
    for (auto &c : list)
        if (c.caster == caster)
            cord = &c;
    const bool fresh = !cord;
    if (fresh) {
        if (list.size() >= 24)
            return;
        static int ids = 0;
        Cord c;
        c.id = ids = ids % 60000 + 1;
        c.caster = caster;
        list.push_back(c);
        cord = &list.back();
    }
    cord->stuff = stuff;
    cord->from = from;
    cord->to = to;
    cord->rgb = rgb;
    cord->last = now;
    // whoever stands at its other end holds it (the cord follows the body between the host's refreshes)
    cord->held = 0;
    float best = 3.f * 3.f;
    for (auto &entry : g.m_world.m_creatures) {
        Creature *o = entry.second;
        if (!o || o->m_id == caster)
            continue;
        const float d = V3(o->m_entityData.position - to).squaredLength();
        if (d < best) {
            best = d;
            cord->held = o->m_id;
        }
    }
    if (!fresh && now - cord->stepped < 600)
        return;
    cord->stepped = now;
    Particle part;
    part.type = CordPart;
    part.age = 0;
    part.lifetime = 1 << 29;
    part.motionDisabled = 1;
    part.position = part.startPosition = from;
    part.size = 4.f;
    part.spin = V3(float(cord->id), 0.f, 0.f);
    g.m_particles.push_front(part);
}
// The two ends of a cord now: the bodies where the client draws them, else where the host last said.
template <class G>
void cordEnds(G &g, const Cord &c, Pos &a, Pos &b)
{
    a = c.from;
    b = c.to;
    if (Creature *o = g.m_world.creatureByID(c.caster)) {
        a = o->m_entityData.position;
        a[2] += Fixed(o->m_entityData.appearance.size[2] * .3f);
    }
    if (Creature *o = c.held ? g.m_world.creatureByID(c.held) : nullptr)
        b = o->m_entityData.position;
}
template <class G>
bool stepCord(G &g, Particle &part, int)
{
    Cord *c = cordOf(int(part.spin[0]));
    const long long now = tellNowMs();
    if (!c || now - c->last > 380) {
        if (c) {
            auto &list = cords();
            *c = list.back();
            list.pop_back();
        }
        return true;
    }
    c->stepped = now;
    Pos a, b;
    cordEnds(g, *c, a, b);
    const V3 d(b - a);
    part.position = moved(a, d * .5f);
    part.size = std::sqrt(d.squaredLength()) * .5f + 1.5f;
    return false;
}
template <class G>
void drawCord(G &g, const Particle &part, const plasma::Matrix<float> &view, const V4 &tint)
{
    Cord *c = cordOf(int(part.spin[0]));
    if (!c)
        return;
    Pos a, b;
    cordEnds(g, *c, a, b);
    const V3 d(b - a);
    const float len = std::sqrt(d.squaredLength());
    if (len < .3f || len > 60.f)
        return;
    const long long now = tellNowMs();
    const float clock = float(now % 1000000), fade = std::clamp(1.f - float(now - c->last - 200) / 180.f, 0.f, 1.f);
    const Look k = lookOf(c->stuff, c->rgb, c->rgb);
    Pen<G> pen(g, view, tint, a);
    const V3 along = d * (1.f / len);
    V3 side(-along[1], along[0], 0.f);
    const float sl = std::sqrt(side[0] * side[0] + side[1] * side[1]);
    side = sl > .01f ? side * (1.f / sl) : V3(1.f, 0.f, 0.f);
    const V3 up(along[1] * side[2] - along[2] * side[1], along[2] * side[0] - along[0] * side[2], along[0] * side[1] - along[1] * side[0]);
    const int n = std::clamp(int(len / .8f) + 3, 4, 16);
    auto point = [&](float f) {
        const float swell = std::sin(f * 3.14159f);
        return d * f + side * (std::sin(f * 9.f - clock * .009f) * .16f * swell) + up * (std::cos(f * 7.f + clock * .007f) * .12f * swell);
    };
    V3 last(0.f, 0.f, 0.f);
    for (int i = 1; i <= n; ++i) {
        const V3 pt = point(float(i) / float(n));
        pen.ink(i & 1 ? c->rgb : k.hot, true, fade);
        pen.bar(last, pt, .075f);
        last = pt;
    }
    // what runs along it: toward the caster (a drain, a pull) or out to the one it holds (a mending)
    const bool inward = c->stuff == Shadow || c->stuff == Arcane;
    pen.ink(blend(c->rgb, V3(1.f, 1.f, 1.f), .5f), true, fade);
    for (int i = 0; i < 4; ++i) {
        float f = fract(clock * .0011f + float(i) * .25f);
        if (inward)
            f = 1.f - f;
        const V3 pt = point(f);
        pen.box(pt[0], pt[1], pt[2], .17f, .17f, .17f, clock * .2f, 45.f);
    }
    pen.end();
}

// ---- the particle loop's and the particle pass's doors -----------------------------------------------------------
// GameController's particle loop, after a particle aged: true when it is over.
template <class G>
bool step(G &g, Particle &p, int ms)
{
    switch (p.type) {
    case FlightPart: return stepFlight(g, p, ms);
    case PatchPart: return stepPatch(g, p, ms);
    case CordPart: return stepCord(g, p, ms);
    default: return false;
    }
}
template <class G>
bool draw(G &g, const Particle &p, const plasma::Matrix<float> &view, const V4 &tint)
{
    if (!mine(p.type))
        return false;
    if (p.age < 0)
        return true;
    switch (p.type) {
    case FlightPart: drawFlight(g, p, view, tint); break;
    case PatchPart: drawPatch(g, p, view, tint); break;
    case RisePart: drawRise(g, p, view, tint); break;
    default: drawCord(g, p, view, tint); break;
    }
    return true;
}

}
}
}
