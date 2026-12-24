#include "cube/VigilGoods.h"
#include "cube/Fieldcraft.h"
#include "cube/Mycology.h"
#include "cube/LootLedger.h"
#include "cube/TravelRemedies.h"
#include "cube/WollaySky.h"
#include "cube/TravelCamp.h"
#include "cube/WollayAngling.h"
#include "cube/CookingPot.h"
// Item operations compute equipment attributes and select item behavior.
#include "cube/Item.h"
#include "cube/StatCurves.h"
#include "cube/DefaultBlocks.h"
#include <stdlib.h>

#include "cube/Fixed.h"

#include "MoonGoods.h"
namespace cube {

namespace {
enum {
    LifePotionCooldownMs = 3000,
    DefaultConsumableCooldownMs = 10000,
    ModifierStepCount = 21,
    HpRegenerationModifierStride = 8,
};
}
using plasma::Vector;

void Item::addSpirit(int x, int y, int z, int material, int level)
{
    for (int i = 0; i < spiritCount; ++i) {
        if (spirits[i].position == Vector<3, signed char>(Vector<3, int>(x, y, z))) {
            spirits[i].material = material;
            spirits[i].level = level;
            return;
        }
    }
    if (spiritCount < maxSpiritCount()) {
        spirits[spiritCount].position = Vector<3, int>(x, y, z);
        spirits[spiritCount].material = material;
        spirits[spiritCount].level = level;
        ++spiritCount;
    }
}

float Item::armor() const
{
    if (category != ItemCategoryChest && category != ItemCategoryShoulder && category != ItemCategoryHands &&
        category != ItemCategoryFeet)
        return 0;
    float scale = 0.5f;
    if (category == ItemCategoryChest)
        scale = 1.0f;
    switch (material) {
    case ItemMaterialSteel: scale *= 1.15f; break;
    case ItemMaterialFilament: scale *= 0.78f; break;
    case ItemMaterialRivet: scale *= 0.93f; break;
    case ItemMaterialMail: scale *= 0.9f; break;
    case ItemMaterialLight:
    case ItemMaterialSilk:
        scale *= 0.75f;
        break;
    case ItemMaterialParrot:
    case ItemMaterialLinen:
    case ItemMaterialCotton:
        scale *= 0.85f;
        break;
    case ItemMaterialSaurian:
        scale *= 0.8f;
        break;
    }
    return itemPowerScale(level + spiritCount * 0.1f, rarity) * scale;
}

int Item::cooldown() const
{
    const int dose=remedies::index(*this);
    if(dose>=0)return remedies::doses[dose].drinkMs;
    if (category != ItemCategoryConsumable)
        return 0;
    switch (id) {
    case ConsumableLifePotion:
        return LifePotionCooldownMs;
    default:
        return DefaultConsumableCooldownMs;
    }
}

float Item::critical() const
{
    if (category != ItemCategoryNeck && category != ItemCategoryRing && category != ItemCategoryWeapon &&
        category != ItemCategoryChest && category != ItemCategoryShoulder && category != ItemCategoryHands &&
        category != ItemCategoryFeet)
        return 0;
    float scale = 0.05f;
    if (isTwoHanded() || category == ItemCategoryChest)
        scale = 0.1f;
    float factor = 1.0f - (float)(modifier % ModifierStepCount) / 20.0f;
    if (material == ItemMaterialGold)
        factor += 1.0f;
    float result = itemDamageScale(level, rarity) * scale * factor;
    if (result < 0.001f)
        return 0;
    return result;
}

Vector<4, float> Item::effectColor() const
{
    int count = 0;
    Vector<4, float> result(0, 0, 0, 0);
    for (int i = 0; i < spiritCount; ++i) {
        if (spirits[i].material >= ItemMaterialFireSpirit) {
            ++count;
            result += materialColor(spirits[i].material, Vector<4, float>(1, 1, 1, 1), 1);
        }
    }
    if (count > 0)
        result *= 1.0f / count;
    return result;
}

// 2.2.5 food balance: the base healing (before level and rarity) grows with how many
// ingredients a dish takes, how hard they are to get and whether it needs a station. Before
// this a fieldcraft muffin (a specimen part and a field herb) healed exactly what a one-
// pumpkin muffin did, a guild broth (a trophy and two herbs) what a one-root soup did, and a
// glowcap broth (cave shimmer cap and ginseng) less than a pumpkin hash. The cookie, which no
// recipe makes but bakers sell, healed nothing. Item identities are unchanged, so every dish
// already in a bag simply heals by the new table. See notes225/vendors-recipes.md.
static float baseNourishment(const Item &i)
{
    if (i.category != ItemCategoryConsumable)
        return 0;
    // 2.2.223: a cooking pot's dish carries its own heal tier (CookingPot.h).
    if (cooking::isDish(i)) { cooking::Dish dish; return cooking::unpack(i, dish) ? float(cooking::healOfTier(dish.healTier)) : 0.f; }
    if (angling::dishId(i.id)) {
        // Storm, Lantern koi, Abyss, Sky, Leviathan, Perch, Deepwater char.
        const float fish[]={290,285,310,320,420,245,260};
        return fish[i.id-angling::FirstDish];
    }
    if(int n=glade::find(i);n==glade::Stew || (n>=glade::Ration && n<=glade::Skewer))return n==glade::Stew?340.f:250.f;
    if (const float stew=mycology::nourishment(i); stew>0) return stew; // Mushroom Woods stews
    const int field=fieldcraft::itemIndex(i);
    if (field>=fieldcraft::FirstPattern && field<fieldcraft::Pairs && (field-fieldcraft::FirstPattern)%10==5)
        return 265.0f; // forager's cake: one specimen part, one field herb, campfire
    if (field>=fieldcraft::Pairs && (field-fieldcraft::Pairs)%5==3)
        return 340.0f; // pair broth: two specimen parts, two field herbs, campfire
    constexpr int GuildPattern=0x17610000;
    if (i.id==ConsumableGinsengSoup && i.material==0 && i.modifier>=GuildPattern && i.modifier<GuildPattern+24)
        return 290.0f; // guild meal: a trophy and two gathered herbs, campfire
    switch (i.id) {
    case ConsumableCookie: return 60.0f;           // bought only
    case ConsumablePineappleSlice: return 110.0f;  // one pineapple, no station
    case ConsumablePumpkinMuffin: return 130.0f;   // one pumpkin, campfire
    case ConsumableSnowBerryMash: return 180.0f;   // one cold-country berry, no station
    case ConsumableGinsengSoup: return 200.0f;     // one root, campfire
    case ConsumableMushroomSpit: return 240.0f;    // ground mushroom and onion, campfire
    case ConsumableSavannaHash: return 240.0f;     // pumpkin and onion, campfire
    case ConsumableGlowcapBroth: return 300.0f;    // cave shimmer cap and ginseng, campfire
    case ConsumableVigorTonic: return 260.0f;
    case ConsumableFocusDraught: return 80.0f;
    case ConsumableLifePotion:
    case ConsumableCactusPotion: return 200.0f;
    }
    return 0;
}

float Item::effectValue() const
{
    const int dose=remedies::index(*this);
    if(dose>=0 && !(category==ItemCategoryConsumable && angling::dishId(id)))
        return itemPowerScale(level,rarity)*remedies::doses[dose].hp;
    const float base=baseNourishment(*this);
    return base>0 ? itemPowerScale(level,rarity)*base : 0;
}

bool Item::fitsClass(int classType) const
{
    switch (category) {
    case ItemCategoryFormula: {
        Item result = *this;
        result.category = formulaCategory;
        result.formulaCategory = ItemCategoryNone;
        if (result.category == ItemCategoryFormula)
            return true;
        return result.fitsClass(classType);
    }
    case ItemCategoryWeapon:
        if (classType == ClassRunekeeper)
            return id == WeaponMace || id == WeaponStaff;
        switch (id) {
        case WeaponDagger:
        case WeaponFist:
        case WeaponLongsword:
            return classType == ClassRogue;
        case WeaponBow:
        case WeaponCrossbow:
        case WeaponBoomerang:
        case WeaponArrows:
            return classType == ClassRanger;
        case WeaponStaff:
        case WeaponWand:
        case WeaponBracelet:
            return classType == ClassMage;
        case WeaponSword:
        case WeaponAxe:
        case WeaponMace:
        case WeaponShield:
        case WeaponGreatsword:
        case WeaponGreataxe:
        case WeaponGreatmace:
            return classType == ClassWarrior;
        }
        break;
    case ItemCategoryChest:
    case ItemCategoryHands:
    case ItemCategoryFeet:
    case ItemCategoryShoulder:
        switch (material) {
        case ItemMaterialSteel: return classType == ClassWarrior;
        case ItemMaterialFilament: return classType == ClassMage || classType == 5;
        case ItemMaterialRivet: return classType == ClassRogue;
        case ItemMaterialMail: return classType == ClassRanger;
        case ItemMaterialIron:
        case ItemMaterialObsidian:
        case ItemMaterialSaurian:
        case ItemMaterialIce:
            return classType == ClassWarrior;
        case ItemMaterialParrot:
        case ItemMaterialLinen:
            return classType == ClassRanger || classType == ClassRunekeeper;
        case ItemMaterialLight:
        case ItemMaterialSilk:
            return classType == ClassMage;
        case ItemMaterialCotton:
            return classType == ClassRogue;
        }
        break;
    }
    return true;
}

float Item::hp() const
{
    if (category != ItemCategoryWeapon && category != ItemCategoryChest && category != ItemCategoryShoulder &&
        category != ItemCategoryHands && category != ItemCategoryFeet)
        return 0;
    float scale = 0.5f;
    if (category == ItemCategoryChest)
        scale = 1.0f;
    float factor = 1.0f - (float)((modifier * HpRegenerationModifierStride) % ModifierStepCount) / 20.0f + 1.0f;
    switch (material) {
    case ItemMaterialIron:
        factor += 1.0f;
        break;
    case ItemMaterialLinen:
        factor += 0.5f;
        break;
    case ItemMaterialCotton:
        factor += 0.75f;
        break;
    }
    return itemPowerScale(level + spiritCount * 0.1f, rarity) * 5.0f * scale * factor;
}
// Item light palette: ordinary/undead candle and shimmer-mushroom RGB emission; other items emit
// no light.
Vector<3, float> Item::lightColor() const
{
    switch (category) {
    case ItemCategoryCandle:
        switch (id) {
        case CandleItemCandle:
            return Vector<3, float>(0.6f, 0.6f, 0.2f);
        case CandleItemUndead:
            return Vector<3, float>(0.0f, 0.6f, 0.2f);
        }
        break;
    case ItemCategoryMaterial:
        switch (id) {
        case MaterialItemShimmerMushroom:
            return Vector<3, float>(0.1f, 0.3f, 0.3f);
        }
        break;
    }
    return Vector<3, float>(0.0f, 0.0f, 0.0f);
}

// Cpp; cases confirmed by alpha's jump table. Material tint palette: RGB plus alpha; spirit
// entries also brighten with glow and inherit tint alpha.
plasma::Vector<4, float> materialColor(int material, const plasma::Vector<4, float> &tint, float glow)
{
    switch (material) {
    case ItemMaterialIron:
        return plasma::Vector<4, float>(0.7f, 0.7f, 0.7f, 1.0f) * tint;
    case ItemMaterialGold:
        return plasma::Vector<4, float>(1.0f, 0.7f, 0.2f, 1.0f) * tint;
    case ItemMaterialSilver:
        return plasma::Vector<4, float>(0.8f, 0.8f, 0.85f, 1.0f) * tint;
    case ItemMaterial3:
        return plasma::Vector<4, float>(0.5f, 0.5f, 0.5f, 1.0f) * tint;
    case ItemMaterialObsidian:
        return plasma::Vector<4, float>(0.1f, 0.1f, 0.1f, 1.0f) * tint;
    case ItemMaterialBone:
        return plasma::Vector<4, float>(0.9f, 0.9f, 0.9f, 1.0f) * tint;
    case ItemMaterialWood:
        return plasma::Vector<4, float>(0.4f, 0.3f, 0.2f, 1.0f) * tint;
    case ItemMaterialFireSpirit:
        return Vector<4, float>(1.0f, 0.5f, 0.1f, glow + tint[3]) * (glow * 0.5f + 1.0f);
    case ItemMaterialUnholySpirit:
        return Vector<4, float>(0.3f, 1.0f, 0.5f, glow + tint[3]) * (glow * 0.5f + 1.0f);
    case ItemMaterialIceSpirit:
        return Vector<4, float>(0.3f, 0.5f, 1.0f, glow + tint[3]) * (glow * 0.5f + 1.0f);
    case ItemMaterialWindSpirit:
        return Vector<4, float>(0.8f, 0.8f, 1.0f, glow + tint[3]) * (glow * 0.5f + 1.0f);
    default:
        return plasma::Vector<4, float>(0.5f, 0.5f, 0.5f, 1.0f) * tint;
    }
}

int Item::maxSpiritCount() const
{
    if (isTwoHanded())
        return SpiritCapacity;
    return SpiritCapacity / 2;
}

int Item::price() const
{
    if(auto k=vigil::goods::identify(*this);k!=vigil::goods::None)return vigil::goods::book[k].price;
    if (category==ItemCategoryMaterial && id>=MaterialArtifactSeal && id<=MaterialRestoredArtifact) {
        const int appraisal[]={6,8,10,28};
        return appraisal[id-MaterialArtifactSeal];
    }
    int star=sky::relicIndex(*this);
    if(star>=0) return star==sky::Meridian?155:24+star*8;
    if(int n=glade::find(*this);n>=0)return glade::price(n);
    if(const int mushroom=mycology::price(*this);mushroom>0) return mushroom;
    if(const int potion=elixir::price(*this);potion>0) return potion; // patch 748 (ElixirItems.h)
    int field=fieldcraft::itemIndex(*this);
    if(field>=0) {
        if(field<fieldcraft::Count) return 4+field/10+field%10;
        if(field<fieldcraft::FirstPattern) return 2+field-fieldcraft::Herb;
        return (field>=fieldcraft::Pairs?44:19)+int(level)*3;
    }
    // Guild goods, trophies, ore and gems used to sell for a copper or two.
    if(const int found=loot::tradeValue(*this);found>0) return found;
    if(wollay::campTool(*this,wollay::CampKit))return 64;
    if(wollay::campTool(*this,wollay::ReedPipe))return 12;
    if(wollay::campTool(*this,lifeway::LuteItem))return 180; // 2.2.39 (Lifeways.h)
    if(wollay::campTool(*this,lifeway::DrumItem))return 60;
    if (category==ItemCategorySpecial && id==angling::ReedRod) return 16;
    if (category==ItemCategoryMaterial && id==angling::GlowPaste) return 2;
    if (category==ItemCategoryMaterial && angling::caughtSpecies(id)>=0) {
        const int premiums[]={4,3,4,5,6,1,2};
        return (std::max)(2,int((std::min)(modifier,900u))*premiums[angling::caughtSpecies(id)]/5);
    }
    // 2.2.6 (recipe-discovery): a written lesson for a dish or remedy (the cook's and apothecary's
    // Formula items, SettlementCounters.inl) costs ten servings of what it teaches, at least 30
    // copper. Alpha's own gear formulas keep Alpha's price below.
    if (category == ItemCategoryFormula && formulaCategory == ItemCategoryConsumable) {
        Item dish = *this;
        dish.category = ItemCategoryConsumable;
        dish.formulaCategory = ItemCategoryNone;
        return (std::max)(30, dish.price() * 10);
    }
    // 2.2.5: food and remedies are priced by what they restore (2 copper per 100 HP at the
    // item's level and rarity), so a better dish costs and sells for more than a plain one.
    // Before, every consumable cost the same 0.2 x power (2 copper at level 1).
    // 2.2.223: a pot dish is worth what it restores and a little for each effect it gives.
    if (cooking::isDish(*this)) {
        cooking::Dish dish;
        if (!cooking::unpack(*this, dish)) return 1;
        return (std::max)(1, int(effectValue() * 0.02f) + 3 * (dish.potency[0] + dish.potency[1]));
    }
    if (category == ItemCategoryConsumable && id != ConsumableBomb) {
        const float restores = effectValue();
        if (restores > 0)
            return (std::max)(1, (int)(restores * 0.02f));
    }
    float scale = 0.2f;
    switch (category) {
    case ItemCategoryWeapon:
    case ItemCategoryChest:
        scale = 2.0f;
        break;
    case ItemCategoryShoulder:
    case ItemCategoryNeck:
        scale = 1.5f;
        break;
    case ItemCategoryHands:
    case ItemCategoryFeet:
    case ItemCategoryRing:
        scale = 1.0f;
        break;
    case ItemCategorySpecial:
        scale = 100.0f;
        break;
    }
    if (isTwoHanded())
        scale *= 2.0f;
    if ((int)(itemPowerScale(level, rarity) * 10.0f * scale) < 1)
        return 1;
    return (int)(itemPowerScale(level, rarity) * 10.0f * scale);
}

float Item::regeneration() const
{
    if (category != ItemCategoryWeapon && category != ItemCategoryChest && category != ItemCategoryShoulder &&
        category != ItemCategoryHands && category != ItemCategoryFeet)
        return 0;
    float scale = 0.1f;
    if (category == ItemCategoryChest)
        scale = 0.2f;
    float factor = (float)((modifier * HpRegenerationModifierStride) % ModifierStepCount) / 20.0f;
    switch (material) {
    case ItemMaterialLinen:
        factor += 0.5f;
        break;
    case ItemMaterialCotton:
        factor += 1.0f;
        break;
    }
    return itemPowerScale(level + spiritCount * 0.1f, rarity) * scale * factor;
}

void Item::removeSpirit(int x, int y, int z)
{
    for (int i = 0; i < spiritCount; ++i) {
        if (Vector<3, int>(x, y, z) == Vector<3, int>(spirits[i].position)) {
            for (; i < spiritCount - 1; ++i)
                spirits[i] = spirits[i + 1];
            --spiritCount;
            return;
        }
    }
}

float Item::regenerationValue() const
{
    if (category != ItemCategoryConsumable)
        return 0;
    if (angling::dishId(id)) return itemDamageScale(level,rarity)*(id==angling::FirstDish+angling::Leviathan?3.f:1.5f);
    switch (id) {
    case ConsumableGlowcapBroth:
        return itemDamageScale(level, rarity) * 2.5f;
    case ConsumableGinsengSoup:
    case ConsumableMushroomSpit:
        return itemDamageScale(level, rarity) * 1.5f;
    }
    return 0;
}

float Item::resistance() const
{
    if (category != ItemCategoryChest && category != ItemCategoryShoulder && category != ItemCategoryHands &&
        category != ItemCategoryFeet)
        return 0;
    float scale = 0.5f;
    if (category == ItemCategoryChest)
        scale = 1.0f;
    switch (material) {
    case ItemMaterialIron:
    case ItemMaterialParrot:
        scale *= 0.85f;
        break;
    case ItemMaterialLinen:
    case ItemMaterialCotton:
        scale *= 0.75f;
        break;
    }
    return itemPowerScale(level + spiritCount * 0.1f, rarity) * scale;
}

float Item::shininess() const
{
    if (category == ItemCategoryNone)
        return 0;
    if (category==ItemCategoryChest && material==ItemMaterialSteel)return .34f;
    if (category==ItemCategoryChest && material==ItemMaterialMail)return .18f;
    if (material == ItemMaterialIron || material == ItemMaterialGold || material == ItemMaterialSilver ||
        material == ItemMaterialIce)
        return 1;
    return 0;
}

float Item::tempo() const
{
    if (category != ItemCategoryNeck && category != ItemCategoryRing && category != ItemCategoryWeapon &&
        category != ItemCategoryChest && category != ItemCategoryShoulder && category != ItemCategoryHands &&
        category != ItemCategoryFeet)
        return 0;
    float scale = 0.1f;
    if (isTwoHanded() || category == ItemCategoryChest)
        scale = 0.2f;
    float factor = (float)(modifier % ModifierStepCount) / 20.0f;
    if (material == ItemMaterialSilver)
        factor += 1.0f;
    float result = itemDamageScale(level, rarity) * scale * factor;
    if (result < 0.001f)
        return 0;
    return result;
}
// Item-label RGBA palette: category overrides followed by rarity colors; red marks an unrecognized
// rarity.
Vector<4, float> Item::textColor() const
{
    if (category == ItemCategoryQuestItem)
        return Vector<4, float>(0.5f, 0.5f, 0.5f, 1);
    if (category == ItemCategoryPlatinumCoin)
        return Vector<4, float>(0.5f, 0.1f, 1, 1);
    if (category == ItemCategoryManaCube)
        return Vector<4, float>(0.2f, 0.5f, 1, 1);
    return rarityColor(rarity);
}

Vector<4, float> rarityColor(int rarity)
{
    switch (rarity) {
    case ItemRarityWhite:
        return Vector<4, float>(1, 1, 1, 1);
    case ItemRarityGreen:
        return Vector<4, float>(0, 1, 0, 1);
    case ItemRarityBlue:
        return Vector<4, float>(0.25f, 0.25f, 1, 1);
    case ItemRarityPurple:
        return Vector<4, float>(0.5f, 0, 1, 1);
    case ItemRarityYellow:
        return Vector<4, float>(1, 1, 0, 1);
    default:
        return Vector<4, float>(1, 0, 0, 1);
    }
}

void Item::varyLevel(float variation, bool increase)
{
    if (level < 2)
        return;
    float fraction = levelBonus(level) - variation;
    if (fraction <= 0) {
        level = 1;
        return;
    }
    int minimum = (int)levelFromBonus(fraction);
    int maximum = level;
    if (minimum < 1)
        minimum = 1;
    if (increase) {
        float upper = levelBonus(maximum) + variation;
        if (upper > 0.9999f)
            upper = 0.9999f;
        maximum = (int)levelFromBonus(upper);
    }
    level = minimum + rand() % (maximum - minimum + 1);
}

float Item::weaponDamage() const
{
    if (category != ItemCategoryWeapon)
        return 0;
    float bonus = spiritCount * 0.1f;
    switch (id) {
    case WeaponDagger:
    case WeaponFist:
        return itemPowerScale(level + bonus, rarity) * 2.0f;
    case WeaponLongsword:
        return itemPowerScale(level + bonus, rarity) * 4.0f;
    case WeaponShield:
        return itemPowerScale(level + bonus, rarity) * 2.0f;
    }
    if (isTwoHanded())
        return itemPowerScale(level + bonus, rarity) * 8.0f;
    return itemPowerScale(level + bonus, rarity) * 4.0f;
}
}
