#pragma once
#include "cube/ItemIds.h"
#include "cube/WollayLands.h"
#include <array>

namespace cube::wollay {
struct TradeLot { int item,material,count; };
inline std::array<TradeLot,5> tradingCargo(Biome biome) {
    std::array<TradeLot,5> lots={{{MaterialItemLog,ItemMaterialWood,8},{MaterialItemFiber,ItemMaterialPlant,8}}};
    switch(biome) {
    case Savanna:
        lots[2]={MaterialItemCapsule,ItemMaterialCotton,6};lots[3]={MaterialItemYarn,ItemMaterialCotton,3};lots[4]={MaterialItemPricklyPear,0,4};break;
    case DeadLands:
        lots[2]={MaterialItemNugget,ItemMaterialIron,6};lots[3]={MaterialItemNugget,ItemMaterialSilver,3};lots[4]={MaterialItemFlask,ItemMaterialGlass,4};break;
    case Swamp:
        lots[2]={MaterialItemGinsengRoot,0,6};lots[3]={MaterialItemMushroom,0,4};lots[4]={MaterialItemFlask,ItemMaterialGlass,4};break;
    case Mushroom:
        lots[2]={MaterialItemShimmerMushroom,0,6};lots[3]={MaterialItemMushroom,0,5};lots[4]={MaterialItemYarn,ItemMaterialLinen,3};break;
    default:
        lots[2]={MaterialItemNugget,ItemMaterialIron,5};lots[3]={MaterialItemYarn,ItemMaterialLinen,3};lots[4]={MaterialItemGinsengRoot,0,4};break;
    }
    return lots;
}
constexpr int CargoSampleTag=0x54524400;
inline bool cargoDisplay(int tag) {return (tag&~7)==CargoSampleTag && (tag&7)<=int(Mushroom);}
inline const wchar_t *cargoDescription(Biome biome) {
    switch(biome) {
    case Savanna:return L"The carts brought cotton, yarn and prickly pears.";
    case DeadLands:return L"The carts brought iron, silver and glass flasks.";
    case Swamp:return L"The carts brought ginseng, mushrooms and glass flasks.";
    case Mushroom:return L"The carts brought shimmer caps, mushrooms and linen yarn.";
    default:return L"The carts brought iron, linen yarn and ginseng.";
    }
}
}
