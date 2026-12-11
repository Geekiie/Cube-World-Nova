// 2.2.18 enemy telegraphs, client side (FoeTelegraph.h).
//   - receive() (GameController.cpp, the frame's particle packets): one MarkPacket -> what it shows;
//   - drawDecal() (GameControllerRender.cpp, the particle pass): one piece of it.
// Patch 701 (the player: "for EVERY SINGLE enemy special attack, you have this just transparent overlay thing ... I hate
// that, if they have an attack, make it an actual effect"): no mark is drawn as an outline, a sweeping front or a
// translucent fill any more. A ground attack winding up stirs the ground in its own stuff, its landing bursts out
// of the ground in that stuff, what it leaves lies there as that stuff, and what is thrown flies its whole path
// every frame (FoeAttackFx.h builds all of it). The keeper's ground strokes are still rebuilt from their own
// pattern (CavernGuard.h, DeepTownWorks.h, ScarWorks.h), cell by cell, exactly as the host strikes them.
// piece/arcAt/runAt/box stay for the traveler's own co-op sigils (ConcordView.inl).
// Client only; no rand().
#pragma once
#include "cube/GameController.h"
#include "cube/Sprite.h"
#include "cube/SpriteManager.h"
#include "cube/SpriteIds.h"
#include "cube/FoeTelegraph.h"
#include "cube/WorldBlocks.h"
#include "cube/CavernGuard.h"
#include "cube/DeepTownWorks.h"
#include "cube/ScarWorks.h"
#include <algorithm>
#include <cmath>

