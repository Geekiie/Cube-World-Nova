#pragma once
// 2.2.17 (the player: "Currently all shops just have the bag sign icon on the map. Can you make unique shop
// icons for each kind of shop in a matching art style"): the map's shop signs by trade.
//
// Alpha signs a vendor on the map by its class (WorldMap::render): a bag for every item vendor, a sword
// for the weapon vendor, armour, the inn, the smithy, the identifier's lens. Nova's counters are all
// item vendors, so they all wore the bag. kind() reads what a person keeps from the tag Nova gives
// them (questZone[2]: a household counter's trade, a ward role, a port or pilgrim tag, a city
// quarter's fence, an underground quartermaster, the tackle keeper's rod) and picks:
// - Alpha's own sign where Alpha has one that fits: the bag (general store, merchant), the sword
//   (weaponsmith), the armour (armourer), the inn, the smithy, the loom (tailor), the saw (materials)
//   and the identifier's lens;
// - for every other trade a new sign built at first sight on Alpha's own bag sign (shop-sign.cub: the
//   bracket and the stained oval board), its bag replaced by a pixel emblem drawn the way Alpha drew
//   its emblems (flat colours, a one-voxel white rim, raised one voxel off both faces of the board):
//   a wheat sheaf (farm stall), a herb sprig (herbalist), a red flask (apothecary), a ring with its
//   stone (jeweller), a loaf (bakery), a horseshoe (stable), a fish (port and tackle keepers), a blue
//   glass bottle (the glass trader), a wagon wheel (the wagon host), a pickaxe (the quartermaster
//   under the town) and a key (the fence).
// The map draws them exactly as Alpha's signs (black silhouette first, then the sign); the built
// signs are scaled to the bag sign's size, so every sign is the same size on the map.
#include "cube/Creature.h"
#include "cube/CreatureIds.h"
#include "cube/HouseholdOrders.h"
#include "cube/SettlementTier.h"
#include "cube/Sprite.h"
#include "cube/SpriteIds.h"
#include "cube/SpriteManager.h"
#include "cube/TownDepths.h"
#include "cube/WollayAngling.h"
#include "cube/WollayPilgrims.h"
#include "cube/WollayResidents.h"
#include <cstring>
#include <memory>

