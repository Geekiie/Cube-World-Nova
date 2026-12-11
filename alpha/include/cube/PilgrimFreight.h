#pragma once
#include "cube/Item.h"

namespace cube::wollay {
constexpr int CargoMark=0x49000000;
enum Goods { Glass=1,Freight,Drawing,Seal };
struct RoadParcel {
    int item;
    const char *art[2];
    const wchar_t *label[2];
};
inline constexpr RoadParcel roadParcels[]={
    {MaterialItemCrystal,{"alder-glass","reach-glass"},{L"Alder Fold quarry glass",L"Glass Reach quarry glass"}},
    {MaterialItemLog,{"axle-freight","axle-freight"},{L"Bram's stolen freight",L"Bram's stolen freight"}},
    {MaterialItemFiber,{"alder-drawings","reach-drawings"},{L"Alder Fold mason's plans",L"Glass Reach mason's plans"}},
    {MaterialItemOrb,{"alder-charter","reach-charter"},{L"Alder Fold's sealed charter",L"Glass Reach's sealed charter"}}
};
inline const RoadParcel *signedRoadParcel(int category,int item,int stamp) {
    const int kind=stamp&15;
    if(category!=ItemCategoryMaterial || (stamp&0xff000000)!=CargoMark || kind<Glass || kind>Seal)return nullptr;
    const auto &parcel=roadParcels[kind-1];
    return item==parcel.item?&parcel:nullptr;
}
}
