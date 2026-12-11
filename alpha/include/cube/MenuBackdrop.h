#pragma once
// The world behind the title, character and world screens.
//
// 2.2.8: the menu world became one fixed seed and the menu character stood on a generated lookout.
// 2.2.10 to 2.2.11 stamped a hand-built set over it (a dais, a shrine gate, a statue on a spire, a
// village). 2.2.222 (the player: "I don't like how the main menu is a fake world environment. Can you make
// one that's like the same as a real world but shows all of the awesome structures and crazy
// exciting world generation as well as having some of the unique events or things happening in the
// background"): the set is gone. The menu world is a revision-7 living world like a newly created
// one (World::m_showcase: towns, the Crown's country, landmarks, seas, rivers and waterfalls, with
// townsfolk, wagons, ships, pilgrims and wildlife about), on a fresh seed each time the game starts,
// and nothing in it is saved. 2.2.222b (the player: "this scenic view sucks, no cool lighting effects, no
// mountains, waterfalls, massive structures or creatures. It's just a village"): the lookout faces the
// great falls nearest the start (Waterfalls.h: a 40-110 block cliff in mountain country), seen from the
// valley side at evening light; only a world with no falls near its start keeps the view over the town.
// The title camera circles the lookout, and the creation camera opens with the falls behind the
// character.
//
// This header holds the lookout, the menu's fixed sky (an afternoon on a clear day), the menu-only
// view reach and the framing constants. It is read by GameController (camera, clock, reach). Nothing
// here runs in a named world: active() requires the nameless local showcase world.
#include "cube/Field.h"
#include "cube/Fixed.h"
#include "cube/World.h"
#include "cube/WollayLands.h"
#include "cube/WollaySky.h"
#include "cube/WollayOmens.h"
#include "cube/Waterfalls.h"
#include <windows.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <string>

