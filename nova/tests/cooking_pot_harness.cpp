// 2.2.223 the cooking pot's rules (include/cube/CookingPot.h), offline: every family of bag item is read as an
// ingredient, many pots are resolved and named, dishes pack into an Item and read back, stray modifiers and
// meal buffs never read as dishes, and the heal stays in Alpha's food range.
// Build: cl /nologo /std:c++17 /EHsc /I<work>\include /I<work>\plasma\include cooking_pot_harness.cpp
#include "cube/CookingPot.h"
#include <cstdio>
#include <cstdlib>
#include <cwchar>
#include <initializer_list>
#include <vector>
using namespace cube;
using namespace cube::cooking;

static int failures = 0;
static void check(bool ok, const char *why) { if (!ok) { std::fprintf(stderr, "FAIL: %s\n", why); ++failures; } }

static Item mat(int id, unsigned modifier = 0, int material = 0) {
    Item i; i.category = ItemCategoryMaterial; i.id = (unsigned char)id; i.modifier = modifier; i.material = (unsigned char)material; return i;
}
static Item eat(int id, unsigned modifier = 0) { Item i; i.category = ItemCategoryConsumable; i.id = (unsigned char)id; i.modifier = modifier; return i; }
static Item pet(int id) { Item i; i.category = ItemCategoryPetFood; i.id = (unsigned char)id; return i; }
static Item field(int n) { return mat(194, raw::FieldMark + unsigned(n)); }
static Item myco(int n) { return mat(194, raw::MycoMark + unsigned(n)); }
static Item game(int kind) { return mat(GameMaterial, unsigned(kind)); }
static Item fish(int id, unsigned cm = 30) { return mat(id, cm); }

static Dish cook(std::initializer_list<Item> items, float roll = 1.f) {
    std::vector<Item> v(items);
    return resolve(v.data(), int(v.size()), roll);
}
static void show(const char *label, const Dish &d) {
    std::wprintf(L"%-34hs -> %-40ls HP %3d", label, name(d).c_str(), healOfTier(d.healTier));
    for (const auto &l : lines(d)) std::wprintf(L" | %ls", l.c_str());
    std::wprintf(L"\n");
}
static bool named(const Dish &d, const wchar_t *expected) { return name(d) == expected; }

