#pragma once
// 2.2.11 (notes2211/starter-gear.md): what a new traveler sets out with.
//
// The player: "Make it so you don't spawn with an iron lamp, or really any good gear AT ALL. Make new
// basic weapons and gear for every class." Alpha's kit was an iron sword pair and an iron shield,
// iron daggers, fist weapons and a longsword, a gold bracelet pair, a crossbow, a gold and a
// silver ring and an iron lamp. A new character now carries only humble, home-made things: each
// is a level 1 white piece on an existing Alpha category, marked by Mark+index in Item::modifier
// (as Mycology.h does), with its own name, description and model. Nothing is renumbered and no
// save layout or packet changes; an existing character keeps whatever it already has.
#include "cube/CreatureIds.h"
#include "cube/Item.h"
#include "cube/ItemIds.h"
#include "Nova.h"

namespace cube {
namespace starter {
// 'ST'. No other item mark uses this value.
constexpr unsigned Mark = 0x53540000u;
// 2.2.17 (the player: "in character creation, give me starting weapon options"): the other weapons each
// class can wield, as humble as the first ones, appended after TallowStub so earlier marks keep
// their meaning.
enum Piece { KnottedClub, PlankShield, AshCudgel, GnarledBranch, SaplingBow, BoneKnife, TallowStub,
             RibBlade, AntlerHatchet, RibGreatblade, ShoulderGreataxe, PegCrossbow, ThrowingStick, WillowWand,
             TinBangle, RustedLongsword, KnuckleWraps, PieceCount };

inline Item piece(int n)
{
    Item i;
    if (n < 0 || n >= PieceCount) return i;
    i.category = ItemCategoryWeapon;
    i.material = ItemMaterialWood;
    i.level = 1;
    i.rarity = ItemRarityWhite;
    i.modifier = Mark + unsigned(n);
    switch (n) {
    case KnottedClub: i.id = WeaponGreatmace; break;
    case PlankShield: i.id = WeaponShield; break;
    case AshCudgel: i.id = WeaponMace; break;
    case GnarledBranch: i.id = WeaponStaff; break;
    case SaplingBow: i.id = WeaponBow; break;
    case BoneKnife: i.id = WeaponDagger; i.material = ItemMaterialBone; break;
    case TallowStub: i.category = ItemCategoryLamp; i.id = LampLamp; break;
    case RibBlade: i.id = WeaponSword; i.material = ItemMaterialBone; break;
    case AntlerHatchet: i.id = WeaponAxe; i.material = ItemMaterialBone; break;
    case RibGreatblade: i.id = WeaponGreatsword; i.material = ItemMaterialBone; break;
    case ShoulderGreataxe: i.id = WeaponGreataxe; i.material = ItemMaterialBone; break;
    case PegCrossbow: i.id = WeaponCrossbow; break;
    case ThrowingStick: i.id = WeaponBoomerang; break;
    case WillowWand: i.id = WeaponWand; break;
    case TinBangle: i.id = WeaponBracelet; i.material = ItemMaterialSilver; break;
    // Alpha has these only in iron.
    case RustedLongsword: i.id = WeaponLongsword; i.material = ItemMaterialIron; break;
    case KnuckleWraps: i.id = WeaponFist; i.material = ItemMaterialIron; break;
    }
    return i;
}
inline int index(const Item &i)
{
    if (i.modifier < Mark || i.modifier >= Mark + unsigned(PieceCount)) return -1;
    const int n = int(i.modifier - Mark);
    const Item p = piece(n);
    return i.category == p.category && i.id == p.id && i.material == p.material ? n : -1;
}
inline bool stub(const Item &i) { return index(i) == TallowStub; }

inline const wchar_t *name(const Item &i)
{
    static constexpr const wchar_t *names[PieceCount] = {
        L"Knotted Club", L"Plank Shield", L"Ash Cudgel", L"Gnarled Branch", L"Sapling Bow",
        L"Whittled Bone Knife", L"Pitch Candle", L"Rib Blade", L"Antler Hatchet", L"Rib Greatblade",
        L"Shoulder-Blade Greataxe", L"Peg Crossbow", L"Bent Boomerang", L"Willow Twig Wand", L"Tin Bangle",
        L"Rusted Longsword", L"Riveted Knuckle Wraps"};
    const int n = index(i);
    return n >= 0 ? names[n] : nullptr;
}
// The tooltip's line of plain description: what the thing is, never what to do with it.
inline const wchar_t *lore(const Item &i)
{
    static constexpr const wchar_t *lines[PieceCount] = {
        L"A length of oak root, heavier at one end. Its knots are worn smooth where a hand has gripped it.",
        L"Three weathered planks pegged to two crossbars and bound with twine. It has already turned a few blows.",
        L"A short stick of seasoned ash, thick at the head, with a strip of hide wound round the grip.",
        L"A crooked branch broken from an old tree. A few dry leaves still cling to its fork.",
        L"A green sapling bent into a bow and strung with plaited gut. It creaks a little at full draw.",
        L"A splinter of bone scraped to an edge and lashed to a short grip of cord.",
        L"A stub of pine pitch round a twist of plant fibre, set in a hollowed chip of wood. Its flame is small and smoky.",
        L"A long rib ground flat along one side and bound to a hilt of cord. It bites, but not deep.",
        L"A forked antler sharpened at its broad end and lashed to a short haft of ash.",
        L"Two great ribs bound back to back into one long, heavy blade with a grip of plaited hide.",
        L"A broad shoulder blade set on a long pole and wedged tight. Clumsy, but it lands hard.",
        L"A stock of pegged pine with a bow of bent ash. The trigger is a whittled peg.",
        L"A crooked stick shaved thin and smooth. Thrown flat, it curves back toward the hand.",
        L"A peeled willow twig, pale and smooth, a pebble bound into the fork at its tip.",
        L"A ring of soft tin hammered round a stick. It dents when pressed.",
        L"A long single-edged blade, pitted with rust. Its cord grip has been rewound many times.",
        L"Strips of hide wound round the hand, with iron rivets set over the knuckles."};
    const int n = index(i);
    return n >= 0 ? lines[n] : nullptr;
}
// Model slot (inventory icon, ground drop and the piece in hand or at the belt), or -1 for
// Alpha's own model of the category when the file is missing.
inline int model(const Item &i)
{
    static constexpr const char *files[PieceCount] = {
        "starter-knotted-club.cub", "starter-plank-shield.cub", "starter-ash-cudgel.cub",
        "starter-gnarled-branch.cub", "starter-sapling-bow.cub", "starter-bone-knife.cub",
        "starter-tallow-stub.cub", "starter-rib-blade.cub", "starter-antler-hatchet.cub",
        "starter-rib-greatblade.cub", "starter-shoulder-greataxe.cub", "starter-peg-crossbow.cub",
        "starter-throwing-stick.cub", "starter-willow-wand.cub", "starter-tin-bangle.cub",
        "starter-rusted-longsword.cub", "starter-knuckle-wraps.cub"};
    const int n = index(i);
    if (n < 0) return -1;
    // -2: not looked up yet. 2.2.18 (the player: "You also obviously didn't make any other shitty basic
    // weapons to start out with like you did for the default one"): every piece has its own crude
    // model (notes2218/tools/starter_models.py, model-slots.tsv 7909-7918). 2.2.19 (the player: "The original
    // staff you had for the mage was perfect"): the gnarled branch is the 2.2.11 thin brown branch again
    // (notes2211/starter_models.py, byte-exact). A missing file still falls back to Alpha's model.
    static int cache[PieceCount] = {};
    static bool filled = false;
    if (!filled) { for (int &c : cache) c = -2; filled = true; }
    if (cache[n] == -2) cache[n] = nova::modelSlot("zz-nova-fieldcraft", files[n], -1);
    return cache[n];
}
// The pitch candle's light against Alpha's white lamp (radius 10, colour 0.6/0.5/0.4 x 0.75):
// a smaller, dimmer, warmer glow that still shows the floor of a cave a few steps around.
constexpr float StubRadius = 6.5f;
inline constexpr float stubColor[3] = {0.40f, 0.29f, 0.17f};

// 2.2.15 (the player: "I shouldn't spawn with any light, I should have to get it at a shop or craft
// one somehow."): nobody starts with a light. The pitch candle (piece TallowStub, the identity
// given to 2.2.11-2.2.14 characters, so theirs keep working) is a campfire recipe of one log
// (pitch) and one plant fibre (wick), both from Alpha's bushes. It is learnt the first time a
// plain log is in the bag (RecipeLore.h learnHeld); World::findFormula takes the recipe below.
constexpr int CandleLogs = 1, CandleFibres = 1;
inline bool candleKey(const Item &i)
{
    return i.category == ItemCategoryMaterial && i.id == MaterialItemLog && !i.modifier && !i.flags;
}
inline Item candle() { return piece(TallowStub); }

// 2.2.17: the starting weapons a class may choose at character creation (CharacterStyleWidget's
// Weapon row), each a right hand and a left hand piece (-1 empty). Every weapon type the class
// wields in Alpha is offered once, all level 1 and white.
// 2.2.18 (the player: "a lot of the text is too long for the small textbox ... You don't need to give the
// exact names, you could just do greatsword for club, sword and shield for the sword and shield,
// and dual weilding for the 2 swords no shield. You shouldnt call it a throwing stick its obviously a
// boomerang."): the rows name the way of fighting, not the piece (the piece keeps its own name in the
// tooltip). The warrior also gets two swords without a shield. Every label fits the row's box at the
// creation panel's 12 pixels (CharacterStyleWidget, at most 168 of its 185 pixels).
struct Loadout {
    const wchar_t *label;
    int right, left;
};
inline int loadouts(int classType, const Loadout *&list)
{
    // 2.2.19 (the player: "The club is already classified as a greatsword and is used like one. I just wanted
    // you to use that for the greatsword slot ... a sword and shield one, and a dual wielding one. Not all
    // of these other options. keep it simple."): the warrior has three rows only. "Greatsword" is the
    // 2.2.11 knotted club (its own model, wielded two-handed). RibGreatblade, ShoulderGreataxe and
    // AntlerHatchet stay defined (marks unchanged, models kept) so characters made in 2.2.18 keep them,
    // but no row offers them.
    static const Loadout warrior[] = {{L"Greatsword", KnottedClub, -1},
                                      {L"Sword and shield", RibBlade, PlankShield},
                                      {L"Dual wielding", RibBlade, RibBlade}};
    static const Loadout ranger[] = {{L"Bow", SaplingBow, -1}, {L"Crossbow", PegCrossbow, -1},
                                     {L"Boomerang", ThrowingStick, -1}};
    static const Loadout mage[] = {{L"Staff", GnarledBranch, -1}, {L"Wand", WillowWand, -1},
                                   {L"Bangles", TinBangle, TinBangle}};
    static const Loadout rogue[] = {{L"Daggers", BoneKnife, BoneKnife}, {L"Longsword", RustedLongsword, -1},
                                    {L"Fist wraps", KnuckleWraps, KnuckleWraps}};
    static const Loadout runekeeper[] = {{L"Cudgel", AshCudgel, -1}};
    switch (classType) {
    case ClassWarrior: list = warrior; return int(sizeof(warrior) / sizeof(warrior[0]));
    case ClassRanger: list = ranger; return int(sizeof(ranger) / sizeof(ranger[0]));
    case ClassMage: list = mage; return int(sizeof(mage) / sizeof(mage[0]));
    case ClassRogue: list = rogue; return int(sizeof(rogue) / sizeof(rogue[0]));
    default: list = runekeeper; return 1;
    }
}
// The creation screen's choice for the class being made (wrapped into the class's list by
// loadout()); GameController::equipNewCharacter dresses the new character from it.
inline int &choice()
{
    static int chosen = 0;
    return chosen;
}
inline const Loadout &loadout(int classType)
{
    const Loadout *list = nullptr;
    const int count = loadouts(classType, list);
    int &n = choice();
    n = ((n % count) + count) % count;
    return list[n];
}
}
}
