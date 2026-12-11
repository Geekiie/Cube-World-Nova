#pragma once
// 2.2.223 the cooking pot (the player: "it shouldn't have this menu to give you options, it should just open up the
// cooking pot screen. The cooking pot should be a thing like zelda botw where you can combine any items into it
// and make special food items with different bonuses or benefits (or downsides depending on what you use)").
//
// Pure rules, header-only, no World or engine: what each bag item is as an ingredient (profile), what up to
// five of them become (resolve), and how the result is written into an ordinary Item (pack/unpack) so it
// saves, trades, stacks and travels over the network in fields every item already has:
//   category 1 (consumable), id DishId (60), level = the cook's level, rarity = white (green when cooked
//   to perfection), modifier = the dish (form, noun, seasoning, heal tier, perfect bit, check byte),
//   formulaCategory = its effects (two effects with potency, one downside with severity, duration step).
// Nothing else in the item is used, so two dishes that read the same stack. The check byte keeps a stray
// modifier from ever reading as a dish. The same 24 effect bits are the host's meal buff (MealBuff, a
// float holds them exactly), so every peer decodes the same meal from the same number.
//
// The integration (the pot screen, the classic recipes, eating, the buff, the effects) is in
// CookingPotView.inl, CookingMeal.inl and the hooks named there. tests/cooking_pot_harness.cpp exercises
// this header offline.
#include "cube/Item.h"
#include "cube/ItemIds.h"
#include <algorithm>
#include <string>
#include <vector>

