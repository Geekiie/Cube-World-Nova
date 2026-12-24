#pragma once
// Nova's menu look (2.2.6): "slate cards". It replaces the 2.2.5 walnut-and-brass skin, which
// kept Alpha's layouts and only re-textured them. The layouts are now Nova's own
// (NovaMenuLayout.h places the windows; the widgets lay out their insides). This header gives
// them one visual language:
// - cards: cool dark slate with pixel-rounded corners, a soft shadow, a faint lit top edge and a
//   header strip with a left-aligned title closed by a cyan accent rule (Alpha's own hover cyan);
// - wells: rounded dark slots whose edge takes the item's rarity colour, cyan under the pointer;
// - tabs: rounded segments joined to the card they open;
// - buttons: rounded slate buttons (teal for the confirming action), lit under the pointer;
// - typography: titles 11-12 px white, section labels 8 px cyan capitals, values white, notes in
//   a muted blue-grey.
// The in-play HUD (bars, hotbar, portrait, compass, life bars, speech) keeps Alpha's own art.
//
// Mechanism (unchanged from 2.2.5): gui.plx menu templates are tagged once by name with a role
// (install()); plasma's Node::drawShape asks hook() to paint the node instead (NODE_SKINNED).
// Hit tests, widgets and texts are untouched by the hook.
//
// Cost: one DrawPrimitiveUP of pre-coloured triangles per skinned node, no allocation after the
// first frames (one reserved vertex vector, a fixed table of 64 open tracks), no tree walks.
#include "cube/GameController.h"
#include "cube/InterfaceLayout.h"
#include "cube/InterfaceStyle.h" // patch 757: the vanilla look (NovaSkinVanilla.inl)
#include "cube/Item.h"
#include "cube/ItemIds.h"
#include "cube/FreshPickup.h"
#include "cube/SmithTempers.h"
#include "cube/MapPins.h"
#include "cube/WorldDimensions.h"
#include "cube/widgets/InventoryWidget.h"
#include "cube/widgets/PreviewWidget.h"
#include "cube/widgets/SpriteWidget.h"
#include "plasma/D3D9Engine.h"
#include "plasma/D3D9Vertex.h"
#include "plasma/Display.h"
#include "plasma/Engine.h"
#include "plasma/Font.h"
#include "plasma/FontEngine.h"
#include "plasma/Language.h"
#include "plasma/MeshShape.h"
#include "plasma/Node.h"
#include "plasma/Object.h"
#include "plasma/ScalableFont.h"
#include "plasma/Shape.h"
#include "plasma/StringConversion.h"
#include "plasma/TextShape.h"
#include "plasma/Transformation.h"
#include "plasma/Widget.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace cube {
namespace skin {

enum Role {
    RoleNone = 0,
    RoleHidden,      // a part of a menu template the skin replaces (rims, sheens, borders, labels)
    RolePanel,       // "blackwidget": every menu window
    RoleCell,        // "itembox": a bag slot; "itemframe": the identifier/adapter slot
    RoleWideCell,    // "wideitembox": a recipe or ware row
    RoleSelector,    // "itemselector": the chosen recipe
    RoleTab,         // "tab": the icon draws itself over the skin's tab segment
    RoleArrowUp,
    RoleArrowDown,
    RoleArrowLeft,
    RoleArrowRight,
    RoleThumb,       // "scrollbutton"
    RoleButton,      // "button"
    RoleButtonAlt,   // "button2" (Select)
    RoleEdit,        // "edit"
    RoleEquipSlot,   // "equipmentboxleft/right"
    RoleIconPlate,   // skill-screen and craft buttons: the icon draws over the plate
    RoleIconFrame,
    RoleCraftPlate,  // "craftbar"
    RoleCraftFill,
    RoleTooltip,     // "preview" and "equippedpreview"
    RoleEditText     // the typed text inside an "edit": white, with the skin's dark stroke under it
};

struct Rect {
    float x = 0, y = 0, w = 0, h = 0;
    bool ok() const { return w > .5f && h > .5f; }
    float r() const { return x + w; }
    float b() const { return y + h; }
    float cx() const { return x + w * .5f; }
    float cy() const { return y + h * .5f; }
};
inline Rect grow(const Rect &r, float d) { return Rect{r.x - d, r.y - d, r.w + 2 * d, r.h + 2 * d}; }
inline Rect inset(const Rect &r, float d) { return Rect{r.x + d, r.y + d, r.w - 2 * d, r.h - 2 * d}; }

struct Color { float r, g, b, a; };
inline Color rgba(float r, float g, float b, float a = 1.f) { return Color{r, g, b, a}; }
inline Color alpha(Color c, float k) { c.a *= k; return c; }
inline Color mix(const Color &a, const Color &b, float t)
{
    return Color{a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t, a.a + (b.a - a.a) * t};
}
inline Color lift(Color c, float k) { c.r = (std::min)(1.f, c.r * k); c.g = (std::min)(1.f, c.g * k); c.b = (std::min)(1.f, c.b * k); return c; }

// The palette: slate cards, cyan accent (Alpha's hover colour, softened), gold for money, teal for
// the confirming action.
// Patch 757: one shared set, which syncLook() (NovaSkinVanilla.inl) swaps for the vanilla look.
namespace pal {
inline Color edge{.020f, .028f, .045f, .92f};
inline Color bodyTop{.150f, .172f, .224f, .95f};
inline Color bodyLow{.098f, .110f, .150f, .95f};
inline Color rim{.40f, .48f, .60f, .42f};
inline Color rimTop{.72f, .80f, .92f, .26f};
inline Color headTop{.222f, .262f, .345f, .98f};
inline Color headLow{.180f, .212f, .283f, .98f};
inline Color accent{.38f, .82f, .96f, 1.f};
inline Color gold{1.f, .83f, .36f, 1.f};
inline Color wellTop{.050f, .060f, .085f, .92f};
inline Color wellLow{.078f, .090f, .124f, .92f};
inline Color wellEdge{.46f, .53f, .65f, 1.f};
inline Color buttonTop{.275f, .325f, .425f, 1.f};
inline Color buttonLow{.200f, .240f, .320f, 1.f};
inline Color tealTop{.215f, .540f, .520f, 1.f};
inline Color tealLow{.140f, .385f, .375f, 1.f};
inline Color muted{.84f, .88f, .94f, 1.f};
inline Color ink{.97f, .98f, 1.f, 1.f};
inline Color label{.62f, .90f, 1.f, 1.f};
inline Color good{.50f, .93f, .50f, 1.f};
inline Color bad{1.f, .42f, .38f, 1.f};
inline Color ember{1.f, .62f, .28f, 1.f};
}

// 2.2.17 (the player: "When I looked at it for long enough, the background for that menu also
// disappeared"): a card's open fade was timed in State::now, seconds modulo one hour of uptime. A
// card still open when the hour wrapped saw now - opened fall to about -3600 s, so its fade factor
// went far below zero and the card's body (and every panel open across the wrap) vanished until it
// was closed and opened again. The fade now runs on GetTickCount64's own milliseconds.
struct Track {
    const void *node = nullptr;
    int last = -10;
    unsigned long long opened = 0;
};

struct State {
    GameController *game = nullptr;
    plasma::D3D9Engine *engine = nullptr;
    int frame = 0;
    float now = 0.f;      // seconds
    float alpha = 1.f;    // the current node's opacity (its display's fill alpha, the open fade)
    float px = 0.f, py = 0.f;
    bool pressed = false;
    // 2.2.8 readability: the menu layer's scale (NovaMenuLayout.h sets it from the window: about
    // height / 640, 1.7 at 1080p), and the scale of the space being drawn in now: the scale of the
    // node a hook paints, or 1 for a widget drawing in its own (already scaled) space.
    float scale = 1.f;
    alpha_layout::BookLayout alphaBook{}; // shared by PLX buttons, drawn pages and hit testing
    float k = 1.f;
    Track tracks[64];
    std::vector<plasma::D3D9Vertex> vertices;
    State() { vertices.reserve(6 * 2048); }
};
inline State &state() { static State s; return s; }
// Lengths in the current drawing space: v pixels of the 1x layout.
inline float K() { return state().k; }
inline int kr(float v) { return (std::max)(1, (int)std::floor(v * state().k + .5f)); }

// ---------------------------------------------------------------------------------------------
// Drawing: coloured quads batched into one vertex array, drawn by D3D9Engine::drawColorTriangles.

inline void vertex(float x, float y, const Color &c)
{
    plasma::D3D9Vertex v;
    v.position = plasma::Vector<2, float>(x, y);
    Color t = c;
    if (ui_style::vanilla()) ui_style::recolour(t.r, t.g, t.b, t.a); // patch 757
    v.color = plasma::Vector<4, float>(t.r, t.g, t.b, t.a * state().alpha);
    v.firstNormal = plasma::Vector<2, float>(0.f, 0.f);
    v.secondNormal = plasma::Vector<2, float>(0.f, 0.f);
    v.texture = plasma::Vector<2, float>(0.f, 0.f);
    state().vertices.push_back(v);
}
inline float snap(float v) { return std::floor(v + .5f); }
// A vertical blend from top to low.
inline void quad(float x, float y, float w, float h, const Color &top, const Color &low)
{
    if (w <= 0.f || h <= 0.f || (top.a <= 0.f && low.a <= 0.f)) return;
    const float x0 = snap(x), y0 = snap(y), x1 = snap(x + w), y1 = snap(y + h);
    if (x1 <= x0 || y1 <= y0) return;
    vertex(x0, y0, top); vertex(x1, y0, top); vertex(x1, y1, low);
    vertex(x0, y0, top); vertex(x1, y1, low); vertex(x0, y1, low);
}
inline void fill(float x, float y, float w, float h, const Color &c) { quad(x, y, w, h, c, c); }
// A horizontal blend from left to right.
inline void hquad(float x, float y, float w, float h, const Color &left, const Color &right)
{
    if (w <= 0.f || h <= 0.f) return;
    const float x0 = snap(x), y0 = snap(y), x1 = snap(x + w), y1 = snap(y + h);
    if (x1 <= x0 || y1 <= y0) return;
    vertex(x0, y0, left); vertex(x1, y0, right); vertex(x1, y1, right);
    vertex(x0, y0, left); vertex(x1, y1, right); vertex(x0, y1, left);
}
// Draws the batch: in window pixels (identity) or in the current node's space.
inline void flush(bool identity = true, bool standalone = false)
{
    State &s = state();
    if (s.engine && s.vertices.size() >= 3)
        s.engine->drawColorTriangles(s.vertices.data(), unsigned(s.vertices.size() / 3), identity, standalone);
    s.vertices.clear();
}

// 2.2.17: a texture laid over a rectangle (the start screen's logo): flushes the queued quads first,
// then draws the picture tinted white at the current alpha times a. window: in window pixels.
inline void image(plasma::Texture *texture, float x, float y, float w, float h, float a = 1.f, bool window = true)
{
    State &s = state();
    if (!s.engine || !texture || w <= 0.f || h <= 0.f) return;
    flush(window);
    plasma::D3D9Vertex v[6];
    const float x0 = snap(x), y0 = snap(y), x1 = snap(x + w), y1 = snap(y + h);
    const float px[6] = {x0, x1, x1, x0, x1, x0}, py[6] = {y0, y0, y1, y0, y1, y1};
    const float u[6] = {0, 1, 1, 0, 1, 0}, t[6] = {0, 0, 1, 0, 1, 1};
    for (int i = 0; i < 6; ++i) {
        v[i].position = plasma::Vector<2, float>(px[i], py[i]);
        v[i].color = plasma::Vector<4, float>(1.f, 1.f, 1.f, a * s.alpha);
        v[i].firstNormal = plasma::Vector<2, float>(0.f, 0.f);
        v[i].secondNormal = plasma::Vector<2, float>(0.f, 0.f);
        v[i].texture = plasma::Vector<2, float>(u[i], t[i]);
    }
    s.engine->drawTextureTriangles(v, 2, texture, window);
}

// The rounded-pixel corner: how far row i (0 at the edge) of a corner of radius r is inset.
inline int cornerInset(int r, int i)
{
    if (r <= 0 || i >= r) return 0;
    const float d = float(r - i);
    return (int)std::ceil(float(r) - std::sqrt((std::max)(0.f, float(r * r) - d * d)) - 1e-3f);
}
enum Corners { CornerTL = 1, CornerTR = 2, CornerBL = 4, CornerBR = 8, CornersTop = 3, CornersLeft = 5, CornersAll = 15 };
// A filled rectangle with pixel-rounded corners, blended top to low.
inline void rounded(float x, float y, float w, float h, int r, const Color &top, const Color &low, int corners = CornersAll)
{
    x = snap(x); y = snap(y); w = snap(w); h = snap(h);
    if (ui_style::vanilla() && r <= kr(8)) r = (std::min)(r, kr(2.f)); // patch 757: Alpha's small notches
    r = (std::min)(r, (int)(std::min)(w * .5f, h * .5f));
    if (r <= 0 || h < 2) { quad(x, y, w, h, top, low); return; }
    const float k = 1.f / h;
    for (int i = 0; i < r; ++i) {
        const float in = float(cornerInset(r, i));
        const float lt = (corners & CornerTL) ? in : 0.f, rt = (corners & CornerTR) ? in : 0.f;
        const float lb = (corners & CornerBL) ? in : 0.f, rb = (corners & CornerBR) ? in : 0.f;
        fill(x + lt, y + i, w - lt - rt, 1, mix(top, low, (i + .5f) * k));
        fill(x + lb, y + h - 1 - i, w - lb - rb, 1, mix(top, low, (h - i - .5f) * k));
    }
    quad(x, y + r, w, h - 2 * r, mix(top, low, r * k), mix(top, low, (h - r) * k));
}
inline void rounded(const Rect &q, int r, const Color &top, const Color &low, int corners = CornersAll)
{
    rounded(q.x, q.y, q.w, q.h, r, top, low, corners);
}
inline void rounded(const Rect &q, int r, const Color &c, int corners = CornersAll) { rounded(q.x, q.y, q.w, q.h, r, c, c, corners); }
inline void rounded(float x, float y, float w, float h, int r, const Color &c) { rounded(x, y, w, h, r, c, c, CornersAll); }
// The one-pixel outline of a rounded rectangle.
inline void outline(float x, float y, float w, float h, int r, const Color &c, int corners = CornersAll)
{
    x = snap(x); y = snap(y); w = snap(w); h = snap(h);
    if (w < 2 || h < 2) return;
    if (ui_style::vanilla() && r <= kr(8)) r = (std::min)(r, kr(2.f)); // patch 757
    r = (std::min)(r, (int)(std::min)(w * .5f, h * .5f));
    if (r <= 0) {
        fill(x, y, w, 1, c); fill(x, y + h - 1, w, 1, c);
        fill(x, y + 1, 1, h - 2, c); fill(x + w - 1, y + 1, 1, h - 2, c);
        return;
    }
    auto in = [&](int corner, int i) { return (corners & corner) ? float(cornerInset(r, i)) : 0.f; };
    // The straight runs.
    fill(x + in(CornerTL, 0), y, w - in(CornerTL, 0) - in(CornerTR, 0), 1, c);
    fill(x + in(CornerBL, 0), y + h - 1, w - in(CornerBL, 0) - in(CornerBR, 0), 1, c);
    fill(x, y + r, 1, h - 2 * r, c);
    fill(x + w - 1, y + r, 1, h - 2 * r, c);
    // The stepped corners: on each row, the pixels from its inset to the row above's.
    for (int i = 1; i < r; ++i) {
        const float ltA = in(CornerTL, i), ltB = (std::max)(ltA + 1.f, in(CornerTL, i - 1));
        const float rtA = in(CornerTR, i), rtB = (std::max)(rtA + 1.f, in(CornerTR, i - 1));
        const float lbA = in(CornerBL, i), lbB = (std::max)(lbA + 1.f, in(CornerBL, i - 1));
        const float rbA = in(CornerBR, i), rbB = (std::max)(rbA + 1.f, in(CornerBR, i - 1));
        fill(x + ltA, y + i, ltB - ltA, 1, c);
        fill(x + w - rtB, y + i, rtB - rtA, 1, c);
        fill(x + lbA, y + h - 1 - i, lbB - lbA, 1, c);
        fill(x + w - rbB, y + h - 1 - i, rbB - rbA, 1, c);
    }
}
inline void outline(const Rect &q, int r, const Color &c, int corners = CornersAll) { outline(q.x, q.y, q.w, q.h, r, c, corners); }

inline void shadow(const Rect &q, int r)
{
    if (ui_style::vanilla()) return; // patch 757: Alpha's windows cast none
    const float k = K();
    rounded(q.x + 2 * k, q.y + 3 * k, q.w, q.h, r + 1, rgba(0, 0, 0, .26f), rgba(0, 0, 0, .26f));
    rounded(q.x + 4 * k, q.y + 7 * k, q.w, q.h, r + 2, rgba(0, 0, 0, .12f), rgba(0, 0, 0, .12f));
}
// A rule: a line with a darker line beneath, fading at both ends.
inline void divider(float x, float y, float w, const Color &c = rgba(.50f, .58f, .72f, .40f))
{
    if (w < 8) return;
    const float edge = (std::max)(4.f, snap(w * .08f));
    hquad(x, y, edge, 1, alpha(c, 0.f), c);
    fill(x + edge, y, w - 2 * edge, 1, c);
    hquad(x + w - edge, y, edge, 1, c, alpha(c, 0.f));
    fill(x + edge, y + 1, w - 2 * edge, 1, rgba(0, 0, 0, .75f * c.a));
}
// A pixel triangle pointing dir (0 up, 1 down, 2 left, 3 right).
inline void arrow(float cx, float cy, int n, int dir, const Color &c)
{
    for (int i = 0; i < n; ++i) {
        const float half = float(i);
        switch (dir) {
        case 0: fill(cx - half, cy - n * .5f + i, half * 2 + 1, 1, c); break;
        case 1: fill(cx - half, cy + n * .5f - i, half * 2 + 1, 1, c); break;
        case 2: fill(cx - n * .5f + i, cy - half, 1, half * 2 + 1, c); break;
        default: fill(cx + n * .5f - i, cy - half, 1, half * 2 + 1, c); break;
        }
    }
}
inline float pulse(float speed = 4.f) { return .5f + .5f * std::sin(state().now * speed); }

// ---------------------------------------------------------------------------------------------
// 2.2.39 the interface's small life (the player's vision: "animated pixel UI (icons wobble, borders pulse,
// magic flickers, items glow subtly) staying Alpha-style"). Everything here is slow and faint: a
// hovered icon wobbles once and settles, a pressed button squishes and springs back, card rims
// breathe over seconds, enchanted items hold a soft glow with a mote or two, epic and legendary
// items catch a slow sheen every few seconds. No white, no flash, no cadence faster than a breath.

// Seconds a key (with a sub index: the cell, the node) has been under the pointer; -1 when it is not.
// A small table, so only the few things hovered at once are tracked.
struct HoverTrack {
    const void *key = nullptr;
    int sub = 0, last = -10;
    unsigned long long since = 0;
};
inline float hoverFor(const void *key, int sub, bool over)
{
    static HoverTrack table[8];
    State &s = state();
    HoverTrack *slot = nullptr, *oldest = &table[0];
    for (HoverTrack &h : table) {
        if (h.key == key && h.sub == sub) { slot = &h; break; }
        if (h.last < oldest->last) oldest = &h;
    }
    if (!over) {
        if (slot) slot->key = nullptr;
        return -1.f;
    }
    const unsigned long long now = GetTickCount64();
    if (!slot) { slot = oldest; slot->key = key; slot->sub = sub; slot->since = now; }
    else if (slot->last < s.frame - 1) slot->since = now;
    slot->last = s.frame;
    return now >= slot->since ? float(now - slot->since) * .001f : 0.f;
}
// A hovered icon's tilt in degrees: a quick wobble that settles in about half a second, then a
// faint slow sway while the pointer stays.
inline float wobbleTilt(float t)
{
    if (t < 0.f || ui_style::vanilla()) return 0.f;
    return 8.f * std::sin(t * 17.f) * std::exp(-t * 5.5f) + 1.6f * std::sin(t * 2.1f) * (1.f - std::exp(-t * 3.f));
}
// A hovered icon's growth, 0 to 1 with a small overshoot (about 1.12 at a sixth of a second).
inline float wobblePop(float t)
{
    if (t < 0.f || ui_style::vanilla()) return 0.f;
    return 1.f - std::exp(-t * 12.f) * std::cos(t * 18.f);
}
// A picture laid over a rectangle centred on cx, cy, turned by deg degrees (the hovered skill icon).
inline void imageTilted(plasma::Texture *texture, float cx, float cy, float w, float h, float deg, float a = 1.f)
{
    State &s = state();
    if (!s.engine || !texture || w <= 0.f || h <= 0.f) return;
    if (std::fabs(deg) < .05f) { image(texture, cx - w * .5f, cy - h * .5f, w, h, a, true); return; }
    flush(true);
    const float r = deg * .0174533f, c = std::cos(r), sn = std::sin(r);
    const float hx[4] = {-w * .5f, w * .5f, w * .5f, -w * .5f}, hy[4] = {-h * .5f, -h * .5f, h * .5f, h * .5f};
    const float u[4] = {0, 1, 1, 0}, t[4] = {0, 0, 1, 1};
    static const int order[6] = {0, 1, 2, 0, 2, 3};
    plasma::D3D9Vertex v[6];
    for (int i = 0; i < 6; ++i) {
        const int n = order[i];
        v[i].position = plasma::Vector<2, float>(cx + hx[n] * c - hy[n] * sn, cy + hx[n] * sn + hy[n] * c);
        v[i].color = plasma::Vector<4, float>(1.f, 1.f, 1.f, a * s.alpha);
        v[i].firstNormal = plasma::Vector<2, float>(0.f, 0.f);
        v[i].secondNormal = plasma::Vector<2, float>(0.f, 0.f);
        v[i].texture = plasma::Vector<2, float>(u[n], t[n]);
    }
    s.engine->drawTextureTriangles(v, 2, texture, true);
}
// A button's press: -1 while held (the face squishes in a pixel), then a short spring past its
// rest size on release (up to +1 at about 70 ms, settled by 260 ms). In the current space's pixels.
inline float pressSpring(float x, float y, float w, bool down)
{
    struct Press { int key = 0, last = -10; bool down = false; unsigned long long released = 0; };
    static Press table[8];
    if (ui_style::vanilla()) return 0.f; // patch 757: no spring
    State &s = state();
    const int key = int(snap(x)) * 7919 + int(snap(y)) * 31 + int(snap(w));
    Press *slot = nullptr, *oldest = &table[0];
    for (Press &p : table) {
        if (p.key == key) { slot = &p; break; }
        if (p.last < oldest->last) oldest = &p;
    }
    const unsigned long long now = GetTickCount64();
    if (!slot) {
        if (!down) return 0.f;
        slot = oldest; *slot = Press{}; slot->key = key;
    }
    if (slot->last < s.frame - 1) { slot->down = false; slot->released = 0; }
    slot->last = s.frame;
    if (down) { slot->down = true; return -1.f; }
    if (slot->down) { slot->down = false; slot->released = now; }
    if (!slot->released) return 0.f;
    const float t = float(now - slot->released) * .001f;
    if (t >= .26f) { slot->released = 0; return 0.f; }
    return std::sin(t / .26f * 3.14159f) * std::exp(-t * 6.f) * 1.4f;
}
// The slow breath of a card's inner rim, by where the card stands (so two cards never beat as one).
inline float breath(const Rect &q)
{
    if (ui_style::vanilla()) return 1.f; // patch 757: still
    return .5f + .5f * std::sin(state().now * 1.25f + q.x * .013f + q.y * .007f);
}
// Eight small runes, 5 x 7 cells each ('#' lit), shared by the notices and the map's projection.
inline const char *const *runeGlyph(int i)
{
    static const char *const glyphs[8][7] = {
        {"#...#", "#..#.", "#.#..", "##...", "#.#..", "#..#.", "#...#"},
        {"..#..", ".###.", "#.#.#", "..#..", "..#..", "..#..", "..#.."},
        {"#.#.#", ".###.", "..#..", "..#..", "..#..", "..#..", "..#.."},
        {"###..", "#..#.", "###..", "#.#..", "#..#.", "#...#", "#...#"},
        {"..#..", ".#.#.", "#...#", ".#.#.", "..#..", ".#.#.", "#...#"},
        {"#...#", "##.##", "#.#.#", "##.##", "#...#", "#...#", "#...#"},
        {"#....", "##...", "#.#..", "#..#.", "#.#..", "##...", "#...."},
        {"#...#", "##.##", "#.#.#", "#.#.#", "#.#.#", "##.##", "#...#"}};
    return glyphs[((i % 8) + 8) % 8];
}
// Lit cells of a rune, in the order a hand would cut them (top to bottom).
inline int runeCells(int i) { int n = 0; const char *const *g = runeGlyph(i); for (int r = 0; r < 7; ++r) for (int c = 0; c < 5; ++c) n += g[r][c] == '#'; return n; }
// Draws a rune with its top-left at x, y in cells of size c, its first `shown` cells lit (all when
// negative), each with a faint halo for the glow. The newest cells are a little warmer.
inline void rune(int i, float x, float y, float c, const Color &tone, int shown = -1, float a = 1.f)
{
    const char *const *g = runeGlyph(i);
    int n = 0;
    const int total = runeCells(i);
    if (shown < 0) shown = total;
    for (int pass = 0; pass < 2; ++pass) {
        n = 0;
        for (int r = 0; r < 7; ++r)
            for (int col = 0; col < 5; ++col) {
                if (g[r][col] != '#') continue;
                if (n >= shown) continue;
                const float px = x + col * c, py = y + r * c;
                if (pass == 0) fill(px - c, py - c, c * 3.f, c * 3.f, alpha(tone, .07f * a));
                else {
                    const bool fresh = n >= shown - 3 && shown < total;
                    Color ink = fresh ? lift(tone, 1.18f) : tone;
                    ink.a *= a;
                    fill(px, py, c, c, ink);
                }
                ++n;
            }
    }
}
// A soft horizontal band from x0 to x1 (transparent at both ends, a at its middle), kept inside lo..hi.
inline void sheenRow(float centre, float half, float y, float h, float lo, float hi, const Color &c)
{
    auto at = [&](float x) { const float d = std::fabs(x - centre) / (std::max)(1.f, half); return alpha(c, (std::max)(0.f, 1.f - d)); };
    const float a0 = (std::max)(lo, centre - half), a1 = (std::min)(hi, centre), b0 = (std::max)(lo, centre), b1 = (std::min)(hi, centre + half);
    if (a1 > a0) hquad(a0, y, a1 - a0, h, at(a0), at(a1));
    if (b1 > b0) hquad(b0, y, b1 - b0, h, at(b0), at(b1));
}

inline bool rare(const Item *item)
{
    return item && item->category != ItemCategoryNone && item->rarity >= ItemRarityGreen &&
           item->rarity <= ItemRarityYellow && item->category != ItemCategoryQuestItem &&
           item->category != ItemCategoryPlatinumCoin && item->category != ItemCategoryManaCube;
}
inline Color rarityTone(int rarity, float a = 1.f)
{
    const auto c = rarityColor(rarity);
    return rgba(.15f + .85f * c[0], .15f + .85f * c[1], .15f + .85f * c[2], a);
}
// Alpha's rarity names (the tooltip's type line).
inline const wchar_t *rarityName(int rarity)
{
    switch (rarity) {
    case ItemRarityGreen: return L"Uncommon";
    case ItemRarityBlue: return L"Rare";
    case ItemRarityPurple: return L"Epic";
    case ItemRarityYellow: return L"Legendary";
    default: return L"Common";
    }
}
// The well's life for the item in it: an enchanted item (spirit cubes set in it) glows softly from
// the well's floor in its spirits' colour with a mote rising now and then; a rare item's foot glow
// breathes; an epic or legendary item catches a slow sheen that crosses the well every six to eight
// seconds. salt keeps neighbouring wells out of step.
inline void wellAura(const Rect &q, const Item *item, int salt)
{
    if (!q.ok() || !item || item->category == ItemCategoryNone || ui_style::vanilla()) return;
    // Only real spirit cubes count: a pet keeps its name in its spirits, and other Nova items keep data there.
    const bool spirited = item->spiritCount > 0 && item->spiritCount <= Item::SpiritCapacity && item->category != ItemCategoryPet;
    const auto e = spirited ? item->effectColor() : plasma::Vector<4, float>(0, 0, 0, 0);
    const bool magic = e[0] + e[1] + e[2] > 0.f;
    const bool lit = rare(item) && item->rarity >= ItemRarityBlue;
    if (!magic && !lit) return;
    const State &s = state();
    const Rect in = inset(q, float(kr(2)));
    const unsigned mix32 = unsigned(salt) * 2654435761u;
    const float phase = float((mix32 >> 12) & 1023u) / 1023.f;
    if (magic) {
        const Color c = rgba(.30f + .70f * (std::min)(1.f, e[0]), .30f + .70f * (std::min)(1.f, e[1]), .30f + .70f * (std::min)(1.f, e[2]));
        const float b = .5f + .5f * std::sin(s.now * 1.7f + phase * 6.283f);
        quad(in.x, in.y + in.h * .40f, in.w, in.h * .60f, alpha(c, 0.f), alpha(c, .05f + .09f * b));
        // Two motes rise through the well, each visible for part of its climb.
        for (int m = 0; m < 2; ++m) {
            const float u = std::fmod(s.now * .28f + phase + m * .5f, 1.f);
            if (u > .7f) continue;
            const float f = u / .7f;
            const float mx = in.x + in.w * (.22f + .56f * std::fmod(phase * 3.7f + m * .41f + std::floor(s.now * .28f + phase + m * .5f) * .37f, 1.f));
            const float my = in.b() - in.h * (.12f + .70f * f);
            const float d = float(kr(1.5f));
            fill(mx, my, d, d, alpha(lift(c, 1.15f), .55f * std::sin(f * 3.14159f)));
        }
    }
    if (!lit) return;
    const Color tone = rarityTone(item->rarity);
    if (item->rarity == ItemRarityBlue) {
        quad(in.x, in.b() - in.h * .30f, in.w, in.h * .30f, alpha(tone, 0.f), alpha(tone, .08f * (.5f + .5f * std::sin(s.now * 1.3f + phase * 6.283f))));
        return;
    }
    const float period = 6.f + 2.f * phase;
    const float u = std::fmod(s.now + phase * period, period) / .9f;
    if (u >= 1.f) return;
    const Color sheen = alpha(mix(lift(tone, 1.3f), rgba(1.f, 1.f, 1.f), .25f), .20f * std::sin(u * 3.14159f));
    const int rows = 4;
    const float rh = in.h / rows, half = in.w * .16f;
    for (int r = 0; r < rows; ++r) {
        const float centre = in.x - half + (in.w + 2.f * half) * u + (rows - 1 - r) * in.w * .07f - in.w * .1f;
        sheenRow(centre, half, in.y + r * rh, rh, in.x + 1.f, in.r() - 1.f, sheen);
    }
}

// ---------------------------------------------------------------------------------------------
// Text: Alpha's two passes (a dark stroke, then the fill).

inline plasma::ScalableFont *font()
{
    State &s = state();
    return s.engine ? s.engine->getFontEngine()->getFont(L"resource1.dat") : nullptr;
}
inline float textWidth(const std::wstring &text, float size)
{
    plasma::ScalableFont *f = font();
    if (!f || text.empty()) return 0.f;
    plasma::Matrix<float> flat;
    flat.identity();
    plasma::Vector<2, float> low{}, high{};
    f->measure(text, flat, size * state().k, 0.f, 0.f, 0.f, -1.f, low, high, 0, true, -1, false);
    return high[0] - (std::min)(0.f, low[0]);
}
// Room is measured in screen pixels, sizes in menu units. Leave a stroke on each side.
inline float fitSize(const std::wstring &label, float size, float room)
{
    const float width = textWidth(label, size);
    const float available = (std::max)(1.f, room - 4.f * K());
    return width > available ? size * available / width : size;
}
// Text with its baseline at y: align 0 starts at x, 1 is centred on x, 2 ends at x. Flushes the
// quads first. window: in window pixels (true) or in the current node's space (a widget's draw).
inline void text(const std::wstring &s, float x, float y, float size, const Color &ink, int align = 0,
                 bool window = true, float stroke = 2.f)
{
    State &st = state();
    if (!st.engine || s.empty()) return;
    flush(window);
    plasma::Matrix<float> previous, flat;
    if (window) {
        st.engine->getModelViewMatrix(previous);
        flat.identity();
        st.engine->loadMatrix(flat);
    }
    // Patch 757: under the vanilla look the lettering takes Alpha's colours too (slate inks to white).
    Color t = ink;
    if (ui_style::vanilla()) ui_style::recolour(t.r, t.g, t.b, t.a);
    const float dark[] = {.02f, .03f, .05f, .90f * st.alpha * ink.a}, clear[] = {0, 0, 0, 0};
    const float fillInk[] = {t.r, t.g, t.b, ink.a * st.alpha};
    auto *fonts = st.engine->getFontEngine();
    const int flags = align == 1 ? (1 << plasma::TEXT_CENTER) : align == 2 ? (1 << plasma::TEXT_RIGHT) : 0;
    size *= st.k;
    stroke *= st.k;
    if (stroke > 0.f)
        fonts->renderText(L"resource1.dat", s, 0, 0, snap(x), snap(y), size, stroke, clear, dark, clear, flags, -1, true);
    fonts->renderText(L"resource1.dat", s, 0, 0, snap(x), snap(y), size, 0.f, fillInk, clear, clear, flags, -1, true);
    if (window) st.engine->loadMatrix(previous);
}
// The colours Nova's widgets write in (RGBA arrays for renderText).
inline const float *titleInk() { static const float c[4] = {1.f, 1.f, 1.f, 1.f}; return c; }
inline const float *hoverInk() { static const float c[4] = {.55f, .90f, 1.f, 1.f}; return c; }
// Patch 757: Alpha wrote notes in light grey and section names in white.
inline const float *mutedInk()
{
    static const float c[4] = {.84f, .88f, .94f, 1.f}, v[4] = {.88f, .88f, .88f, 1.f};
    return ui_style::vanilla() ? v : c;
}
inline const float *sectionInk()
{
    static const float c[4] = {.62f, .90f, 1.f, 1.f}, v[4] = {1.f, 1.f, 1.f, 1.f};
    return ui_style::vanilla() ? v : c;
}
inline const float *goldInk() { static const float c[4] = {1.f, .83f, .36f, 1.f}; return c; }

// ---------------------------------------------------------------------------------------------
// Patch 757: the vanilla look's pieces and the two palettes.
#include "cube/NovaSkinVanilla.inl"

// ---------------------------------------------------------------------------------------------
// The pieces.

// The header strip's height on cards that have one.
enum { HeaderHeight = 30 };

// A card: shadow, dark edge, the slate body with a faint lit top line and an inner rim; with a
// header, a lighter strip across the top closed by a cyan accent rule (bright at the left,
// fading to the right).
// style 0 slate, 1 tooltip (darker), 2 forge (warm tint), 3 inner (no shadow, lighter).
inline void card(const Rect &q, int header = 0, int style = 0)
{
    if (!q.ok()) return;
    if (vanilla::on()) { vanilla::card(q, style); return; } // patch 757
    const float k = K();
    const int r = (q.w >= 120 * k && q.h >= 80 * k) ? kr(5) : kr(3);
    const int b = kr(1.5f);
    header = header > 0 ? kr(float(header)) : 0;
    Color top = pal::bodyTop, low = pal::bodyLow;
    if (style == 1) { top = rgba(.090f, .100f, .135f, .97f); low = rgba(.060f, .066f, .092f, .97f); }
    if (style == 2) { top = rgba(.190f, .150f, .140f, .95f); low = rgba(.120f, .092f, .088f, .95f); }
    if (style == 3) { top = rgba(.175f, .200f, .260f, .80f); low = rgba(.130f, .150f, .200f, .80f); }
    // 2.2.16 (the player: the guild, quest and talk menus "slightly transparent like the old inventory
    // looked", not solid black): style 4 is glass, Alpha's old see-through slate; the world shows
    // through the body and, a little less, through the header.
    // 2.2.226 (the player, the notice card "The Dark Well": still reads as solid): the glass is thinner.
    if (style == 4) { top = rgba(.105f, .125f, .170f, .56f); low = rgba(.060f, .072f, .102f, .52f); }
    if (style != 3) {
        if (style == 4) rounded(q.x + 2 * k, q.y + 3 * k, q.w, q.h, r + 1, rgba(0, 0, 0, .16f), rgba(0, 0, 0, .16f));
        else shadow(q, r);
    }
    rounded(q, r, style == 4 ? alpha(pal::edge, .62f) : pal::edge);
    const Rect in = inset(q, float(b));
    rounded(in, r - 1, top, low);
    if (header > 0 && header < in.h) {
        Color ht = pal::headTop, hl = pal::headLow;
        if (style == 2) { ht = rgba(.300f, .200f, .160f, .98f); hl = rgba(.240f, .155f, .120f, .98f); }
        if (style == 4) { ht = rgba(.190f, .225f, .300f, .80f); hl = rgba(.150f, .180f, .245f, .78f); }
        rounded(in.x, in.y, in.w, float(header), r - 1, ht, hl, CornersTop);
        const Color line = style == 2 ? pal::ember : pal::accent;
        const float y = in.y + header;
        const float bright = (std::min)(160.f * k, in.w * .5f);
        const float t = float(kr(2.f));
        const float glow = .86f + .14f * breath(q); // 2.2.39
        hquad(in.x + 1, y - t, bright, t, alpha(line, glow), alpha(line, .45f));
        hquad(in.x + 1 + bright, y - t, in.w - 2 - bright, t, alpha(line, .45f), alpha(line, .10f));
        fill(in.x + 1, y, in.w - 2, float(kr(1.f)), rgba(0, 0, 0, .40f));
    }
    fill(in.x + r, in.y, in.w - 2 * r, 1, style == 2 ? rgba(1.f, .85f, .7f, .22f) : pal::rimTop);
    // 2.2.39: the inner rim breathes, slowly and faintly (the player's vision: "borders pulse").
    outline(inset(in, 1), (std::max)(0, r - 1), alpha(pal::rim, (style == 1 ? .70f : .75f) * (.80f + .20f * breath(q))));
}

// A section label: small cyan capitals, a rule running on to the right.
inline void section(const std::wstring &label, float x, float y, float w, bool window = true)
{
    if (vanilla::on()) { vanilla::section(label, x, y, window); return; } // patch 757
    const float k = K();
    const float tw = textWidth(label, 9.f);
    if (w > tw + 16.f * k) divider(x + tw + 8.f * k, y - 4.f * k, w - tw - 8.f * k, rgba(.55f, .78f, .92f, .55f));
    text(label, x, y, 9.f, pal::label, 0, window, 2.f);
}

// A well for an item: a rounded dark slot whose edge (and an inner glow from below) takes the
// rarity colour for a rare item; cyan and a little lighter under the pointer.
inline void well(const Rect &q, bool hover, int rarity, bool empty)
{
    // 2.2.8: a plain, thick border that always reads against the icon (light slate; white-cyan
    // under the pointer). A rare item's colour sits in a bar along the well's foot and a corner
    // tag, never in the rim, so neighbouring slots stay distinct.
    if (!q.ok()) return;
    if (vanilla::on()) { vanilla::well(q, hover); return; } // patch 757
    const bool lit = rarity >= ItemRarityGreen && rarity <= ItemRarityYellow;
    const int r = kr(4), b = kr(2);
    const Color border = hover ? rgba(.86f, .97f, 1.f) : (empty ? alpha(pal::wellEdge, .70f) : pal::wellEdge);
    rounded(grow(q, 1), r + 1, alpha(pal::edge, .90f));
    rounded(q, r, border);
    const Rect in = inset(q, float(b));
    rounded(in, (std::max)(1, r - b), alpha(pal::wellTop, empty ? .88f : .97f), alpha(pal::wellLow, empty ? .88f : .97f));
    if (lit) {
        const Color c = rarityTone(rarity);
        const float bar = float(kr(3));
        quad(in.x, in.b() - in.h * .35f, in.w, in.h * .35f - bar, alpha(c, 0.f), alpha(c, .22f));
        fill(in.x + float(kr(2)), in.b() - bar, in.w - float(kr(4)), bar, c);
        const int tag = kr(6);
        for (int i = 0; i < tag; ++i) fill(in.x, in.y + i, float(tag - i), 1, c);
    }
    if (hover) rounded(in, (std::max)(1, r - b), rgba(.70f, .92f, 1.f, .10f), rgba(.70f, .92f, 1.f, .04f));
}

// A button: rounded slate (teal when primary); lighter with a cyan edge under the pointer,
// pressed in while held.
inline void button(const Rect &rest, bool hover, bool down, bool primary)
{
    if (!rest.ok()) return;
    if (vanilla::on()) { vanilla::button(rest, hover, down); return; } // patch 757
    // 2.2.39: a press squishes the button a pixel in; on release it springs a little past its size
    // and settles (the player's vision: buttons that feel pressed). The label stays where it was.
    const float spring = pressSpring(rest.x, rest.y, rest.w, down) * K();
    const Rect q = spring != 0.f ? grow(rest, spring) : rest;
    const int r = kr(q.h >= 20 * K() ? 4 : 3), b = kr(1.5f);
    Color top = primary ? pal::tealTop : pal::buttonTop, low = primary ? pal::tealLow : pal::buttonLow;
    if (hover) { top = lift(top, 1.25f); low = lift(low, 1.2f); }
    if (down) std::swap(top, low);
    if (!down) rounded(q.x, q.y + K(), q.w, q.h, r, rgba(0, 0, 0, .30f), rgba(0, 0, 0, .30f));
    rounded(q, r, hover ? rgba(.86f, .97f, 1.f) : pal::edge);
    const Rect face = inset(q, float(b));
    rounded(face, (std::max)(1, r - b), top, low);
    if (!down) fill(face.x + r, face.y, face.w - 2 * r, float(kr(1)), rgba(1, 1, 1, .20f));
}

// A tab segment around a tab icon. Horizontal tabs stand on a card's top edge (rounded at the
// top); vertical tabs on its left edge (rounded at the left). The open tab takes the header's
// colour, a cyan mark and joins the card; the others are darker; the hovered one gets a cyan edge.
inline void tabPlate(const Rect &icon, bool selected, bool hover, bool vertical)
{
    if (!icon.ok()) return;
    if (vanilla::on()) { vanilla::tabPlate(icon, selected, hover); return; } // patch 757
    const float k = K();
    Rect p = grow(icon, 4.f * k);
    if (vertical) { p.w += 4.f * k; if (selected) { p.x -= 2.f * k; p.w += 2.f * k; } }
    else { p.h += 4.f * k; if (selected) { p.y -= 2.f * k; p.h += 2.f * k; } }
    const int corners = vertical ? CornersLeft : CornersTop;
    const int r = kr(4), b = kr(1.5f);
    Color top = selected ? lift(pal::headTop, 1.15f) : rgba(.110f, .125f, .165f, .96f);
    Color low = selected ? lift(pal::headLow, 1.15f) : rgba(.085f, .098f, .130f, .96f);
    if (hover && !selected) { top = lift(top, 1.4f); low = lift(low, 1.35f); }
    rounded(p, r, selected ? rgba(.86f, .97f, 1.f) : (hover ? rgba(.62f, .86f, 1.f) : pal::edge), corners);
    const Rect in = vertical ? Rect{p.x + b, p.y + b, p.w - b, p.h - 2 * b} : Rect{p.x + b, p.y + b, p.w - 2 * b, p.h - b};
    rounded(in, (std::max)(1, r - b), top, low, corners);
    const float t = float(kr(3));
    if (selected) {
        if (vertical) fill(in.x, in.y + 3 * k, t, in.h - 6 * k, pal::accent);
        else fill(in.x + 3 * k, in.y, in.w - 6 * k, t, pal::accent);
    } else {
        if (vertical) fill(p.r() - t, p.y, t, p.h, rgba(0, 0, 0, .35f));
        else fill(p.x, p.b() - t, p.w, t, rgba(0, 0, 0, .35f));
    }
}

// A text tab (Nova's own tab rows: Gear / Stats, Wares / Smithy): a small rounded segment with
// its label centred; the open one lighter with a cyan underline. In window pixels or in the
// current node's space.
inline void textTab(const Rect &q, const std::wstring &label, bool selected, bool hover, bool window)
{
    if (vanilla::on()) { vanilla::textTab(q, label, selected, hover, window); return; } // patch 757
    const float k = K();
    Color top = selected ? rgba(.30f, .40f, .54f, .98f) : rgba(.12f, .14f, .19f, .94f);
    Color low = selected ? rgba(.24f, .32f, .44f, .98f) : rgba(.09f, .11f, .15f, .94f);
    if (hover && !selected) { top = lift(top, 1.4f); low = lift(low, 1.35f); }
    const int r = kr(3), b = kr(1.5f);
    rounded(q, r, selected ? rgba(.86f, .97f, 1.f) : (hover ? rgba(.62f, .86f, 1.f) : pal::edge));
    rounded(inset(q, float(b)), (std::max)(1, r - b), top, low);
    if (selected) fill(q.x + 4 * k, q.b() - b - 3 * k, q.w - 8 * k, 2 * k, pal::accent);
    text(label, q.cx(), q.y + q.h * .5f + 4.f * k, 10.f, selected ? rgba(1, 1, 1) : (hover ? rgba(.85f, .96f, 1.f) : pal::muted), 1,
         window, 2.f);
}

// An amount of coins in Alpha's colours, ending at x: gold, silver and copper ("12g 5s 40c").
// all: every denomination (the purse); otherwise the empty ones are left out. Returns where the
// written amount begins.
inline float coins(int copperBalance, float x, float y, float size, bool window, bool all = false)
{
    if (copperBalance < 0) copperBalance = 0;
    const int values[3] = {copperBalance % 100, copperBalance / 100 % 100, copperBalance / 10000};
    const Color tones[3] = {rgba(.90f, .58f, .20f), rgba(.80f, .83f, .88f), rgba(1.f, .88f, .28f)};
    const wchar_t *marks[3] = {L"c", L"s", L"g"};
    float at = x;
    for (int i = 0; i < 3; ++i) {
        if (!all && values[i] == 0 && !(i == 0 && copperBalance == 0)) continue;
        const std::wstring s = std::to_wstring(values[i]) + marks[i];
        text(s, at, y, size, tones[i], 2, window, 2.f);
        at -= textWidth(s, size) + size * .6f * K();
    }
    return at;
}

// ---------------------------------------------------------------------------------------------
// Geometry of a node as the engine is about to draw it.

inline plasma::Matrix<float> currentMatrix()
{
    plasma::Matrix<float> m;
    m.identity();
    if (state().engine) state().engine->getModelViewMatrix(m);
    return m;
}
// The shape's extent through a matrix (with the enclosing widget's stretch), in window pixels.
inline Rect shapeRect(plasma::Node *n, const plasma::Matrix<float> &m)
{
    Rect r;
    plasma::Shape *shape = n ? n->getShape() : nullptr;
    if (!shape) return r;
    plasma::Vector<2, float> lo = shape->getMinimum(), hi = shape->getMaximum();
    if (n->m_enclosingWidget && shape->isDeformable()) {
        lo = n->m_enclosingWidget->deform(lo, n);
        hi = n->m_enclosingWidget->deform(hi, n);
    }
    const plasma::Vector<2, float> c[4] = {m.transform(lo), m.transform(plasma::Vector<2, float>(hi[0], lo[1])), m.transform(hi),
                                           m.transform(plasma::Vector<2, float>(lo[0], hi[1]))};
    float x0 = c[0][0], y0 = c[0][1], x1 = x0, y1 = y0;
    for (const auto &p : c) {
        x0 = (std::min)(x0, p[0]); y0 = (std::min)(y0, p[1]);
        x1 = (std::max)(x1, p[0]); y1 = (std::max)(y1, p[1]);
    }
    r.x = snap(x0); r.y = snap(y0); r.w = snap(x1) - r.x; r.h = snap(y1) - r.y;
    return r;
}
inline Rect ownRect(plasma::Node *n) { return shapeRect(n, currentMatrix()); }
inline plasma::Node *child(plasma::Node *n, const wchar_t *name)
{
    for (plasma::Node *c : n->m_children)
        if (c->getName() == name) return c;
    return nullptr;
}
inline Color fillOf(plasma::Node *n)
{
    if (!n || !n->display()) return rgba(1, 1, 1, 1);
    const auto f = n->display()->fillColor();
    return rgba(f[0], f[1], f[2], f[3]);
}
inline bool hovered(plasma::Node *n)
{
    return n && n->widget() && n->widget()->isPointerOver();
}
inline bool inside(const Rect &r) { const State &s = state(); return s.px >= r.x && s.px < r.r() && s.py >= r.y && s.py < r.b(); }
inline bool textured(plasma::Node *n)
{
    plasma::Shape *shape = n ? n->getShape() : nullptr;
    if (!shape || (shape->getType() != plasma::SHAPE_SMOOTH_MESH && shape->getType() != plasma::SHAPE_MESH)) return false;
    return static_cast<plasma::MeshShape *>(shape)->m_texture.value() != plasma::NO_OBJECT_ID;
}

// Seconds since the key began to show (it was not drawn the frame before), from a fixed table.
inline float openedFor(const void *key)
{
    State &s = state();
    const unsigned long long now = GetTickCount64();
    Track *oldest = &s.tracks[0];
    for (Track &t : s.tracks) {
        if (t.node == key) {
            if (t.last < s.frame - 1) t.opened = now;
            t.last = s.frame;
            return now >= t.opened ? float(now - t.opened) * .001f : 0.f;
        }
        if (t.last < oldest->last) oldest = &t;
    }
    oldest->node = key; oldest->last = s.frame; oldest->opened = now;
    return 0.f;
}

// ---------------------------------------------------------------------------------------------
// The roles.

inline InventoryWidget *listOf(GameController &g, plasma::Node *panel)
{
    if (panel == g.m_inventoryNode) return g.m_inventoryWidget;
    if (panel == g.m_craftingNode) return g.m_craftingWidget;
    if (panel == g.m_tradePanel) return g.m_tradeWidget;
    return nullptr;
}
// The title a card wears in its header strip when its widget does not write one itself.
inline const wchar_t *panelTitle(GameController &g, plasma::Node *n)
{
    if (n == g.m_optionsPanel) return L"Options";
    // (The character creation's style card has no header: its first row starts 12 pixels down.)
    if (n == g.m_blueprintNode) return L"Recipe";
    // 2.2.15: the customization bench writes no title of its own.
    if (n == g.m_voxelPanel) return L"Customization Bench";
    return nullptr;
}

inline void drawPanel(GameController &g, plasma::Node *n)
{
    const Rect r = ownRect(n);
    if (!r.ok()) return;
    const float opened = openedFor(n);
    State &s = state();
    s.alpha *= (std::max)(.35f, (std::min)(1.f, .35f + opened / .14f * .65f));
    InventoryWidget *list = listOf(g, n);
    const bool sheet = g.m_characterWidget && g.m_characterWidget->getParentWidget() &&
                       n == g.m_characterWidget->getParentWidget()->getNode();
    const bool system = n == g.m_systemPanel;
    const wchar_t *name = panelTitle(g, n);
    const bool forge = list && list->m_viewMode == InventoryViewVendor && list->m_section == InventoryWidget::SectionForge;
    // The skill screen writes its own title ("Skills") into its header strip.
    const int header = (list || sheet || system || name || n == g.m_skillPanel) ? HeaderHeight : 0;
    card(r, header, forge ? 2 : 0);
    if (list) {
        // The scroll groove and the footer well (the bag's purse, the vendor's deal).
        if (list->m_rowCount > 1) {
            // Centred under the thumb, which stands 28 pixels from the list's right edge.
            const float k = K();
            const float thumb = list->m_scrollButton && list->m_scrollButton->widget() ? list->m_scrollButton->widget()->viewWidth() : 20.f;
            const Rect groove{snap(r.r() - 33.f * k + thumb * .5f), r.y + (float(list->m_trackTop) - 2.f) * k, 10.f * k,
                              r.h - (float(list->m_trackTop + list->m_trackBottom) - 4.f) * k};
            if (groove.h > 10) rounded(groove, kr(3), rgba(.03f, .04f, .06f, .80f));
        }
        if (list->m_footer > 0) {
            const float k = K();
            const Rect foot{r.x + 8.f * k, r.b() - (float(list->m_footer) - 2.f) * k, r.w - 16.f * k, (float(list->m_footer) - 10.f) * k};
            divider(r.x + 10.f * k, foot.y - 5.f * k, r.w - 20.f * k, rgba(.60f, .68f, .82f, .50f));
            rounded(foot, kr(3), rgba(.05f, .06f, .085f, .65f), rgba(.07f, .08f, .11f, .65f));
            outline(foot, kr(3), rgba(.45f, .52f, .65f, .45f));
        }
        return;
    }
    if (name) text(name, r.x + 14.f * K(), r.y + 21.f * K(), 12.f, rgba(1, 1, 1), 0, true, 2.f);
    // Patch 724 (the player: "There's currently no way to view the join code. Make it so if I open up the pause
    // menu, it'll show the code there"): a host's pause menu carries the code on a card under it.
    if (system) {
        const std::wstring code = g.hostCode();
        if (!code.empty()) {
            const float k = K();
            const Rect box{r.x, r.b() + 8.f * k, r.w, 52.f * k};
            card(box, 0, 0);
            text(L"Join code", box.cx(), box.y + 19.f * k, 9.f, rgba(.74f, .80f, .90f), 1, true, 2.f);
            text(code.c_str(), box.cx(), box.y + 40.f * k, fitSize(code,15.f,box.w-12.f*k), rgba(1, 1, 1), 1, true, 2.f);
        }
    }
}

// The list cell's stack and state, from its place in the grid.
struct CellInfo {
    const ItemStack *stack = nullptr;
    int index = -1;
    InventoryWidget *list = nullptr;
};
inline CellInfo cellInfo(GameController &g, plasma::Node *cell, const Rect &r)
{
    CellInfo info;
    InventoryWidget *list = cell->getParent() ? listOf(g, cell->getParent()) : nullptr;
    if (!list || !list->m_inventory || list->m_tabIndex < 0 ||
        list->m_tabIndex >= (int)list->m_inventory->m_inventoryTabs.size() || list->m_tabIndex >= (int)list->m_scrollRows.size())
        return info;
    const auto content = list->getContentPosition();
    const float k = K();
    // m_cellWidth / m_cellHeight are already at the menus' scale.
    const float pitchX = list->m_cellWidth + 5 * k, pitchY = list->m_cellHeight + 5 * k;
    const int columns = list->gridColumns();
    const int column = (int)std::floor((r.x - (content[0] + 10.f * k)) / pitchX + .5f);
    const int row = (int)std::floor((r.y - (content[1] + 40.f * k)) / pitchY + .5f);
    info.list = list;
    if (column < 0 || column >= columns || row < 0 || row >= list->gridRows()) return info;
    const int slot = columns * list->m_scrollRows[list->m_tabIndex] + row * columns + column;
    if (slot < 0 || slot >= list->shownCount()) return info;
    const int index = list->shownIndex(slot);
    const auto &tab = list->m_inventory->m_inventoryTabs[list->m_tabIndex];
    info.index = index;
    if (index >= 0 && index < (int)tab.size()) info.stack = &tab[index];
    return info;
}

inline void drawCell(GameController &g, plasma::Node *n, bool wide)
{
    const Rect r = ownRect(n);
    if (!r.ok()) return;
    const CellInfo info = cellInfo(g, n, r);
    const ItemStack *stack = info.stack;
    const bool filled = stack && stack->item.category != ItemCategoryNone &&
                        (stack->quantity != 0 || (info.list && info.list->m_viewMode != InventoryViewBag));
    if (wide && info.list && !stack) return; // the rows past a list's end stay blank
    const int rarity = filled && rare(&stack->item) ? stack->item.rarity : -1;
    const bool hover = inside(r) && g.isCursorVisible();
    if (!wide) {
        if (!vanilla::on()) well(r, hover, rarity, !filled);
        if (filled && info.list && g.m_player && info.list->m_inventory == &g.m_player->m_inventory &&
            fresh_pickup::highlighted(stack->item, hover)) {
            auto wash = inset(r, float(kr(2)));
            if (rarity >= ItemRarityGreen) wash.h -= float(kr(4));
            rounded(wash, kr(2), rgba(.09f,.39f,.74f,.97f), rgba(.045f,.20f,.45f,.97f));
        }
        if (filled) wellAura(r, &stack->item, info.index * 31 + (info.list ? info.list->m_tabIndex : 0) * 977); // 2.2.39
        return;
    }
    // A row card: the item's well at the left, then a rounded strip for the name and the price.
    const float k = K();
    const Rect socket{r.x, r.y, (std::min)(r.h, r.w), r.h};
    const Rect strip{socket.r() - 4.f * k, r.y + 3 * k, r.w - socket.w + 4.f * k, r.h - 6 * k};
    int kind = -1;
    if (filled && info.list == g.m_tradeWidget && info.list->m_section == InventoryWidget::SectionForge) {
        size_t first = 0, count = 0;
        if (smithy::forgeRows(g, first, count) && info.index >= (int)first && info.index < (int)(first + count))
            kind = smithy::forgeKind(size_t(info.index) - first);
    }
    if (!vanilla::on()) {
        Color top = rgba(.135f, .155f, .205f, filled ? .94f : .40f), low = rgba(.105f, .120f, .160f, filled ? .94f : .40f);
        if (hover) { top = lift(top, 1.45f); low = lift(low, 1.4f); }
        if (kind >= 0) { top = mix(top, rgba(.30f, .19f, .12f, .92f), .55f); low = mix(low, rgba(.20f, .12f, .08f, .92f), .55f); }
        rounded(strip, kr(3), hover ? rgba(.86f, .97f, 1.f) : alpha(pal::edge, .9f));
        rounded(inset(strip, float(kr(1.5f))), kr(2), top, low);
        if (filled) {
            Color stripe = rarity >= 0 ? rarityTone(rarity) : rgba(.42f, .48f, .58f, .8f);
            if (kind == 0) stripe = pal::good;
            else if (kind == 1) stripe = pal::muted;
            else if (kind == 2) stripe = pal::ember;
            else if (kind == 3) stripe = pal::accent;
            fill(strip.r() - 6.f * k, strip.y + 4 * k, 3 * k, strip.h - 8 * k, stripe);
        }
        well(socket, hover, rarity, !filled);
        if (filled) wellAura(socket, &stack->item, info.index * 31 + 7919); // 2.2.39
    }
    if (kind >= 0) {
        static const wchar_t *kinds[] = {L"Ready to collect", L"On the anvil", L"Commission", L"Upgrade"};
        text(kinds[kind], strip.r() - 12.f * k, strip.y + 12.f * k, fitSize(kinds[kind],8.f,78.f*k), kind == 0 ? pal::good : kind == 2 ? pal::ember : pal::muted, 2,
             true, 1.5f);
    }
}

inline void drawSelector(const Rect &r)
{
    if (!r.ok()) return;
    if (vanilla::on()) { vanilla::selector(r); return; } // patch 757
    const Rect a = grow(r, (2.f + pulse(5.f)) * K());
    outline(a, kr(5), rgba(.86f, .97f, 1.f));
    outline(inset(a, 1), kr(4), rgba(.86f, .97f, 1.f));
    outline(inset(a, 2), kr(3), alpha(pal::accent, .6f));
}

inline void drawTab(GameController &g, plasma::Node *n)
{
    const Rect icon = ownRect(n);
    if (!icon.ok()) return;
    plasma::Node *frame = child(n, L"frame");
    const Color f = fillOf(frame);
    const bool selected = f.g > .5f && f.r < .5f && f.b < .5f;
    const bool hover = f.g > .5f && f.r < .5f && f.b > .5f;
    bool vertical = false;
    if (plasma::Node *parent = n->getParent())
        if (g.m_craftingWidget && parent == g.m_craftingWidget->getNode()) vertical = g.m_craftingWidget->m_verticalTabs;
    tabPlate(icon, selected, hover, vertical);
}

inline void drawArrow(plasma::Node *n, int dir)
{
    const Rect r = ownRect(n);
    if (!r.ok()) return;
    const bool hover = hovered(n), down = hover && state().pressed;
    if (vanilla::on()) { vanilla::arrowButton(r, dir, hover); return; } // patch 757
    const Rect q = inset(r, 2 * K());
    rounded(q, kr(3), hover ? rgba(.86f, .97f, 1.f) : pal::edge);
    rounded(inset(q, float(kr(1.5f))), kr(2), hover ? lift(pal::buttonTop, 1.3f) : pal::buttonTop, down ? pal::buttonTop : pal::buttonLow);
    const int size = (int)(std::max)(3.f, (std::min)(q.w, q.h) * .40f);
    arrow(snap(q.cx()), snap(q.cy()), size, dir, rgba(1.f, 1.f, 1.f));
}

inline void drawThumb(plasma::Node *n)
{
    const Rect r = ownRect(n);
    if (!r.ok()) return;
    const bool hover = hovered(n);
    if (vanilla::on()) { vanilla::thumb(r, hover); return; } // patch 757
    const float k = K();
    const Rect t{snap(r.cx() - 5.f * k), r.y + k, 10.f * k, (std::max)(10.f * k, r.h - 2 * k)};
    rounded(t, kr(5), pal::edge);
    rounded(inset(t, k), kr(4), hover ? rgba(.86f, .97f, 1.f) : rgba(.70f, .76f, .86f), hover ? pal::accent : rgba(.52f, .58f, .68f));
}

inline void drawEdit(plasma::Node *n)
{
    const Rect r = ownRect(n);
    if (!r.ok()) return;
    const bool hover = hovered(n);
    if (vanilla::on()) { vanilla::edit(r, hover); return; } // patch 757
    rounded(r, kr(3), hover ? rgba(.86f, .97f, 1.f) : pal::wellEdge);
    rounded(inset(r, float(kr(1.5f))), kr(2), rgba(.045f, .055f, .080f, .97f), rgba(.080f, .092f, .125f, .97f));
}
// The typed text of an edit field (character name, world name and seed, server address). gui.plx
// gives it Alpha's black ink, made for Alpha's light field; on the skin's dark well it vanished.
// It is written like every other menu text: the dark stroke first (here), then plasma's own pass
// draws the fill, which editTextInk keeps white.
inline void editTextInk(plasma::TextShape *t)
{
    const auto &c = t->m_color.value().m_elements;
    const float want = 1.f;
    if (std::fabs(c[0] - want) < .01f && std::fabs(c[1] - want) < .01f && std::fabs(c[2] - want) < .01f && c[3] > .99f) return;
    t->m_color = plasma::Vector<4, float>(want, want, want, 1.f);
    t->m_strokeColor = plasma::Vector<4, float>(0.f, 0.f, 0.f, 1.f);
    t->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
}
inline void drawEditText(plasma::Node *n)
{
    State &s = state();
    plasma::Shape *shape = n->getShape();
    if (!shape || shape->getType() != plasma::SHAPE_TEXT) return;
    auto *t = static_cast<plasma::TextShape *>(shape);
    editTextInk(t);
    if (!t->m_font || t->m_string.value().empty()) return;
    // The labels above the fields stroke 3 px at 12 px; the same share at the field's own size.
    const float stroke = (std::max)(2.f, (std::min)(3.f, t->m_pixelSize * .25f));
    const float dark[] = {.02f, .03f, .05f, .90f}, clear[] = {0, 0, 0, 0};
    s.engine->getFontEngine()->lock();
    s.engine->beginTextDrawing(n);
    t->m_font->renderText(t->m_string.value(), 0.f, 0.f, t->m_pixelSize, stroke, t->m_spacing, t->m_lineSpacing,
                          t->m_wrapWidth, clear, dark, clear, t->m_flags, (t->m_hintingFlags & (1 << plasma::TEXT_HINTED)) != 0);
    s.engine->endTextDrawing(n);
    s.engine->getFontEngine()->unlock();
}

// The equipment slots' names, by EquipmentButton index, written under each slot.
inline const wchar_t *equipCaption(int index)
{
    static const wchar_t *names[] = {L"Off Hand", L"Main Hand", L"Ring", L"Ring", L"Neck", L"Shoulders", L"Chest",
                                     L"Hands", L"Feet", L"Light", L"Special", L"Pet", L"Head"};
    return index >= 0 && index < 13 ? names[index] : L"";
}
inline void drawEquip(GameController &g, plasma::Node *n)
{
    const Rect r = ownRect(n);
    if (!r.ok()) return;
    const Item *item = nullptr;
    if (plasma::Node *bg = child(n, L"background"))
        // The background's widget is not always a SpriteWidget; only trust a real one.
        if (auto *sprite = dynamic_cast<SpriteWidget *>(bg->widget())) item = sprite->m_item;
    const bool worn = item && item->category != ItemCategoryNone;
    if (!vanilla::on()) well(r, inside(r) && g.isCursorVisible(), worn && rare(item) ? item->rarity : -1, !worn);
    int index = -1;
    for (int i = 0; i < (int)g.m_equipmentBoxes.size(); ++i)
        if (g.m_equipmentBoxes[i] == n) { index = i; break; }
    if (vanilla::on()) {
        if (index < 0) return;
        const bool right = (index & 1) != 0;
        auto caption=[&](const std::wstring &label,float dy) {
            text(label, right ? r.x - 6.f*K() : r.r() + 6.f*K(), r.cy() + dy*K(),
                 fitSize(label, 9.f, 106.f*K()), vanilla::tone::white, right ? 2 : 0, true, 2.f);
        };
        if (index < 2) {
            caption(right ? L"Right" : L"Left", -3.f);
            caption(L"Weapon", 9.f);
        } else {
            caption(index == 2 ? L"Left Ring" : index == 3 ? L"Right Ring" :
                    index == 5 ? L"Shoulder" : equipCaption(index), 3.f);
        }
        return;
    }
    if (worn) wellAura(r, item, 4001 + index * 53); // 2.2.39
    if (!worn && !vanilla::on()) {
        // An empty slot shows a faint cross.
        const float cx = snap(r.cx()), cy = snap(r.cy()), k = K();
        fill(cx - 5 * k, cy, 11 * k, float(kr(1.5f)), rgba(.62f, .70f, .82f, .40f));
        fill(cx, cy - 5 * k, float(kr(1.5f)), 11 * k, rgba(.62f, .70f, .82f, .40f));
    }
    text(equipCaption(index), r.cx(), r.b() + 11.f * K(), 8.f, worn ? pal::ink : pal::muted, 1, true, 2.f);
}

inline void drawIconPlate(plasma::Node *n)
{
    const Rect icon = ownRect(n);
    if (!icon.ok()) return;
    const bool hover = hovered(n);
    if (vanilla::on()) { vanilla::iconPlate(icon, hover); return; } // patch 757
    const Rect r = grow(icon, 3 * K());
    rounded(r, kr(4), hover ? rgba(.86f, .97f, 1.f) : pal::wellEdge);
    rounded(inset(r, float(kr(2))), kr(3), hover ? lift(pal::buttonTop, 1.2f) : rgba(.20f, .235f, .305f), rgba(.13f, .15f, .20f));
}
inline void drawIconFrame(plasma::Node *n)
{
    const Rect r = ownRect(n);
    if (!r.ok()) return;
    const Color f = fillOf(n);
    const bool tinted = f.r < .9f || f.g < .9f || f.b < .9f;
    if (vanilla::on() && !tinted) return; // patch 757: the plate's own frame is enough
    outline(r, kr(3), tinted ? rgba(f.r, f.g, f.b, 1.f) : rgba(.55f, .62f, .74f, .9f));
    if (tinted) outline(inset(r, 1), kr(3), rgba(f.r, f.g, f.b, 1.f));
}

// The item card: darker than a menu card, sized to what PreviewWidget wrote last frame; a header
// band lit faintly in the item's rarity colour and closed by a rarity rule; a showcase well
// behind the turning model. PreviewWidget writes the name, type line, stats and description in
// those regions.
inline void drawTooltip(GameController &g, plasma::Node *n)
{
    Rect r = ownRect(n);
    if (!r.ok()) return;
    PreviewWidget *preview = g.m_previewWidget;
    const bool main = n == g.m_previewNode;
    const Item *item = main && preview ? preview->m_item : nullptr;
    if (preview) {
        // The cards are laid out at the menus' scale (PreviewWidget): 300 and 250 wide at 1x.
        r.w = snap((main ? 300.f : 250.f) * K());
        const float want = main ? preview->m_cardHeight : preview->m_compareHeight;
        r.h = snap((want > 40.f ? want : 300.f) * K());
    }
    card(r, 0, 1);
    if (!preview || vanilla::on()) return; // patch 757: Alpha's item card is plain glass
    if (item) {
        const Color c = rare(item) ? rarityTone(item->rarity) : rgba(.55f, .62f, .74f);
        const float k = K();
        const float head = (preview->m_headerHeight > 0.f ? preview->m_headerHeight : 44.f) * k;
        quad(r.x + 2, r.y + 2, r.w - 4, head - 2, alpha(c, rare(item) ? .22f : .10f), alpha(c, .03f));
        const float t = float(kr(2));
        hquad(r.x + 2, r.y + head, (r.w - 4) * .6f, t, alpha(c, 1.f), alpha(c, .35f));
        hquad(r.x + 2 + (r.w - 4) * .6f, r.y + head, (r.w - 4) * .4f, t, alpha(c, .35f), alpha(c, 0.f));
        if (preview->m_showcase[2] > 1.f) {
            const Rect w{r.x + preview->m_showcase[0] * k, r.y + preview->m_showcase[1] * k, preview->m_showcase[2] * k,
                         preview->m_showcase[3] * k};
            rounded(w, kr(4), rgba(.035f, .040f, .058f, .75f), rgba(.075f, .085f, .115f, .75f));
            outline(w, kr(4), alpha(c, .45f));
        }
    } else if (!main) {
        const float k = K();
        quad(r.x + 2, r.y + 2, r.w - 4, 26 * k, rgba(.60f, .68f, .80f, .14f), rgba(.60f, .68f, .80f, .0f));
        hquad(r.x + 2, r.y + 26 * k, r.w * .6f, float(kr(2)), rgba(.60f, .68f, .80f, .8f), rgba(.60f, .68f, .80f, .0f));
    }
}

// ---------------------------------------------------------------------------------------------
// The hook.

// 2.2.222g (the player: "Make the create a character button always visible, but leave it grayed out until
// you type your character name in"): one button the menus hold greyed (it is disabled too, so it
// takes no press): its plate is drawn faint and does not light under the pointer.
// Slot 0 is Create Character, slot 1 Create World.
inline plasma::Node *&greyed(int slot = 0) { static plasma::Node *node[2] = {}; return node[slot & 1]; }
inline bool hook(plasma::Node *n)
{
    State &s = state();
    GameController *game = s.game;
    if (!game || !s.engine) return false;
    syncLook(); // patch 757
    GameController &g = *game;
    const int role = n->skinRole();
    // Retain the native frames and cells. Dynamic item cards, slot labels
    // and editable text still need to match the active layout.
    if (ui_style::vanilla()) {
        auto dynamicPanel = [&](plasma::Node *p) {
            return p && (p == g.m_systemPanel || p == g.m_optionsPanel || p == g.m_voxelPanel);
        };
        if (role == RoleHidden) {
            auto *parent = n->getParent();
            // The original slots have two caption nodes. Only our measured
            // caption is wanted, even when a template starts out hidden.
            return (n->getShape() && n->getShape()->getType() == plasma::SHAPE_TEXT) ||
                   (parent && parent->skinRole() == RoleTooltip) || dynamicPanel(parent);
        }
        // Keep Nova's join code, bench and settings titles, new-item
        // highlights and forge order status alongside the Alpha controls.
        if (role != RoleEditText && role != RoleTooltip && role != RoleEquipSlot &&
            role != RoleCell && role != RoleWideCell && !(role == RolePanel && dynamicPanel(n))) return false;
    }
    if (role == RoleHidden) return true;
    if (role == RoleEditText) {
        // The stroke goes under plasma's own fill pass, which still draws (and the caret with it).
        flush(true);
        drawEditText(n);
        return false;
    }
    // The clock and the pointer, also on the start screens (beginFrame runs with the game screen).
    s.now = float(GetTickCount64() % 3600000ull) * .001f;
    {
        const auto p = g.m_engine->getPointer();
        s.px = p[0]; s.py = p[1];
        s.pressed = g.m_engine->isButtonDown(plasma::MOUSE_BUTTON_LEFT);
    }
    const float keep = s.alpha;
    s.alpha = n->display() ? (std::max)(0.f, (std::min)(1.f, fillOf(n).a)) : 1.f;
    // The menus are laid out and drawn at the menus' scale (NovaMenuLayout.h).
    s.k = s.scale;
    bool skip = true;
    switch (role) {
    case RolePanel: s.alpha = 1.f; drawPanel(g, n); break;
    case RoleCell: drawCell(g, n, false); skip = !vanilla::on(); break;
    case RoleWideCell: drawCell(g, n, true); skip = !vanilla::on(); break;
    case RoleSelector: drawSelector(ownRect(n)); break;
    case RoleTab: s.alpha = 1.f; drawTab(g, n); skip = false; break;
    case RoleArrowUp: drawArrow(n, 0); break;
    case RoleArrowDown: drawArrow(n, 1); break;
    case RoleArrowLeft: drawArrow(n, 2); break;
    case RoleArrowRight: drawArrow(n, 3); break;
    case RoleThumb: s.alpha = 1.f; drawThumb(n); break;
    case RoleButton:
    case RoleButtonAlt: {
        bool grey = false;
        for (plasma::Node *p = n; p && !grey; p = p->getParent()) grey = p == greyed(0) || p == greyed(1);
        s.alpha = grey ? .34f : 1.f;
        const bool hover = !grey && hovered(n);
        button(ownRect(n), hover, hover && s.pressed, role == RoleButtonAlt);
        break;
    }
    case RoleEdit: s.alpha = 1.f; drawEdit(n); break;
    case RoleEquipSlot: s.alpha = 1.f; drawEquip(g, n); skip = !vanilla::on(); break;
    case RoleIconPlate:
        s.alpha = 1.f;
        drawIconPlate(n);
        skip = !textured(n);
        break;
    case RoleIconFrame: s.alpha = 1.f; drawIconFrame(n); break;
    case RoleCraftPlate: {
        s.alpha = 1.f;
        const Rect r = ownRect(n);
        if (vanilla::on()) { vanilla::craftPlate(r); break; } // patch 757
        rounded(r, kr(4), pal::wellEdge);
        rounded(inset(r, float(kr(2))), kr(3), rgba(.05f, .06f, .085f, .95f), rgba(.08f, .09f, .12f, .95f));
        break;
    }
    case RoleCraftFill: {
        s.alpha = 1.f;
        const Rect r = ownRect(n);
        if (vanilla::on()) { vanilla::craftFill(r); break; } // patch 757
        rounded(r, 2, rgba(.45f, .90f, 1.f, .95f), rgba(.18f, .58f, .62f, .95f));
        fill(r.x + 2, r.y, r.w - 4, 1, rgba(1, 1, 1, .35f));
        break;
    }
    case RoleTooltip: s.alpha = 1.f; drawTooltip(g, n); break;
    default: skip = false; break;
    }
    flush(true);
    s.alpha = keep;
    return skip;
}

// ---------------------------------------------------------------------------------------------
// Tagging by gui.plx name: the menu templates only. The HUD's ("hpbar", "mpbar", "staminabar",
// "castbar", "experiencebar", "lifebar", the creature life bars, "abilitybutton",
// "quickitembutton", "menubutton", "speech", "landname") are left to Alpha.

inline bool isText(plasma::Node *n) { return n->getShape() && n->getShape()->getType() == plasma::SHAPE_TEXT; }
inline void hideTree(plasma::Node *n)
{
    if (!isText(n)) n->setSkinRole(RoleHidden);
    for (plasma::Node *c : n->m_children) hideTree(c);
}
inline int rootRole(const std::wstring &name)
{
    if (name == L"blackwidget") return RolePanel;
    if (name == L"itembox" || name == L"itemframe") return RoleCell;
    if (name == L"wideitembox") return RoleWideCell;
    if (name == L"itemselector") return RoleSelector;
    if (name == L"tab") return RoleTab;
    if (name == L"upbutton") return RoleArrowUp;
    if (name == L"downbutton") return RoleArrowDown;
    if (name == L"leftbutton") return RoleArrowLeft;
    if (name == L"rightbutton" || name == L"rightarrow") return RoleArrowRight;
    if (name == L"scrollbutton") return RoleThumb;
    if (name == L"button") return RoleButton;
    if (name == L"button2") return RoleButtonAlt;
    if (name == L"edit") return RoleEdit;
    if (name == L"equipmentboxleft" || name == L"equipmentboxright") return RoleEquipSlot;
    if (name == L"skillbutton" || name == L"childskillbutton" || name == L"specializationbutton" || name == L"craftbutton")
        return RoleIconPlate;
    if (name == L"craftbar") return RoleCraftPlate;
    if (name == L"preview" || name == L"equippedpreview") return RoleTooltip;
    return RoleNone;
}
// The typed text nodes anywhere under an edit field.
inline void tagEditText(plasma::Node *n)
{
    for (plasma::Node *c : n->m_children) {
        if (isText(c)) {
            c->setSkinRole(RoleEditText);
            editTextInk(static_cast<plasma::TextShape *>(c->getShape()));
        }
        tagEditText(c);
    }
}
// Tags one template (or live instance) and its parts.
inline void tagTemplate(plasma::Node *n, int role)
{
    if (!n || isText(n)) return;
    n->setSkinRole(role);
    if (role == RoleEdit) tagEditText(n);
    for (plasma::Node *c : n->m_children) {
        const std::wstring &name = c->getName();
        if (isText(c)) {
            // The equipment slots' own labels give way to the skin's captions under each slot
            // (the slots no longer stand in Alpha's two facing columns).
            if (role == RoleEquipSlot) c->setSkinRole(RoleHidden);
            continue;
        }
        switch (role) {
        case RolePanel:
        case RoleTooltip:
        case RoleEdit:
            if (name == L"Shape") c->setSkinRole(RoleHidden);
            break;
        case RoleButton:
        case RoleButtonAlt:
            if (name == L"Shape" || name == L"clip") hideTree(c);
            break;
        case RoleTab:
        case RoleArrowUp: case RoleArrowDown: case RoleArrowLeft: case RoleArrowRight:
            if (name == L"border" || name == L"frame") hideTree(c);
            break;
        case RoleEquipSlot:
            if (name == L"background" || name == L"frame") c->setSkinRole(RoleHidden);
            for (plasma::Node *part : c->m_children)
                if (isText(part)) part->setSkinRole(RoleHidden);
            break;
        case RoleIconPlate:
            if (name == L"frame") c->setSkinRole(RoleIconFrame);
            else if (name == L"border") c->setSkinRole(RoleHidden);
            break;
        case RoleCraftPlate:
            if (name == L"bar") c->setSkinRole(RoleCraftFill);
            else if (name == L"Shape" || name == L"border" || name == L"frame") hideTree(c);
            break;
        default:
            break;
        }
    }
}
// Every live node by name (instances already made keep their template's name).
inline void tagTree(plasma::Node *n)
{
    if (!n) return;
    const int role = rootRole(n->getName());
    if (role != RoleNone) tagTemplate(n, role);
    for (plasma::Node *c : n->m_children) tagTree(c);
}

inline void install(GameController &g, std::initializer_list<plasma::Node *> templates)
{
    State &s = state();
    s.game = &g;
    s.engine = static_cast<plasma::D3D9Engine *>(g.m_engine);
    for (plasma::Node *t : templates) tagTree(t);
    tagTree(g.m_engine->root());
    plasma::g_nodeSkinHook = &hook;
}

// Once a frame before the window is drawn: the clock and the pointer.
inline void beginFrame(GameController &g)
{
    State &s = state();
    if (!s.game) return;
    syncLook(); // patch 757
    ++s.frame;
    s.now = float(GetTickCount64() % 3600000ull) * .001f;
    const auto p = g.m_engine->getPointer();
    s.px = p[0]; s.py = p[1];
    s.pressed = g.m_engine->isButtonDown(plasma::MOUSE_BUTTON_LEFT);
}

// Patch 723 (MapPins.h): on the big map, the coordinates under the pointer in small text beside it, the names
// of the traveler's pins, and the right-click wheel that sets or removes one. Drawn in window pixels with
// the view and projection of the map render just before it (WorldMap::m_view, m_projection). The ground under
// the pointer is found by solving the projection for a level plane and then stepping that plane to the
// terrain's own height there, three times.
inline void mapPins(GameController &g, float w, float h)
{
    State &s = state();
    auto &st = map_pins::state();
    const float k = s.k;
    st.seenMs = GetTickCount64();
    st.hoverValid = false;
    st.hoverPin = false;
    if (!g.m_player) return;
    const auto &V = g.m_worldMap.m_view, &P = g.m_worldMap.m_projection;
    const float vw = float(g.m_engine->viewportWidth()), vh = float(g.m_engine->viewportHeight());
    if (vw < 8.f || vh < 8.f) return;
    const auto &at = g.m_player->m_entityData.position;
    const auto offset = g.getMapOffset();
    const int baseX = int(at[0]), baseY = int(at[1]);
    const float fracX = float(at[0] - Fixed(baseX)) + float(offset[0]), fracY = float(at[1] - Fixed(baseY)) + float(offset[1]);
    const float baseZ = float(at[2]);
    struct Clip { float x, y, w, depth; };
    const auto clip = [&](float X, float Y, float Z) {
        const plasma::Vector<3, float> q = V * plasma::Vector<3, float>(X, Y, Z);
        return Clip{P[0] * q[0] + P[4] * q[1] + P[8] * q[2] + P[12], P[1] * q[0] + P[5] * q[1] + P[9] * q[2] + P[13],
                    P[3] * q[0] + P[7] * q[1] + P[11] * q[2] + P[15], q[2]};
    };
    // A point of the map (blocks from the map's centre) in window pixels; false behind the view.
    const auto pixelOf = [&](float X, float Y, float Z, float &px, float &py) {
        const Clip c = clip(X, Y, Z);
        if (c.depth <= 0.f || std::fabs(c.w) < 1e-6f) return false;
        px = (c.x / c.w) * vw * .5f + vw * .5f;
        py = vh * .5f - (c.y / c.w) * vh * .5f;
        return true;
    };
    const float nx = s.px / (vw * .5f) - 1.f, ny = 1.f - s.py / (vh * .5f);
    float X = 0.f, Y = 0.f, level = 0.f;
    bool found = false;
    for (int pass = 0; pass < 4; ++pass) {
        const Clip a = clip(0.f, 0.f, level), bx = clip(128.f, 0.f, level), cy = clip(0.f, 128.f, level);
        const float Bx = (bx.x - a.x) / 128.f, By = (bx.y - a.y) / 128.f, Bw = (bx.w - a.w) / 128.f;
        const float Cx = (cy.x - a.x) / 128.f, Cy = (cy.y - a.y) / 128.f, Cw = (cy.w - a.w) / 128.f;
        const float a11 = Bx - nx * Bw, a12 = Cx - nx * Cw, b1 = nx * a.w - a.x;
        const float a21 = By - ny * Bw, a22 = Cy - ny * Cw, b2 = ny * a.w - a.y;
        const float det = a11 * a22 - a12 * a21;
        if (std::fabs(det) < 1e-12f) { found = false; break; }
        X = (b1 * a22 - a12 * b2) / det;
        Y = (a11 * b2 - b1 * a21) / det;
        const Clip there = clip(X, Y, level);
        found = there.depth > 0.f && std::fabs(X) < 60000.f && std::fabs(Y) < 60000.f;
        if (!found) break;
        const int wx = baseX + int(std::floor(fracX + X)), wy = baseY + int(std::floor(fracY + Y));
        if (wx < 0 || wy < 0 || wx >= BlocksPerWorld || wy >= BlocksPerWorld) { found = false; break; }
        st.hoverX = wx; st.hoverY = wy;
        const float ground = g.m_world.terrainHeight(wx, wy, 0);
        st.hoverZ = int(ground);
        level = ground - baseZ;
    }
    const bool inFrame = s.px > 12.f * k && s.py > 36.f * k && s.px < w - 12.f * k && s.py < h - 12.f * k;
    st.hoverValid = found && inFrame;
    // The pins' names, and the pin under the pointer.
    const auto pins = g.m_worldMap.pins();
    const float lift = 100.f + (std::clamp)(9.f / (std::max)(.05f, g.m_mapZoom), .6f, 60.f) * 9.f;
    float nearest = 22.f * k;
    for (const auto &p : pins) {
        const float dx = float(p[0] - baseX) - fracX, dy = float(p[1] - baseY) - fracY;
        float px, py;
        if (!pixelOf(dx, dy, float(p[2]) - baseZ + lift, px, py)) continue;
        if (px < 0.f || py < 0.f || px > w || py > h) continue;
        const auto &kind = map_pins::kinds[(std::clamp)(p[3], 0, map_pins::KindCount - 1)];
        text(kind.name, px, py - 12.f * k, 8.f, rgba(kind.r, kind.g, kind.b), 1, true, 2.f);
        const float away = std::hypot(px - s.px, py - s.py);
        if (!st.wheel && away < nearest) { nearest = away; st.hoverPin = true; st.hoverPinX = p[0]; st.hoverPinY = p[1]; }
    }
    // The coordinates under the pointer, beside it.
    if (st.hoverValid && !st.wheel) {
        wchar_t line[64];
        swprintf(line, 64, L"E %d   N %d", surveyCoordinate(st.hoverX), surveyCoordinate(st.hoverY));
        const float tw = textWidth(line, 8.f) + 10.f * k;
        float x = s.px + 16.f * k, y = s.py + 14.f * k;
        if (x + tw > w - 14.f * k) x = s.px - 10.f * k - tw;
        if (y + 16.f * k > h - 14.f * k) y = s.py - 22.f * k;
        rounded(x, y, tw, 15.f * k, kr(3), rgba(.03f, .05f, .08f, .72f));
        text(line, x + 5.f * k, y + 11.f * k, 8.f, rgba(.93f, .96f, 1.f), 0, true, 0.f);
        if (st.hoverPin) text(L"Right click: remove or change", x + 5.f * k, y + 24.f * k, 7.f, rgba(.80f, .86f, .92f), 0, true, 2.f);
    }
    // The wheel.
    st.hot = -1;
    if (!st.wheel) return;
    const float cx = (std::clamp)(st.wheelX, 84.f * k, (std::max)(84.f * k, w - 84.f * k));
    const float cy = (std::clamp)(st.wheelY, 96.f * k, (std::max)(96.f * k, h - 96.f * k));
    const float ring = 50.f * k, knob = 17.f * k, hub = 13.f * k;
    rounded(cx - ring - knob - 6.f * k, cy - ring - knob - 6.f * k, 2.f * (ring + knob + 6.f * k), 2.f * (ring + knob + 6.f * k),
            int(ring + knob + 6.f * k), rgba(.03f, .05f, .08f, .62f));
    float bx[map_pins::KindCount], by[map_pins::KindCount];
    for (int i = 0; i < map_pins::KindCount; ++i) {
        const float a = float(i) * 1.0471976f - 1.5707963f;
        bx[i] = cx + std::cos(a) * ring; by[i] = cy + std::sin(a) * ring;
        if (std::hypot(s.px - bx[i], s.py - by[i]) <= knob + 2.f * k) st.hot = i;
    }
    if (std::hypot(s.px - cx, s.py - cy) <= hub + 2.f * k) st.hot = map_pins::Centre;
    for (int i = 0; i < map_pins::KindCount; ++i) {
        const auto &kind = map_pins::kinds[i];
        const bool hot = st.hot == i;
        const float r = knob + (hot ? 3.f * k : 0.f);
        rounded(bx[i] - r, by[i] - r, 2.f * r, 2.f * r, int(r), hot ? rgba(1.f, 1.f, 1.f, .95f) : rgba(.10f, .13f, .18f, .95f));
        const float in = r - 3.f * k;
        rounded(bx[i] - in, by[i] - in, 2.f * in, 2.f * in, int(in), rgba(kind.r, kind.g, kind.b), rgba(kind.r * .72f, kind.g * .72f, kind.b * .72f));
        // Each kind's own mark in the knob, in dark ink (cut-outs in the knob's colour).
        const Color ink = rgba(.08f, .10f, .14f, .92f), cut = rgba(kind.r, kind.g, kind.b);
        const float ox = bx[i], oy = by[i];
        const auto bar = [&](float x, float y, float bw, float bh, const Color &c) { fill(ox + x * k, oy + y * k, bw * k, bh * k, c); };
        switch (i) {
        case 0:   // flag: a staff and a pennant
            bar(-4, -7, 2, 14, ink); bar(-2, -7, 8, 6, ink);
            break;
        case 1:   // danger: an exclamation mark
            bar(-1.5f, -7, 3, 9, ink); bar(-1.5f, 4, 3, 3, ink);
            break;
        case 2:   // treasure: a chest, its lid and its lock
            bar(-6, -5, 12, 4, ink); bar(-6, 0, 12, 6, ink); bar(-1, -2, 2, 4, cut);
            break;
        case 3:   // camp: a tent and its door
            for (int r = 0; r < 6; ++r) bar(-1.f - float(r), -6.f + 2.f * float(r), 2.f + 2.f * float(r), 2, ink);
            bar(-1, 2, 2, 4, cut);
            break;
        case 4:   // resource: a cut stone
            bar(-3, -6, 6, 2, ink); bar(-5, -4, 10, 2, ink); bar(-6, -2, 12, 2, ink);
            bar(-4, 0, 8, 2, ink); bar(-2, 2, 4, 2, ink); bar(-1, 4, 2, 2, ink);
            break;
        default:  // note: a written page
            bar(-5, -7, 10, 14, ink); bar(-3, -4, 6, 1.5f, cut); bar(-3, -1, 6, 1.5f, cut); bar(-3, 2, 4, 1.5f, cut);
            break;
        }
    }
    {
        const bool hot = st.hot == map_pins::Centre;
        const float r = hub + (hot ? 2.f * k : 0.f);
        rounded(cx - r, cy - r, 2.f * r, 2.f * r, int(r), hot ? rgba(1.f, 1.f, 1.f, .95f) : rgba(.10f, .13f, .18f, .95f));
        const float in = r - 3.f * k;
        const Color core = st.onPin ? rgba(.86f, .26f, .24f) : rgba(.30f, .34f, .40f);
        rounded(cx - in, cy - in, 2.f * in, 2.f * in, int(in), core);
        text(L"X", cx, cy + 4.f * k, 9.f, rgba(1.f, 1.f, 1.f), 1, true, 2.f);
    }
    const wchar_t *word = st.hot == map_pins::Centre ? (st.onPin ? L"Remove pin" : L"Close") :
                          st.hot >= 0 ? map_pins::kinds[st.hot].name : (st.onPin ? L"Change or remove" : L"Set a pin");
    text(word, cx, cy + ring + knob + 20.f * k, 9.f, rgba(1.f, 1.f, 1.f), 1, true, 2.f);
}

// The big map's frame and legend, in window pixels before the map screen is drawn: a soft
// darkening at the edges; a thin rounded frame inset 10 pixels with a title tab (the world's
// name) at the top centre; a small legend card at the bottom left saying what the label colours
// mean (MapOverlayWidget writes zone and region names by their level against the player's). The
// map's own content and labels are drawn over it by others.
inline void mapFrame(GameController &g)
{
    State &s = state();
    if (!s.engine) return;
    beginFrame(g);
    const float keep = s.alpha;
    s.alpha = 1.f;
    s.k = s.scale;
    const float k = s.k;
    const float w = float(g.m_windowWidth), h = float(g.m_windowHeight), e = 56.f * k;
    // Patch 757: under the vanilla look the map is Alpha's: no darkened edges, frame, veil or runes.
    const bool plain = vanilla::on();
    const Color dark = rgba(.02f, .03f, .05f, .55f), none = alpha(dark, 0.f);
    if (!plain) {
        quad(0, 0, w, e, dark, none);
        quad(0, h - e, w, e, none, dark);
        hquad(0, e, e, h - 2 * e, dark, none);
        hquad(w - e, e, e, h - 2 * e, none, dark);
    }
    const Rect frame{10.f * k, 10.f * k, w - 20.f * k, h - 20.f * k};
    for (int t = 0; t < kr(2) && !plain; ++t) outline(inset(frame, float(t)), kr(8) - t, rgba(.70f, .78f, .90f, .80f));
    if (!plain) outline(grow(frame, 1), kr(8) + 1, alpha(pal::edge, .9f));
    // 2.2.39 the map's projection (the player's vision: "magical map projection"): as the map opens, its
    // picture is unveiled from the middle outward inside a faint cyan edge with a few scan lines,
    // over about half a second; a dark slate veil gives way, nothing brightens. Small runes then
    // keep the frame's four corners, breathing faintly while the map is open.
    if (!plain) {
        const float t = openedFor(&g.m_mapOpen);
        if (t < .55f) {
            const float u = t / .55f, ease = 1.f - (1.f - u) * (1.f - u) * (1.f - u);
            const float sx = .22f + .78f * ease, sy = .10f + .90f * ease;
            const Rect open{snap(frame.cx() - frame.w * sx * .5f), snap(frame.cy() - frame.h * sy * .5f), snap(frame.w * sx), snap(frame.h * sy)};
            const Color veil = rgba(.025f, .040f, .065f, .82f * (1.f - ease));
            fill(0, 0, w, open.y, veil);
            fill(0, open.b(), w, h - open.b(), veil);
            fill(0, open.y, open.x, open.h, veil);
            fill(open.r(), open.y, w - open.r(), open.h, veil);
            const float fade = 1.f - u;
            outline(open, kr(6), rgba(.45f, .88f, 1.f, .50f * fade));
            outline(grow(open, 1), kr(6) + 1, rgba(.45f, .88f, 1.f, .16f * fade));
            const float step = (std::max)(3.f, 4.f * k);
            for (float y = open.y + step; y < open.b() - 1.f; y += step) fill(open.x + 1, y, open.w - 2, 1, rgba(.55f, .90f, 1.f, .045f * fade));
        }
        const float cell = (std::max)(1.f, snap(1.5f * k));
        const float glowIn = (std::min)(1.f, (std::max)(0.f, (t - .35f) / .5f));
        if (glowIn > 0.f) {
            const Color tone = rgba(.50f, .86f, 1.f, (.26f + .08f * std::sin(s.now * 1.4f)) * glowIn);
            const float m = 14.f * k, rw = 5.f * cell, rh = 7.f * cell;
            const float xs[4] = {frame.x + m, frame.r() - m - rw, frame.x + m, frame.r() - m - rw};
            const float ys[4] = {frame.y + m, frame.y + m, frame.b() - m - rh, frame.b() - m - rh};
            const int which = int(g.m_world.getSeed() & 7);
            for (int c = 0; c < 4; ++c) rune(which + c * 3, snap(xs[c]), snap(ys[c]), cell, tone);
        }
    }
    // The title tab.
    // Patch 722 (the player: "don't have the name of the world, have the name of the region you're in").
    std::wstring name = g.m_shownPlace;
    if (name.empty()) name = widenString(g.m_world.getName());
    if (name.empty()) name = L"Map";
    const float tw = (std::min)(w * .5f, textWidth(name, 12.f) + 44.f * k);
    const Rect tab{snap(w * .5f - tw * .5f), 4.f * k, snap(tw), 28.f * k};
    card(tab, 0, 0);
    if (!plain) fill(tab.x + 6 * k, tab.b() - 4 * k, tab.w - 12 * k, float(kr(2)), pal::accent);
    text(name, tab.cx(), tab.y + 19.f * k, 12.f, rgba(1, 1, 1), 1, true, 2.f);
    mapPins(g, w, h);
    // 2.2.9: no names-by-level legend; the name colours speak for themselves.
    constexpr bool showLegend = false;
    const Rect legend{22.f * k, h - 22.f * k - 92.f * k, 200.f * k, 92.f * k};
    if (showLegend && legend.y > h * .4f && legend.r() < w * .4f) {
        card(legend, 0, 0);
        section(L"NAMES BY LEVEL", legend.x + 10.f * k, legend.y + 18.f * k, legend.w - 20.f * k);
        const Color swatch[3] = {rgba(1.f, 1.f, 1.f), rgba(.35f, 1.f, .45f), rgba(1.f, .30f, .30f)};
        const wchar_t *words[3] = {L"Below your level", L"Around your level", L"Above your level"};
        for (int i = 0; i < 3; ++i) {
            const float y = legend.y + 30.f * k + i * 19.f * k;
            rounded(legend.x + 12.f * k, y, 12.f * k, 12.f * k, kr(2), rgba(.9f, .95f, 1.f));
            rounded(legend.x + 13.f * k + 1, y + k + 1, 10.f * k - 2, 10.f * k - 2, kr(2), swatch[i], mix(swatch[i], rgba(0, 0, 0), .2f));
            text(words[i], legend.x + 32.f * k, y + 11.f * k, 9.f, pal::ink, 0, true, 2.f);
        }
    }
    flush(true, true);
    s.alpha = keep;
}

// For widgets drawing in their own space (dialogs, menus): a card or a button there.
inline void localWindow(plasma::Engine *engine, float x, float y, float w, float h, int style = 0)
{
    State &s = state();
    if (!s.engine) s.engine = static_cast<plasma::D3D9Engine *>(engine);
    const float keep = s.alpha;
    s.alpha = 1.f;
    s.k = s.scale;
    card(Rect{x, y, w, h}, 0, style == 1 ? 1 : 0);
    flush(false);
    s.alpha = keep;
}
inline void localPlank(plasma::Engine *engine, float x, float y, float w, float h, bool hover, bool down, bool primary = false)
{
    State &s = state();
    if (!s.engine) s.engine = static_cast<plasma::D3D9Engine *>(engine);
    const float keep = s.alpha;
    s.alpha = 1.f;
    s.k = s.scale;
    button(Rect{x, y, w, h}, hover, down, primary);
    flush(false);
    s.alpha = keep;
}
// The menus' scale, which Nova's menu widgets multiply their 1x layout by.
inline float scaleOf(plasma::Widget *) { return state().scale; }
// A leaf node (cell, tab icon, arrow, slot, button icon) drawn at the menus' scale.
inline void fitLeaf(plasma::Node *node)
{
    if (!node || !node->transformation()) return;
    const float k = state().scale;
    plasma::Matrix<float> &deformation = node->transformation()->m_deformation.value();
    if (std::fabs(deformation.m_elements[0] - k) < 1e-4f && std::fabs(deformation.m_elements[5] - k) < 1e-4f) return;
    deformation.identity();
    deformation.scale(k, k, 1.f);
    node->transformation()->attributesChanged(plasma::ATTRIBUTES_CHANGED_ALL);
}
// The engine, for widgets that draw skin pieces in their own space (they call flush(false)).
inline void useEngine(plasma::Engine *engine)
{
    State &s = state();
    if (!s.engine) s.engine = static_cast<plasma::D3D9Engine *>(engine);
    s.alpha = 1.f;
    s.k = s.scale;
}
}
}
