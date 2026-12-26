// 2.2.39 the fantasy notices and the low-life atmosphere (NovaUiFeel.h has the rules). Included at
// the end of GameControllerRender.cpp, outside namespace cube. Everything is drawn with the menus'
// own coloured quads (NovaSkin.h) in window pixels: no texture, no shader, no allocation per frame
// beyond the letter's wrapped lines.
//
// - Runes (discoveries, a level, a rank): at the top centre a row of small runes is cut one after
//   another, each cell glowing softly as it is written, then the runes fade upward as the readable
//   title rises in their place, with its line under it. About five seconds, then gone.
// - The raven (guild post and news away from the speaker): a small pixel raven flies in from the
//   right edge, hovers under the minimap, lets a rolled letter fall and flies off; the letter opens
//   into a short parchment note (Alpha-sized type, dark ink, no stroke) that rolls up after a read.
// - The wisp (a rumor just heard): a pale mote leaves the traveler toward where the place lies,
//   drifting a few dozen blocks with a short trail, and fades out after about three seconds.
// - Low life (under about a third of the life bar): the frame greys from its edges inward (bloom
//   composite) under a faint dark edge veil, a soft heartbeat thumps, and the world's sounds are
//   low-passed. All three ease in and out; the middle of the screen keeps its colour and light.
#include <deque>

