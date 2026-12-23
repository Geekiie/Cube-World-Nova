// Included by NovaSkin.h inside namespace cube::skin, after the drawing primitives and the text.
//
// The vanilla look (InterfaceStyle.h, Options > Interface > Vanilla): the pieces of NovaSkin.h drawn as
// Cube World Alpha drew its own menus. Measured from Alpha's screens at 1920 x 1080 (the world creation
// screen's Back and Create World buttons and edit fields, and the bag, equipment and stats windows of the
// pre-2.2.5 builds): a window is black glass (the world shows through at about a third) inside a white
// frame two pixels wide, itself inside a black edge three pixels wide, and each of the three has its
// corners notched in the same few steps; item slots in a bag are plain lighter squares; equipment slots
// are small framed windows; the chosen tab's frame is green, anything under the pointer turns cyan; edit
// fields are light grey-beige with black typing; scroll arrows are white triangles; lettering is white
// with a black stroke. No shadows, header strips, accent rules or animation.

namespace vanilla {

inline bool on() { return ui_style::vanilla(); }

namespace tone {
const Color edge{0.f, 0.f, 0.f, .90f};
const Color white{1.f, 1.f, 1.f, 1.f};
const Color glass{0.f, 0.f, 0.f, .72f};
const Color darkGlass{0.f, 0.f, 0.f, .78f};
const Color thinGlass{0.f, 0.f, 0.f, .68f};
const Color cyan{.40f, .96f, 1.f, 1.f};
const Color green{.28f, .86f, .30f, 1.f};
const Color slot{.62f, .62f, .62f, .16f};
const Color field{.81f, .80f, .74f, .96f};
}

// How far row `row` of a rectangle `h` rows tall is cut in at its corners (45 degree notches of `cut`
// steps); -1 outside the rectangle.
inline int chamferAt(int cut, int row, int h)
{
    if (row < 0 || row >= h) return -1;
    const int d = (std::min)(row, h - 1 - row);
    return d >= cut ? 0 : cut - d;
}
// The part of the notched rectangle `outer` that lies outside the notched rectangle `inner` (all of
// `outer` when `inner` is empty), in one colour. Row by row near the corners, one quad per side for the
// rows between, so a frame costs a few dozen quads.
inline void band(const Rect &outer, int cutOuter, const Rect &inner, int cutInner, const Color &c)
{
    const float X = snap(outer.x), Y = snap(outer.y);
    const int W = int(snap(outer.w)), H = int(snap(outer.h));
    if (W < 1 || H < 1 || c.a <= 0.f) return;
    cutOuter = (std::max)(0, (std::min)(cutOuter, ((std::min)(W, H) - 1) / 2));
    const bool hole = inner.ok();
    const int ix = hole ? int(snap(inner.x) - X) : 0, iy = hole ? int(snap(inner.y) - Y) : 0;
    const int IW = hole ? int(snap(inner.w)) : 0, IH = hole ? int(snap(inner.h)) : 0;
    if (hole) cutInner = (std::max)(0, (std::min)(cutInner, ((std::min)(IW, IH) - 1) / 2));
    const int top = (std::max)(cutOuter, hole ? iy + cutInner : 0);
    const int bottom = (std::min)(H - cutOuter, hole ? iy + IH - cutInner : H);
    const auto row = [&](int r, float height) {
        const int o = chamferAt(cutOuter, r, H);
        const int i = hole ? chamferAt(cutInner, r - iy, IH) : -1;
        if (i < 0) {
            fill(X + o, Y + r, float(W - 2 * o), height, c);
            return;
        }
        const int left = ix + i, right = ix + IW - i;
        if (left > o) fill(X + o, Y + r, float(left - o), height, c);
        if (W - o > right) fill(X + right, Y + r, float(W - o - right), height, c);
    };
    for (int r = 0; r < H; ++r) {
        if (r >= top && r < bottom) {
            row(r, float(bottom - top));
            r = bottom - 1;
            continue;
        }
        row(r, 1.f);
    }
}
inline int notch() { return kr(2.f); }
// Alpha's window: the black edge, the frame and the glass, all notched alike.
inline void box(const Rect &q, const Color &glass, const Color &frame, float edgeWidth = 1.5f, float frameWidth = 1.25f)
{
    if (!q.ok()) return;
    const int c = notch();
    const int e = edgeWidth > 0.f ? kr(edgeWidth) : 0, f = kr(frameWidth);
    const Rect a = inset(q, float(e)), b = inset(a, float(f));
    if (e > 0) band(q, c, a, c, tone::edge);
    band(a, c, b, c, frame);
    band(b, c, Rect{}, 0, glass);
}

// card() in vanilla: style 0 and 2 (forge) the window's glass, 1 (item cards) darker, 3 (a box inside a
// card) a thin frame round a faint glass, 4 (the guild's see-through cards) thinner glass. Alpha drew no
// header strips: a title stands on the glass.
inline void card(const Rect &q, int style)
{
    if (style == 3) { box(q, rgba(0, 0, 0, .30f), alpha(tone::white, .80f), 0.f, 1.f); return; }
    box(q, style == 1 ? tone::darkGlass : style == 4 ? tone::thinGlass : tone::glass, tone::white);
}
// A section label: Alpha's white capitals, no rule.
inline void section(const std::wstring &label, float x, float y, bool window)
{
    text(label, x, y, 9.f, tone::white, 0, window, 2.f);
}
// An item slot in a list: a plain lighter square; a white frame under the pointer.
inline void well(const Rect &q, bool hover)
{
    if (!q.ok()) return;
    const int c = kr(1.f);
    band(q, c, Rect{}, 0, tone::slot);
    if (hover) band(q, c, inset(q, float(kr(1.25f))), c, tone::white);
}
// An equipment slot: a small window of its own, cyan-framed under the pointer.
inline void slot(const Rect &q, bool hover)
{
    box(q, rgba(0, 0, 0, .55f), hover ? tone::cyan : tone::white);
}
inline void button(const Rect &q, bool hover, bool down)
{
    box(q, down ? rgba(0, 0, 0, .84f) : hover ? rgba(.04f, .16f, .20f, .74f) : tone::glass, hover ? tone::cyan : tone::white);
}
inline void tabPlate(const Rect &icon, bool selected, bool hover)
{
    if (!icon.ok()) return;
    box(grow(icon, 3.f * K()), rgba(0, 0, 0, .50f), selected ? tone::green : hover ? tone::cyan : tone::white);
}
inline void textTab(const Rect &q, const std::wstring &label, bool selected, bool hover, bool window)
{
    box(q, selected ? rgba(0, 0, 0, .40f) : tone::glass, selected ? tone::green : hover ? tone::cyan : tone::white, 1.f, 1.f);
    text(label, q.cx(), q.y + q.h * .5f + 4.f * K(), fitSize(label, 10.f, q.w - 6.f*K()), hover && !selected ? tone::cyan : tone::white, 1, window, 2.f);
}
// A scroll or step arrow: a white triangle on a black one, cyan under the pointer.
inline void arrowButton(const Rect &r, int dir, bool hover)
{
    if (!r.ok()) return;
    const int size = (int)(std::max)(3.f, (std::min)(r.w, r.h) * .50f);
    const int rim = kr(1.f);
    arrow(snap(r.cx()), snap(r.cy()), size + 2 * rim, dir, tone::edge);
    arrow(snap(r.cx()), snap(r.cy()), size, dir, hover ? tone::cyan : tone::white);
}
inline void thumb(const Rect &r, bool hover)
{
    if (!r.ok()) return;
    const float k = K();
    const Rect t{snap(r.cx() - 4.f * k), r.y + k, 8.f * k, (std::max)(10.f * k, r.h - 2 * k)};
    band(t, kr(1.5f), Rect{}, 0, tone::edge);
    band(inset(t, float(kr(1.f))), kr(1.f), Rect{}, 0, hover ? tone::cyan : tone::white);
}
inline void edit(const Rect &r, bool hover)
{
    box(r, tone::field, hover ? tone::cyan : tone::white, 1.f, 1.f);
}
// The chosen row of a list: a white frame.
inline void selector(const Rect &r)
{
    if (!r.ok()) return;
    const Rect a = grow(r, 2.f * K());
    band(a, notch(), inset(a, float(kr(1.5f))), notch(), tone::white);
}
inline void iconPlate(const Rect &icon, bool hover)
{
    if (!icon.ok()) return;
    box(grow(icon, 3.f * K()), rgba(0, 0, 0, .50f), hover ? tone::cyan : tone::white);
}
inline void craftPlate(const Rect &r)
{
    box(r, rgba(0, 0, 0, .70f), tone::white, 1.f, 1.f);
}
inline void craftFill(const Rect &r)
{
    if (!r.ok()) return;
    fill(r.x, r.y, r.w, r.h, rgba(.36f, .70f, 1.f, .95f));
    fill(r.x, r.y, r.w, float(kr(1.f)), rgba(1, 1, 1, .45f));
}
}

