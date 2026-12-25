// 2.2.19 the schools' own sounds (the player: "I also dont like how the impact effects of the water vs fire feels the
// exact same just a different color. The water blasts should splash on impact and feel like youre throwing
// water"; "add an earth mage type and an electric mage type"). Fire keeps Alpha's fireball and fire-hit, water
// Alpha's watersplash; a heavy water blast adds a slosh and the patter of falling drops, a fire blast a deep
// whoomp; earth and electric have their own casts and impacts: a stone scrape, a gravel crunch and a rumble;
// a static snap, a short discharge and a thunder crack.
//
// Prepared once on the client into memory (Audio::pcmSound) with FoeCries' small synthesiser, like the
// enemies' cries: no file, no packet change (an ordinary SoundPacket.sound; an old build plays nothing for an
// id it does not know), no rand() (FoeCries' own xorshift).
#pragma once
#include "cube/BulletPacket.h"
#include "cube/SpellCueIds.h"
#include "cube/FoeCries.h"
#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

namespace cube {
namespace spellsound {

inline bool sound(int id) { return id >= WaterSlosh && id < Last; }
inline const char *name(int id)
{
    static const char *const names[] = {"water-slosh", "water-patter", "earth-cast", "earth-crunch", "earth-rumble",
                                        "electric-cast", "electric-zap", "electric-thunder", "fire-whoomp", "storm-roll", "waystone", "waygate"};
    static_assert(sizeof(names) / sizeof(names[0]) == Last - WaterSlosh, "one name per sound");
    return sound(id) ? names[id - WaterSlosh] : "";
}

// The impact sound of a spell of this element (big: a blast); 0 keeps Alpha's (fire, water's light bolts).
inline int impactOf(int element, bool big)
{
    switch (element) {
    case ElementWater: return big ? WaterSlosh : 0; // Alpha's splash, and a slosh for a blast
    case ElementEarth: return big ? EarthRumble : EarthCrunch;
    case ElementElectric: return big ? ElectricThunder : ElectricZap;
    default: return big ? FireWhoomp : 0;
    }
}
inline int castOf(int element)
{
    switch (element) {
    case ElementEarth: return EarthCast;
    case ElementElectric: return ElectricCast;
    default: return 0;
    }
}

// One budget per listener. A chain can deliver a packet per link in a frame.
// Keep the first strike's stereo location and let its tail decay between casts.
struct CueMix {
    unsigned long long until[4]{};
    bool allow(int id, unsigned long long now, float &gain, float &pitch)
    {
        const bool howl=id==cries::WolfHowl;
        if (!howl && (id<ElectricCast || id>ElectricThunder)) return true;
        const int k=howl ? 3 : id-ElectricCast;
        if (now<until[k] || (k==1 && now<until[2]) || gain<=.012f) return false;
        constexpr unsigned gap[] = {72,96,245,1200};
        constexpr float trim[] = {.56f,.61f,.68f,.72f};
        until[k]=now+gap[k];
        gain=(std::min)(gain,1.f)*trim[k];
        pitch=std::clamp(pitch,howl?.82f:.93f,howl?1.12f:1.06f);
        return true;
    }
};

namespace make {
using namespace cries::synth;

// A wet slap (bright noise through a falling band), then a slosh (low gurgle) and a few drops.
inline std::vector<short> waterSlosh()
{
    auto out = frames(.9f);
    Rng r;
    Reso b1, b2, d;
    Low low;
    Osc o;
    for (unsigned i = 0; i < out.size(); ++i) {
        const float t = at(i);
        float x = 0.f;
        const float n = r.n();
        const float slap = std::exp(-t / .035f);
        x += b1.run(n, curve(t, {{0.f, 2600.f}, {.12f, 900.f}}), 900.f) * slap * 2.2f;
        const float slosh = env(t, .02f, .7f, .45f);
        const float wob = 260.f + 120.f * std::sin(Pi2 * 9.f * t) + 80.f * std::sin(Pi2 * 4.3f * t);
        x += b2.run(low.run(n, .25f), wob, 120.f) * slosh * 1.6f;
        // Drops: short pitched blips falling in pitch.
        for (int k = 0; k < 6; ++k) {
            const float s = t - (.18f + .09f * k + .013f * (k * k % 5));
            if (s >= 0.f && s < .05f) {
                const float f = 1400.f - 300.f * k + 900.f * std::exp(-s / .01f);
                x += o.sine(f) * std::exp(-s / .012f) * .35f;
            }
        }
        out[i] = x + d.run(n, 5200.f, 2400.f) * slap * .4f;
    }
    return finish(out);
}
// A patter of drops landing over most of a second.
inline std::vector<short> waterPatter()
{
    auto out = frames(1.0f);
    Rng r;
    Osc o;
    std::vector<std::pair<float, float>> drops;
    for (int k = 0; k < 16; ++k)
        drops.push_back({.02f + .9f * r.u() * r.u(), 900.f + 1500.f * r.u()});
    for (unsigned i = 0; i < out.size(); ++i) {
        const float t = at(i);
        float x = 0.f;
        for (const auto &dr : drops) {
            const float s = t - dr.first;
            if (s >= 0.f && s < .04f)
                x += std::sin(Pi2 * dr.second * s * (1.f + 3.f * s)) * std::exp(-s / .008f) * .5f + r.n() * std::exp(-s / .003f) * .25f;
        }
        out[i] = x * (1.f - .6f * t);
    }
    (void)o;
    return finish(out);
}
// A stone scrape and a low heave.
inline std::vector<short> earthCast()
{
    auto out = frames(.7f);
    Rng r;
    Reso b, lo;
    Low l;
    Osc o;
    for (unsigned i = 0; i < out.size(); ++i) {
        const float t = at(i);
        const float n = r.n();
        const float grit = (r.u() < .08f ? 1.f : .25f) * n;
        float x = b.run(grit, curve(t, {{0.f, 700.f}, {.5f, 1300.f}}), 500.f) * env(t, .05f, .6f, .25f) * 1.4f;
        x += lo.run(l.run(n, .05f), 70.f + 30.f * t, 40.f) * env(t, .1f, .7f, .3f) * 4.f;
        x += o.sine(48.f + 20.f * t) * env(t, .15f, .7f, .35f) * .35f;
        out[i] = x;
    }
    return finish(out);
}
// A rock bursting: a deep thump and a crunch of gravel.
inline std::vector<short> earthCrunch()
{
    auto out = frames(.55f);
    Rng r;
    Reso body, grit;
    Osc o;
    for (unsigned i = 0; i < out.size(); ++i) {
        const float t = at(i);
        const float n = r.n();
        float x = o.sine(curve(t, {{0.f, 110.f}, {.12f, 52.f}})) * std::exp(-t / .07f) * 1.1f;
        x += body.run(n, 180.f, 140.f) * std::exp(-t / .05f) * 3.f;
        const float crackle = r.u() < (.22f * std::exp(-t / .18f)) ? n * 2.f : n * .12f;
        x += grit.run(crackle, 1900.f, 1500.f) * env(t, .005f, .5f, .3f) * .9f;
        out[i] = x;
    }
    return finish(out);
}
// The ground heaving: a long low rumble with stones knocking.
inline std::vector<short> earthRumble()
{
    auto out = frames(1.5f);
    Rng r;
    Reso a, b, k;
    Low l1, l2;
    Osc o;
    for (unsigned i = 0; i < out.size(); ++i) {
        const float t = at(i);
        const float n = r.n();
        float x = a.run(l1.run(n, .03f), 45.f + 15.f * std::sin(Pi2 * .7f * t), 30.f) * 9.f * env(t, .04f, 1.5f, .9f);
        x += b.run(l2.run(n, .12f), 120.f, 90.f) * 2.f * std::exp(-t / .5f);
        x += o.sine(38.f) * std::exp(-t / .35f) * .9f;
        const float knock = r.u() < .0016f * (1.f - t / 1.5f) ? 1.f : 0.f;
        x += k.run(knock * 30.f, 650.f + 400.f * r.u(), 300.f);
        out[i] = x;
    }
    return finish(out);
}
// Short dry arc, discharge, close strike, and the more distant weather roll.
// Defined in the client translation unit containing NativeCues.inl.
std::vector<short> electricCast();
std::vector<short> electricZap();
std::vector<short> electricThunder();
std::vector<short> stormRoll();
std::vector<short> waystone();
std::vector<short> waygate();

// A fire blast's deep whoomp and crackle.
inline std::vector<short> fireWhoomp()
{
    auto out = frames(.8f);
    Rng r;
    Reso b, c;
    Low l;
    for (unsigned i = 0; i < out.size(); ++i) {
        const float t = at(i);
        const float n = r.n();
        float x = b.run(l.run(n, .08f), curve(t, {{0.f, 90.f}, {.2f, 160.f}, {.7f, 80.f}}), 70.f) * 9.f *
                  env(t, .015f, .75f, .5f);
        const float pop = r.u() < .02f * std::exp(-t / .4f) ? n * 2.f : 0.f;
        x += c.run(pop, 2600.f, 2000.f);
        out[i] = x;
    }
    return finish(out);
}
inline std::vector<short> of(int id)
{
    switch (id) {
    case WaterSlosh: return waterSlosh();
    case WaterPatter: return waterPatter();
    case EarthCast: return earthCast();
    case EarthCrunch: return earthCrunch();
    case EarthRumble: return earthRumble();
    case ElectricCast: return electricCast();
    case ElectricZap: return electricZap();
    case ElectricThunder: return electricThunder();
    case FireWhoomp: return fireWhoomp();
    case StormRoll: return stormRoll();
    case Waystone: return waystone();
    case Waygate: return waygate();
    default: return {};
    }
}
}

// The audio id of a sound, made the first time it is asked for (client; GameController::playSound).
inline int load(Audio &audio, int id)
{
    if (!sound(id))
        return 0;
    const std::string key = std::string("nova-spell-") + name(id);
    if (const int known = audio.pcmSound(key, nullptr, 0, cries::synth::Rate))
        return known;
    const auto pcm = make::of(id);
    return pcm.empty() ? 0 : audio.pcmSound(key, pcm.data(), unsigned(pcm.size()), cries::synth::Rate);
}

}
}