namespace cube {
namespace ui_feel {
namespace {
using skin::Color;
using skin::Rect;
using skin::rgba;

struct RuneNotice {
    std::wstring title, line;
    int tone = ToneDiscovery;
    float age = 0.f, lineAt = 0.f;
    unsigned long long queued = 0;
};
struct Letter {
    std::wstring from, words;
    std::string receipt;
    float age = 0.f;
    int sounds = 0;
};
struct Wisp {
    bool on = false, placed = false;
    int x = 0, y = 0;
    float age = 0.f, dx = 0.f, dy = 0.f;
    plasma::Vector<3, Fixed> origin;
};
struct Notices {
    std::deque<RuneNotice> runes;
    std::deque<Letter> letters;
    std::deque<std::string> readLetters;
    Wisp wisp;
    std::vector<std::pair<std::wstring, unsigned long long>> recent;
    // Low life.
    float low = 0.f, fraction = 1.f, sinceCheck = 1.f, beatIn = 0.f, beat = 0.f;
};
Notices &notes() { static Notices n; return n; }

// False for a key seen within the window (and remembers it otherwise).
bool fresh(const std::wstring &key, unsigned long long window)
{
    auto &recent = notes().recent;
    const unsigned long long now = GetTickCount64();
    recent.erase(std::remove_if(recent.begin(), recent.end(),
                                [&](const std::pair<std::wstring, unsigned long long> &r) { return now - r.second > 600000ull; }),
                 recent.end());
    for (const auto &r : recent)
        if (r.first == key && now - r.second < window) return false;
    if (recent.size() >= 48) recent.erase(recent.begin());
    recent.push_back({key, now});
    return true;
}
float clamp01(float v) { return v < 0.f ? 0.f : v > 1.f ? 1.f : v; }
float smooth(float v) { v = clamp01(v); return v * v * (3.f - 2.f * v); }
Color toneOf(int tone)
{
    switch (tone) {
    case ToneLevel: return rgba(1.f, .84f, .42f);
    case ToneGuild: return rgba(.62f, .80f, 1.f);
    default: return rgba(.52f, .93f, 1.f);
    }
}

// ---- runes ----------------------------------------------------------------------------------------
constexpr float RuneStep = .085f, RuneCut = .24f, Resolve = .45f;
int runeCount(const RuneNotice &r) { return (std::max)(4, (std::min)(10, int(r.title.size() + 1) / 2)); }
float runesWritten(const RuneNotice &r) { return (runeCount(r) - 1) * RuneStep + RuneCut; }
float runesHold(const RuneNotice &r) { return 2.4f + (std::min)(3.f, .035f * float(r.line.size())); }
float runesEnd(const RuneNotice &r)
{
    const float resolved = runesWritten(r) + .25f + Resolve;
    return (std::max)(resolved + runesHold(r), r.lineAt + 3.f) + .7f;
}
void drawRunes(GameController &g, RuneNotice &r, float ms)
{
    r.age += ms;
    const float k = skin::K();
    const float W = float(g.m_windowWidth), H = float(g.m_windowHeight);
    const int n = runeCount(r);
    const float c = (std::max)(2.f, skin::snap(2.2f * k));
    const float runeW = 5.f * c, gap = 2.4f * c, rowW = n * runeW + (n - 1) * gap;
    const float top = skin::snap((std::max)(78.f * k, H * .15f));
    const float written = runesWritten(r), resolveAt = written + .25f, end = runesEnd(r) - .7f;
    const float whole = r.age < .15f ? r.age / .15f : r.age > end ? clamp01(1.f - (r.age - end) / .7f) : 1.f;
    const float runeA = r.age < resolveAt ? 1.f : clamp01(1.f - (r.age - resolveAt) / Resolve);
    const float textA = smooth((r.age - resolveAt - .1f) / .4f);
    const float lineA = smooth((r.age - (std::max)(resolveAt + .5f, r.lineAt)) / .35f);
    const Color tone = toneOf(r.tone);
    const float titleSize = 15.f, lineSize = 9.5f;
    const float tw = skin::textWidth(r.title, titleSize), lw = r.line.empty() ? 0.f : skin::textWidth(r.line, lineSize);
    // A soft dark band behind, so the runes and the words read over snow or a bright sky.
    const float bandW = (std::max)(rowW, (std::max)(tw, lw)) + 70.f * k;
    const float bandH = (r.line.empty() ? 36.f : 52.f) * k;
    const float bx = skin::snap(W * .5f - bandW * .5f), by = top - 9.f * k, fade = 26.f * k;
    const Color band = rgba(.02f, .03f, .05f, .30f * whole), none = skin::alpha(band, 0.f);
    skin::hquad(bx, by, fade, bandH, none, band);
    skin::fill(bx + fade, by, bandW - 2.f * fade, bandH, band);
    skin::hquad(bx + bandW - fade, by, fade, bandH, band, none);
    // The runes, cut one after another, fading upward as the words come.
    if (runeA > 0.f) {
        const float x0 = skin::snap(W * .5f - rowW * .5f), y0 = skin::snap(top - 3.f * k * (1.f - runeA));
        for (int i = 0; i < n; ++i) {
            const float started = r.age - i * RuneStep;
            if (started <= 0.f) continue;
            const int glyph = int(r.title.empty() ? i : unsigned(r.title[(i * 2) % r.title.size()]) * 7u + unsigned(i));
            const int cells = skin::runeCells(glyph);
            const int shown = started >= RuneCut ? cells : int(std::ceil(cells * started / RuneCut));
            skin::rune(glyph, x0 + i * (runeW + gap), y0, c, tone, shown, runeA * whole);
        }
    }
    // The quads go first with the interface's own blend states (as NovaDialogMenu.h does), then the words.
    skin::flush(true, true);
    const float mid = top + 3.5f * c;
    if (textA > 0.f) {
        const Color ink = skin::mix(skin::lift(tone, 1.08f), rgba(1.f, 1.f, 1.f), .35f);
        skin::text(r.title, W * .5f, mid + 5.f * k + 3.f * k * (1.f - textA), titleSize, skin::alpha(ink, textA * whole), 1, true, 2.f);
    }
    if (lineA > 0.f && !r.line.empty())
        skin::text(r.line, W * .5f, mid + 23.f * k, lineSize, skin::alpha(skin::pal::muted, lineA * whole), 1, true, 2.f);
}

// ---- the raven ------------------------------------------------------------------------------------
// The raven, 16 x 10 cells facing left (beak 'y', eye 'e'): wings up, wings down.
const char *const *ravenRows(int frame)
{
    static const char *const up[10] = {"........kk......", ".......kkk......", "......kkkk......", ".....kkkkk......", "..kkkkkkkkkk....",
                                       "ykekkkkkkkkkkkk.", "..kkkkkkkkkkkkkk", ".....kkkk....kk.", "................", "................"};
    static const char *const down[10] = {"................", "................", "................", "................", "..kkkkkkkkkk....",
                                         "ykekkkkkkkkkkkk.", "..kkkkkkkkkkkkkk", ".....kkkkk...kk.", "......kkkk......", ".......kkk......"};
    return frame ? down : up;
}
void drawRaven(float cx, float cy, float c, int frame, float a)
{
    const char *const *rows = ravenRows(frame);
    const float x0 = skin::snap(cx - 8.f * c), y0 = skin::snap(cy - 5.f * c);
    for (int pass = 0; pass < 2; ++pass)
        for (int j = 0; j < 10; ++j)
            for (int i = 0; i < 16; ++i) {
                const char ch = rows[j][i];
                if (ch == '.') continue;
                const float px = x0 + i * c, py = y0 + j * c;
                // A faint pale rim first, so the raven reads against a night sky; then the bird.
                if (pass == 0) { skin::fill(px - 1.f, py - 1.f, c + 2.f, c + 2.f, rgba(.78f, .82f, .92f, .22f * a)); continue; }
                Color t = ch == 'y' ? rgba(.34f, .33f, .36f) : ch == 'e' ? rgba(.92f, .84f, .48f) : rgba(.10f, .11f, .16f);
                if (ch == 'k') t = skin::mix(t, rgba(.22f, .26f, .38f), clamp01(1.f - float(j) / 6.f) * .55f);
                t.a *= a;
                skin::fill(px, py, c, c, t);
            }
}
// The rolled letter: a short parchment roll with a red band, centred on x, y.
void drawRoll(float x, float y, float c, float a)
{
    const float w = 9.f * c, h = 3.f * c;
    const Rect q{skin::snap(x - w * .5f), skin::snap(y - h * .5f), skin::snap(w), skin::snap(h)};
    skin::fill(q.x + c * .5f, q.y + c * .7f, q.w, q.h, rgba(0, 0, 0, .30f * a));
    skin::rounded(q, skin::kr(2), rgba(.30f, .20f, .12f, .95f * a));
    skin::rounded(skin::inset(q, 1.f), skin::kr(2), rgba(.95f, .89f, .72f, a), rgba(.80f, .71f, .52f, a));
    skin::fill(q.cx() - c * .6f, q.y + 1.f, c * 1.2f, q.h - 2.f, rgba(.70f, .16f, .12f, a));
}
std::vector<std::wstring> wrap(const std::wstring &s, float size, float width, int most)
{
    // Wrapped in the player's language (plasma/Language.h): translated whole, then cut.
    std::wstring spaced = plasma::lang::plain(s);
    for (wchar_t &ch : spaced)
        if (ch == L'\n') ch = L' ';
    std::vector<std::wstring> lines = plasma::lang::wrap(
        spaced, width, [size](const std::wstring &line) { return skin::textWidth(line, size); });
    if (int(lines.size()) > most) {
        lines.resize(size_t(most));
        std::wstring &last = lines.back();
        while (!last.empty() && skin::textWidth(last + L"...", size) > width) last.pop_back();
        last += L"...";
    }
    return lines;
}
void cue(GameController &g, const char *name, float volume, float pitch)
{
    if (!g.m_audio) return;
    if (const int id = g.m_audio->soundId(name)) g.m_audio->play(id, volume * g.m_options.soundVolume * .01f, 0.f, pitch, false);
}
// Times (seconds): the flight in, the hover, the fall, the opening, the read, the rolling up.
constexpr float FlyIn = 1.15f, Hover = 1.55f, Fall = 1.85f, Opened = 2.25f, RollUp = .30f, Gone = .30f;
float letterRead(const Letter &l) { return (std::max)(5.f, (std::min)(10.f, 3.5f + .05f * float(l.words.size()))); }
float letterEnd(const Letter &l) { return Opened + letterRead(l) + RollUp + Gone; }
Rect bezier(float t, float x0, float y0, float x1, float y1, float x2, float y2)
{
    const float u = 1.f - t;
    return Rect{u * u * x0 + 2.f * u * t * x1 + t * t * x2, u * u * y0 + 2.f * u * t * y1 + t * t * y2, 0.f, 0.f};
}
void drawLetter(GameController &g, Letter &l, float ms)
{
    l.age += ms;
    const float k = skin::K();
    const float W = float(g.m_windowWidth), H = float(g.m_windowHeight);
    const auto corner = wollay::mineCorner(g.m_windowWidth, g.m_windowHeight);
    const float cardW = skin::snap((std::min)(280.f * k, W * .36f));
    const float right = float(corner.right), x = right - cardW;
    const float y = skin::snap((std::min)(float(corner.bottom) + 22.f * k, H * .6f));
    const float c = (std::max)(2.f, skin::snap(2.4f * k));
    const float wordSize = 9.5f, fromSize = 10.f;
    const auto lines = wrap(l.words, wordSize, cardW - 26.f * k, 4);
    const float cardH = skin::snap((34.f + 13.f * float(lines.size()) + 8.f) * k);
    // The raven's way in, its hover and its way out.
    const float hx = right - 46.f * k, hy = y - 26.f * k;
    float rx = hx, ry = hy, ra = 1.f;
    int frame = 0;
    bool carrying = l.age < Hover, raven = true;
    if (l.age < FlyIn) {
        const float t = 1.f - (1.f - l.age / FlyIn) * (1.f - l.age / FlyIn);
        const Rect p = bezier(t, W + 50.f * k, y - 140.f * k, W - 30.f * k, y - 150.f * k, hx, hy);
        rx = p.x; ry = p.y; frame = int(l.age / .11f) & 1;
        ra = clamp01(l.age / .2f);
    } else if (l.age < Hover) {
        ry = hy + std::sin((l.age - FlyIn) * 9.f) * 2.f * k; frame = int(l.age / .16f) & 1;
    } else if (l.age < Hover + 1.35f) {
        const float t = (l.age - Hover) / 1.35f, e = t * t;
        const Rect p = bezier(e, hx, hy, right - 140.f * k, y - 40.f * k, x - 180.f * k, -60.f * k);
        rx = p.x; ry = p.y; frame = int(l.age / .09f) & 1;
        ra = clamp01((1.f - t) / .25f);
    } else raven = false;
    if (l.sounds == 0 && l.age > .35f) { l.sounds = 1; cue(g, "nova-crow-caw.wav", .12f, 1.06f); }
    if (l.sounds == 1 && l.age > Fall) { l.sounds = 2; cue(g, "guild-folio.wav", .20f, 1.02f); }
    // The letter: carried, falling, then opened into the note, then rolled up again.
    const float end = Opened + letterRead(l);
    const float rollX = x + cardW * .5f, rollY = y + 1.5f * c; // where the card's top opens from
    if (carrying) drawRoll(rx + 3.f * c, ry + 6.f * c, c * .8f, ra);
    else if (l.age < Fall) {
        const float t = (l.age - Hover) / (Fall - Hover), e = t * t;
        drawRoll(hx + 3.f * c + (rollX - hx - 3.f * c) * e, hy + 6.f * c + (rollY - hy - 6.f * c) * e, c * (.8f + .2f * t), 1.f);
    } else {
        float open = l.age < Opened ? smooth((l.age - Fall) / (Opened - Fall)) : 1.f;
        float a = 1.f;
        if (l.age > end) open = 1.f - smooth((l.age - end) / RollUp);
        if (l.age > end + RollUp) { open = 0.f; a = clamp01(1.f - (l.age - end - RollUp) / Gone); }
        const float h = skin::snap((std::max)(3.f * c, cardH * open));
        const Rect q{x, y, cardW, h};
        skin::rounded(q.x + 2.f * k, q.y + 3.f * k, q.w, q.h, skin::kr(4), rgba(0, 0, 0, .22f * a), rgba(0, 0, 0, .22f * a));
        skin::rounded(q, skin::kr(4), rgba(.30f, .20f, .12f, .95f * a));
        skin::rounded(skin::inset(q, float(skin::kr(1.5f))), skin::kr(3), rgba(.95f, .90f, .75f, .97f * a), rgba(.86f, .78f, .59f, .97f * a));
        // The roll still turning out at the foot while it opens.
        if (open < 1.f) drawRoll(q.cx(), q.b() - 1.5f * c, c, a);
        // The wax seal at the top left.
        const float sx = q.x + 14.f * k, sy = q.y + 13.f * k, sr = 4.f * k;
        if (h > 18.f * k) {
            skin::rounded(skin::Rect{sx - sr, sy - sr, sr * 2.f, sr * 2.f}, skin::kr(3), rgba(.62f, .12f, .10f, a), rgba(.46f, .08f, .07f, a));
            skin::fill(sx - 1.f * k, sy - sr + 1.f * k, 2.f * k, 1.f * k, rgba(1.f, .55f, .45f, .55f * a));
        }
        const float ink = l.age < Opened ? smooth((l.age - Fall - .25f) / .2f) * a : a * (l.age > end ? clamp01(1.f - (l.age - end) / (RollUp * .6f)) : 1.f);
        skin::flush(true, true);
        if (ink > 0.f && h >= cardH * .9f) {
            skin::text(l.from, q.x + 26.f * k, q.y + 17.f * k, fromSize, rgba(.46f, .16f, .10f, ink), 0, true, 0.f);
            skin::divider(q.x + 10.f * k, q.y + 23.f * k, q.w - 20.f * k, rgba(.45f, .30f, .18f, .45f * ink));
            for (size_t i = 0; i < lines.size(); ++i)
                skin::text(lines[i], q.x + 13.f * k, q.y + (37.f + 13.f * float(i)) * k, wordSize, rgba(.19f, .13f, .08f, ink), 0, true, 0.f);
        }
    }
    if (raven) drawRaven(rx, ry, c, frame, ra);
}

// ---- the wisp -------------------------------------------------------------------------------------
constexpr float WispLife = 3.4f;
bool project(GameController &g, const plasma::Vector<3, Fixed> &at, float &sx, float &sy, float &depth)
{
    plasma::Vector<3, float> view(at + plasma::Vector<3, Fixed>(g.m_drawOriginX, g.m_drawOriginY, Fixed(0)));
    view = g.m_viewMatrix * view;
    if (view[2] <= .5f) return false;
    depth = view[2];
    plasma::Vector<3, float> screen = view;
    g.m_projectionMatrix.transform(screen);
    sx = (screen[0] * .5f + .5f) * float(g.m_engine->viewportWidth());
    sy = (-screen[1] * .5f + .5f) * float(g.m_engine->viewportHeight());
    return sx > -40.f && sy > -40.f && sx < float(g.m_windowWidth) + 40.f && sy < float(g.m_windowHeight) + 40.f;
}
plasma::Vector<3, Fixed> wispAt(const Wisp &w, float t)
{
    const float u = clamp01(t / WispLife);
    const float travel = 1.2f + 22.f * (1.f - (1.f - u) * (1.f - u));
    const float sway = std::sin(t * 2.6f) * .7f * u;
    const float ox = w.dx * travel - w.dy * sway, oy = w.dy * travel + w.dx * sway;
    const float oz = 1.5f + .9f * u + .22f * std::sin(t * 3.7f);
    return w.origin + plasma::Vector<3, Fixed>(plasma::Vector<3, float>(ox, oy, oz));
}
void drawWisp(GameController &g, Wisp &w, float ms)
{
    if (!w.on || !g.m_player) return;
    if (!w.placed) {
        w.placed = true;
        w.origin = g.m_player->m_entityData.position;
        float dx = float(Fixed(w.x) - w.origin[0]), dy = float(Fixed(w.y) - w.origin[1]);
        const float d = std::sqrt(dx * dx + dy * dy);
        if (d > 8.f) { dx /= d; dy /= d; } else { dx = dy = 0.f; }
        w.dx = dx; w.dy = dy;
    }
    w.age += ms;
    if (w.age >= WispLife) { w.on = false; return; }
    const float k = skin::K();
    const float a = clamp01(w.age / .35f) * clamp01((WispLife - w.age) / 1.1f);
    const Color core = rgba(.80f, 1.f, .93f), glow = rgba(.45f, .95f, .80f);
    // The trail, oldest first, then the mote.
    for (int i = 6; i >= 0; --i) {
        const float t = w.age - .09f * float(i);
        if (t < 0.f) continue;
        float sx, sy, depth;
        if (!project(g, wispAt(w, t), sx, sy, depth)) continue;
        const float c = (std::max)(1.f, skin::snap((std::min)(3.f, (std::max)(.8f, 30.f / depth)) * k));
        const float x = skin::snap(sx), y = skin::snap(sy);
        if (i > 0) {
            const float fade = a * .45f * (1.f - float(i) / 7.f);
            skin::fill(x - c * .5f, y - c * .5f, c, c, skin::alpha(glow, fade));
            continue;
        }
        const float flicker = .85f + .15f * std::sin(w.age * 13.f);
        skin::fill(x - 3.f * c, y - 3.f * c, 6.f * c, 6.f * c, skin::alpha(glow, .07f * a));
        skin::fill(x - 2.f * c, y - 2.f * c, 4.f * c, 4.f * c, skin::alpha(glow, .16f * a * flicker));
        skin::fill(x - c, y - c, 2.f * c, 2.f * c, skin::alpha(core, .85f * a));
    }
}

// ---- low life -------------------------------------------------------------------------------------
int heartSound(GameController &g)
{
    return g.m_audio?g.m_audio->soundId("field-heartbeat.wav"):0;
}
void lowLife(GameController &g, float ms, bool playing)
{
    Notices &n = notes();
    Creature *me = g.m_player;
    n.sinceCheck += ms;
    if (n.sinceCheck >= .12f) {
        n.sinceCheck = 0.f;
        n.fraction = 1.f;
        if (me && me->m_entityData.hp > 0.f) {
            const float most = me->maxHP();
            if (most > 0.f) n.fraction = clamp01(me->m_entityData.hp / most);
        }
    }
    const bool alive = me && me->m_entityData.hp > 0.f;
    const float target = playing && alive ? smooth((.32f - n.fraction) / .22f) : 0.f;
    n.low += (target - n.low) * (std::min)(1.f, ms / (target > n.low ? .5f : 1.1f));
    if (n.low < .002f && target == 0.f) n.low = 0.f;
    n.beat *= std::exp(-ms * 4.5f);
    if (playing && alive && n.low > .12f) {
        n.beatIn -= ms;
        if (n.beatIn <= 0.f) {
            n.beatIn = 1.15f - .35f * n.low;
            n.beat = 1.f;
            if (const int id = heartSound(g))
                g.m_audio->play(id, (.10f + .20f * n.low) * g.m_options.soundVolume * .01f, 0.f, 1.f, false);
        }
    } else n.beatIn = .25f;
    if (g.m_audio) g.m_audio->muffle(n.low * .7f);
}
}

void runes(const std::wstring &title, const std::wstring &line, int tone)
{
    if (title.empty() || !fresh(L"r:" + title + L"|" + line, 60000ull)) return;
    auto &all = notes().runes;
    // 2.2.222: a full line drops the oldest waiting notice, never the newest (a level could be lost).
    if (all.size() >= 4) all.erase(all.begin() + 1);
    RuneNotice r;
    r.title = title.size() > 64 ? title.substr(0, 64) : title;
    r.line = line.size() > 140 ? line.substr(0, 137) + L"..." : line;
    r.tone = tone;
    r.queued = GetTickCount64();
    all.push_back(r);
}
void runesLine(const std::wstring &line, int tone)
{
    if (line.empty()) return;
    auto &all = notes().runes;
    // 2.2.222: a line told within 2 s of a notice belongs under it even when that notice already carried
    // one (a finished mission's "One more skill point" gives way to the class points; it used to open
    // a second notice with the points as its title).
    if (!all.empty() && GetTickCount64() - all.back().queued < 2000ull) {
        all.back().line = line.size() > 140 ? line.substr(0, 137) + L"..." : line;
        all.back().lineAt = all.back().age;
        return;
    }
    runes(line, L"", tone);
}
void raven(const std::wstring &from, const std::wstring &words)
{
    if (words.empty() || !fresh(L"v:" + from + L"|" + words, 600000ull)) return;
    auto &all = notes().letters;
    if (all.size()>=3) {
        auto it=std::find_if(all.rbegin(),all.rend(),[](const Letter &l){return l.receipt.empty();});
        if(it==all.rend())return;
        all.erase(std::next(it).base());
    }
    Letter l;
    l.from = from.empty() ? std::wstring(L"A letter") : from.substr(0, 40);
    l.words = words.size() > 400 ? words.substr(0, 400) : words;
    all.push_back(l);
}
// 2.2.222: leaving a world forgets every notice (runes, wisp and the repeat list too), so the next
// world never opens with the last one's level or rumor.
void leaveLetters() {
    auto &n=notes();
    n.letters.clear();n.readLetters.clear();n.runes.clear();n.wisp=Wisp{};n.recent.clear();
}
bool addressedRaven(GameController &g,const std::string &key,const std::wstring &from,const std::wstring &words) {
    BytesIO b;bool found=false;
    if(!g.m_charactersDatabase.readOptional(key,b,found))return false;
    if(found)return b.size()==1 && b.data()[0]==1;
    auto &done=notes().readLetters;
    auto seen=std::find(done.begin(),done.end(),key);
    if(seen!=done.end()) {
        const char read=1;
        if(!g.m_charactersDatabase.write(key,&read,1))return false;
        done.erase(seen);return true;
    }
    auto &all=notes().letters;
    if(all.size()>=3 || std::any_of(all.begin(),all.end(),[&](const Letter &l){return l.receipt==key;}))return false;
    Letter l;l.from=from.substr(0,40);l.words=words.substr(0,400);l.receipt=key;all.push_back(l);return false;
}
void wisp(int x, int y)
{
    Wisp &w = notes().wisp;
    w = Wisp{};
    w.on = true;
    w.x = x;
    w.y = y;
}
float edgeGrey() { return notes().low * .85f; }

// The same seven button nodes carry every loadout, including the quick item's
// 3D preview. Paint under them in one batch, before Plasma draws any icons,
// cooldown masks, input labels or selected frames. Keep the gap between keys clear.
static void hotbarWells(GameController &g)
{
    auto top = skin::pal::bodyTop, low = skin::pal::wellLow;
    top.a = low.a = 1.f;
    for (auto *button : g.m_abilityButtons) {
        if (!button || !button->isVisible() || !button->isShown()) continue;
        auto *frame = button->findNode(L"frame");
        Rect well;
        if (frame && frame->getShape())
            well = skin::inset(skin::shapeRect(frame, frame->m_matrix), 2.f);
        if (!well.ok()) well = skin::shapeRect(button, button->m_matrix);
        if (well.ok()) skin::rounded(well, 2, top, low);
    }
}

void atmosphere(GameController &g)
{
    skin::State &s = skin::state();
    if (!s.engine || !g.m_player || !g.m_gameScreen->isVisible() || !g.m_engine->root()->isVisible()) return;
    Notices &n = notes();
    const float keepAlpha = s.alpha, keepK = s.k;
    s.alpha = 1.f;
    s.k = s.scale;
    if (!g.m_mapOpen && n.low > .01f) {
        // The edge veil: dark and cool, a breath darker on each heartbeat; never over the middle.
        const float W = float(g.m_windowWidth), H = float(g.m_windowHeight), e = (std::min)(W, H) * .20f;
        const Color c = rgba(.05f, .06f, .08f, (.15f + .06f * n.beat) * n.low), none = skin::alpha(c, 0.f);
        skin::quad(0, 0, W, e, c, none);
        skin::quad(0, H - e, W, e, none, c);
        skin::hquad(0, 0, e, H, c, none);
        skin::hquad(W - e, 0, e, H, none, c);
    }
    if (!g.m_mapOpen) drawWisp(g, n.wisp, (std::min)(100.f, (std::max)(0.f, float(g.m_frameMilliseconds))) * .001f);
    hotbarWells(g);
    skin::flush(true, true);
    s.alpha = keepAlpha;
    s.k = keepK;
}

void draw(GameController &g)
{
    const float ms = (std::min)(100.f, (std::max)(0.f, float(g.m_frameMilliseconds))) * .001f;
    const bool playing = g.m_player && g.m_gameScreen && g.m_gameScreen->isVisible() && g.m_engine->root()->isVisible() &&
                         !(g.m_startScreen && g.m_startScreen->isVisible()) && !g.m_mapOpen;
    lowLife(g, ms, playing);
    skin::State &s = skin::state();
    Notices &n = notes();
    // 2.2.222: notices wait while a menu or card holds the pointer, or the traveler is down; they used to
    // play out (and a raven's letter count as read) under the bag, the skill book or a talk card.
    const bool shown = playing && !g.isCursorVisible() && g.m_player->m_entityData.hp > 0.f;
    if (!shown || !s.engine || (n.runes.empty() && n.letters.empty())) return;
    // Keep ordinary notices queued while a reveal, phase change or the
    // closing scene is playing. Defeat notices belong to the fall itself.
    if(g.m_world.m_vigil) {
        const int scene=g.m_world.m_vigil->localScene;
        if((scene>0 && scene!=4)||g.m_world.m_vigil->showingReply)return;
        const int i=vigil::where(g.m_player->m_entityData.position);
        if(scene!=4&&vigil::phase(g.m_world.m_vigil->viewPhases,i))return;
    }
    const float keepAlpha = s.alpha, keepK = s.k;
    s.alpha = 1.f;
    s.k = s.scale;
    if (!n.runes.empty()) {
        RuneNotice &r = n.runes.front();
        drawRunes(g, r, ms);
        if (r.age >= runesEnd(r)) n.runes.pop_front();
    }
    if (!n.letters.empty()) {
        Letter &l = n.letters.front();
        drawLetter(g, l, ms);
        if (l.age >= letterEnd(l)) {
            // The host holds the letter until its own traveler has actually seen the parchment.
            if(!l.receipt.empty()) {
                if(n.readLetters.size()>=8)n.readLetters.pop_front();
                n.readLetters.push_back(l.receipt);
            }
            n.letters.pop_front();
        }
    }
    skin::flush(true, true);
    s.alpha = keepAlpha;
    s.k = keepK;
}
}
}