namespace cube { namespace cooking {

constexpr unsigned char DishId = 60;        // consumable id of every pot dish (free in Alpha and Nova)
constexpr unsigned char GameMaterial = 230; // raw game from hunted animals: modifier 0 meat, 1 bird, 2 crab
constexpr unsigned char MealBuff = 218;     // host status: strength = the dish's 24 effect bits
constexpr int Slots = 5;

// ---- ingredient tags ------------------------------------------------------------------------------
enum Tag : unsigned {
    Meat = 1u << 0, Fish = 1u << 1, Vegetable = 1u << 2, Fruit = 1u << 3, Grain = 1u << 4, Mushroom = 1u << 5,
    Herb = 1u << 6, Spice = 1u << 7, Sweet = 1u << 8, Monster = 1u << 9, Insect = 1u << 10, Mineral = 1u << 11,
    Water = 1u << 12, Prepared = 1u << 13, Potion = 1u << 14, Inedible = 1u << 15, Odd = 1u << 16,
    Explosive = 1u << 17, Glowing = 1u << 18, Salt = 1u << 19, Honey = 1u << 20
};
constexpr unsigned FoodTags = Meat | Fish | Vegetable | Fruit | Grain | Mushroom | Sweet;

// ---- effects ---------------------------------------------------------------------------------------
enum Effect : unsigned char {
    NoEffect, Mighty, Tough, Hasty, Energizing, Spicy, Chilly, Sneaky, Mystic, Breezy, Tidal, Wise, Lucky,
    Mending, Nimble, Soothing, Hearty, EffectCount
};
enum Downside : unsigned char { NoDownside, Sluggish, Queasy, Sickly, Leaden, Brittle, DownsideCount };

// ---- dish forms ------------------------------------------------------------------------------------
enum Form : unsigned char {
    Dubious, RockHard, WarmWater, Elixir, Tea, SpicePaste, Skewer, Roast, Stew, Chowder, Grilled, Platter,
    Curry, Saute, Soup, Hash, Roasted, Salad, Compote, Simmered, Medley, Juice, Porridge, Pie, Cake,
    Flatbread, Candy, Feast, SurfAndTurf, FormCount
};

// ---- nouns -----------------------------------------------------------------------------------------
enum Noun : unsigned char {
    NoNoun, NMeat, NBird, NCrab, NWolf, NStormFish, NKoi, NAbyssFish, NSkyFish, NLeviathan, NPerch, NChar, NRoe,
    NFish, NPumpkin, NRadish, NOnion, NCabbage, NCarrot, NCress, NSorrel, NAgave, NVegetable, NPineapple,
    NPricklyPear, NSnowberry, NMelon, NBerry, NFruit, NCorn, NBread, NGrain, NMushroom, NGlowcap, NChanterelle,
    NWoodcap, NMorel, NPolypore, NGlowgill, NCap, NHoney, NGrub, NSugar, NGinseng, NHeartflower, NHerb,
    NBlossom, NCookie, NJerky, NSpice, NMint, NEmberroot, NNectar, NMango, NApple, NCake, NNounCount
};
inline const wchar_t *nounWord(int n) {
    static const wchar_t *words[NNounCount] = {L"", L"Meat", L"Bird", L"Crab", L"Wolf", L"Storm Fish", L"Koi",
        L"Abyss Fish", L"Sky Fish", L"Leviathan", L"Perch", L"Char", L"Roe", L"Fish", L"Pumpkin", L"Radish",
        L"Onion", L"Cabbage", L"Carrot", L"Cress", L"Sorrel", L"Agave", L"Vegetable", L"Pineapple",
        L"Prickly Pear", L"Snowberry", L"Melon", L"Berry", L"Fruit", L"Corn", L"Bread", L"Grain", L"Mushroom",
        L"Glowcap", L"Chanterelle", L"Woodcap", L"Morel", L"Polypore", L"Glowgill", L"Cap", L"Honey", L"Grub",
        L"Sugar", L"Ginseng", L"Heartflower", L"Herb", L"Blossom", L"Cookie", L"Jerky", L"Spice", L"Mint",
        L"Emberroot", L"Nectar", L"Mango", L"Apple", L"Cake"};
    return n > 0 && n < NNounCount ? words[n] : L"";
}

// What one unit of a bag item brings to the pot.
struct Profile {
    unsigned tags = 0;
    int heal = 0;                 // base nourishment it adds (before the dish's own shaping)
    unsigned char effect = 0;     // Effect it carries
    unsigned char power = 0;      // 1 common, 2 uncommon, 3 rare
    unsigned char noun = 0;       // Noun it lends a dish
    unsigned char downside = 0;   // Downside it carries on its own
    unsigned char sickness = 0;   // severity of that downside
    bool ok = false;              // true: the pot accepts it
};

// The Nova item families this header recognises by their raw marks (the integration static_asserts that
// these still match FieldcraftCatalog / Mycology / WollayAngling / TownGuildGoods / TravelCamp).
namespace raw {
constexpr unsigned FieldMark = 0x4e460000u, MycoMark = 0x4d590000u;
constexpr int Goods194 = 194, FirstCatch = 82, Perch = 94, Char = 95, FirstAnglingDish = 170, AnglingDishes = 7;
constexpr int FirstTea = 204, TeaCount = 4, Produce = 220, ProduceEnd = 225, FirstGather = 150, FirstTrophy = 168,
              TrophyEnd = 192, WindPlume = 87, SunOpal = 88, Pollen = 90, GlowPaste = 198;
}

inline Profile make(unsigned tags, int heal, int effect = 0, int power = 0, int noun = 0, int down = 0, int sev = 0) {
    Profile p;
    p.tags = tags; p.heal = heal; p.effect = (unsigned char)effect; p.power = (unsigned char)(effect ? (std::max)(1, power) : 0);
    p.noun = (unsigned char)noun; p.downside = (unsigned char)down; p.sickness = (unsigned char)(down ? (std::max)(1, sev) : 0);
    p.ok = true;
    return p;
}

// Fieldcraft habitats (n/10): quarry, clockwork, river, woodland, kiln, tomb, fen, alpine, desert, hedgerow.
inline int habitatEffect(int habitat) {
    static const unsigned char e[10] = {Tough, Hasty, Tidal, Mending, Spicy, Sneaky, Soothing, Energizing, Chilly, Lucky};
    return habitat >= 0 && habitat < 10 ? e[habitat] : 0;
}

inline Profile fieldcraftProfile(int n) {
    if (n < 0) return {};
    if (n < 100) {
        const int habitat = n / 10, part = n % 10, e = habitatEffect(habitat);
        if (part == 5) {
            // The soft, rich part of each habitat's creature.
            switch (habitat) {
            case 0: case 2: case 6: return make(Fish, 45, e, 1, NRoe);
            case 1: return make(Monster | Odd, 5, 0, 0, 0, Queasy, 1);                 // oil bladder
            case 3: return make(Insect | Sweet | Honey, 40, e, 1, NGrub);             // sweet grub comb
            case 4: return make(Mushroom, 40, e, 1, NMorel);                          // porous morel cap
            case 5: return make(Sweet | Honey, 35, e, 1, NHoney);                     // paper honey
            case 7: return make(Fruit, 40, e, 1, NSnowberry);                         // snowberry crop
            case 8: return make(Vegetable | Sweet, 40, e, 1, NAgave);                 // agave seedpod
            default: return make(Meat | Sweet | Honey, 50, e, 1, NHoney);             // honey fat
            }
        }
        if (part == 7) {
            // Liquids: nectars and syrups are sweet, the rest are elixir bases.
            if (habitat == 3 || habitat == 4 || habitat == 9) return make(Water | Sweet, 20, e, 2, NNectar);
            return make(Monster | Water, 0, e, 2);
        }
        if (part == 9) return make(Monster, 0, e, 3);                                 // keeper core
        static const unsigned char byPart[10] = {Mighty, Tough, Mighty, Breezy, Mighty, 0, Hasty, 0, Spicy, 0};
        return make(Monster, 0, byPart[part], 2);
    }
    if (n < 110) {
        switch (n) {
        case 100: return make(Herb, 15, Tough, 2, NHerb);
        case 101: return make(Herb, 10, Soothing, 2, NHerb);
        case 102: return make(Herb, 15, Tidal, 2, NHerb);
        case 103: return make(Herb | Vegetable, 25, Hasty, 2, NSorrel);
        case 104: return make(Mushroom, 30, Spicy, 2, NMorel);
        case 105: return make(Herb, 10, Sneaky, 2, NHerb);
        case 106: return make(Herb | Spice, 15, Mending, 2, NHerb);
        case 107: return make(Herb, 15, Energizing, 2, NHerb);
        case 108: return make(Herb | Salt, 10, Chilly, 2, NHerb);
        default: return make(Spice, 10, Wise, 2, NSpice);
        }
    }
    return {};
}

inline Profile mycologyProfile(int n) {
    switch (n) {
    case 0: return make(Spice | Odd, 5, Spicy, 1, NSpice, Queasy, 1);
    case 1: return make(Mushroom, 35, Tough, 1, NCap);
    case 2: case 5: return make(Inedible, 0);
    case 3: return make(Monster, 0, Soothing, 2, 0, Sickly, 2);
    case 4: return make(Mushroom | Glowing, 30, Mystic, 2, NGlowgill);
    case 6: return make(Mushroom, 35, Mending, 1, NWoodcap);
    case 7: return make(Mushroom, 40, Hearty, 1, NChanterelle);
    default: return {};
    }
}

inline Profile materialProfile(const Item &i) {
    const int id = i.id;
    if (id == raw::Goods194) {
        const unsigned mark = i.modifier & 0xffff0000u, n = i.modifier & 0xffffu;
        if (mark == raw::FieldMark) return fieldcraftProfile(int(n));
        if (mark == raw::MycoMark) return mycologyProfile(int(n));
        return {};
    }
    // A caught fish keeps its length in the modifier; raw game its kind.
    if (id >= raw::FirstCatch && id < raw::FirstCatch + 5) {
        static const Profile fish[5] = {make(Fish, 70, Hasty, 2, NStormFish), make(Fish | Glowing, 65, Mystic, 2, NKoi),
            make(Fish, 75, Sneaky, 2, NAbyssFish), make(Fish, 75, Breezy, 2, NSkyFish), make(Fish, 120, Hearty, 3, NLeviathan)};
        Profile p = fish[id - raw::FirstCatch];
        if (id == raw::FirstCatch + 1 && i.rarity >= ItemRarityYellow) p.power = 3; // the spectral koi
        return p;
    }
    if (id == raw::Perch) return make(Fish, 50, 0, 0, NPerch);
    if (id == raw::Char) return make(Fish, 60, Tidal, 1, NChar);
    if (id == GameMaterial) {
        switch (i.modifier) {
        case 0: return make(Meat, 80, 0, 0, NMeat);
        case 1: return make(Meat, 60, Hasty, 1, NBird);
        case 2: return make(Fish, 60, Tough, 1, NCrab);
        default: return {};
        }
    }
    // Every other material with a modifier is a parcel, a relic or a keepsake: never an ingredient.
    if (i.modifier) return {};
    switch (id) {
    case MaterialItemNugget:
        switch (i.material) {
        case ItemMaterialEmerald: return make(Mineral, 0, Mending, 2);
        case ItemMaterialSapphire: return make(Mineral, 0, Tidal, 2);
        case ItemMaterialRuby: return make(Mineral, 0, Mighty, 2);
        case ItemMaterialDiamond: return make(Mineral, 0, Tough, 3);
        case ItemMaterialGold: return make(Mineral, 0, Lucky, 1);
        case ItemMaterialSilver: return make(Mineral, 0, Wise, 1);
        default: return make(Mineral | Inedible, 0);
        }
    case MaterialItemLog: case MaterialItemFiber: case MaterialItemHair: case MaterialItemYarn:
    case MaterialItemCube: case MaterialItemCapsule: case MaterialItemFlask:
        return make(Inedible, 0);
    case MaterialItemFeather: return make(Monster, 0, Breezy, 1);
    case MaterialItemHorn: case MaterialItemClaw: return make(Monster, 0, Mighty, 1);
    case MaterialItemCobweb: return make(Monster, 0, Nimble, 1);
    case MaterialItemCrystal: return make(Mineral, 0, Chilly, 2);
    case MaterialItemOrb: return make(Mineral, 0, Mystic, 2);
    case MaterialItemSpirit:
        switch (i.material) {
        case ItemMaterialFireSpirit: return make(Mineral, 0, Spicy, 2);
        case ItemMaterialIceSpirit: return make(Mineral, 0, Chilly, 2);
        case ItemMaterialWindSpirit: return make(Mineral, 0, Breezy, 2);
        case ItemMaterialUnholySpirit: return make(Mineral, 0, Sneaky, 2);
        default: return make(Mineral | Inedible, 0);
        }
    case MaterialItemMushroom: return make(Mushroom, 40, 0, 0, NMushroom);
    case MaterialItemPumpkin: return make(Vegetable, 50, 0, 0, NPumpkin);
    case MaterialItemPineapple: return make(Fruit, 45, Energizing, 1, NPineapple);
    case MaterialItemRadishSlice: return make(Vegetable, 30, Tough, 1, NRadish);
    case MaterialItemShimmerMushroom: return make(Mushroom | Glowing, 40, Mystic, 1, NGlowcap);
    case MaterialItemGinsengRoot: return make(Herb, 45, Mending, 1, NGinseng);
    case MaterialItemOnionSlice: return make(Vegetable | Spice, 25, Spicy, 1, NOnion);
    case MaterialItemHeartflower: return make(Herb, 60, Hearty, 1, NHeartflower);
    case MaterialItemPricklyPear: return make(Fruit, 35, Chilly, 1, NPricklyPear);
    case MaterialItemFrozenHeartflower: return make(Herb, 60, Energizing, 2, NHeartflower);
    case MaterialItemSoulflower: return make(Herb, 40, Mystic, 2, NBlossom);
    case MaterialItemWaterFlask: return make(Water, 0);
    case MaterialItemSnowBerry: return make(Fruit, 35, Chilly, 1, NSnowberry);
    case raw::WindPlume: return make(Monster, 0, Breezy, 3);
    case raw::SunOpal: return make(Mineral, 0, Lucky, 3);
    case raw::Pollen: return make(Herb | Sweet, 15, Mystic, 1, NBlossom);
    case raw::GlowPaste: return make(Mushroom | Glowing | Odd, 10, 0, 0, NGlowcap, Queasy, 1);
    case 220: return make(Fruit, 50, Chilly, 1, NMelon);
    case 221: return make(Vegetable, 40, Tough, 1, NCabbage);
    case 222: return make(Vegetable, 35, Hasty, 1, NCarrot);
    case 223: return make(Grain, 45, 0, 0, NCorn);
    case 224: return make(Fruit, 30, 0, 0, NBerry);
    default: break;
    }
    if (id >= raw::FirstGather && id < raw::FirstTrophy) {
        switch (id - raw::FirstGather) {
        case 0: return make(Herb, 15, Mending, 2, NHerb);          // roadside vervain
        case 1: return make(Inedible, 0);                          // amber resin
        case 2: return make(Spice, 10, Sneaky, 2, NSpice);         // larkspur seed
        case 3: return make(Herb, 15, Hasty, 2, NHerb);            // wind nettle
        case 4: return make(Mushroom, 30, Tough, 2, NPolypore);    // birch polypore
        case 5: return make(Spice, 10, Wise, 2, NSpice);           // marsh saffron
        case 6: return make(Spice | Mineral | Salt, 0, 0);         // prism salt: seasons, adds no effect
        case 7: return make(Herb, 10, Mystic, 2, NBlossom);        // vein violet
        case 8: return make(Inedible, 0);                          // tomb flax
        case 9: return make(Mineral, 0, Wise, 2);                  // cipher amber
        case 10: return make(Mineral, 0, Tidal, 3);                // mirror pearl
        case 11: return make(Herb | Vegetable, 20, Tidal, 2, NCress);
        case 12: return make(Herb, 10, Soothing, 2, NHerb);        // feverfew of the deep
        case 13: return make(Mushroom, 30, Sneaky, 2, NMorel);     // blind morel
        case 14: return make(Spice, 10, Spicy, 2, NSpice);         // ember clove
        case 15: return make(Mineral, 0, Chilly, 2);               // kiln mica
        case 16: return make(Herb, 10, Mending, 2, NHerb);         // night balm
        default: return make(Mineral, 0, Lucky, 2);                // star quartz
        }
    }
    if (id >= raw::FirstTrophy && id < raw::TrophyEnd) {
        switch (id - raw::FirstTrophy) {
        case 0: return make(Meat | Monster, 40, Mighty, 2, NWolf); // greywolf sinew
        case 1: return make(Monster, 0, Sneaky, 3);                // echo membrane
        case 2: return make(Sweet | Insect | Honey, 40, Energizing, 2, NHoney);
        case 3: return make(Monster, 0, Mending, 2);               // meadow gel
        case 4: return make(Monster | Water, 0, Tidal, 2);         // springwater gel
        case 5: return make(Monster, 0, Tough, 2);                 // scriven bone
        case 6: return make(Mineral, 0, Tough, 3);                 // rockling lodestone
        case 7: return make(Monster, 0, Tough, 2);                 // tideplate shell
        case 8: return make(Monster, 0, Sneaky, 3);                // vesper veil
        case 9: return make(Inedible, 0);                          // gnoll braid
        case 10: return make(Mineral, 0, Mighty, 3);               // ogre knucklestone
        case 11: return make(Insect, 0, Tough, 2);                 // elm carapace
        case 12: return make(Insect, 0, Spicy, 2);                 // coalheart wax
        case 13: return make(Monster | Water, 0, Tidal, 2);        // rain bladder
        case 14: return make(Monster, 0, Tough, 2);                // river scute
        case 15: return make(Mushroom | Monster, 15, Wise, 2, NMushroom, Sickly, 1); // grave mycelium
        case 16: return make(Mineral, 0, Wise, 3);                 // rune bearing
        case 17: return make(Mineral, 0, Mystic, 3, 0, Brittle, 1);// phylactery shard
        case 18: return make(Monster, 0, Spicy, 2);                // winter fleece
        case 19: return make(Monster, 0, Mighty, 3);               // crucible heart
        case 20: return make(Mineral, 0, Chilly, 3);               // rime lens
        case 21: return make(Herb, 15, Wise, 3, NHerb);            // oracle reed
        case 22: return make(Monster, 0, Hasty, 3);                // cindered tine
        default: return make(Monster, 0, Breezy, 3);               // lantern silk
        }
    }
    if (id >= 61 && id <= 64) return make(Inedible, 0);            // artifact pieces
    return make(Inedible, 0);
}

inline Profile consumableProfile(const Item &i) {
    const unsigned mark = i.modifier & 0xffff0000u, n = i.modifier & 0xffffu;
    if (i.id == DishId || i.id == 255) return {};                  // pot dishes and mod items
    if (i.id >= raw::FirstAnglingDish && i.id < raw::FirstAnglingDish + raw::AnglingDishes) {
        static const unsigned char e[7] = {Hasty, Mystic, Sneaky, Breezy, Hearty, 0, Tidal};
        return make(Fish | Prepared, 75, e[i.id - raw::FirstAnglingDish], 1, NFish);
    }
    if (i.id >= raw::FirstTea && i.id < raw::FirstTea + raw::TeaCount) {
        if (i.modifier == 0x4f524348u) return make(Herb | Water, 25, Mystic, 2, NBlossom);
        static const unsigned char e[4] = {Mending, Energizing, Spicy, Soothing};
        static const unsigned char nouns[4] = {NGinseng, NMint, NEmberroot, NBlossom};
        return make(Herb | Water, 20, e[i.id - raw::FirstTea], 1, nouns[i.id - raw::FirstTea]);
    }
    if (mark == raw::MycoMark) {
        if (n == 11) return make(Potion, 40, Soothing, 2);
        if (n == 14) return make(Explosive | Inedible, 0);
        return make(Mushroom | Prepared | Water, 80, 0, 0, NMushroom);
    }
    if (mark == raw::FieldMark) {
        if (i.id == ConsumableFocusDraught || i.id == ConsumableVigorTonic) return make(Potion, 40, habitatEffect(int(n) % 10), 1);
        return make(Prepared | Grain, 80, 0, 0, NCake);
    }
    switch (i.id) {
    case ConsumableCookie: return make(Sweet | Grain, 25, 0, 0, NCookie);
    case ConsumableLifePotion: return make(Potion, 60, Mending, 1);
    case ConsumableCactusPotion: return make(Potion, 50, Chilly, 1);
    case ConsumableManaPotion: return make(Potion, 30, Mystic, 2);
    case ConsumableGinsengSoup: return make(Herb | Water | Prepared, 60, Mending, 1, NGinseng);
    case ConsumableSnowBerryMash: return make(Fruit | Prepared, 50, Chilly, 1, NSnowberry);
    case ConsumableMushroomSpit: return make(Mushroom | Prepared, 60, 0, 0, NMushroom);
    case ConsumableBomb: return make(Explosive | Inedible, 0);
    case ConsumablePineappleSlice: return make(Fruit, 35, Energizing, 1, NPineapple);
    case ConsumablePumpkinMuffin: return make(Grain | Vegetable | Sweet | Prepared, 40, 0, 0, NPumpkin);
    case ConsumableSavannaHash: return make(Vegetable | Prepared, 60, 0, 0, NPumpkin);
    case ConsumableGlowcapBroth: return make(Mushroom | Water | Glowing | Prepared, 70, Mystic, 1, NGlowcap);
    case ConsumableVigorTonic: return make(Potion, 40, Energizing, 2);
    case ConsumableFocusDraught: return make(Potion, 30, Mystic, 2);
    default: return {};
    }
}

inline Profile petFoodProfile(const Item &i) {
    switch (i.id) {
    case 20: return make(Meat, 50, 0, 0, NJerky);                              // smoked game strip
    case 33: return make(Vegetable | Sweet, 40, 0, 0, NPumpkin);
    case 35: return make(Vegetable, 35, Hasty, 1, NCarrot);
    case 102: return make(Grain, 40, 0, 0, NBread);
    case 103: return make(Vegetable | Spice, 45, Spicy, 1, NVegetable);         // curry
    case 180: return make(Grain | Sweet | Honey, 40, 0, 0, NCake);              // honey oat cake
    case 181: return make(Sweet | Glowing, 25, Mystic, 1, NNectar);             // glowcap nectar
    case 59: return make(Fruit | Water | Sweet, 25, 0, 0, NMango);
    case 60: return make(Fruit, 45, 0, 0, NFruit);
    case 62: case 106: return make(Fruit | Water | Sweet, 25, 0, 0, NBerry);
    case 75: case 98: return make(Fruit | Sweet, 30, 0, 0, NApple);
    case 36: return make(Fruit | Sweet, 30, 0, 0, NBerry);
    case 22: case 23: case 25: case 26: case 27: case 56: case 58: case 67: case 87: case 88: case 90: case 91:
    case 99: case 105: case 151:
        return make(Sweet | Grain, 30, 0, 0, NCake);
    case 19: case 30: case 34: case 37: case 38: case 39: case 40: case 50: case 53: case 55: case 57: case 61:
    case 63: case 64: case 65: case 66: case 74: case 86: case 92: case 93: case 104:
        return make(Sweet, 25, 0, 0, NSugar);
    default: return make(Monster | Odd, 0, 0, 0, 0, Queasy, 1);                // bait
    }
}

inline Profile profile(const Item &i) {
    if (i.spiritCount != 0) return {};
    switch (i.category) {
    case ItemCategoryMaterial: return materialProfile(i);
    case ItemCategoryConsumable: return consumableProfile(i);
    case ItemCategoryPetFood: return i.modifier ? Profile{} : petFoodProfile(i);
    default: return {};
    }
}
inline bool ingredient(const Item &i) { return profile(i).ok; }

// ---- the dish -------------------------------------------------------------------------------------
struct Dish {
    unsigned char form = Dubious, noun = 0, seasoning = 0, healTier = 0;
    bool perfect = false;
    unsigned char effect[2] = {0, 0}, potency[2] = {0, 0};
    unsigned char downside = 0, severity = 0, duration = 0;
    unsigned char special = 0; // Patch 733: a village cook's house special (1..SpecialCount), never from a pot
};
enum Seasoning : unsigned char { Plain, Herbed, Salted, Honeyed, Spiced, Glazed, Glowing2, Smoky, SeasoningCount };

inline int healOfTier(int t) {
    static const int heal[16] = {0, 20, 50, 80, 120, 160, 200, 240, 280, 320, 360, 420, 480, 540, 600, 660};
    return t >= 0 && t < 16 ? heal[t] : 0;
}
inline int secondsOfStep(int s) {
    static const int seconds[16] = {60, 90, 120, 150, 180, 240, 300, 360, 420, 480, 540, 600, 720, 840, 960, 1200};
    return s >= 0 && s < 16 ? seconds[s] : 0;
}
inline int tierFor(float heal) {
    int best = 0;
    for (int t = 0; t < 16; ++t) if (healOfTier(t) <= heal + .5f) best = t;
    return best;
}
inline int stepFor(int seconds) {
    int best = 0;
    for (int s = 0; s < 16; ++s) if (secondsOfStep(s) <= seconds) best = s;
    return best;
}

// The 24 effect bits (formulaCategory and the meal buff's strength).
inline unsigned effectBits(const Dish &d) {
    return (d.effect[0] & 31u) | (d.potency[0] & 3u) << 5 | (d.effect[1] & 31u) << 7 | (d.potency[1] & 3u) << 12 |
           (d.downside & 7u) << 14 | (d.severity & 3u) << 17 | (d.duration & 15u) << 19;
}
inline unsigned checkByte(unsigned low24, unsigned bits) {
    unsigned h = (low24 * 2654435761u) ^ (bits * 40503u) ^ 0x7a3c9e15u;
    h ^= h >> 15; h *= 2246822519u; h ^= h >> 13;
    return h & 0xffu;
}
// ---- Patch 733: house specials ------------------------------------------------------------------------
// The player: "when an npc can cook for you, I don't want the options to just be the basic stuff I can already
// craft myself, it should be like actual unique food items. Also, make it so I just pay for the food rather
// than giving them the materials." Each village cook sells four dishes of their own, for coin. A special is
// a pot dish with its own name and a pairing of effects the pot does not give (modifier bits 19..22 hold
// which), so it eats, heals, buffs and saves like any pot dish and can never be cooked by the traveler.
struct Special {
    const wchar_t *name, *note;
    unsigned char form, noun, seasoning, healTier, effect0, potency0, effect1, potency1, duration;
    int price; // copper
};
constexpr int SpecialCount = 12;
inline const Special &special(int n) {
    static const Special table[SpecialCount + 1] = {
        {L"", L"", Dubious, 0, Plain, 0, 0, 0, 0, 0, 0, 0},
        // the innkeeper's pot
        {L"Hearthpot Stew", L"Slow beef and barley from the inn's own pot", Stew, NMeat, Herbed, 6, Hearty, 2, Tough, 2, 9, 34},
        {L"Traveler's Supper", L"A full board for the road ahead", Feast, NNounCount - 1, Plain, 7, Energizing, 2, Hasty, 2, 9, 42},
        {L"Night-Watch Broth", L"Dark herb broth the night porters swear by", Soup, NHerb, Herbed, 4, Sneaky, 2, Wise, 2, 11, 28},
        {L"Cellar Pie", L"Mushroom and gravy under a thick crust", Pie, NMushroom, Salted, 5, Mighty, 2, Lucky, 2, 9, 36},
        // the baker's oven
        {L"Honeycrust Loaf", L"Warm bread with a crackling honey crust", Flatbread, NBread, Honeyed, 5, Mending, 2, Soothing, 2, 11, 26},
        {L"Orchard Tart", L"Sliced apple on almond cream", Pie, NApple, Glazed, 4, Nimble, 2, Lucky, 2, 9, 30},
        {L"Seeded Trail Bread", L"Dense, dark and good for a long day's walk", Flatbread, NGrain, Salted, 4, Energizing, 2, Breezy, 2, 12, 24},
        {L"Festival Spice Bun", L"Baked for fair days, hot with clove", Cake, NSpice, Spiced, 4, Spicy, 2, Mighty, 2, 9, 30},
        // the market grill
        {L"Charred Market Skewer", L"Pepper beef seared black over the coals", Skewer, NMeat, Smoky, 5, Mighty, 2, Hasty, 2, 9, 32},
        {L"Glazed River Catch", L"The morning's fish under a sweet glaze", Grilled, NFish, Glazed, 5, Tidal, 2, Wise, 2, 11, 30},
        {L"Firepit Hash", L"Corn and roots turned in the embers", Roasted, NCorn, Spiced, 6, Hearty, 2, Chilly, 2, 9, 28},
        {L"Smoked Forest Platter", L"Wild mushrooms smoked over green wood", Platter, NMushroom, Smoky, 4, Mystic, 2, Sneaky, 2, 11, 34},
    };
    return table[n >= 1 && n <= SpecialCount ? n : 0];
}
inline Dish specialDish(int n) {
    Dish d;
    if (n < 1 || n > SpecialCount) return d;
    const Special &s = special(n);
    d.form = s.form; d.noun = s.noun; d.seasoning = s.seasoning; d.healTier = s.healTier;
    d.effect[0] = s.effect0; d.potency[0] = s.potency0; d.effect[1] = s.effect1; d.potency[1] = s.potency1;
    d.duration = s.duration; d.special = (unsigned char)n;
    return d;
}
inline unsigned modifierBits(const Dish &d) {
    const unsigned low = (d.form & 31u) | (d.noun & 63u) << 5 | (d.seasoning & 7u) << 11 | (d.healTier & 15u) << 14 |
                         (d.perfect ? 1u : 0u) << 18 | (d.special & 15u) << 19;
    return low | checkByte(low, effectBits(d)) << 24;
}
// Reads the effect half alone (the buff carries only these bits).
inline bool readEffects(unsigned bits, Dish &d) {
    if (bits >= (1u << 23)) return false;
    d.effect[0] = bits & 31u; d.potency[0] = (bits >> 5) & 3u; d.effect[1] = (bits >> 7) & 31u; d.potency[1] = (bits >> 12) & 3u;
    d.downside = (bits >> 14) & 7u; d.severity = (bits >> 17) & 3u; d.duration = (bits >> 19) & 15u;
    for (int k = 0; k < 2; ++k) {
        if (d.effect[k] >= EffectCount) return false;
        if ((d.effect[k] != 0) != (d.potency[k] != 0)) return false;
    }
    if (d.effect[0] == 0 && d.effect[1] != 0) return false;
    if (d.effect[1] && d.effect[1] == d.effect[0]) return false;
    if (d.downside >= DownsideCount || (d.downside != 0) != (d.severity != 0)) return false;
    return true;
}
inline bool isDish(const Item &i) { return i.category == ItemCategoryConsumable && i.id == DishId; }
inline bool unpack(const Item &i, Dish &d) {
    if (!isDish(i) || i.formulaCategory < 0) return false;
    const unsigned bits = unsigned(i.formulaCategory), low = i.modifier & 0xffffffu;
    if ((i.modifier >> 24) != checkByte(low, bits) || !readEffects(bits, d)) return false;
    d.form = low & 31u; d.noun = (low >> 5) & 63u; d.seasoning = (low >> 11) & 7u; d.healTier = (low >> 14) & 15u;
    d.perfect = (low >> 18) & 1u; d.special = (low >> 19) & 15u;
    if ((low >> 23) || d.special > SpecialCount || d.form >= FormCount || d.noun >= NNounCount) return false;
    return true;
}
inline Item pack(const Dish &d, int level) {
    Item i;
    i.category = ItemCategoryConsumable; i.id = DishId; i.level = short((std::max)(1, level));
    i.rarity = (unsigned char)(d.perfect ? ItemRarityGreen : ItemRarityWhite);
    i.modifier = modifierBits(d); i.formulaCategory = int(effectBits(d));
    return i;
}
// The recipe as the cookbook keeps it: one entry per dish whatever level or luck cooked it.
inline Item recipeKey(Dish d) { d.perfect = false; return pack(d, 1); }
inline Item recipeKey(const Item &dish) { Dish d; return unpack(dish, d) ? recipeKey(d) : Item(); }

// ---- words ----------------------------------------------------------------------------------------
inline const wchar_t *effectAdjective(int e) {
    static const wchar_t *w[EffectCount] = {L"", L"Mighty", L"Tough", L"Hasty", L"Energizing", L"Spicy", L"Chilly",
        L"Sneaky", L"Mystic", L"Breezy", L"Tidal", L"Wise", L"Lucky", L"Mending", L"Nimble", L"Soothing", L"Hearty"};
    return e > 0 && e < EffectCount ? w[e] : L"";
}
inline const wchar_t *effectWord(int e) {
    static const wchar_t *w[EffectCount] = {L"", L"Might", L"Toughness", L"Haste", L"Energy", L"Warmth", L"Cool",
        L"Stealth", L"Focus", L"Lift", L"Swimming", L"Wisdom", L"Luck", L"Mending", L"Grip", L"Soothing", L"Heart"};
    return e > 0 && e < EffectCount ? w[e] : L"";
}
inline const wchar_t *downsideWord(int d) {
    static const wchar_t *w[DownsideCount] = {L"", L"Sluggish", L"Queasy", L"Sickly", L"Leaden", L"Brittle"};
    return d > 0 && d < DownsideCount ? w[d] : L"";
}
inline const wchar_t *seasoningWord(int s) {
    static const wchar_t *w[SeasoningCount] = {L"", L"Herbed", L"Salted", L"Honeyed", L"Spiced", L"Glazed", L"Glowing", L"Smoky"};
    return s > 0 && s < SeasoningCount ? w[s] : L"";
}
inline std::wstring formName(int form, const std::wstring &noun) {
    auto n = [&](const wchar_t *fallback) { return noun.empty() ? std::wstring(fallback) : noun; };
    switch (form) {
    case Dubious: return L"Dubious Food";
    case RockHard: return L"Rock-Hard Food";
    case WarmWater: return L"Warm Water";
    case Elixir: return L"Elixir";
    case Tea: return n(L"Herb") + L" Tea";
    case SpicePaste: return L"Spice Paste";
    case Skewer: return n(L"Meat") + L" Skewer";
    case Roast: return n(L"Meat") + L" Roast";
    case Stew: return n(L"Meat") + L" Stew";
    case Chowder: return n(L"Fish") + L" Chowder";
    case Grilled: return L"Grilled " + n(L"Fish");
    case Platter: return n(L"Fish") + L" Platter";
    case Curry: return n(L"Vegetable") + L" Curry";
    case Saute: return L"Fried " + n(L"Mushroom");
    case Soup: return n(L"Vegetable") + L" Soup";
    case Hash: return n(L"Vegetable") + L" Hash";
    case Roasted: return L"Roasted " + n(L"Vegetable");
    case Salad: return n(L"Garden") + L" Salad";
    case Compote: return n(L"Fruit") + L" Compote";
    case Simmered: return L"Simmered " + n(L"Fruit");
    case Medley: return n(L"Fruit") + L" Medley";
    case Juice: return n(L"Fruit") + L" Juice";
    case Porridge: return n(L"Grain") + L" Porridge";
    case Pie: return n(L"Meat") + L" Pie";
    case Cake: return n(L"Honey") + L" Cake";
    case Flatbread: return n(L"Corn") + L" Flatbread";
    case Candy: return n(L"Sugar") + L" Candy";
    case Feast: return L"Wayfarer's Feast";
    case SurfAndTurf: return L"Surf and Turf";
    default: return L"Dish";
    }
}
inline std::wstring name(const Dish &d) {
    if (d.special) return special(d.special).name; // Patch 733
    std::wstring words;
    auto add = [&](const wchar_t *w) { if (w && *w) { if (!words.empty()) words += L' '; words += w; } };
    if (d.form == Dubious || d.form == RockHard) {
        if (d.seasoning == Smoky) add(L"Smoky");
        add(formName(d.form, L"").c_str());
        return words;
    }
    add(effectAdjective(d.effect[0]));
    if (d.seasoning != Glowing2 || d.effect[0] != Mystic) add(seasoningWord(d.seasoning));
    add(formName(d.form, nounWord(d.noun)).c_str());
    return words;
}
inline std::wstring name(const Item &i) { Dish d; return unpack(i, d) ? name(d) : std::wstring(); }

// Effect values by potency (index 1..3).
struct Strength { float a[4]; };
inline float value(int effect, int potency) {
    static const float v[EffectCount][4] = {
        {0, 0, 0, 0},
        {0, .06f, .12f, .18f},   // Mighty: damage dealt
        {0, .05f, .10f, .15f},   // Tough: damage taken
        {0, .06f, .10f, .15f},   // Hasty: run speed
        {0, .25f, .50f, .80f},   // Energizing: stamina recovery
        {0, 1, 1, 1},            // Spicy: slows and frost wear off twice as fast (and stuns at 2+)
        {0, 1, 1, 1},            // Chilly: hot ground and fire burn less
        {0, .10f, .20f, .30f},   // Sneaky: sneaking speed, and concealment builds
        {0, .04f, .08f, .12f},   // Mystic: ability mana cost (and mana returns)
        {0, .08f, .15f, .22f},   // Breezy: glide speed (and cost)
        {0, .15f, .25f, .35f},   // Tidal: swim speed
        {0, .05f, .10f, .15f},   // Wise: experience
        {0, .08f, .15f, .22f},   // Lucky: forage and ore finds (and crits)
        {0, .002f, .004f, .006f},// Mending: share of health a second out of a fight
        {0, .15f, .30f, .45f},   // Nimble: climbing cost
        {0, 1, 1, 1},            // Soothing: poison wears off twice as fast
        {0, .05f, .10f, .15f}};  // Hearty: maximum health
    return effect > 0 && effect < EffectCount && potency >= 1 && potency <= 3 ? v[effect][potency] : 0.f;
}
inline float penalty(int downside, int severity) {
    static const float v[DownsideCount][4] = {{0, 0, 0, 0}, {0, .08f, .14f, .20f}, {0, 1.f, 2.f, 3.f},
        {0, .0025f, .004f, .006f}, {0, .25f, .40f, .55f}, {0, .05f, .10f, .15f}};
    return downside > 0 && downside < DownsideCount && severity >= 1 && severity <= 3 ? v[downside][severity] : 0.f;
}
inline std::wstring percent(float f) { return std::to_wstring(int(f * 100.f + .5f)) + L"%"; }
inline std::wstring effectLine(int e, int p) {
    const float v = value(e, p);
    switch (e) {
    case Mighty: return L"Attack +" + percent(v);
    case Tough: return L"Damage taken -" + percent(v);
    case Hasty: return L"Run speed +" + percent(v);
    case Energizing: return L"Stamina recovers " + percent(v) + L" faster";
    case Spicy: return p >= 2 ? L"Warm: frost, slows and stuns wear off faster" : L"Warm: frost and slows wear off faster";
    case Chilly: return L"Cool: hot ground burns 35% less";
    case Sneaky: return L"Sneak " + percent(v) + L" faster, unseen sooner";
    case Mystic: return L"Mana returns; abilities cost " + percent(v) + L" less";
    case Breezy: return L"Glide " + percent(v) + L" faster for less stamina";
    case Tidal: return L"Swim " + percent(v) + L" faster";
    case Wise: return L"Experience from foes +" + percent(v);
    case Lucky: return L"Better finds gathering and mining";
    case Mending: return L"Mend " + std::to_wstring(int(v * 1000.f + .5f) / 10) + L"." +
                         std::to_wstring(int(v * 1000.f + .5f) % 10) + L"% HP/s out of a fight";
    case Nimble: return L"Climbing costs " + percent(v) + L" less stamina";
    case Soothing: return p >= 2 ? L"Poison and revival sickness fade faster" : L"Poison wears off twice as fast";
    case Hearty: return L"Max HP +" + percent(v);
    default: return L"";
    }
}
inline std::wstring downsideLine(int d, int s) {
    switch (d) {
    case Sluggish: return L"Sluggish: run speed -" + percent(penalty(d, s));
    case Queasy: return L"Queasy: the world sways";
    case Sickly: return L"Sickly: lose a little health (not below 40%)";
    case Leaden: return L"Leaden: stamina recovers " + percent(penalty(d, s)) + L" slower";
    case Brittle: return L"Brittle: damage taken +" + percent(penalty(d, s));
    default: return L"";
    }
}
inline std::wstring durationText(int step) {
    const int s = secondsOfStep(step);
    return s % 60 ? std::to_wstring(s / 60) + L"m " + std::to_wstring(s % 60) + L"s" : std::to_wstring(s / 60) + L" min";
}
// The tooltip's lines (after the name and the HP line).
inline std::vector<std::wstring> lines(const Dish &d) {
    std::vector<std::wstring> out;
    for (int k = 0; k < 2; ++k) if (d.effect[k]) out.push_back(effectLine(d.effect[k], d.potency[k]));
    if (d.downside) out.push_back(downsideLine(d.downside, d.severity));
    if (d.effect[0] || d.downside) out.push_back(L"Lasts " + durationText(d.duration));
    if (d.perfect) out.push_back(L"Cooked to perfection");
    return out;
}
// The bag title while the meal works: "Spicy, Mighty (4m)".
inline std::wstring benefitText(const Dish &d, int milliseconds) {
    if (milliseconds <= 0) return {};
    std::wstring text;
    for (int k = 0; k < 2; ++k) if (d.effect[k]) { if (!text.empty()) text += L", "; text += effectAdjective(d.effect[k]); }
    if (d.downside) { if (!text.empty()) text += L", "; text += downsideWord(d.downside); }
    if (text.empty()) return {};
    const int minutes = (milliseconds + 59999) / 60000;
    return text + L" (" + std::to_wstring(minutes) + L"m)";
}

// ---- resolving a pot ------------------------------------------------------------------------------
struct Pot {
    Profile unit[Slots];
    int count = 0;
};
inline Pot potOf(const Item *items, int n) {
    Pot p;
    for (int k = 0; k < n && p.count < Slots; ++k) {
        const Profile q = profile(items[k]);
        if (q.ok) p.unit[p.count++] = q;
    }
    return p;
}

// roll: a number in [0,1) drawn by the cook (the perfect-dish chance); pass 1 for the preview.
inline Dish resolve(const Pot &pot, float roll = 1.f) {
    Dish d;
    if (pot.count <= 0) return d;
    int meat = 0, fish = 0, veg = 0, fruit = 0, grain = 0, mush = 0, sweet = 0, herb = 0, spice = 0, water = 0,
        critter = 0, mineral = 0, inedible = 0, odd = 0, potion = 0, explosive = 0, glowing = 0, salt = 0, honey = 0,
        prepared = 0, food = 0, rare = 0;
    float heal = 0.f;
    for (int k = 0; k < pot.count; ++k) {
        const Profile &u = pot.unit[k];
        const unsigned t = u.tags;
        const bool isFood = (t & FoodTags) != 0;
        if (t & Meat) ++meat;
        if (t & Fish) ++fish;
        if (t & Vegetable) ++veg;
        if (t & Fruit) ++fruit;
        if (t & Grain) ++grain;
        if (t & Mushroom) ++mush;
        if ((t & Sweet) && !(t & (Meat | Fish | Vegetable | Fruit | Grain | Mushroom))) ++sweet;
        if ((t & Herb) && !isFood) ++herb;
        if ((t & Spice) && !isFood) ++spice;
        if ((t & Water) && !isFood) ++water;
        if ((t & (Monster | Insect)) && !isFood) ++critter;
        if ((t & Mineral) && !(t & (Inedible | Salt))) ++mineral;
        if (t & Inedible) ++inedible;
        if (t & Odd) ++odd;
        if ((t & Potion) && !isFood) ++potion;
        if (t & Explosive) ++explosive;
        if (t & Glowing) ++glowing;
        if (t & Salt) ++salt;
        if (t & Honey) ++honey;
        if (t & Prepared) ++prepared;
        if (isFood) ++food;
        if (u.power >= 3) ++rare;
        heal += float(u.heal);
    }
    const int kinds = (meat > 0) + (fish > 0) + (veg > 0) + (fruit > 0) + (grain > 0) + (mush > 0);
    // The star: the richest food unit whose kind the dish is built round (chosen after the form).
    auto star = [&](unsigned want) {
        int best = -1, score = -1;
        for (int k = 0; k < pot.count; ++k) {
            const Profile &u = pot.unit[k];
            if (!(u.tags & want) || !u.noun) continue;
            const int s = u.power * 100 + u.heal;
            if (s > score) { score = s; best = k; }
        }
        return best >= 0 ? pot.unit[best].noun : (unsigned char)0;
    };
    bool keepEffects = true;
    // ---- the form
    if (explosive) {
        d.form = Dubious; d.seasoning = Smoky; keepEffects = false;
    } else if (inedible > 0) {
        // Wood, cloth, metal: only stone and wood together is rock-hard; anything soft in it is mush.
        keepEffects = false;
        d.form = food == 0 && critter == 0 && herb == 0 && spice == 0 && potion == 0 && water == 0 ? RockHard : Dubious;
    } else if (food == 0) {
        if (critter > 0) d.form = Elixir;
        else if (potion > 0) d.form = Elixir;
        else if (herb > 0) d.form = Tea;
        else if (spice > 0) d.form = SpicePaste;
        else if (mineral > 0) { d.form = RockHard; keepEffects = false; }
        else if (water > 0) d.form = WarmWater;
        else d.form = Dubious;
    } else if (critter > 0) {
        // Monster parts and critters cooked with food (BotW's rule): it turns to mush.
        d.form = Dubious; keepEffects = false;
    } else if (mineral > food) {
        d.form = RockHard; keepEffects = false;
    } else if (kinds >= 4) {
        d.form = Feast;
    } else if (meat && fish) {
        d.form = SurfAndTurf;
    } else if (grain && water && !meat && !fish) {
        d.form = Porridge; d.noun = star(Fruit) ? star(Fruit) : star(Grain);
    } else if (grain && (meat || fish)) {
        d.form = Pie; d.noun = meat ? star(Meat) : star(Fish);
    } else if (grain && fruit) {
        d.form = Pie; d.noun = star(Fruit);
    } else if (grain && (veg || mush)) {
        d.form = Pie; d.noun = star(Vegetable | Mushroom);
    } else if (grain && sweet) {
        d.form = Cake; d.noun = star(Sweet);
    } else if (grain) {
        d.form = Flatbread; d.noun = star(Grain);
    } else if (spice && veg && (meat || fish)) {
        d.form = Curry; d.noun = meat ? star(Meat) : star(Fish);
    } else if (meat && (veg || mush || water)) {
        d.form = Stew; d.noun = star(Meat);
    } else if (fish && (veg || mush || water)) {
        d.form = Chowder; d.noun = star(Fish);
    } else if (meat) {
        d.form = meat >= 3 ? Roast : Skewer; d.noun = star(Meat);
    } else if (fish) {
        d.form = fish >= 3 ? Platter : Grilled; d.noun = star(Fish);
    } else if (mush && veg) {
        d.form = mush >= veg ? Saute : Hash; d.noun = mush >= veg ? star(Mushroom) : star(Vegetable);
    } else if (mush) {
        d.form = water ? Soup : mush >= 3 ? Saute : Skewer; d.noun = star(Mushroom);
    } else if (veg && fruit) {
        d.form = Salad; d.noun = star(Vegetable);
    } else if (veg) {
        d.form = water ? Soup : herb && veg >= 2 ? Salad : veg >= 2 ? Hash : Roasted; d.noun = star(Vegetable);
    } else if (fruit) {
        d.form = water ? Juice : sweet ? Compote : fruit >= 2 ? Medley : Simmered; d.noun = star(Fruit);
    } else {
        d.form = Candy; d.noun = star(Sweet);
    }
    if (d.form == Tea) d.noun = star(Herb);
    if ((d.form == Medley || d.form == Hash) && !d.noun) d.noun = star(FoodTags);
    // ---- the seasoning word
    if (d.seasoning != Smoky && d.form != Dubious && d.form != RockHard) {
        const bool sweetDish = d.form == Cake || d.form == Candy || d.form == Compote || d.form == Juice;
        const bool nounIsHerb = d.form == Tea;
        if (sweet && (d.form == Skewer || d.form == Roast)) d.seasoning = Glazed;
        else if (honey && !sweetDish && d.noun != NHoney) d.seasoning = Honeyed;
        else if (herb && !nounIsHerb && d.form != Elixir) d.seasoning = Herbed;
        else if (spice && d.form != Curry && d.form != SpicePaste && d.form != Elixir) d.seasoning = Spiced;
        else if (salt && d.form != Elixir) d.seasoning = Salted;
        else if (glowing && d.form != Elixir) d.seasoning = Glowing2;
    }
    // ---- heal
    float shaped;
    if (d.form == Dubious) shaped = (std::max)(20.f, heal * .25f);
    else if (d.form == RockHard) shaped = 20.f;
    else if (d.form == WarmWater) shaped = 20.f;
    else if (d.form == Elixir) shaped = 30.f + heal * .5f;
    else {
        float bonus = 1.f + .10f * float((std::min)(3, herb + spice)) + (salt ? .10f : 0.f) + .08f * float((std::max)(0, kinds - 1));
        if (water && food) bonus += .05f;
        shaped = 60.f + 1.6f * heal * bonus;
        if (d.form == Tea || d.form == SpicePaste) shaped = 40.f + heal;
    }
    shaped = (std::min)(shaped, 640.f);
    d.healTier = (unsigned char)tierFor(shaped);
    // ---- effects
    int score[EffectCount] = {}, units[EffectCount] = {};
    int downScore[DownsideCount] = {};
    for (int k = 0; k < pot.count; ++k) {
        const Profile &u = pot.unit[k];
        if (u.effect) { score[u.effect] += u.power; ++units[u.effect]; }
        if (u.downside) downScore[u.downside] += u.sickness;
    }
    int first = 0, second = 0, distinct = 0;
    if (keepEffects) {
        for (int e = 1; e < EffectCount; ++e) {
            if (!score[e]) continue;
            ++distinct;
            if (!first || score[e] > score[first] || (score[e] == score[first] && units[e] > units[first])) { second = first; first = e; }
            else if (!second || score[e] > score[second]) second = e;
        }
        // Two flavors both come through; with a third in the pot only a strong second one does.
        if (second && distinct >= 3 && score[second] < 2) second = 0;
    }
    auto potencyOf = [](int s) { return s <= 2 ? 1 : s <= 5 ? 2 : 3; };
    if (first) {
        d.effect[0] = (unsigned char)first; d.potency[0] = (unsigned char)potencyOf(score[first]);
        if (second) { d.effect[1] = (unsigned char)second; d.potency[1] = (unsigned char)potencyOf(score[second]); }
        // A third flavor fights the first two: each is a step weaker.
        if (distinct >= 3)
            for (int k = 0; k < 2; ++k) if (d.potency[k] > 1) --d.potency[k];
    }
    // An elixir with nothing to give is only murky water.
    if (d.form == Elixir && !d.effect[0]) { d.form = Dubious; d.seasoning = Plain; }
    // "Spicy Spiced" says it twice.
    if (d.seasoning == Spiced && d.effect[0] == Spicy) d.seasoning = salt ? Salted : glowing ? Glowing2 : Plain;
    // ---- downsides
    int down = 0, sev = 0;
    for (int x = 1; x < DownsideCount; ++x) if (downScore[x] > sev) { down = x; sev = downScore[x]; }
    if (d.form == Dubious) { down = Queasy; sev = (std::max)(1, (std::min)(3, inedible + critter + explosive * 2 + odd)); }
    if (d.form == RockHard) { down = Sluggish; sev = (std::max)(1, (std::min)(3, mineral + inedible - 1)); }
    if (spice >= 3 && spice > food) { if (down != Queasy || sev < 1) { down = Queasy; sev = 1; } }
    if (glowing >= 4 && !down) { down = Queasy; sev = 1; }
    if (meat + grain >= 5 && !herb && !spice && !down) { down = Leaden; sev = 1; }      // overstuffed
    if (d.effect[0] == Soothing || d.effect[1] == Soothing)
        if (down == Sickly || down == Queasy) { down = 0; sev = 0; }
    d.downside = (unsigned char)down; d.severity = (unsigned char)(down ? (std::min)(3, sev) : 0);
    // ---- duration: more food and more of the effect's own ingredients last longer
    if (d.effect[0] || d.downside) {
        int effectUnits = 0;
        for (int k = 0; k < 2; ++k) if (d.effect[k]) effectUnits += units[d.effect[k]];
        int seconds = 90 + 40 * food + 60 * effectUnits;
        if (d.form == Elixir) seconds = 120 + 75 * effectUnits;
        if (!d.effect[0]) seconds = 60 + 30 * d.severity;
        d.duration = (unsigned char)(std::min)(stepFor(seconds), 13); // at most 14 minutes before luck
    }
    // ---- cooked to perfection
    if (d.form != Dubious && d.form != RockHard && d.form != WarmWater) {
        const float chance = (std::min)(.18f, .06f + .02f * float(kinds) + (rare ? .04f : 0.f) + (food >= 4 ? .02f : 0.f));
        if (roll < chance) {
            d.perfect = true;
            if (d.effect[0] && d.potency[0] < 3) ++d.potency[0];
            else if (d.effect[0]) d.duration = (unsigned char)(std::min)(15, d.duration + 2);
            else d.healTier = (unsigned char)(std::min)(15, d.healTier + 2);
            if (d.severity > 1) --d.severity;
            else if (d.severity == 1) { d.downside = 0; d.severity = 0; if (!d.effect[0]) d.duration = 0; }
        }
    }
    return d;
}
inline Dish resolve(const Item *items, int n, float roll = 1.f) { return resolve(potOf(items, n), roll); }

// The meal's own share of a remedy's effect bits (TravelRemedies.h Effect values, repeated here so this
// header stays free of the remedy table; CookingMeal.inl static_asserts them).
namespace remedy_bits { constexpr unsigned Rest = 1, Mana = 2, Breath = 4, Swim = 16, Grip = 32, Ember = 64, Poison = 128,
                                          Quiet = 256, Thaw = 1024, Recovery = 2048; }
inline unsigned remedyBits(const Dish &d) {
    unsigned bits = 0;
    for (int k = 0; k < 2; ++k) {
        const int p = d.potency[k];
        switch (d.effect[k]) {
        case Energizing: if (p >= 2) bits |= remedy_bits::Breath; break;
        case Spicy: bits |= remedy_bits::Thaw; break;
        case Chilly: bits |= remedy_bits::Ember; break;
        case Sneaky: bits |= remedy_bits::Quiet; break;
        case Mystic: bits |= remedy_bits::Mana; break;
        case Mending: if (p >= 2) bits |= remedy_bits::Rest; break;
        case Soothing: bits |= remedy_bits::Poison; if (p >= 2) bits |= remedy_bits::Recovery; break;
        default: break;
        }
    }
    return bits;
}

} }
