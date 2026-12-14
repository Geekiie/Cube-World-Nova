#pragma once
#include "cube/WollayLands.h"
#include <algorithm>

// Settlement tiers for worlds created at revision 6 ("relief", 2.2.4) or later
// (m_marketTerritories>=6). The tier is a pure function of the town's record (size and
// key), so the client, the server and both zones of a straddling house always agree. Older
// worlds, including 2.2.3's revision-5 worlds, keep the untiered towns they were generated with.
namespace cube::wollay::settlement {
constexpr int TieredRevision=6;
enum Tier { HamletTier, VillageTier, TownTier, CityTier, SeatTier };

inline bool tiered(const TownPlan &p) { return p.compact && p.revision>=TieredRevision; }
inline Tier tierOf(const TownPlan &p) {
    switch(p.size) {
    case wollay::Village: return (p.key>>9)%5<2 ? HamletTier : VillageTier;
    case wollay::TradingVillage: return TownTier;
    case wollay::City: return CityTier;
    default: return SeatTier;
    }
}

// Household shop trades (worlds at TieredRevision+). The values continue orders::DoorTrade (0..4) in the low byte
// of a household's quest tag.
// Innhouse is a city's or seat's second (or third) inn on a street lot, built as an inn.
// 2.2.17 (the player: "Oh I got leftovers. There needs to be identifiers in the town."): Identifier is
// Alpha's identifier house (House.cpp HouseVariantAnalyzer, ClassAnalyzer) as a revision-7 counter.
enum Shop { NoShop=-1, FarmStall=5, Grocer, Herbalist, Apothecary, Weaponsmith, Armourer, Tailor, Materials, Jeweller, Innhouse, Identifier, ShopEnd };
inline bool isShop(int trade) { return trade>=FarmStall && trade<ShopEnd; }

// The central ward already has an inn, a working weaponsmith, a bakery and a stable.
// Give each remaining trade a single address. Shops outrank regional preferences.
inline int roster(const TownPlan &,Biome,int *out,int capacity) {
    constexpr int trades[]={Grocer,Identifier,Armourer,Materials,Tailor,Apothecary,Herbalist,Jeweller,FarmStall};
    int count=0;
    for(int trade:trades) {
        if(count>=capacity)break;
        out[count++]=trade;
    }
    return count;
}

inline int storeys(const TownPlan &p,unsigned seed,bool shop) {
    if(!tiered(p)) return 1;
    const unsigned r=(seed>>21)%10u;
    switch(tierOf(p)) {
    case HamletTier: return 1;
    case VillageTier: return r==0 && !shop ? 2 : 1;
    case TownTier: return shop || r<4 ? 2 : 1;
    case CityTier: return shop || r<6 ? 2 : 1;
    default: return shop || r<8 ? 2 : 1;
    }
}

// A seeded, smooth relief over the town's house lots, in whole blocks above the street.
// Neighbouring lots on a 40-block lattice rise together, so a street reads as a slope with
// terraced plinths rather than a pad. Small places stay lower.
inline int plinth(const TownPlan &p,int u,int v) {
    if(!tiered(p)) return 0;
    const Tier tier=tierOf(p);
    const int top=tier==HamletTier ? 1 : tier==VillageTier ? 2 : 3;
    constexpr int Cell=40;
    const int cu=u>=0 ? u/Cell : -1-((-1-u)/Cell), cv=v>=0 ? v/Cell : -1-((-1-v)/Cell);
    const int fu=u-cu*Cell, fv=v-cv*Cell;
    auto corner=[&](int a,int b){ return int(landHash(p.key^0x7e11u,cu+a,cv+b)&255u); };
    const int south=corner(0,0)*(Cell-fu)+corner(1,0)*fu, north=corner(0,1)*(Cell-fu)+corner(1,1)*fu;
    const int value=(south*(Cell-fv)+north*fv)/(Cell*Cell);
    return std::clamp(value*(top+2)/256-1,0,top);
}
}