int main() {
    // ---- examples from the brief
    Dish d = cook({game(0), game(0)}); show("meat + meat", d);
    check(named(d, L"Meat Skewer") && d.form == Skewer && !d.effect[0], "meat + meat is a meat skewer");
    d = cook({game(0), game(0), mat(164), mat(22)}); show("meat meat clove heartflower", d);
    check(d.form == Skewer && d.effect[0] == Spicy && d.effect[1] == Hearty, "spicy hearty meat skewer");
    check(named(d, L"Spicy Herbed Meat Skewer"), "named after the meat");
    d = cook({fish(94), field(106)}); show("perch + sedge marjoram", d);
    check(named(d, L"Mending Herbed Grilled Perch") || name(d).find(L"Grilled Perch") != std::wstring::npos, "herbed fish");
    check(d.effect[0] == Mending, "marjoram mends");
    d = cook({fish(95), mat(24)}); show("char + frozen heartflower", d);
    check(d.form == Grilled && d.noun == NChar && d.effect[0] == Energizing, "energizing herbed char");
    d = cook({mat(224), mat(170)}); show("berries + honeycomb", d);
    check(d.form == Compote && name(d).find(L"Compote") != std::wstring::npos && d.effect[0] == Energizing, "fruit + sweet is a compote");
    d = cook({mat(MaterialItemMushroom), mat(MaterialItemShimmerMushroom), myco(7)}); show("three mushrooms", d);
    check(d.form == Saute, "mushroom combo is a saute");
    d = cook({mat(MaterialItemClaw), mat(170 + 9)}); show("claw + elm carapace", d);
    check(d.form == Elixir && name(d).find(L"Elixir") != std::wstring::npos, "monster part + insect is an elixir");
    d = cook({mat(MaterialItemClaw), mat(MaterialItemHorn), field(0)}); show("claw horn quarry tooth", d);
    check(d.form == Elixir && d.effect[0] == Mighty && d.potency[0] >= 2, "mighty elixir");
    d = cook({mat(MaterialItemLog), game(0)}); show("log + meat", d);
    check(d.form == Dubious && d.downside == Queasy && !d.effect[0], "nonsense is dubious and queasy");
    d = cook({mat(MaterialItemLog), mat(MaterialItemNugget, 0, ItemMaterialIron)}); show("log + iron nugget", d);
    check(d.form == RockHard && d.downside == Sluggish, "stone and wood are rock-hard");
    d = cook({mat(raw::SunOpal)}); show("sun opal alone", d);
    check(d.form == RockHard && healOfTier(d.healTier) <= 40, "a gem alone is rock-hard");
    d = cook({game(0), mat(raw::SunOpal)}); show("meat + sun opal", d);
    check(d.form == Skewer && d.effect[0] == Lucky && d.potency[0] == 2, "sun opal is an exotic additive");
    d = cook({mat(MaterialItemCrystal), fish(82), mat(222)}); show("crystal storm fish carrot", d);
    check(d.form == Chowder && (d.effect[0] == Hasty || d.effect[0] == Chilly), "chilly / hasty chowder");
    d = cook({eat(ConsumableBomb), game(0)}); show("bomb + meat", d);
    check(named(d, L"Smoky Dubious Food") && d.severity == 3, "a bomb makes smoky dubious food");
    d = cook({mat(MaterialItemWaterFlask)}); show("water", d);
    check(named(d, L"Warm Water"), "water is warm water");
    // ---- forms
    d = cook({game(0), mat(222), mat(MaterialItemPumpkin)}); show("meat carrot pumpkin", d);
    check(d.form == Stew && d.noun == NMeat && d.effect[0] == Hasty, "hasty meat stew");
    d = cook({game(0), game(0), game(0)}); show("three meats", d);
    check(d.form == Roast, "three meats roast");
    d = cook({game(0), game(1), mat(223), mat(222), mat(224)}); show("meat bird corn carrot berry", d);
    check(d.form == Feast, "four kinds is a feast");
    d = cook({game(0), fish(94)}); show("meat + perch", d);
    check(d.form == SurfAndTurf, "surf and turf");
    d = cook({mat(223), mat(MaterialItemWaterFlask)}); show("corn + water", d);
    check(d.form == Porridge, "porridge");
    d = cook({mat(223), game(0)}); show("corn + meat", d);
    check(named(d, L"Meat Pie"), "meat pie");
    d = cook({mat(223), mat(224)}); show("corn + berries", d);
    check(named(d, L"Berry Pie"), "berry pie");
    d = cook({mat(223), field(55)}); show("corn + paper honey", d);
    check(d.form == Cake, "honey cake");
    d = cook({mat(223), mat(150)}); show("corn + vervain", d);
    check(d.form == Flatbread && d.seasoning == Herbed, "herbed corn flatbread");
    d = cook({game(0), mat(221), mat(164)}); show("meat cabbage clove", d);
    check(d.form == Curry, "curry");
    d = cook({fish(83), fish(94), fish(95)}); show("three fish", d);
    check(d.form == Platter, "fish platter");
    d = cook({mat(MaterialItemMushroom), mat(MaterialItemWaterFlask)}); show("mushroom + water", d);
    check(d.form == Soup, "mushroom soup");
    d = cook({mat(221), mat(222)}); show("cabbage + carrot", d);
    check(d.form == Hash, "hash");
    d = cook({mat(MaterialItemPumpkin)}); show("pumpkin", d);
    check(named(d, L"Roasted Pumpkin"), "roasted pumpkin");
    d = cook({mat(221), mat(222), mat(150)}); show("cabbage carrot vervain", d);
    check(d.form == Salad, "salad");
    d = cook({mat(221), mat(220)}); show("cabbage + melon", d);
    check(d.form == Salad, "fruit salad");
    d = cook({mat(220)}); show("melon", d);
    check(named(d, L"Chilly Simmered Melon"), "simmered melon");
    d = cook({mat(220), mat(224)}); show("melon + berries", d);
    check(d.form == Medley, "medley");
    d = cook({mat(220), mat(MaterialItemWaterFlask)}); show("melon + water", d);
    check(d.form == Juice, "juice");
    d = cook({pet(30), pet(74)}); show("two candies", d);
    check(d.form == Candy, "candy");
    d = cook({mat(MaterialItemGinsengRoot), mat(MaterialItemWaterFlask)}); show("ginseng + water", d);
    check(named(d, L"Mending Ginseng Tea"), "ginseng tea");
    d = cook({mat(164), mat(152)}); show("clove + larkspur", d);
    check(d.form == SpicePaste, "spice paste");
    d = cook({eat(ConsumableLifePotion), mat(MaterialItemSoulflower)}); show("life potion + soulflower", d);
    check(d.form == Elixir, "potion + herb is an elixir");
    // ---- every family is accepted (or refused) as expected
    for (int n = 0; n < 110; ++n) check(ingredient(field(n)), "every fieldcraft part and herb");
    for (int n : {0, 1, 2, 3, 4, 5, 6, 7}) check(ingredient(myco(n)), "mushroom woods goods");
    for (int id = 150; id < 192; ++id) check(ingredient(mat(id)), "guild gatherables and trophies");
    for (int id = 82; id <= 86; ++id) check(ingredient(fish(id, 40)), "caught fish keep their length");
    for (int id = 0; id <= 27; ++id) check(ingredient(mat(id)), "alpha materials");
    for (int id = 220; id <= 224; ++id) check(ingredient(mat(id)), "produce");
    for (int id = 0; id <= 9; ++id) check(ingredient(eat(id)), "alpha consumables");
    for (int id = 170; id <= 176; ++id) check(ingredient(eat(id)), "angling dishes");
    for (int id = 204; id <= 207; ++id) check(ingredient(eat(id)), "camp teas");
    check(!ingredient(eat(DishId)), "a pot dish does not go back in the pot");
    check(!ingredient(eat(255)), "mod items stay out");
    check(!ingredient(mat(MaterialItemGinsengRoot, 0x46520001u)), "a freight parcel is never an ingredient");
    check(!ingredient(mat(88, 0x534b0001u)), "a marked relic is never an ingredient");
    { Item w; w.category = ItemCategoryWeapon; check(!ingredient(w), "gear stays out"); }
    { Item p = mat(MaterialItemSpirit, 0, ItemMaterialFireSpirit); p.spiritCount = 1; check(!ingredient(p), "items with spirits stay out"); }
    // ---- packing, stacking, validation
    int packed = 0;
    std::vector<Item> all;
    for (int a = 0; a < 110; a += 7) for (int b = 150; b < 192; b += 5) for (int c : {0, 1, 2}) {
        Item set[3] = {field(a), mat(b), game(c)};
        for (float roll : {0.f, .5f, 1.f}) {
            const Dish x = resolve(set, 3, roll);
            const Item item = pack(x, 12);
            Dish y;
            check(unpack(item, y), "a packed dish reads back");
            check(name(x) == name(y) && effectBits(x) == effectBits(y) && x.healTier == y.healTier && x.perfect == y.perfect, "round trip");
            check(healOfTier(y.healTier) <= 660, "heal in range");
            check(y.duration <= 15 && secondsOfStep(y.duration) <= 1200, "duration in range");
            check(effectBits(y) < (1u << 23), "buff bits fit a float");
            check(float(effectBits(y)) == float(double(effectBits(y))) && unsigned(float(effectBits(y))) == effectBits(y), "exact as a float");
            Item again = pack(x, 12);
            check(again == item, "same pot, same stack");
            check(recipeKey(item) == recipeKey(pack(x, 40)), "the cookbook entry ignores the level");
            ++packed;
            all.push_back(item);
        }
    }
    // Stray modifiers never read as a dish.
    int false_reads = 0;
    for (unsigned m = 0; m < 200000; ++m) {
        Item i = eat(DishId, m * 2654435761u);
        i.formulaCategory = int(m * 40503u & 0x7fffff);
        Dish y; if (unpack(i, y)) ++false_reads;
    }
    check(false_reads < 1200, "the check byte rejects stray values (about 1 in 256 or fewer)");
    // A buff with any bits outside 23 is refused.
    { Dish y; check(!readEffects(1u << 23, y), "too many bits"); check(!readEffects(31u, y), "effect without potency"); }
    // ---- balance: one or two raw items stay near Alpha's single dishes; five rich ones stay under the cap
    check(healOfTier(cook({mat(MaterialItemPumpkin)}).healTier) >= 120 && healOfTier(cook({mat(MaterialItemPumpkin)}).healTier) <= 160, "one pumpkin near the muffin (130)");
    check(healOfTier(cook({game(0), game(0)}).healTier) <= 360, "two meats under a fish feast");
    {
        const Dish big = cook({fish(86), fish(86), fish(86), fish(86), fish(86)});
        show("five leviathans", big);
        check(healOfTier(big.healTier) <= 640 && big.effect[0] == Hearty && big.potency[0] == 3, "capped, hearty 3");
    }
    // ---- downsides and cures
    d = cook({mat(183), mat(MaterialItemMushroom)}); show("grave mycelium + mushroom", d);
    check(d.downside == Sickly, "grave mycelium is sickly");
    d = cook({mat(183), mat(MaterialItemMushroom), mat(162), mat(162)}); show("grave mycelium + feverfew", d);
    check(d.downside == NoDownside, "feverfew soothes it");
    d = cook({myco(3)}); show("puffcap sac alone", d);
    check(d.form == Elixir && d.effect[0] == Soothing && !d.downside, "puffcap is a soothing elixir");
    d = cook({mat(164), mat(164), mat(164), game(1)}); show("three cloves + bird", d);
    check(d.downside == Queasy, "too much spice is queasy");
    d = cook({game(0), game(0), game(0), mat(223), mat(223)}); show("five heavy", d);
    check(d.downside == Leaden, "overstuffed");
    // ---- perfect dishes
    d = cook({game(0), mat(164)}, 0.f); show("perfect spicy skewer", d);
    check(d.perfect && d.potency[0] == 2, "perfection raises the potency");
    check(pack(d, 5).rarity == ItemRarityGreen, "a perfect dish is green");
    d = cook({mat(MaterialItemLog)}, 0.f);
    check(!d.perfect, "no luck saves rock-hard food");
    // ---- remedy share
    check(remedyBits(cook({game(0), mat(164)})) == remedy_bits::Thaw, "spicy thaws");
    check(remedyBits(cook({mat(162), mat(162), mat(162)})) == (remedy_bits::Poison | remedy_bits::Recovery), "soothing tea");
    // ---- three effects fight
    d = cook({mat(164), mat(153), mat(152), game(0)}); show("clove nettle larkspur meat", d);
    check(d.effect[0] && d.potency[0] == 1, "a third effect weakens the rest");
    std::printf("%d dishes packed; %d stray reads in 200000\n", packed, false_reads);
    std::printf(failures ? "FAILED %d\n" : "OK\n", failures);
    return failures ? 1 : 0;
}
