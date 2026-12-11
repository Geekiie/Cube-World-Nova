#pragma once
// 2.2.222 (the player: "for NPC's that're actually important to the building or whatever like the inn keeper
// or the guild receptionist, you should give them a special icon above their head instead of just this
// exclamation mark cuz then they just look like regular npc's").
//
// The people who keep a place get a small sign over the head while they are at their post and awake:
// - the innkeeper a bed (the ward keeper from 5:00 to 23:00, a street inn's keeper at its counter);
// - the guild hall's front-desk clerk a quill and ink pot, the four job-desk keepers a scroll;
// - the class masters on the hall's loft two crossed blades;
// - a smith at the forge an anvil (the ward smith, weaponsmiths and armourers at their counters);
// - each counter its trade, drawn like the map's shop signs (NovaShopIcons.h): Alpha's own bag
//   (general store, merchant, tailor, materials), a sheaf, herb, flask, ring, loaf, horseshoe (the
//   stable's ostler), wheel (the wagon host), fish, glass, pick or key; Alpha's lens for the identifier;
// - at a port: the broth cook a pot, the counting house a coin stack, the charter clerk a scroll.
// "Available" is what the person's routine already publishes: a counter keeper's trade class while
// the window is open (HouseholdWalk, the port counters, the ward smith at the forge), the ward
// merchant's and baker's AtWork, the keeper's desk hours; nobody asleep (AbilitySleep).
// The gold "!" stays for news: drawn small beside the role sign when this person has a lead for the
// traveler (TownRumors.h marker 1); the grey "?" is not drawn over someone who has a role sign.
//
// The new signs are built at first sight from pixel rows in the map signs' manner (flat colours, a
// one-voxel white rim), three voxels deep, with a dark outline in the middle layer so they read
// against sky and plaster alike (GameControllerRender, creature pass).
#include "cube/NovaShopIcons.h"
#include "cube/GuildContracts.h"
#include "cube/World.h"