namespace cube {
namespace shop_icons {

enum Emblem { NoEmblem = -1, Sheaf, Herb, Flask, Ring, Loaf, Horseshoe, Fish, Glass, Wheel, Pick, Key, EmblemCount };

// What a sign shows: one of Alpha's sign sprites, or one of the emblems on a built board.
struct Sign {
    int sprite = -1;
    int emblem = NoEmblem;
    bool any() const { return sprite >= 0 || emblem >= 0; }
};
inline Sign alpha(int sprite) { Sign s; s.sprite = sprite; return s; }
inline Sign built(int emblem) { Sign s; s.emblem = emblem; return s; }

// Alpha's own choice by class (the fallback for anyone Nova does not tag).
inline Sign byClass(int classType)
{
    switch (classType) {
    case ClassAnalyzer: return alpha(SpriteIdentifierSign);
    case ClassInnkeeper: return alpha(SpriteInnSign);
    case ClassItemVendor: return alpha(SpriteShopSign);
    case ClassArmorVendor: return alpha(SpriteArmorShopSign);
    case ClassWeaponVendor: return alpha(SpriteWeaponShopSign);
    case ClassSmith: return alpha(SpriteSmithySign);
    case ClassCarpenter: return alpha(SpriteCarpentersshopSign);
    case ClassTailor: return alpha(SpriteWeavingmillSign);
    default: return Sign();
    }
}

constexpr int CityQuarterTag = 0x43510000, CityQuarterFence = 11; // CityQuarters.inl Tag, Kind::Fence

inline Sign tradeSign(int trade)
{
namespace st = wollay::settlement;
        switch (trade) {
        case st::FarmStall: return built(Sheaf);
        case st::Grocer: return alpha(SpriteShopSign);
        case st::Herbalist: return built(Herb);
        case st::Apothecary: return built(Flask);
        case st::Weaponsmith: return alpha(SpriteWeaponShopSign);
        case st::Armourer: return alpha(SpriteArmorShopSign);
        case st::Tailor: return alpha(SpriteWeavingmillSign);
        case st::Materials: return alpha(SpriteCarpentersshopSign);
        case st::Jeweller: return built(Ring);
        case st::Innhouse: return alpha(SpriteInnSign);
        case st::Identifier: return alpha(SpriteIdentifierSign);
        case wollay::orders::OvenTrade: return built(Loaf);
        case wollay::orders::StableTrade: return built(Wheel); // patch 725: the wagon office
        default: break;
        }
        return {};
}
inline Sign kind(const Creature &c)
{
    const auto &e = c.m_entityData;
    const int tag = e.questZone[2];
    const int family = tag & 0xffff0000;
    if (family == wollay::orders::FamilyTag) {
            const auto sign=tradeSign(tag & 255);
        return sign.any()?sign:byClass(e.classType);
    }
    if (wollay::portResident(tag)) return built(Fish);
    if (wollay::pilgrim(tag)) {
        if ((tag & 255) == wollay::GlassTrader) return built(Glass);
        if ((tag & 255) == wollay::WagonHost) return built(Wheel);
        return byClass(e.classType);
    }
    if (family == CityQuarterTag && (tag & 255) == CityQuarterFence) return built(Key);
    if (town_depths::marked(tag) && town_depths::roleOf(tag) == town_depths::Quartermaster) return built(Pick);
    // The tackle keeper by the pond (WollayFishing.cpp) keeps a reed rod on its counter.
    if (e.classType == ClassItemVendor && !c.m_inventory.m_inventoryTabs.empty())
        for (const auto &stack : c.m_inventory.m_inventoryTabs[0])
            if (stack.item.category == ItemCategorySpecial && stack.item.id == angling::ReedRod) return built(Fish);
    switch (wollay::wardRole(c)) {
    case wollay::Smith: return alpha(SpriteSmithySign);
    case wollay::Merchant: return alpha(SpriteShopSign);
    case wollay::Baker: return built(Loaf);
    case wollay::Keeper: return alpha(SpriteInnSign);
    default: break;
    }
    return byClass(e.classType);
}

// ---- the emblems -------------------------------------------------------------------------------
// Rows from the top, at most 11 wide and 11 tall; '.' empty, letters are the emblem's colours. The
// white rim is added around the shape.
struct Art {
    const char *rows[11];
};
inline const Art &art(int emblem)
{
    static const Art sheaf = {{".y.y.y.", "yYyYyYy", ".yYyYy.", "..yYy..", "..yYy..", "..rrr..", "..yYy..",
                               ".yY.Yy.", "yY..Yy.", "y.....y", nullptr}};
    static const Art herb = {{"....l....", "...lLl...", "..lLl.l..", ".lLl.lLl.", "..l.lLl..", "l..lLl...",
                              "Ll.ls....", ".lLs.....", "..s......", ".s.......", nullptr}};
    static const Art flask = {{"...cc...", "...gg...", "...gg...", "..gggg..", ".grrrrg.", "grwrrrrg", "grrrrrrg",
                               "grrrrrrg", ".grrrrg.", "..gggg..", nullptr}};
    static const Art ring = {{"...bb...", "..bBBb..", "..bBBb..", "...bb...", "..yyyy..", ".y....y.", "y......y",
                              "y......y", ".y....y.", "..yyyy..", nullptr}};
    static const Art loaf = {{"..........", "...bbbb...", ".bbcbbcbb.", "bbcbbcbbcb", "bbbbbbbbbb", "dbbbbbbbbd",
                              ".dddddddd.", nullptr, nullptr, nullptr, nullptr}};
    static const Art horseshoe = {{"ss.....ss", "ss.....ss", "ss.....ss", "sS.....Ss", "sS.....Ss", ".sS...Ss.",
                                   "..sSSSs..", "...sss...", nullptr, nullptr, nullptr}};
    static const Art fish = {{"....fff....", "..fffffff.t", ".fefffffftt", "ffffffffftt", ".fFFFFFFftt",
                              "..fffffff.t", "....fff....", nullptr, nullptr, nullptr, nullptr}};
    static const Art glass = {{"...cc...", "...gg...", "...gg...", "..gggg..", ".gBBBBg.", "gBwBBBBg", "gBBBBBBg",
                               "gBBBBBBg", ".gBBBBg.", "..gggg..", nullptr}};
    static const Art wheel = {{"..hhhhh..", ".h..h..h.", "h.h.h.h.h", "h..hhh..h", "hhhhHhhhh", "h..hhh..h",
                               "h.h.h.h.h", ".h..h..h.", "..hhhhh..", nullptr, nullptr}};
    static const Art pick = {{"..sssss..", ".s..h..s.", "s...h...s", "....h....", "....h....", "....h....",
                              "....h....", "....h....", "....H....", nullptr, nullptr}};
    static const Art key = {{".yyy.......", "y...y......", "y...yyyyyyy", "y...y...y.y", ".yyy....y..", nullptr,
                             nullptr, nullptr, nullptr, nullptr, nullptr}};
    switch (emblem) {
    case Sheaf: return sheaf;
    case Herb: return herb;
    case Flask: return flask;
    case Ring: return ring;
    case Loaf: return loaf;
    case Horseshoe: return horseshoe;
    case Fish: return fish;
    case Glass: return glass;
    case Wheel: return wheel;
    case Pick: return pick;
    default: return key;
    }
}
inline bool colour(int emblem, char c, plasma::Vector<3, unsigned char> &out)
{
    auto rgb = [&](int r, int g, int b) { out = plasma::Vector<3, unsigned char>((unsigned char)r, (unsigned char)g, (unsigned char)b); return true; };
    switch (c) {
    case 'y': return rgb(244, 200, 72);
    case 'Y': return rgb(196, 142, 36);
    case 'r': return emblem == Sheaf ? rgb(178, 52, 40) : rgb(214, 40, 48);
    case 'l': return rgb(96, 186, 64);
    case 'L': return rgb(52, 124, 40);
    case 's': return emblem == Herb ? rgb(122, 90, 44) : rgb(168, 172, 182);
    case 'S': return rgb(110, 114, 124);
    case 'g': return rgb(194, 222, 236);
    case 'w': return rgb(255, 255, 255);
    case 'c': return rgb(150, 100, 52);
    case 'b': return emblem == Loaf ? rgb(212, 138, 58) : rgb(58, 136, 250);
    case 'B': return emblem == Glass ? rgb(40, 150, 200) : rgb(166, 212, 255);
    case 'd': return rgb(150, 86, 34);
    case 'f': return rgb(122, 170, 200);
    case 'F': return rgb(206, 228, 238);
    case 'e': return rgb(20, 24, 30);
    case 't': return rgb(88, 128, 168);
    case 'h': return rgb(150, 100, 50);
    case 'H': return rgb(92, 60, 30);
    default: return false;
    }
}

// Builds the emblem's sign on a copy of Alpha's bag sign (30 x 5 x 25: the bracket and the board in
// the three middle layers, the emblem raised on the front layer y 0 and the back layer y 4).
inline std::unique_ptr<Sprite> build(IDirect3DDevice9 *device, Sprite *bag, int emblem)
{
    if (!bag || bag->sizeX() < 20 || bag->sizeY() < 5 || bag->sizeZ() < 18) return nullptr;
    using Color = plasma::Vector<3, unsigned char>;
    const Color empty(0, 0, 0), rim(255, 255, 255);
    const int X = bag->sizeX(), Y = bag->sizeY(), Z = bag->sizeZ();
    auto sign = std::make_unique<Sprite>(device, false);
    sign->resize(X, Y, Z);
    // The board: the back board layer (no bag on it) stands for both board faces; the middle layer
    // keeps the bracket, coloured like the faces where the board is.
    const int front = 1, middle = 2, back = Y - 2;
    for (int x = 0; x < X; ++x)
        for (int z = 0; z < Z; ++z) {
            const Color board = bag->voxel(x, back, z);
            sign->voxel(x, front, z) = board;
            sign->voxel(x, back, z) = board;
            const Color core = bag->voxel(x, middle, z);
            sign->voxel(x, middle, z) = (core != empty && board != empty) ? board : core;
        }
    // The board's middle: where the bag's own emblem sat (its rim and colours on the front layer).
    int lowX = X, highX = -1, lowZ = Z, highZ = -1;
    for (int x = 0; x < X; ++x)
        for (int z = 0; z < Z; ++z)
            if (bag->voxel(x, 0, z) != empty) {
                lowX = (std::min)(lowX, x); highX = (std::max)(highX, x);
                lowZ = (std::min)(lowZ, z); highZ = (std::max)(highZ, z);
            }
    const float cx = highX >= 0 ? (lowX + highX) * .5f : X * .45f, cz = highZ >= 0 ? (lowZ + highZ) * .5f : Z * .33f;
    const Art &a = art(emblem);
    int rows = 0, cols = 0;
    while (rows < 11 && a.rows[rows]) { cols = (std::max)(cols, int(std::strlen(a.rows[rows]))); ++rows; }
    const int left = int(std::floor(cx - cols * .5f + .5f)), top = int(std::floor(cz + rows * .5f));
    auto at = [&](int i, int j, Color &c) {
        if (j < 0 || j >= rows || i < 0 || i >= int(std::strlen(a.rows[j]))) return false;
        return colour(emblem, a.rows[j][i], c);
    };
    for (int j = -1; j <= rows; ++j)
        for (int i = -1; i <= cols; ++i) {
            Color c;
            bool solid = at(i, j, c), edge = false;
            if (!solid)
                for (int dj = -1; dj <= 1 && !edge; ++dj)
                    for (int di = -1; di <= 1 && !edge; ++di) {
                        Color n;
                        edge = (di || dj) && at(i + di, j + dj, n);
                    }
            if (!solid && !edge) continue;
            const int x = left + i, z = top - j;
            if (x < 0 || x >= X || z < 0 || z >= Z) continue;
            sign->voxel(x, 0, z) = solid ? c : rim;
            sign->voxel(X - 1 - x, Y - 1, z) = solid ? c : rim; // the back reads the same way round
        }
    sign->updateMesh();
    return sign;
}

// The sprite to draw for a sign, building an emblem's board on first use (game thread, while the map
// draws). nullptr when there is nothing to draw.
inline Sprite *sprite(SpriteManager &sprites, IDirect3DDevice9 *device, const Sign &s)
{
    if (s.sprite >= 0) return sprites.sprite(s.sprite);
    if (s.emblem < 0 || s.emblem >= EmblemCount) return nullptr;
    // Kept for the whole run (never destroyed after the device at exit).
    static Sprite *boards[EmblemCount] = {};
    static bool tried[EmblemCount] = {};
    if (!tried[s.emblem]) {
        tried[s.emblem] = true;
        boards[s.emblem] = build(device, sprites.sprite(SpriteShopSign), s.emblem).release();
    }
    return boards[s.emblem] ? boards[s.emblem] : sprites.sprite(SpriteShopSign);
}
}
}
