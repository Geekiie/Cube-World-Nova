#pragma once
// 2.2.11 guild rank emblems (the player: "cool icons for each guild rank"). Pixel emblems drawn with the menus'
// own skin quads (NovaSkin.h), one 16 x 16 design per rank, each more worked than the one before:
//   Copper   a round copper medallion with a short sword struck on it;
//   Iron     a riveted iron heater shield with a sword down its middle;
//   Silver   a silver shield on a blue field with two crossed swords;
//   Gold     a gold shield on a red field with an emerald, under a gold crown;
//   Mithril  a pale mithril shield on a violet field with a starstone, crowned, winged, and a light
//            that runs across its metal.
// Every cell is a voxel-like square shaded from the top left, edged dark, over a soft drop shadow, so
// it reads like the game's own cube art at any size. Used by the guild's talk menu, the guild journal,
// the HUD (beside the portrait) and the character sheet (beside the name).
#include "cube/NovaSkin.h"
#include <cmath>

namespace cube {
namespace guild_emblem {

enum Cell { None, Edge, Body, Rim, Field, Charge, Hilt, Gem, Crown, Wing, Feather, Rivet };

inline bool shieldAt(int rank, int x, int y)
{
    const float dx = std::fabs(float(x) - 7.5f);
    if (rank <= 0) {
        const float dy = float(y) - 7.5f;
        return dx * dx + dy * dy <= 49.f;
    }
    const int top = rank >= 3 ? 4 : 1, straight = rank >= 3 ? 9 : 7;
    if (y < top || y > 15) return false;
    const float widest = rank >= 4 ? 4.5f : 6.5f; // mithril's is narrower: its wings take the sides
    const float half = y <= straight ? widest : widest * float(15 - y) / float(15 - straight) + .35f;
    return dx <= half;
}

// The kind of one cell of a rank's emblem.
inline int cell(int rank, int x, int y)
{
    if (x < 0 || y < 0 || x > 15 || y > 15) return None;
    const bool in = shieldAt(rank, x, y);
    if (!in) {
        // The crown over the gold and mithril shields: a band and three points with gems.
        if (rank >= 3 && y <= 3) {
            if (y == 3 && x >= 4 && x <= 11) return (x == 7 || x == 8) ? Gem : Crown;
            if (y >= 1 && (x == 4 || x == 11 || x == 7 || x == 8)) return Crown;
            if (y == 2 && (x == 5 || x == 10)) return Crown;
            if (y == 0 && (x == 4 || x == 11)) return Gem;
            return None;
        }
        // Mithril's wings, feathered, rising outward from the shield's shoulders.
        if (rank >= 4) {
            const int xl = x <= 2 ? x : x >= 13 ? 15 - x : -1;
            if (xl >= 0 && y >= 6 - (3 * (2 - xl)) / 2 && y <= 10 - (2 - xl))
                return ((y + xl) % 2 == 0) ? Feather : Wing;
        }
        return None;
    }
    // Depth from the rim: 0 on the edge, 1 just inside it.
    auto inside = [&](int a, int b) { return a >= 0 && b >= 0 && a <= 15 && b <= 15 && shieldAt(rank, a, b); };
    if (!inside(x - 1, y) || !inside(x + 1, y) || !inside(x, y - 1) || !inside(x, y + 1)) return Edge;
    const bool rim = !inside(x - 2, y) || !inside(x + 2, y) || !inside(x, y - 2) || !inside(x, y + 2);
    switch (rank) {
    case 0: // copper medallion: a ring, a short sword
        if ((x == 7 || x == 8) && y >= 3 && y <= 9) return Charge;
        if (y == 9 && x >= 5 && x <= 10) return Hilt;
        if ((x == 7 || x == 8) && (y == 10 || y == 11)) return Hilt;
        {
            const float d = std::sqrt((x - 7.5f) * (x - 7.5f) + (y - 7.5f) * (y - 7.5f));
            if (d > 4.6f && d <= 5.5f) return Rim;
        }
        return rim ? Rim : Body;
    case 1: // iron: rivets at the corners, a sword down the middle
        if ((x == 3 || x == 12) && (y == 3 || y == 7)) return Rivet;
        if ((x == 7 || x == 8) && y >= 3 && y <= 10) return Charge;
        if (y == 9 && x >= 5 && x <= 10) return Hilt;
        if ((x == 7 || x == 8) && (y == 11 || y == 12)) return Hilt;
        return rim ? Rim : Body;
    case 2: // silver: two swords crossed point down on a blue field, their hilts in the top corners
        if ((y == 2 && (x == 2 || x == 5 || x == 10 || x == 13)) || (y == 4 && (x == 2 || x == 13))) return Hilt;
        if (rim) return Rim;
        if (y >= 3 && y <= 10 && (x - y == 0 || x - y == 1 || x + y == 15 || x + y == 14)) return Charge;
        return Field;
    default: { // gold and mithril: a gem on the field
        if (rim) return Rim;
        const float d = std::fabs(x - 7.5f) + std::fabs(y - 9.5f);
        if (d <= 2.f) return Gem;
        if (rank >= 4 && d <= 3.f) return Charge;
        return Field;
    }
    }
}

struct Tones { skin::Color dark, base, light, shine, field, charge, hilt, gem, crown, wing, feather; };
inline Tones tones(int rank)
{
    using skin::rgba;
    switch (rank) {
    case 0: return {rgba(.30f, .14f, .06f), rgba(.74f, .42f, .20f), rgba(.95f, .64f, .38f), rgba(1.f, .86f, .64f),
                    rgba(.74f, .42f, .20f), rgba(.93f, .92f, .88f), rgba(.42f, .26f, .12f), rgba(1.f, 1.f, 1.f),
                    rgba(1.f, .8f, .3f), rgba(1.f, 1.f, 1.f), rgba(1.f, 1.f, 1.f)};
    case 1: return {rgba(.12f, .13f, .15f), rgba(.46f, .48f, .52f), rgba(.68f, .70f, .74f), rgba(.90f, .92f, .95f),
                    rgba(.46f, .48f, .52f), rgba(.88f, .90f, .94f), rgba(.36f, .24f, .14f), rgba(1.f, 1.f, 1.f),
                    rgba(1.f, .8f, .3f), rgba(1.f, 1.f, 1.f), rgba(1.f, 1.f, 1.f)};
    case 2: return {rgba(.20f, .22f, .30f), rgba(.76f, .79f, .86f), rgba(.94f, .96f, 1.f), rgba(1.f, 1.f, 1.f),
                    rgba(.18f, .31f, .66f), rgba(.98f, .98f, 1.f), rgba(.86f, .70f, .30f), rgba(1.f, 1.f, 1.f),
                    rgba(1.f, .8f, .3f), rgba(1.f, 1.f, 1.f), rgba(1.f, 1.f, 1.f)};
    case 3: return {rgba(.40f, .23f, .04f), rgba(.95f, .72f, .20f), rgba(1.f, .90f, .50f), rgba(1.f, .98f, .80f),
                    rgba(.62f, .12f, .12f), rgba(1.f, .95f, .70f), rgba(.55f, .36f, .08f), rgba(.22f, .86f, .46f),
                    rgba(1.f, .80f, .26f), rgba(1.f, 1.f, 1.f), rgba(1.f, 1.f, 1.f)};
    default: return {rgba(.14f, .28f, .46f), rgba(.60f, .84f, .96f), rgba(.86f, .97f, 1.f), rgba(1.f, 1.f, 1.f),
                     rgba(.32f, .20f, .64f), rgba(.80f, .92f, 1.f), rgba(.50f, .70f, .90f), rgba(.78f, .96f, 1.f),
                     rgba(.80f, .94f, 1.f), rgba(.94f, .97f, 1.f), rgba(.56f, .76f, .94f)};
    }
}

// Queues the emblem of rank (0 Copper .. 4 Mithril) as skin quads with its top-left at (x, y), size
// pixels square; the caller flushes (skin::flush(true) in window pixels, flush(false) in a widget).
inline void draw(float x, float y, float size, int rank, float alpha = 1.f)
{
    if (rank < 0 || size < 4.f) return;
    rank = rank > 4 ? 4 : rank;
    const Tones t = tones(rank);
    const float p = size / 16.f;
    const float now = skin::state().now;
    // The drop shadow, then the cells.
    for (int pass = 0; pass < 2; ++pass)
        for (int j = 0; j < 16; ++j)
            for (int i = 0; i < 16; ++i) {
                const int c = cell(rank, i, j);
                if (c == None) continue;
                const float cx = x + i * p, cy = y + j * p;
                if (pass == 0) {
                    skin::fill(cx + p * .7f, cy + p * .9f, p + .5f, p + .5f, skin::rgba(0, 0, 0, .42f * alpha));
                    continue;
                }
                // Light from the top left across the metal.
                const float lit = (std::max)(0.f, (std::min)(1.f, 1.f - float(i + j) / 22.f));
                skin::Color tone;
                switch (c) {
                case Edge: tone = t.dark; break;
                case Rim: tone = skin::mix(t.base, t.shine, lit * .8f); break;
                case Body: tone = skin::mix(skin::mix(t.base, t.dark, .18f), t.light, lit * .75f); break;
                case Field: tone = skin::mix(t.field, skin::lift(t.field, 1.35f), lit * .6f); break;
                case Charge: tone = skin::mix(t.charge, skin::rgba(1, 1, 1), lit * .4f); break;
                case Hilt: tone = t.hilt; break;
                case Gem: tone = skin::mix(t.gem, skin::rgba(1, 1, 1), (i + j) % 3 == 0 ? .45f : 0.f); break;
                case Crown: tone = skin::mix(t.crown, skin::rgba(1, .98f, .85f), lit * .5f); break;
                case Wing: tone = t.wing; break;
                case Feather: tone = t.feather; break;
                case Rivet: tone = t.shine; break;
                default: tone = t.base; break;
                }
                // Mithril: a band of light runs across the metal every few seconds.
                if (rank >= 4 && (c == Rim || c == Body || c == Wing || c == Crown)) {
                    const float band = std::fmod(now * 6.f, 40.f) - 12.f;
                    const float d = std::fabs(float(i + j) * .5f - band);
                    if (d < 2.f) tone = skin::mix(tone, skin::rgba(1, 1, 1), (2.f - d) * .3f);
                }
                tone.a *= alpha;
                skin::fill(cx, cy, p + .5f, p + .5f, tone);
            }
}

// The rank's name (TownGuild.h rankName), for labels beside an emblem.
inline const wchar_t *name(int rank)
{
    static const wchar_t *const names[] = {L"Copper", L"Iron", L"Silver", L"Gold", L"Mithril"};
    return names[rank < 0 ? 0 : rank > 4 ? 4 : rank];
}
}
}
