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

// Which shops a town keeps. A hamlet has a farm stall and perhaps one more counter, a
// village general goods and usually an herbalist, a market town the everyday trades and a
// city or seat every trade, doubled counters and its region's specialty.
inline int roster(const TownPlan &p,Biome land,int *out,int capacity) {
    int n=0;
    // 2.2.8 (revision 7, the player: "2 supplies sellers right next to each other that sell the same
    // stuff"): a hamlet, village or town keeps one counter of each trade; a city or seat at most
    // two (StreetParcels.h shopFronts puts the second in another quarter). The ward forge already
    // sells weapons and the ward inn keeps rooms, so a weapon counter or street inn counts one more.
    // 2.2.9 (the player: "There also shouldn't be repeat vendors that sell the same things as other
    // vendors"): a city or seat now keeps one counter of each trade too. Every trade's goods are
    // its own (SettlementCounters.inl stockTrade), so a second counter could only repeat the first.
    const bool single=p.compact && p.revision>=7;
    const bool paired=false;
    auto add=[&](int shop){
        if(single || paired) {
            int have=(shop==Weaponsmith || shop==Innhouse) ? 1 : 0;
            for(int i=0;i<n;++i) if(out[i]==shop) ++have;
            if(have>=(single?1:2)) return;
        }
        if(n<capacity) out[n++]=shop;
    };
    const unsigned k=p.key;
    const bool damp=land==Swamp || land==Mushroom;
    const Tier tier=tierOf(p);
    switch(tier) {
    case HamletTier:
        add(FarmStall);
        if(damp) add(Herbalist); else if((k>>3)&1u) add(Grocer);
        break;
    case VillageTier:
        add(Grocer); add(FarmStall);
        if(damp || (k>>4)%3u) add(Herbalist);
        if((k>>6)%3u==0) add(Materials);
        break;
    case TownTier:
        add(Grocer); add(Herbalist); add(Apothecary); add(Materials); add(Tailor);
        if((k>>5)&1u) add(Armourer);
        add(FarmStall);
        break;
    default:
        add(Grocer); add(Apothecary); add(Herbalist); add(Materials); add(Tailor);
        add(Armourer); add(Weaponsmith); add(Jeweller); add(Grocer);
        if(tier==SeatTier) { add(Materials); add(Apothecary); add(Tailor); }
        // A second inn off the square; a seat has a third.
        add(Innhouse);
        if(tier==SeatTier) add(Innhouse);
        break;
    }
    if(tier>=TownTier) {
        // Each country adds its own counter: grain, cotton, iron, swamp remedies or caps.
        const int specialty[]={FarmStall,Tailor,Weaponsmith,Apothecary,Herbalist};
        add(specialty[land]);
    }
    // Keep the first counter of a small place first; shuffle the rest by town.
    for(int i=n-1;i>1;--i) {
        const int j=1+int(landHash(k^0x5409u,i,n)%unsigned(i));
        std::swap(out[i],out[j]);
    }
    // 2.2.17: every Alpha village kept an identifier (House.cpp placed one of each shop variant,
    // the analyzer among them). A revision-7 village, town, city or seat keeps one too, second in
    // the list so it always finds a house (a hamlet has none). Revision 6 is unchanged.
    if(single && tier>=VillageTier && n>0) {
        const int keep=(std::min)(n,capacity-1);
        for(int i=keep;i>1;--i) out[i]=out[i-1];
        out[1]=Identifier;
        n=keep+1;
    }
    return n;
}

// Two storeys are rare in a hamlet and usual in a seat. Every town-and-up shop lives over
// its counter.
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