namespace cube {
namespace role_icons {

// Shop emblems keep their NovaShopIcons numbers; the role signs follow them.
enum Art { Bed = shop_icons::EmblemCount, Quill, Scroll, Anvil, Pot, Coins, Blades, ArtEnd };

struct Icon {
    int sprite = -1;  // one of Alpha's overhead sprites (the bag, the lens)
    int art = -1;     // a built sign (a shop emblem or one of Art)
    bool any() const { return sprite >= 0 || art >= 0; }
};
inline Icon alpha(int sprite) { Icon i; i.sprite = sprite; return i; }
inline Icon built(int art) { Icon i; i.art = art; return i; }

// A map sign turned into an overhead sign: Alpha's shop sign becomes Alpha's overhead bag, the
// identifier's sign its lens, the inn's a bed, the smithy's an anvil; a built emblem stays.
inline Icon fromSign(const shop_icons::Sign &s)
{
    if (s.emblem >= 0) return built(s.emblem);
    switch (s.sprite) {
    case SpriteIdentifierSign: return alpha(SpriteIconAnalyze);
    case SpriteInnSign: return built(Bed);
    case SpriteSmithySign: case SpriteWeaponShopSign: case SpriteArmorShopSign: return built(Anvil);
    case -1: return Icon();
    default: return alpha(SpriteIconVendor);
    }
}

// The sign over this person now (none when they keep no place, or are away from it or asleep).
inline Icon of(const World &w, const Creature &c)
{
    const auto &e = c.m_entityData;
    if (e.hostilityType != HostilityFriendlyNpc || e.hp <= 0 || e.currentAbility == AbilitySleep) return Icon();
    const int tag = e.questZone[2], family = tag & 0xffff0000;
    const int hour = int(w.m_time / World::MillisecondsPerHour);
    const bool open = e.classType != ClassNone;
    if (e.appearance.appearanceFlags & (1 << AppearanceFlagClassMaster)) return built(Blades);
    // The ward's named residents (WollayResidents.cpp): only the keepers of a place.
    const int ward = wollay::wardRole(c);
    if (ward >= 0) {
        const int acts = wollay::wardActions(c);
        switch (ward) {
        case wollay::Keeper: return hour >= 5 && hour < 23 ? built(Bed) : Icon();   // desk hours (InnRooms.h)
        case wollay::Smith: return e.classType == ClassWeaponVendor ? built(Anvil) : Icon();
        case wollay::Merchant: return (acts & wollay::AtWork) ? alpha(SpriteIconVendor) : Icon();
        case wollay::Baker: return (acts & wollay::AtWork) ? role_icons::built(shop_icons::Loaf) : Icon();
        default: return Icon();
        }
    }
    // The adventurers' guild hall (TownGuildHall.cpp: Actor | role, pose bits above).
    if (guild::actor(tag)) {
        const int role = tag & 255;
        if (role == guild::Clerk) return built(Quill);
        if (role >= guild::Warden && role <= guild::Cartographer) return built(Scroll);
        return Icon();
    }
    // A household counter, the bakery or the stable: its trade while the window is open.
    if (family == wollay::orders::FamilyTag) {
        if (!open) return Icon();
        return fromSign(shop_icons::kind(c));
    }
    // A port's counters (WollayPilgrims.cpp, jobs 0..5 keep counter hours).
    if (wollay::portResident(tag)) {
        if (!open) return Icon();
        switch (tag & 255) {
        case 1: return built(Pot);
        case 3: return built(Anvil);
        case 4: return built(Coins);
        case 5: return built(Scroll);
        default: return role_icons::built(shop_icons::Fish);
        }
    }
    if (wollay::pilgrim(tag)) {
        const int role = tag & 255;
        if (role == wollay::GlassTrader) return role_icons::built(shop_icons::Glass);
        if (role == wollay::WagonHost) return role_icons::built(shop_icons::Wheel);
        return Icon();
    }
    // Anyone else who opens a trade window (the city fence, the quartermaster under the town, the
    // tackle keeper, an Alpha vendor), the identifier and an Alpha innkeeper or smith.
    switch (e.classType) {
    case ClassItemVendor: case ClassWeaponVendor: case ClassArmorVendor: return fromSign(shop_icons::kind(c));
    case ClassAnalyzer: return alpha(SpriteIconAnalyze);
    case ClassInnkeeper: return built(Bed);
    case ClassSmith: return built(Anvil);
    default: return Icon();
    }
}

// ---- the new signs ---------------------------------------------------------------------------
inline const shop_icons::Art &art(int which)
{
    using A = shop_icons::Art;
    // Side views, rows from the top. Letters are colours (colour below); '.' is empty.
    static const A bed = {{"h..........", "hpp........", "hppbbbbbbbb", "hbbbbbbbbbb", "hBBBBBBBBBh", "hhhhhhhhhhh",
                           "h.........h", nullptr, nullptr, nullptr, nullptr}};
    static const A quill = {{".........fF", "........fFf", ".......fFf.", "......fFf..", ".....fFf...", "....fFf....",
                             "...sf......", "..s........", ".kkk.......", "kKKKk......", "kkkkk......"}};
    static const A scroll = {{".cpppppppc.", "cCpppppppCc", "cCpnnnnnpCc", "cCpppppppCc", "cCpnnnnppCc",
                              "cCpppppppCc", ".cpppppppc.", nullptr, nullptr, nullptr, nullptr}};
    static const A anvil = {{"AAAAAAAAA..", "aaaaaaaaaAA", ".aaaaaaa...", "...aaa.....", "...aaa.....",
                             ".aaaaaaa...", "aaaaaaaaa..", nullptr, nullptr, nullptr, nullptr}};
    static const A pot = {{"..v...v..", "...v...v.", "..v...v..", "kkkkkkkkk", "kKSSSSSKk", ".kkkkkkk.", ".kkkkkkk.",
                           "..kkkkk..", ".k.....k.", nullptr, nullptr}};
    static const A coins = {{"...yyyyy...", "..yYYYYYy..", "...yyyyy...", ".yyyyy.....", "yYYYYYy....",
                             ".yyyyyyyyy.", "...yYYYYYy.", ".yyyyyyyy..", "yYYYYYy....", ".yyyyy.....", nullptr}};
    static const A blades = {{"s.........s", ".s.......s.", "..s.....s..", "...s...s...", "....s.s....", ".....s.....",
                              "....h.h....", "...HhHhH...", "..h.....h..", ".h.......h.", "o.........o"}};
    switch (which) {
    case Bed: return bed;
    case Quill: return quill;
    case Scroll: return scroll;
    case Anvil: return anvil;
    case Pot: return pot;
    case Coins: return coins;
    case Blades: return blades;
    default: return shop_icons::art(which);
    }
}
inline bool colour(int which, char c, plasma::Vector<3, unsigned char> &out)
{
    if (which < shop_icons::EmblemCount) return shop_icons::colour(which, c, out);
    auto rgb = [&](int r, int g, int b) { out = plasma::Vector<3, unsigned char>((unsigned char)r, (unsigned char)g, (unsigned char)b); return true; };
    switch (c) {
    case 'h': return which == Blades ? rgb(150, 100, 50) : rgb(132, 84, 46);   // oak, a hilt's grip
    case 'H': return rgb(214, 170, 70);                                          // brass guard
    case 'o': return rgb(214, 170, 70);                                          // pommel
    case 'p': return which == Bed ? rgb(236, 230, 214) : rgb(232, 212, 160);    // pillow, parchment
    case 'b': return rgb(206, 54, 52);                                           // blanket
    case 'B': return rgb(150, 34, 40);
    case 'f': return rgb(244, 244, 236);                                         // feather
    case 'F': return rgb(196, 198, 206);
    case 's': return which == Blades ? rgb(196, 202, 214) : rgb(90, 70, 50);     // blade, quill shaft
    case 'k': return rgb(62, 60, 66);                                            // iron, ink pot
    case 'K': return which == Pot ? rgb(96, 92, 96) : rgb(40, 52, 120);
    case 'S': return rgb(214, 130, 52);                                          // stew
    case 'v': return rgb(214, 220, 226);                                         // steam
    case 'c': return rgb(176, 136, 84);                                          // scroll's rolls
    case 'C': return rgb(140, 100, 60);
    case 'n': return rgb(70, 64, 80);                                            // writing
    case 'a': return rgb(112, 118, 130);                                         // anvil iron
    case 'A': return rgb(176, 182, 194);
    case 'y': return rgb(244, 200, 72);                                          // gold
    case 'Y': return rgb(196, 142, 36);
    default: return false;
    }
}

// A free-standing sign: the art and its white rim on all three layers, a dark outline round the rim in
// the middle layer. Width along x, depth y (3), height z.
inline std::unique_ptr<Sprite> build(IDirect3DDevice9 *device, int which)
{
    using Color = plasma::Vector<3, unsigned char>;
    const shop_icons::Art &a = art(which);
    int rows = 0, cols = 0;
    while (rows < 11 && a.rows[rows]) { cols = (std::max)(cols, int(std::strlen(a.rows[rows]))); ++rows; }
    if (!rows || !cols) return nullptr;
    const int X = cols + 4, Y = 3, Z = rows + 4;
    auto sign = std::make_unique<Sprite>(device, false);
    sign->resize(X, Y, Z);
    auto at = [&](int i, int j, Color &c) {
        if (j < 0 || j >= rows || i < 0 || i >= int(std::strlen(a.rows[j]))) return false;
        return colour(which, a.rows[j][i], c);
    };
    auto borders = [&](int i, int j, int reach) {
        for (int dj = -reach; dj <= reach; ++dj)
            for (int di = -reach; di <= reach; ++di) {
                Color n;
                if ((di || dj) && at(i + di, j + dj, n)) return true;
            }
        return false;
    };
    const Color rim(255, 255, 255), outline(28, 24, 22);
    for (int j = -2; j <= rows + 1; ++j)
        for (int i = -2; i <= cols + 1; ++i) {
            Color c;
            const int x = i + 2, z = rows + 1 - j;
            if (at(i, j, c)) {
                for (int y = 0; y < Y; ++y) sign->voxel(x, y, z) = c;
            } else if (borders(i, j, 1)) {
                for (int y = 0; y < Y; ++y) sign->voxel(x, y, z) = rim;
            } else if (borders(i, j, 2)) {
                sign->voxel(x, 1, z) = outline;
            }
        }
    sign->updateMesh();
    return sign;
}

// The sprite to draw (game thread). Built signs are kept for the whole run.
inline Sprite *sprite(SpriteManager &sprites, IDirect3DDevice9 *device, const Icon &icon)
{
    if (icon.sprite >= 0) return sprites.sprite(icon.sprite);
    if (icon.art < 0 || icon.art >= ArtEnd) return nullptr;
    static Sprite *signs[ArtEnd] = {};
    static bool tried[ArtEnd] = {};
    if (!tried[icon.art]) {
        tried[icon.art] = true;
        signs[icon.art] = build(device, icon.art).release();
    }
    return signs[icon.art];
}
// Drawn about 0.7 blocks wide whatever the sprite's own size.
constexpr float Width = .7f;
}
}
