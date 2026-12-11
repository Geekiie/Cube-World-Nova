#pragma once
#include "cube/CavernRelief.h"
#include "cube/CreatureRarity.h"

namespace cube { namespace cavern_bands {
// Each row is a terrain family. Its four ecological bands forage at different
// underground shifts. Each band has a distinct lead, follower and scavenger.
// Numbers are local to the ten original named creatures of that habitat.
constexpr int occupants[6][4][3]={
    {{0,2,9},{3,6,8},{5,1,7},{4,2,6}}, // crystal, burrow, roost, salt seep
    {{0,1,8},{3,6,4},{5,7,2},{9,1,2}}, // casting, stack, sump, press
    {{0,6,3},{1,5,7},{4,8,2},{9,5,7}}, // reed edge, shoal, flood plain, weir
    {{0,2,5},{3,6,8},{4,9,5},{1,7,2}}, // root bed, canopy, glade, hollow
    {{0,2,1},{3,6,8},{4,5,7},{9,5,6}}, // hot bed, lantern cap, moss, spore vent
    {{0,2,5},{3,6,8},{1,7,5},{4,9,2}}  // folio, belfry, ink sump, crypt
};
inline int arrival(unsigned geology,int biome,int day,int time,unsigned long long slot) {
    if(biome<0 || biome>=6 || (slot&3u)==0)return -1;
    // Long-term inhabitants retain their original spawn. Passing bands change
    // when the host next creates an absent creature, never while it is alive.
    unsigned group=unsigned(slot/4),shift=unsigned(std::max(0,time))/7200000u;
    unsigned route=caverns::hash(geology,int(group),day);
    int band=int((route+shift)%4u);
    const int visitor=biome*10+occupants[biome][band][(slot&3u)-1];
    // A passing elite (colossus, saurian, wight, warden) leads its band only
    // one visit in its tier's KeepOneIn; otherwise the resident stays.
    if(!rarity::keeps(rarity::ofSpecies(visitor),caverns::hash(route,int(slot&0x7fffffffu),day+int(shift))))return -1;
    return visitor;
}
}}