namespace cube {
namespace tell {

// The top of the ground under a point: the first solid block with air over it, from 2 above to 5 below.
inline float groundAt(World &w, const Pos &p)
{
    const int x = int(p[0]), y = int(p[1]), z = int(std::floor(float(p[2])));
    for (int h = z + 2; h >= z - 5; --h) {
        if (w.getBlock(x, y, h, nullptr).isSolid() && !w.getBlock(x, y, h + 1, nullptr).isSolid())
            return float(h + 1) + .035f;
    }
    return float(p[2]) + .035f;
}

// = fieldcraft::danger (Fieldcraft.cpp): a field species' struck ground, kept identical so the decal is the blow.
inline bool fieldDanger(int pattern, float along, float cross, float reach)
{
    const float r = along * along + cross * cross;
    const float ar = (along - reach) * (along - reach) + cross * cross;
    switch (pattern) {
    case 0: return along > 0 && along < 12 && std::abs(cross) < 1.6f;
    case 1: return r > 16 && r < 70;
    case 2: return ar < 11;
    case 3: return along > 0 && along < 10 && std::abs(cross) < .6f + .54f * along;
    case 4: return r < 110 && (std::abs(along) < 1.3f || std::abs(cross) < 1.3f);
    case 5: return along > 0 && along < 10 && std::abs(cross - 2.8f * std::sin(along * .48f)) < 1.8f;
    case 6: return along > 0 && along < 12 && std::abs(std::abs(cross) - .48f * along) < 1.3f;
    case 7: return ar < 23 && ar > 3;
    case 8: return r < 115 && std::abs(std::abs(cross) - 3) < 1.4f;
    default: return r < 7 || (r > 40 && r < 80);
    }
}

struct Brush {
    plasma::Vector<3, float> rgb;
    float alpha;
    int life;
};
// One flat piece: centred at `at` (x, y; z from the ground there unless `onGround` is false), turned by yaw
// (degrees), length x width x height.
template <class G>
void piece(G &g, Pos at, float yaw, float length, float width, float height, const Brush &brush, bool onGround = true)
{
    if (onGround)
        at[2] = Fixed(groundAt(g.m_world, at));
    Particle p;
    p.type = DecalPart;
    p.age = 0;
    p.lifetime = brush.life;
    p.motionDisabled = 1;
    p.position = at;
    p.startPosition = at;
    p.rotation = plasma::Vector<3, float>(0.f, 0.f, yaw);
    p.velocity = plasma::Vector<3, float>(0.f, 0.f, 0.f);
    p.spin = plasma::Vector<3, float>(0.f, 0.f, 0.f);
    p.color = plasma::Vector<4, float>(brush.rgb[0], brush.rgb[1], brush.rgb[2], brush.alpha);
    p.size = (std::max)(length, width);
    p.matrix.identity();
    p.matrix.scale(length / p.size, width / p.size, height / p.size);
    g.m_particles.push_front(p);
}
inline Pos offset(const Pos &c, float x, float y)
{
    Pos p = c;
    p[0] += Fixed(x);
    p[1] += Fixed(y);
    return p;
}
// An arc of pieces at radius r from angle a0 to a1 (radians).
template <class G>
void arcAt(G &g, const Pos &c, float r, float a0, float a1, float width, const Brush &brush, float spacing, int cap)
{
    if (r < .2f) {
        piece(g, c, 0.f, width, width, .03f, brush);
        return;
    }
    const float span = a1 - a0;
    const int n = std::clamp(int(std::fabs(span) * r / spacing + .5f), 3, cap);
    const float step = span / float(n);
    const float length = std::fabs(step) * r * 1.08f;
    for (int i = 0; i < n; ++i) {
        const float a = a0 + step * (float(i) + .5f);
        piece(g, offset(c, std::cos(a) * r, std::sin(a) * r), a * 57.29578f + 90.f, length, width, .03f, brush);
    }
}
// A straight run of pieces from p (local offsets along heading h).
template <class G>
void runAt(G &g, const Pos &c, float h, float along0, float along1, float side, float width, const Brush &brush,
           float spacing, int cap)
{
    const float cx = std::cos(h), cy = std::sin(h);
    const float len = along1 - along0;
    if (len <= .05f)
        return;
    const int n = std::clamp(int(len / spacing + .5f), 1, cap);
    const float step = len / float(n);
    for (int i = 0; i < n; ++i) {
        const float a = along0 + step * (float(i) + .5f);
        piece(g, offset(c, cx * a - cy * side, cy * a + cx * side), h * 57.29578f, step * 1.06f, width, .03f, brush);
    }
}

// ---- 2.2.19: impacts, props, statuses ---------------------------------------------------------------------
// One box piece of a prop or an impact: `hold` keeps its alpha to the end (a prop refreshed by the host), `age` < 0
// waits that long before it shows (a shockwave ring rolling out). `grounded`: its bottom on the ground under `at`
// (lifted by `lift`); otherwise centred at `at`.
template <class G>
void box(G &g, Pos at, float yaw, float length, float width, float height, const Brush &brush, bool grounded,
         float lift = 0.f, int age = 0, bool hold = true)
{
    if (grounded)
        at[2] = Fixed(groundAt(g.m_world, at) - .035f + height * .5f + lift);
    Particle p;
    p.type = DecalPart;
    p.age = age;
    p.lifetime = brush.life;
    p.motionDisabled = 1;
    p.position = at;
    p.startPosition = at;
    p.rotation = plasma::Vector<3, float>(0.f, 0.f, yaw);
    p.velocity = plasma::Vector<3, float>(0.f, 0.f, 0.f);
    p.spin = plasma::Vector<3, float>(hold ? 1.f : 0.f, 0.f, 0.f);
    p.color = plasma::Vector<4, float>(brush.rgb[0], brush.rgb[1], brush.rgb[2], brush.alpha);
    p.size = (std::max)(length, (std::max)(width, height));
    p.matrix.identity();
    p.matrix.scale(length / p.size, width / p.size, height / p.size);
    g.m_particles.push_front(p);
}
inline Pos raised(const Pos &c, float z)
{
    Pos p = c;
    p[2] += Fixed(z);
    return p;
}
// A stable 0..1 scatter from a position and an index (no rand()).
inline float scatter(const Pos &at, int i)
{
    unsigned h = unsigned(int(float(at[0]) * 4.f)) * 73856093u ^ unsigned(int(float(at[1]) * 4.f)) * 19349663u ^
                 unsigned(i + 1) * 83492791u;
    h ^= h >> 13;
    h *= 0x5bd1e995u;
    h ^= h >> 15;
    return float(h & 0xffff) / 65535.f;
}
// The client's own statuses (daze, blind), run by frame().
struct ClientStatus {
    int daze = 0, blind = 0, clock = 0;
    unsigned seed = 0x2545f491u;
};
inline ClientStatus &status()
{
    static ClientStatus s;
    return s;
}
inline float noise(ClientStatus &s)
{
    s.seed ^= s.seed << 13;
    s.seed ^= s.seed >> 17;
    s.seed ^= s.seed << 5;
    return float(s.seed & 0xffff) / 65535.f;
}

// An area blow's impact: shockwave rings rolling out from the centre (more and wider for a heavy one), a dark
// scuff where it struck, and a short camera shake near a heavy one.
template <class G>
void impactAt(G &g, const Pos &c, float radius, float weight)
{
    // Physical impact already throws local debris. Reserve a small nearby camera impulse for heavy contact.
    if (g.m_player && weight >= .3f) {
        const float d = std::sqrt(plasma::Vector<3, float>(g.m_player->m_entityData.position - c).squaredLength());
        const float reach = radius * 1.6f + 8.f;
        if (d < reach)
            g.m_screenShake = (std::max)(g.m_screenShake, weight * .18f * (1.f - d / reach));
    }
}

// A status for the traveler standing here (afflict on the host): slow, daze (aim wobble), blind (dust veil).
template <class G>
void applyStatus(G &g, int kind, int ms)
{
    if (!g.m_player || ms <= 0)
        return;
    ms = (std::min)(ms, 6000);
    if (kind == StatusSlow)
        g.m_player->m_entityData.slowedTime = (std::max)(g.m_player->m_entityData.slowedTime, ms);
    else if (kind == StatusDaze)
        status().daze = (std::max)(status().daze, ms);
    else if (kind == StatusBlind)
        status().blind = (std::max)(status().blind, ms);
}

// Once a frame (GameController update): the daze nudges the aim a little this way and that, the blindness keeps a
// veil of dark dust round your head.
template <class G>
void frame(G &g, int ms)
{
    ClientStatus &s = status();
    if (!g.m_player || (s.daze <= 0 && s.blind <= 0))
        return;
    if (g.m_player->m_entityData.hp <= 0.f) {
        s.daze = s.blind = 0;
        return;
    }
    const int before = s.clock;
    s.clock += ms;
    if (s.clock > 1 << 29)
        s.clock = 0;
    if (s.daze > 0) {
        s.daze -= ms;
        if (s.clock / 90 != before / 90) {
            const float yaw = (noise(s) - .5f) * 3.2f, pitch = (noise(s) - .5f) * 1.2f;
            g.m_targetCameraRotation[2] += yaw;
            g.m_targetCameraRotation[0] = std::clamp(g.m_targetCameraRotation[0] + pitch, 0.f, 180.f);
            // 2.2.222: no screen shake while dazed (a spore zone re-applies daze every pulse, so it shook the
            // screen the whole time you stood in it); the aim wobble is the effect.
        }
    }
    if (s.blind > 0) {
        s.blind -= ms;
        if (s.clock / 70 != before / 70) {
            const auto &e = g.m_player->m_entityData;
            for (int i = 0; i < 5; ++i) {
                Particle p;
                p.type = ParticleLitCube;
                p.motionDisabled = 1;
                p.lifetime = 420;
                p.position = e.position;
                p.position[0] += Fixed((noise(s) - .5f) * 2.6f);
                p.position[1] += Fixed((noise(s) - .5f) * 2.6f);
                p.position[2] += Fixed(e.appearance.size[2] * .2f + noise(s) * 1.4f);
                p.startPosition = p.position;
                p.size = .35f + .3f * noise(s);
                const float tone = .07f + .06f * noise(s);
                p.color = plasma::Vector<4, float>(tone * 1.2f, tone * 1.05f, tone, 1.f);
                g.m_particles.push_front(p);
            }
        }
    }
}

// Keep Alpha model materials and normal lighting on things a creature actually holds or throws.
template <class G>
void propModel(G &g, const Pos &at, int slot, float span, float yaw, float pitch, bool foot,
               const plasma::Vector<3,float> &color, int life)
{
    Particle p{};
    p.type = DecalPart; p.lifetime = life; p.motionDisabled = 1;
    p.position = p.startPosition = at; p.rotation = {pitch,0.f,yaw};
    p.color = {color[0],color[1],color[2],1.f}; p.spin = {1.f,float(slot+1),foot ? 1.f : 0.f};
    p.size = span; p.matrix.identity(); g.m_particles.push_front(p);
}
}
}
#include "cube/FoeAttackFx.h"
namespace cube {
namespace tell {

template <class G>
bool receive(G &g, const ServerUpdates::ParticlePacket &pk)
{
    if (pk.type != MarkPacket)
        return false;
    if (!g.m_player)
        return true;
    const int shape = shapeOf(pk.count), stuff = stuffOf(pk.count);
    const float size = pk.size, fill = pk.acceleration[0], heading = pk.acceleration[1], extra = pk.acceleration[2];
    if (!(size > .01f && size < 48.f) || !std::isfinite(fill) || !std::isfinite(heading) || !std::isfinite(extra))
        return true;
    if (plasma::Vector<3, float>(pk.position - g.m_player->m_entityData.position).squaredLength() > 120.f * 120.f)
        return true;
    const Pos &c = pk.position;
    const plasma::Vector<3, float> tint(std::clamp(pk.color[0], 0.f, 1.f), std::clamp(pk.color[1], 0.f, 1.f),
                                        std::clamp(pk.color[2], 0.f, 1.f));
    switch (shape) {
    case Impact:
        impactAt(g, c, size, std::clamp(extra, 0.f, 1.f));
        return true;
    case Prop:
        // a prop or what an attack left on the ground: kept and drawn every frame (FoeAttackFx.h Patch)
        afx::notePatch(g, int(extra), stuff, c, size, fill, heading, tint, std::clamp(pk.color[3], 0.f, 1.f));
        return true;
    case Status:
        if (taggedActor(pk) == g.m_player->m_id)
            applyStatus(g, int(fill + .5f), int(heading));
        return true;
    case BodyMotion:
        if (Creature *actor = g.m_world.creatureByID(taggedActor(pk))) {
            auto &m = actor->m_foe;
            m.poseGesture = int(fill) % 64;
            m.poseArt = int(fill) / 64;
            m.poseLead = std::clamp(int(heading), 80, 8000);
            m.poseForce = std::clamp(extra, .3f, 1.6f);
            m.poseStart = tellNowMs();
        }
        return true;
    case BodyFlash:
        noteBodyFlash(taggedActor(pk));
        return true;
    case Throw: {
        // (hurl) acceleration = the whole way to its mark, spread = its time, color[3] = its arc
        const plasma::Vector<3, float> way = pk.acceleration;
        if (way.squaredLength() < 90.f * 90.f)
            afx::fly(g, std::clamp(bodyOf(pk.count), 1, int(BodyCount) - 1), stuff, c, way, std::clamp(int(pk.spread), 40, 4000),
                     std::clamp(size, .05f, 4.f), std::clamp(pk.color[3], 0.f, 12.f), tint);
        return true;
    }
    case Spray:
        afx::spray(g, stuff, c, std::clamp(size, .5f, 30.f), std::clamp(extra, .1f, 3.2f), heading, std::clamp(int(pk.spread), 60, 3000), tint);
        return true;
    case Cord: {
        const int packed = int(pk.spread);
        Pos end = c;
        end += Pos(pk.acceleration);
        afx::noteCord(g, taggedActor(pk), stuff, c, end,
                      plasma::Vector<3, float>(float((packed >> 16) & 255) / 255.f, float((packed >> 8) & 255) / 255.f, float(packed & 255) / 255.f));
        return true;
    }
    default:
        break;
    }
    const bool hot = fill >= 1.99f;
    const float f = hot ? 1.f : std::clamp(fill, 0.f, 1.f);
    const int holdMs = hot ? std::clamp(int((fill - 2.f) * 1000.f + .5f), 0, 6000) : 0;
    const float k = std::clamp(pk.color[3], .1f, 1.f);
    afx::Area area;
    area.shape = shape;
    area.c = c;
    area.size = size;
    area.heading = heading;
    switch (shape) {
    case Circle:
        break;
    case Ring:
        area.extra = std::clamp(extra, 0.f, size - .2f);
        break;
    case Arc:
        area.extra = std::clamp(extra, .1f, 3.14159f);
        break;
    case Line:
        area.extra = std::clamp(extra, .2f, 6.f);
        break;
    case Stroke: {
        // A keeper's ground stroke, rebuilt from its pattern (Fieldcraft guardTurn's `reaches`).
        const int pack = int(extra);
        const int pattern = pack & 15, beat = (pack >> 4) & 3, cycle = (pack >> 6) & 3;
        const bool echo = (pack >> 8) & 1, oldGiant = (pack >> 9) & 1;
        const int court = ((pack >> 10) & 255) - 1, work = ((pack >> 18) & 31) - 1;
        const bool field = (pack >> 23) & 1; // a field species' strike (Fieldcraft.cpp encounter)
        const float reach = field ? size : std::clamp(size, 3.f, 14.f);
        auto reaches = [&](float along, float side) {
            if (field)
                return fieldDanger(pattern, along, side, reach);
            if (echo) {
                const float radius = along * along + side * side;
                return radius > 36.f && radius < 113.f && !(along < 0 && std::abs(side) < 2.8f);
            }
            if (court >= 0)
                return deep_work::stroke(court, beat, along, side, reach);
            if (work < 0)
                return guard::threatened(pattern, along, side, reach);
            return scarworks::struck(work, oldGiant ? (beat + cycle) % 3 : beat, along, side, reach);
        };
        const float dx = std::cos(heading), dy = std::sin(heading);
        static std::vector<std::pair<float, float>> cells; // update thread
        cells.clear();
        for (int a = -16; a <= 16 && cells.size() < 160; a += 2)
            for (int b = -16; b <= 16 && cells.size() < 160; b += 2)
                if (reaches(float(a), float(b)))
                    cells.emplace_back(float(a) * dx - float(b) * dy, float(a) * dy + float(b) * dx);
        if (hot)
            afx::burstCells(g, c, cells, stuff, tint, (bodyOf(pk.count) & SurfaceOnly) != 0);
        else
            afx::stirCells(g, c, cells, stuff, tint, f);
        return true;
    }
    default:
        return true;
    }
    if (hot)
        afx::burst(g, area, stuff, tint, holdMs, (bodyOf(pk.count) & SurfaceOnly) != 0);
    else
        afx::stir(g, area, stuff, tint, f, k);
    return true;
}

// Draws one decal piece (GameControllerRender's particle pass): translucent and self-lit, fading over the
// last 30 % of its life.
template <class G>
bool drawDecal(G &g, const Particle &p, const plasma::Matrix<float> &view, const plasma::Vector<4, float> &tint)
{
    if (afx::draw(g, p, view, tint)) // patch 701: flights, patches, bursts and cords (FoeAttackFx.h)
        return true;
    if (p.type != DecalPart)
        return false;
    if (p.age < 0)
        return true; // 2.2.19: a shockwave ring that has not rolled out yet
    const float t = std::clamp(float(p.age) / float((std::max)(1, p.lifetime)), 0.f, 1.f);
    // 2.2.19: a prop (spin[0] set) holds its alpha until the host's next refresh replaces it.
    const float alpha = p.color[3] * (p.spin[0] > .5f || t < .7f ? 1.f : (1.f - t) / .3f);
    if (alpha <= .004f)
        return true;
    if (p.spin[1] >= 1.f) {
        auto *model = g.m_world.m_spriteManager.sprite(int(p.spin[1])-1);
        if (!model || model->sizeX() <= 0) return true;
        const float k = p.size / float((std::max)({model->sizeX(),model->sizeY(),model->sizeZ()}));
        plasma::Matrix<float> m; m.identity();
        m.translate(float(p.position[0]+g.m_drawOriginX),float(p.position[1]+g.m_drawOriginY),float(p.position[2]));
        m.rotateZ(p.rotation[2]); m.rotateX(p.rotation[0]); m.scale(k,k,k);
        m.translate(-model->sizeX()*.5f,-model->sizeY()*.5f,p.spin[2] ? 0.f : -model->sizeZ()*.5f);
        g.m_shader->setMatrices(m,view,g.m_projectionMatrix);
        g.m_shader->setMaterialColor({p.color[0]*tint[0],p.color[1]*tint[1],p.color[2]*tint[2],1.f});
        model->draw();
        g.m_shader->setMaterialColor({1.f,1.f,1.f,1.f});
        return true;
    }
    g.m_shader->setAlpha(alpha);
    g.m_shader->setMaterialColor(plasma::Vector<4, float>(p.color[0] * tint[0], p.color[1] * tint[1], p.color[2] * tint[2], 14.f));
    plasma::Matrix<float> m;
    m.identity();
    m.translate(float(p.position[0] + g.m_drawOriginX), float(p.position[1] + g.m_drawOriginY), float(p.position[2]));
    m.rotateZ(p.rotation[2]);
    m.scale(p.size, p.size, p.size);
    m *= p.matrix;
    m.translate(-.5f, -.5f, -.5f);
    g.m_shader->setMatrices(m, view, g.m_projectionMatrix);
    g.m_cubeSprite->draw();
    g.m_shader->setAlpha(1.f);
    g.m_shader->setMaterialColor(plasma::Vector<4, float>(1.f, 1.f, 1.f, 1.f));
    return true;
}

}
}
