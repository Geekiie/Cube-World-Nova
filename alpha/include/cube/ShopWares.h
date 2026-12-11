#pragma once
// 2.2.8: render-only shop wares. A trade building lays a few of the goods it sells on its counter,
// display table, shelf or outdoor rack as real item models (SpriteManager::itemSprite), kept in
// the zone's render-only display list (Zone::m_guildDisplays), so no saved object index, hover
// target or pickup changes. The item travels in the display's unused38 tag.
#include "cube/Item.h"
#include <algorithm>
#include <array>
#include <map>

namespace cube::wollay::wares {
constexpr int Tag=0x5E000000;
inline bool is(int tag) { return (unsigned(tag)&0xFF000000u)==unsigned(Tag); }
inline int encode(int category,int id,int material) {
    return Tag|((category&63)<<18)|((id&255)<<10)|((material&255)<<2);
}
inline Item item(int tag) {
    Item ware;
    ware.category=static_cast<unsigned char>((tag>>18)&63);
    ware.id=static_cast<unsigned char>((tag>>10)&255);
    ware.material=static_cast<unsigned char>((tag>>2)&255);
    return ware;
}
// Patch 700 (the player, 2026-12-06: "when there's stuff that's on display for shops (if its a display
// stand, not the table that the shopkeep is sitting at) then make it so I can pay for them right
// there. Like it'll show purchase instead of pick-up and show the cost."): a ware on a shop's
// display stand, case, rack, crate, barrel, shelf or yard table carries ForSale in its tag's low
// bit. The client offers it under the crosshair as "Purchase (E)" with its price
// (GameController.cpp stand_purchase) and, once paid for, leaves that place empty until the next
// day's restock. The counter row in front of the keeper stays for show: that is the keeper's trade.
constexpr int ForSale=1;
inline bool forSale(int tag) { return is(tag) && (tag&ForSale); }
// Patch 736 (the player, 2026-12-10, in the armourer's: "it's all just the same iron armor"): a display
// can be one piece of the keeper's own shelf (OrganicFrontage.inl shopWares takes them from the stock
// the keeper sells). The tag has no room for the rest of the piece, so its rarity, level, look
// (modifier) and flags travel in the display's occupantId, marked Whole. A display without the mark
// is the plain kind of thing its tag names.
constexpr long long Whole=1LL<<62;
inline long long pack(const Item &piece) {
    return Whole|(long long)(unsigned)piece.modifier|((long long)(piece.rarity&15)<<32)|
           ((long long)(unsigned short)piece.level<<36)|((long long)piece.flags<<52);
}
inline Item whole(int tag,long long more) {
    Item ware=item(tag);
    if(more&Whole) {
        ware.modifier=(unsigned)(more&0xffffffffLL);
        ware.rarity=static_cast<unsigned char>((more>>32)&15);
        ware.level=static_cast<short>((more>>36)&0xffff);
        ware.flags=static_cast<unsigned char>((more>>52)&255);
    }
    return ware;
}
// The item handed over: the keeper's own piece as it stands, or for a plain display gear and
// remedies at the buyer's level.
inline Item bought(int tag,long long more,int level) {
    Item ware=whole(tag,more);
    if(!(more&Whole) && ware.scalesWithLevel()) ware.level=static_cast<decltype(ware.level)>((std::max)(1,level));
    return ware;
}
// Which way a drawn ware looks. Alpha's worn pieces (chest, shoulders, gloves, boots, amulets, hats)
// are modelled with their front toward the model's +y; a weapon's broad side lies across its x. A
// display's rotation is the quarter turns that bring that side to the customer (OrganicFrontage.inl
// Site::showing); the renderer adds only a slight skew for these, so a stand reads as set out.
inline bool fronted(int category) {
    return category==ItemCategoryWeapon || category==ItemCategoryChest || category==ItemCategoryShoulder ||
           category==ItemCategoryHands || category==ItemCategoryFeet || category==ItemCategoryNeck ||
           category==ItemCategoryHeadgear;
}
using Spot=std::array<long long,3>;
inline std::map<Spot,int> &soldOn() { static std::map<Spot,int> days; return days; }
inline bool sold(const Spot &spot,int day) {
    const auto &days=soldOn();
    const auto found=days.find(spot);
    return found!=days.end() && found->second==day;
}
inline void sell(const Spot &spot,int day) {
    auto &days=soldOn();
    if(days.size()>4096) days.clear();
    days[spot]=day;
}
}