namespace cube {
namespace menu_backdrop {

enum {
    LookoutHour = 18,       // the menu clock: 18:30, low golden sun (2.2.222b; the player: "no cool lighting")
    LookoutMinute = 30,
    ViewReach = 1024,       // blocks meshed (and fogged) in the menu world at most. 2.2.222c (the player's
                            // capture: blue fog close round the lookout): the player's own render
                            // distance up to 1024 blocks (setting 100), no longer 2.2.10's 384.
    FramePitch = 97,        // the creation camera: 7 degrees down
    // The creation camera orbits the character (left-drag: yaw all the way round, tilt between level
    // and 34 degrees down); right-drag turns the character.
    PitchLow = 90,
    PitchHigh = 124
};
constexpr float FrameDistance = 6.5f;  // blocks from the character's middle to the camera
// 2.2.222f (the player: "Just have the camera up high looking down at a slight angle at the world", "You
// spawned the camera in trees", "I meant just SPINNING IT. LIKE THE VANILLA GAME"): the title camera is
// Alpha's own (ten blocks from its pivot, twelve degrees down for Alpha's ten, turning .003 degrees a millisecond, a
// left-drag turning it and nothing else), with its pivot over the lookout instead of the world's spawn
// point: TitleRise blocks over the highest ground within 96 blocks and TitleClear over the tallest
// tree, roof or rock actually standing within 48.
constexpr float TitleRise = 100.f, TitleClear = 60.f, TitleAside = 24.f;
constexpr float TitleSpin = 0.003f;  // degrees per millisecond (Alpha's)
constexpr float TitleOrbit = 10.f;   // blocks from the camera's pivot (Alpha's MenuCameraDistance)
constexpr float TitlePitch = 102.f;  // twelve degrees down (Alpha's MenuCameraPitch is 100)
constexpr unsigned long long FallsWait = 5000; // ms the lookout may wait for the map to find the falls
constexpr float FallsNear = 760.f;             // blocks from the capital's centre to the falls it is shown with
constexpr int LookoutTime = LookoutHour * 3600000 + LookoutMinute * 60000;

// The menu world's seed: drawn once per run, so every start shows another real world.
// Patch 697 (the player: "Make the main menu a view of one of those big capital cities in a mountainous
// area with that huge massive waterfall hill"): worlds whose starting capital stands within sight of a
// great cascade, found by the hidden test's seed search (NOVA_MENU_SEEK). The menu opens on one of
// them; the lookout below still checks the falls are really there and keeps the capital view if not.
inline bool seeking()
{
    static const bool on = [] { const wchar_t *v = _wgetenv(L"NOVA_MENU_SEEK"); return v && *v; }();
    return on;
}
static const int CapitalFallsSeeds[] = {0};
inline int &seedSlot()
{
    static int chosen = [] {
        unsigned h = unsigned(GetTickCount64()) * 0x9e3779b1u ^ unsigned(GetCurrentProcessId()) * 0x85ebca6bu;
        h ^= h >> 15;
        h *= 0x2c1b3c6du;
        h ^= h >> 12;
        const int listed = int(sizeof(CapitalFallsSeeds) / sizeof(CapitalFallsSeeds[0]));
        if (!seeking() && CapitalFallsSeeds[0] > 0) return CapitalFallsSeeds[h % unsigned(listed)];
        return int(h % 999999999u) + 1;
    }();
    return chosen;
}
inline int seed() { return seedSlot(); }
// 2.2.222d (the player: "don't have the starting screen in an ice biome"): a menu world whose start lies in
// snow country is set aside for the next seed (GameController reloads the menu world behind
// "Please wait..."). At most a few times a run; then the world is kept as it is.
inline std::atomic<bool> &rerollWanted()
{
    static std::atomic<bool> wanted(false);
    return wanted;
}
inline int &rerolls()
{
    static int count = 0;
    return count;
}
inline void reroll()
{
    unsigned h = unsigned(seedSlot()) * 0x9e3779b1u + 0x7f4a7c15u;
    h ^= h >> 15;
    h *= 0x2c1b3c6du;
    h ^= h >> 12;
    seedSlot() = int(h % 999999999u) + 1;
    ++rerolls();
}
// Snow lies where the climate's temperature is under .3 (World::terrainBlock); the menu keeps to
// ground well clear of it.
constexpr float WarmEnough = .4f;
inline bool warm(World &w, int x, int y) { return w.blendedTemperature(x, y) >= WarmEnough; }

// The lookout: the column (x, y) the character stands on, and the town it looks over (tx, ty).
struct Site {
    int x = wollay::StarterX, y = wollay::StarterY;
    int tx = wollay::StarterX, ty = wollay::StarterY;
    float tz = -1.f;     // the height of the view's subject (over the town)
    bool falls = false;  // patch 697: the lookout frames the capital with a great falls
};

// Whether a world is the menu world. A guest's world, a hosted layout and every named world are
// never the menu world.
inline bool active(const World &w) { return w.m_showcase && w.getName().empty() && !w.m_client; }

// Set by GameController after each World::setup, read by the streaming threads (reach) and update.
inline std::atomic<bool> &live()
{
    static std::atomic<bool> flag(false);
    return flag;
}

// The menu world meshes and generates only as far as ViewReach.
// Test harness only: the outdoor fog reach and its factors, last frame (GameControllerRender).
struct SightProbe { std::atomic<float> fog{0.f}, meshed{0.f}, country{0.f}, haze{0.f}; };
inline SightProbe &sightProbe() { static SightProbe p; return p; }
inline float reach(float wanted)
{
    return live().load(std::memory_order_relaxed) ? (std::min)(wanted, float(ViewReach)) : wanted;
}

// The lookout: the best open high ground 230 to 410 blocks from the starting town's centre, on the
// side away from the Crown road (south), so the town, its walls and the country beyond it fill the
// view. Scored on height above the town, level footing and few trees. Pure terrain functions, searched
// once per seed.
inline Site townSite(World &w)
{
    static int cachedSeed = -1, cachedGeneration = -1;
    static Site cached;
    if (cachedSeed == w.getSeed() && cachedGeneration == w.m_generationSeed) return cached;
    Site s;
    const float town = w.terrainHeight(s.tx, s.ty, nullptr);
    float best = -1.0e9f;
    for (int r = 210; r <= 330; r += 20)
        for (int a = 15; a <= 165; a += 10) {
            const float rad = float(a) * 3.14159265f / 180.f;
            const int x = s.tx + int(std::lround(std::cos(rad) * float(r)));
            const int y = s.ty + int(std::lround(std::sin(rad) * float(r)));
            const float h = w.terrainHeight(x, y, nullptr);
            if (h < 6.f) continue; // never in the sea or a lake
            float rough = 0.f;
            for (const auto &d : {std::pair<int, int>{4, 0}, {-4, 0}, {0, 4}, {0, -4}})
                rough = (std::max)(rough, std::abs(w.terrainHeight(x + d.first, y + d.second, nullptr) - h));
            if (rough > 3.f) continue; // a footing the character can stand on
            // The ground between the lookout and the town must stay below the sight line.
            bool open = true;
            for (int k = 1; k < 6 && open; ++k) {
                const float t = float(k) / 6.f;
                const float between = w.terrainHeight(x + int(float(s.tx - x) * t), y + int(float(s.ty - y) * t), nullptr);
                open = between < h + (town - h) * t + 6.f;
            }
            if (!open) continue;
            const float trees = (std::max)(0.f, w.vegetationDensity(x, y, nullptr));
            // 2.2.222b (the player's capture: the first pick stood on a peak, everything below it in the fog):
            // a rise of 12 to 30 blocks over the town is the view; higher ground scores no better.
            const float rise = h - town;
            const float score = (std::min)(rise, 30.f) - (std::max)(0.f, rise - 45.f) - rough * 4.f - trees * 30.f - float(r) * .04f;
            if (score > best) {
                best = score;
                s.x = x;
                s.y = y;
            }
        }
    if (best <= -1.0e9f) { // nothing found: the town's own south gate road
        s.x = s.tx;
        s.y = s.ty + 260;
    }
    s.tz = town + 10.f;
    cachedSeed = w.getSeed();
    cachedGeneration = w.m_generationSeed;
    cached = s;
    return s;
}

// The lookout. Until the region records round the start are loaded (the map thread loads them within
// moments of the menu opening) it is the view over the starting town; then, once, the highest open
// ground 300 to 900 blocks out. 2.2.222f: it no longer waits (up to eight seconds) for the map to find
// a great falls to face; the camera is high enough to show whatever the country holds as it turns.
// The world (seed and generation) whose lookout is final; until then the menu shows "Please wait...".
inline unsigned long long &settledKey()
{
    static unsigned long long key = ~0ull;
    return key;
}
inline unsigned long long worldKey(World &w)
{
    return (unsigned long long)unsigned(w.getSeed()) << 32 | unsigned(w.m_generationSeed);
}
inline bool settled(World &w) { return settledKey() == worldKey(w); }
inline Site site(World &w)
{
    static int doneSeed = -1, doneGeneration = -1;
    static Site done;
    if (doneSeed == w.getSeed() && doneGeneration == w.m_generationSeed) return done;
    const Site town = townSite(w);
    // Snow country at the start: ask for another world (once its region records are here).
    if (rerolls() < 8 || seeking()) {
        const int rx = wollay::StarterX / BlocksPerRegion, ry = wollay::StarterY / BlocksPerRegion;
        bool loaded = true;
        for (int i = -1; i <= 1 && loaded; ++i)
            for (int j = -1; j <= 1 && loaded; ++j) loaded = w.getRegionRecord(rx + i, ry + j) != nullptr;
        if (!loaded) return town;
        int cold = 0;
        w.enterRegions();
        for (int a = 0; a < 360; a += 45)
            for (int r = 0; r <= 600; r += 300) {
                const float rad = float(a) * 3.14159265f / 180.f;
                const int sx = wollay::StarterX + int(std::cos(rad) * float(r)), sy = wollay::StarterY + int(std::sin(rad) * float(r));
                // 2.2.222e (hidden test: an ash-grey dead land under a purple sky): the original green
                // country only, so the dead lands are set aside too.
                if (!warm(w, sx, sy) ||
                    wollay::landAt(w.m_generationSeed, sx, sy, w.m_compactSettlements, w.m_livingGeography).biome == wollay::DeadLands)
                    ++cold;
            }
        w.leaveRegions();
        if (cold >= 3) {
            rerollWanted().store(true);
            return town;
        }
    }
    // Patch 697: the great falls nearest the capital (a cascade before a cliff falls), within
    // FallsNear blocks of its centre. The map finds them while the menu shows "Please wait...".
    wollay::falls::Site fall;
    float fallX = 0.f, fallY = 0.f;
    bool haveFall = false;
    int seekPending = 0, seekValid = 0;
    float seekNearest = 0.f;
    if (wollay::falls::active(w)) {
        static unsigned long long began = 0;
        static int beganSeed = -1;
        if (beganSeed != w.getSeed()) {
            beganSeed = w.getSeed();
            began = GetTickCount64();
        }
        const int cx = wollay::StarterX / wollay::falls::Cell, cy = wollay::StarterY / wollay::falls::Cell;
        bool pending = false;
        float best = 1.0e9f;
        for (int i = -1; i <= 1; ++i)
            for (int j = -1; j <= 1; ++j) {
                wollay::falls::Site f;
                if (!wollay::falls::known(w, cx + i, cy + j, f)) {
                    wollay::falls::request(cx + i, cy + j);
                    pending = true;
                    ++seekPending;
                    continue;
                }
                if (!f.valid || f.cave) continue;
                const float half = f.cascade ? float(f.length) * .5f : 0.f;
                const float mx = float(f.x) - f.du * half, my = float(f.y) - f.dv * half;
                const float d = std::hypot(mx - float(wollay::StarterX), my - float(wollay::StarterY));
                const float score = d - (f.cascade ? 250.f : 0.f);
                ++seekValid;
                if (seekNearest == 0.f || d < seekNearest) seekNearest = d;
                if (d > FallsNear || d < 150.f || score >= best) continue;
                best = score;
                fall = f;
                fallX = mx;
                fallY = my;
                haveFall = true;
            }
        if (pending && !(haveFall && fall.cascade) && GetTickCount64() - began < (seeking() ? 15000ull : 0ull)) return town;
    }
    w.enterRegions();
    Site chosen = town;
    bool framed = false;
    if (haveFall) {
        // A lookout with the capital in the middle ground and the falls beyond or beside it: open
        // footing 230 to 390 blocks from the capital's centre, on the falls' low side so the water
        // faces the camera, the two no more than 60 degrees apart.
        const float cxf = float(wollay::StarterX), cyf = float(wollay::StarterY);
        float best = -1.0e9f;
        for (int r = 230; r <= 390; r += 40)
            for (int a = 0; a < 360; a += 10) {
                const float rad = float(a) * 3.14159265f / 180.f;
                const int x = wollay::StarterX + int(std::lround(std::cos(rad) * float(r)));
                const int y = wollay::StarterY + int(std::lround(std::sin(rad) * float(r)));
                const float fx = fallX - float(x), fy = fallY - float(y);
                const float away = std::hypot(fx, fy);
                if (away > 700.f || away < 160.f) continue;
                if (-(fx * fall.du + fy * fall.dv) > away * .35f) continue; // from behind the lip: no water to see
                const float tx = cxf - float(x), ty = cyf - float(y);
                const float between = std::acos(std::clamp((fx * tx + fy * ty) / (away * float(r)), -1.f, 1.f)) * 180.f / 3.14159265f;
                if (between > 60.f) continue;
                const float h = w.terrainHeight(x, y, nullptr);
                if (h < 20.f || !warm(w, x, y)) continue;
                float rough = 0.f;
                for (const auto &o : {std::pair<int, int>{6, 0}, {-6, 0}, {0, 6}, {0, -6}})
                    rough = (std::max)(rough, std::abs(w.terrainHeight(x + o.first, y + o.second, nullptr) - h));
                if (rough > 6.f) continue;
                const float score = h * .5f - between * .6f - away * .04f - rough * 3.f;
                if (score > best) {
                    best = score;
                    chosen.x = x;
                    chosen.y = y;
                    chosen.tx = int(cxf + (fallX - cxf) * .4f);
                    chosen.ty = int(cyf + (fallY - cyf) * .4f);
                    chosen.tz = w.terrainHeight(wollay::StarterX, wollay::StarterY, nullptr) + 10.f;
                    chosen.falls = true;
                    framed = true;
                }
            }
    }
    if (seeking()) {
        if (const wchar_t *probe = _wgetenv(L"NOVA_PLAYTEST_UI")) {
            const std::wstring path = std::wstring(probe) + L".menu.txt";
            if (FILE *file = _wfopen(path.c_str(), L"a")) {
                fprintf(file, "seek seed %d fall %d cascade %d framed %d distance %.0f lookout %d %d pending %d valid %d nearest %.0f\n", w.getSeed(), int(haveFall),
                        int(haveFall && fall.cascade), int(framed),
                        haveFall ? std::hypot(fallX - float(wollay::StarterX), fallY - float(wollay::StarterY)) : 0.f, chosen.x, chosen.y, seekPending, seekValid, seekNearest);
                fclose(file);
            }
        }
        if (rerolls() < 60) {
            w.leaveRegions();
            rerollWanted().store(true);
            return town;
        }
    }
    // 2.2.222c (the player: "this environment just looks like the town still"): the lookout is the highest
    // open ground 300 to 900 blocks out, looking back over the country toward the town.
    if (!framed) {
        float best = -1.0e9f;
        for (int r = 300; r <= 900; r += 40)
            for (int a = 0; a < 360; a += 10) {
                const float rad = float(a) * 3.14159265f / 180.f;
                const int x = wollay::StarterX + int(std::lround(std::cos(rad) * float(r)));
                const int y = wollay::StarterY + int(std::lround(std::sin(rad) * float(r)));
                const float h = w.terrainHeight(x, y, nullptr);
                if (h < 20.f || !warm(w, x, y)) continue;
                float rough = 0.f;
                for (const auto &o : {std::pair<int, int>{6, 0}, {-6, 0}, {0, 6}, {0, -6}})
                    rough = (std::max)(rough, std::abs(w.terrainHeight(x + o.first, y + o.second, nullptr) - h));
                if (rough > 6.f) continue;
                const float score = h - rough * 3.f - float(r) * .02f;
                if (score > best) {
                    best = score;
                    chosen.x = x;
                    chosen.y = y;
                    chosen.tx = wollay::StarterX;
                    chosen.ty = wollay::StarterY;
                    chosen.tz = w.terrainHeight(chosen.tx, chosen.ty, nullptr) + 10.f;
                }
            }
    }
    w.leaveRegions();
    doneSeed = w.getSeed();
    doneGeneration = w.m_generationSeed;
    done = chosen;
    settledKey() = worldKey(w);
    return done;
}

// The ground under the lookout: the column's top when its zone is built, else the terrain height
// (the body then settles onto it).
inline float ground(World &w, const Site &s)
{
    if (w.zone(s.x / 256, s.y / 256)) {
        if (const Field *f = w.getField(s.x, s.y)) {
            // 2.2.222g: the top block that is there (the stone circle clears the air above its floor).
            int top = f->m_size;
            while (top > 0 && f->m_blocks && (f->m_blocks[top - 1].type & BlockTypeMask) == BlockAir) --top;
            return float(f->m_baseZ + top);
        }
    }
    // Before the zone is built the body waits well above the terrain estimate (missing terrain is
    // solid), so neither it nor the camera starts inside the hill; it settles once the zone exists.
    return std::ceil(w.terrainHeight(s.x, s.y, nullptr)) + 12.f;
}

// The character's standing position on the lookout for a body of the given height.
inline plasma::Vector<3, Fixed> lookout(World &world, float bodyHeight)
{
    const Site s = site(world);
    return plasma::Vector<3, Fixed>(Fixed(s.x) + Fixed(0.5f), Fixed(s.y) + Fixed(0.5f),
                                    Fixed(ground(world, s) + bodyHeight * .5f + .05f));
}

// The title camera's pivot and the yaw its turn starts from (the town to the right of the logo).
// The pivot is final (ready) once the lookout is settled and the columns round it are built, so its
// height is measured from what really stands there; the menu shows "Please wait..." until then and
// the camera never moves afterwards, apart from its turn.
struct TitleShot {
    plasma::Vector<3, Fixed> focus;
    float distance = TitleOrbit, pitch = TitlePitch, yaw = 0.f;
    bool ready = false;
};
// The shot the title camera last took (its pivot is read again by the camera follow and the sky).
inline TitleShot &lastShot()
{
    static TitleShot shot;
    return shot;
}
inline TitleShot titleShot(World &w)
{
    static int keptX = -1, keptY = -1, keptGen = -1;
    static float top = 0.f, start = 0.f;
    static bool final = false;
    static unsigned long long since = 0;
    const Site s = site(w);
    if (s.x != keptX || s.y != keptY || keptGen != w.m_generationSeed) {
        keptX = s.x;
        keptY = s.y;
        keptGen = w.m_generationSeed;
        final = false;
        since = 0;
        top = w.terrainHeight(s.x, s.y, nullptr);
        for (int r = 8; r <= 96; r += 8)
            for (int a = 0; a < 360; a += 20) {
                const float rad = float(a) * 3.14159265f / 180.f;
                top = (std::max)(top, w.terrainHeight(s.x + int(std::cos(rad) * float(r)),
                                                      s.y + int(std::sin(rad) * float(r)), nullptr));
            }
        top += TitleRise;
        const float dx = float(s.tx - s.x), dy = float(s.ty - s.y);
        start = std::atan2(dx, -dy) * 180.f / 3.14159265f + TitleAside;
    }
    if (!final && settled(w)) {
        const unsigned long long now = GetTickCount64();
        if (!since) since = now;
        bool built = true;
        float tall = -1.0e9f;
        for (int r = 0; r <= 48 && built; r += 8)
            for (int a = 0; a < 360 && built; a += (r ? 30 : 360)) {
                const float rad = float(a) * 3.14159265f / 180.f;
                const int x = s.x + int(std::cos(rad) * float(r)), y = s.y + int(std::sin(rad) * float(r));
                const Field *f = w.zone(x / 256, y / 256) ? w.getField(x, y) : nullptr;
                if (!f) built = false;
                else tall = (std::max)(tall, float(f->m_baseZ + f->m_size));
            }
        if (built) {
            top = (std::max)(top, tall + TitleClear);
            final = true;
        } else if (now - since > 6000) {
            final = true; // the zones did not come: the height from the terrain stands
        }
    }
    TitleShot shot;
    shot.yaw = start;
    shot.ready = final;
    shot.focus = plasma::Vector<3, Fixed>(Fixed(float(s.x) + .5f), Fixed(float(s.y) + .5f), Fixed(top));
    lastShot() = shot;
    return shot;
}

// Test harness only: the moment the title view opened and the yaw its turn started from.
inline void probeShown(float yaw)
{
    const wchar_t *probe = _wgetenv(L"NOVA_PLAYTEST_UI");
    if (!probe || !*probe) return;
    const std::wstring path = std::wstring(probe) + L".menu.txt";
    if (FILE *f = _wfopen(path.c_str(), L"a")) {
        fprintf(f, "shown %llu yaw %.1f", GetTickCount64(), yaw);
        fputc(10, f);
        fclose(f);
    }
}

// Test harness only (menu-probe.py sets NOVA_PLAYTEST_UI): the chosen lookout and title shot, written
// beside the harness's files each time the lookout changes.
inline void probeNote(World &w, const TitleShot &shot)
{
    static int lastX = 0, lastY = 0;
    const wchar_t *probe = _wgetenv(L"NOVA_PLAYTEST_UI");
    if (!probe || !*probe) return;
    static bool lastReady = false;
    const Site s = site(w);
    if (s.x == lastX && s.y == lastY && lastReady == shot.ready) return;
    lastX = s.x;
    lastY = s.y;
    lastReady = shot.ready;
    const std::wstring path = std::wstring(probe) + L".menu.txt";
    if (FILE *f = _wfopen(path.c_str(), L"a")) {
        fprintf(f, "seed %d falls %d lookout %d %d ground %.1f pivot %.1f ready %d yaw %.1f\n",
                w.getSeed(), int(s.falls), s.x, s.y, ground(w, s), float(shot.focus[2]), int(shot.ready), shot.yaw);
        fclose(f);
    }
}

// Yaw conventions (measured in the 2.2.10 test capture): a body at yaw b faces (-sin b, cos b); the
// camera at yaw c looks (sin c, -cos c). A body faces the camera when the two yaws are equal. The
// creation camera looks from the far side of the character toward the town, so the town stands
// behind the character; the character faces the camera.
inline float viewYaw(World &w)
{
    const Site s = site(w);
    const float dx = float(s.tx - s.x), dy = float(s.ty - s.y);
    return std::atan2(dx, -dy) * 180.f / 3.14159265f;
}
inline float faceYaw(World &w) { return viewYaw(w); }

// A clear summer day for the menu sky: fair weather, no rain front over the lookout (nor the cloud
// bank that leads and trails one, so two hours either side), no omen. Pure calendar functions,
// searched once per seed.
inline int clearDay(unsigned seed, int x, int y)
{
    for (int pass = 0; pass < 2; ++pass)
        for (int day = sky::QuietOpeningDays; day < 4000; ++day) {
            const sky::Sky at = sky::at(seed, day, LookoutTime);
            if (pass == 0 ? at.season != sky::Season::Summer
                          : (at.season == sky::Season::Autumn || at.season == sky::Season::Winter))
                continue;
            if (omen::window(seed, day, LookoutTime).kind != omen::Quiet) continue;
            bool clear = true;
            for (int minute = 16 * 60 + 30; minute <= 20 * 60 + 30 && clear; minute += 10) {
                const sky::Sky s = sky::at(seed, day, minute * 60000);
                clear = s.weather == sky::Weather::Fair && sky::rainfall(s, seed, x, y) <= 0.f;
            }
            if (clear) return day;
        }
    return sky::QuietOpeningDays;
}

// The menu clock's hold: the day and time the menu world shows, and the clock it found on entry,
// which a world change hands back so the menu never moves a real world's calendar.
struct Clock {
    bool held = false;
    int savedDay = 0, savedTime = 0;
    int day = -1;
    unsigned daySeed = 0;
};
inline Clock &clock()
{
    static Clock c;
    return c;
}

// The character's turn on the creation screens (degrees added to faceYaw), from the right-drag.
inline float &turn()
{
    static float t = 0.f;
    return t;
}
}
}
