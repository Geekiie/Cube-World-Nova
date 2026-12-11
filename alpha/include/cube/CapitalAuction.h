#pragma once
// Patch 731: the auction at a grand capital's exchange (GrandLandmarks.inl lays the court; the host's side
// is src/cube/CapitalAuction.inl). The player, 2026-12-10: "people in the chairs actually bidding and talking like
// an event, items on display, NPCs bid, one wins and collects the item, auction ends at end of day and
// everyone including the stand guy leaves"; the traveler bids by sitting on a bench.
//
// Shared by host and client: the hours, the lots, and what an auction line carries. A line is a guild
// ScenarioLine passage whose move is one of the beats below: deepest the speaker, discoveries the lot and its
// number, anchor the price in copper (patch 739), depth a wording turn.
#include "cube/Item.h"
#include "cube/ItemIds.h"

namespace cube::auction {
constexpr int Hour = 3600000;
constexpr int ArriveAt = 9 * Hour, OpenAt = 10 * Hour, CloseAt = 17 * Hour; // Spawn hours and the sale itself
enum Beat { Open = 30, Present, Bid, Standing, Once, Twice, Sold, Collected, Close, Offer, TravelerBid, TravelerWon, Poor,
            Last = Poor };
inline bool line(int move) { return move >= Open && move <= Last; }
// A sale is heard across its whole court. A line is otherwise heard within a dozen blocks of its speaker and a
// choice strip closes seven and a half blocks from the person it answers, but the auctioneer stands ten to
// thirteen blocks from the benches: on the hidden tour nothing he said was ever shown, and the traveler's bid
// strip shut in the frame it opened. voiceReach is set around the saying of one auction line.
constexpr float Earshot = 46.f;
inline float &voiceReach() { static float reach = 0.f; return reach; }

struct Lot { const wchar_t *name; unsigned char category, id, material, rarity; short price; };
inline const Lot *lots(int &count) {
    static const Lot all[] = {
        {L"a duelist's sword from the old fencing school", ItemCategoryWeapon, WeaponSword, ItemMaterialIron, ItemRarityPurple, 60},
        {L"a knight's greatsword, carried at two sieges", ItemCategoryWeapon, WeaponGreatsword, ItemMaterialIron, ItemRarityPurple, 70},
        {L"a hunter's longbow of mountain yew", ItemCategoryWeapon, WeaponBow, ItemMaterialWood, ItemRarityPurple, 60},
        {L"a court mage's staff", ItemCategoryWeapon, WeaponStaff, ItemMaterialWood, ItemRarityPurple, 60},
        {L"a gold ring from a merchant prince's estate", ItemCategoryRing, 0, ItemMaterialGold, ItemRarityBlue, 40},
        {L"a silver amulet, maker unknown", ItemCategoryNeck, 0, ItemMaterialSilver, ItemRarityBlue, 40},
        {L"a gilded breastplate from the royal armoury", ItemCategoryChest, 0, ItemMaterialGold, ItemRarityPurple, 80},
        {L"a silk court robe", ItemCategoryChest, 0, ItemMaterialSilk, ItemRarityPurple, 70},
        {L"a pair of gilded gauntlets", ItemCategoryHands, 0, ItemMaterialGold, ItemRarityBlue, 50},
        {L"a master's crossbow", ItemCategoryWeapon, WeaponCrossbow, ItemMaterialWood, ItemRarityBlue, 50},
        {L"a pair of gilded boots", ItemCategoryFeet, 0, ItemMaterialGold, ItemRarityBlue, 50},
        {L"a matched pair of daggers", ItemCategoryWeapon, WeaponDagger, ItemMaterialIron, ItemRarityPurple, 55},
        {L"a gold amulet set with a single stone", ItemCategoryNeck, 0, ItemMaterialGold, ItemRarityPurple, 65},
        {L"a warden's shield", ItemCategoryWeapon, WeaponShield, ItemMaterialIron, ItemRarityPurple, 55},
        {L"a longsword out of a hero's tomb", ItemCategoryWeapon, WeaponLongsword, ItemMaterialIron, ItemRarityYellow, 120},
        {L"a silver ring with a royal hallmark", ItemCategoryRing, 0, ItemMaterialSilver, ItemRarityPurple, 60},
        {L"a wizard's wand", ItemCategoryWeapon, WeaponWand, ItemMaterialWood, ItemRarityPurple, 55},
        {L"a pair of gilded shoulder plates", ItemCategoryShoulder, 0, ItemMaterialGold, ItemRarityPurple, 60},
    };
    count = int(sizeof(all) / sizeof(*all));
    return all;
}
inline Item item(int lot, int level, unsigned key) {
    int n = 0; const Lot *all = lots(n);
    const Lot &l = all[(lot % n + n) % n];
    Item it;
    it.category = l.category; it.id = l.id; it.material = l.material; it.rarity = l.rarity;
    it.level = short(level < 1 ? 1 : level); it.modifier = key % 9973u; it.flags = 0;
    return it;
}
inline unsigned pack(int lot, int number) { return unsigned(lot & 255) | unsigned(number & 255) << 8; }
inline int lotOf(unsigned discoveries) { return int(discoveries & 255); }
inline int numberOf(unsigned discoveries) { return int((discoveries >> 8) & 255); }
} // namespace cube::auction