// 2.2.9 (the player: "Shop signs are stuck in the walls ... having a sign with text with the names of
// whatever shop it is outside of the shop would be useful"): each counter hangs a lettered board
// from an oak bracket that projects from its front corner, square to the facade, so it reads
// from down the street. The board is a render-only display (Zone::m_guildDisplays) whose tag
// carries the trade; size[0..1] is the world direction it points out from the wall. The client
// letters it (ShopSignModel.inl) on both faces.
namespace cube::wollay::signs {
constexpr int Tag=0x5D000000;
inline bool is(int tag) { return (unsigned(tag)&0xFF000000u)==unsigned(Tag); }
inline int encode(int trade) { return Tag|(trade&0xFFFF); }
inline int trade(int tag) { return tag&0xFFFF; }
// Up to two short lines per trade (settlement::Shop values; 40 bakery, 41 stable). Each reads as
// the keeper's own trade name (WollayResidents householdShopName) and matches what they sell.
inline int lines(int trade,const wchar_t *&first,const wchar_t *&second) {
    second=nullptr;
    switch(trade) {
    case 5: first=L"FARM";second=L"STALL";return 2;
    case 6: first=L"GENERAL";second=L"STORE";return 2;
    case 7: first=L"HERBALIST";return 1;
    case 8: first=L"APOTHECARY";return 1;
    case 9: first=L"WEAPON";second=L"SMITH";return 2;
    case 10: first=L"ARMOURER";return 1;
    case 11: first=L"TAILOR";return 1;
    case 12: first=L"MATERIALS";return 1;   // logs, fibre and metals
    case 13: first=L"JEWELLER";return 1;
    case 14: first=L"INN";return 1;
    case 15: first=L"IDENTIFIER";return 1;   // 2.2.17: Alpha's identifier (ClassAnalyzer)
    case 40: first=L"BAKERY";return 1;
    case 41: first=L"WAGON";second=L"RIDES";return 2;   // patch 725: the stable is the wagon office
    case 42: first=L"BLACKSMITH";return 1;   // 2.2.11: the ward forge
    // 2.2.15 (CustomizationBench.h): the ward forge with its customization bench; in a market town
    // and up the bench also adapts gear (the artificer's work).
    case 43: first=L"BLACKSMITH";return 1; // The player, 2026-12-06: "This sign should just say blacksmith"
    case 44: first=L"BLACKSMITH";return 1;
    case 45: first=L"MARKET";return 1;       // patch 725: the ward's market canopy (WardSigns.inl)
    case 46: first=L"STABLE";return 1;       // patch 725: the ward stable keeps its name (41 is the wagon office)
    // 2.2.11 (InnRooms.h PlaqueTrade): an inn room's number beside its door.
    case 61: first=L"1";return 1;
    case 62: first=L"2";return 1;
    case 63: first=L"3";return 1;
    case 64: first=L"4";return 1;
    default: first=nullptr;return 0;
    }
}
inline bool plaque(int trade) { return trade>=61 && trade<=64; }
// 2.2.16: the drawn board (ShopSignModel.inl builds and scales it with these): its length along
// size[0..1] and its height down from the bracket (both in blocks), for a board at most limit long
// (size[2], or 3.4). The builders check every course and column the board will cover.
constexpr int SignLineHeight=7, SignMargin=3;
inline bool extent(int trade,float limit,float &length,float &height) {
    const wchar_t *a,*b;
    const int count=lines(trade,a,b);
    if(!count) return false;
    int longest=1;
    auto width=[](const wchar_t *s){ int n=0; while(s && s[n]) ++n; return n*4-1; };
    longest=(std::max)(longest,width(a));
    if(count>1) longest=(std::max)(longest,width(b));
    const float voxels=float(longest+2*SignMargin),tall=float(count*SignLineHeight+4);
    const float voxel=(std::min)(plaque(trade)?1.f/14.f:1.f/9.f,(limit>0.f?limit:3.4f)/voxels);
    length=voxels*voxel;height=tall*voxel+.15f;   // it hangs .15 under the bracket
    return true;
}
// The longest a projecting trade board is made: centred three blocks out from the facade it then
// spans 2.05..4.95, inside the bracket's last three columns.
constexpr float BracketBoard=2.9f;
// 2.2.11: Alpha's scarecrow model standing in a hamlet garden (drawn by ShopSignModel.inl);
// size[0] is its height in blocks.
constexpr int Scarecrow=Tag|80;
}