// The palette's two sets (pal:: holds the one in use; syncLook swaps them when the choice changes).
struct Palette {
    Color edge, bodyTop, bodyLow, rim, rimTop, headTop, headLow, accent, gold, wellTop, wellLow, wellEdge, buttonTop,
        buttonLow, tealTop, tealLow, muted, ink, label, good, bad, ember;
};
inline const Palette &novaPalette()
{
    static const Palette p{{.020f, .028f, .045f, .92f}, {.150f, .172f, .224f, .95f}, {.098f, .110f, .150f, .95f},
                           {.40f, .48f, .60f, .42f},     {.72f, .80f, .92f, .26f},    {.222f, .262f, .345f, .98f},
                           {.180f, .212f, .283f, .98f},  {.38f, .82f, .96f, 1.f},     {1.f, .83f, .36f, 1.f},
                           {.050f, .060f, .085f, .92f},  {.078f, .090f, .124f, .92f}, {.46f, .53f, .65f, 1.f},
                           {.275f, .325f, .425f, 1.f},   {.200f, .240f, .320f, 1.f},  {.215f, .540f, .520f, 1.f},
                           {.140f, .385f, .375f, 1.f},   {.84f, .88f, .94f, 1.f},     {.97f, .98f, 1.f, 1.f},
                           {.62f, .90f, 1.f, 1.f},       {.50f, .93f, .50f, 1.f},     {1.f, .42f, .38f, 1.f},
                           {1.f, .62f, .28f, 1.f}};
    return p;
}
inline const Palette &vanillaPalette()
{
    static const Palette p{{0.f, 0.f, 0.f, .90f},       {0.f, 0.f, 0.f, .64f},       {0.f, 0.f, 0.f, .64f},
                           {1.f, 1.f, 1.f, .85f},       {1.f, 1.f, 1.f, 0.f},        {1.f, 1.f, 1.f, .07f},
                           {1.f, 1.f, 1.f, .05f},       {.40f, .96f, 1.f, 1.f},      {1.f, .86f, .30f, 1.f},
                           {.62f, .62f, .62f, .16f},    {.62f, .62f, .62f, .16f},    {1.f, 1.f, 1.f, 1.f},
                           {0.f, 0.f, 0.f, .64f},       {0.f, 0.f, 0.f, .64f},       {0.f, 0.f, 0.f, .64f},
                           {0.f, 0.f, 0.f, .64f},       {.88f, .88f, .88f, 1.f},     {1.f, 1.f, 1.f, 1.f},
                           {1.f, 1.f, 1.f, 1.f},        {.45f, .95f, .45f, 1.f},     {1.f, .40f, .36f, 1.f},
                           {1.f, .62f, .28f, 1.f}};
    return p;
}
// Once a frame (beginFrame) and before any hook paints: puts the chosen look's colours into pal::.
inline void syncLook()
{
    static int shown = -1;
    const int look = ui_style::chosen();
    if (look == shown) return;
    shown = look;
    const Palette &p = look == ui_style::Vanilla ? vanillaPalette() : novaPalette();
    pal::edge = p.edge; pal::bodyTop = p.bodyTop; pal::bodyLow = p.bodyLow; pal::rim = p.rim; pal::rimTop = p.rimTop;
    pal::headTop = p.headTop; pal::headLow = p.headLow; pal::accent = p.accent; pal::gold = p.gold;
    pal::wellTop = p.wellTop; pal::wellLow = p.wellLow; pal::wellEdge = p.wellEdge; pal::buttonTop = p.buttonTop;
    pal::buttonLow = p.buttonLow; pal::tealTop = p.tealTop; pal::tealLow = p.tealLow; pal::muted = p.muted;
    pal::ink = p.ink; pal::label = p.label; pal::good = p.good; pal::bad = p.bad; pal::ember = p.ember;
}
