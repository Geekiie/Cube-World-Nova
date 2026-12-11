#pragma once
#include "cube/ServerUpdates.h"
#include "cube/RaceIds.h"
#include <cstring>

namespace cube { namespace legacy {
constexpr int LastLightPage=0x4c535431;
struct NamedPlace {
    char name[16]{};
    int x=0,y=0,z=0,day=0;
    bool valid() const {
        return name[0] && std::memchr(name,0,sizeof(name)) && day>=0 &&
            x>=0 && x<0x1000000 && y>=0 && y<0x1000000 && z>=-1000000 && z<=1000000;
    }
};
using LastLight=NamedPlace;
static_assert(sizeof(LastLight)==32,"Saved companion farewell");
inline ServerUpdates::ScarPassage namedPlacePage(const NamedPlace &leaf,long long player,int seed,int reply) {
    ServerUpdates::ScarPassage e{};
    e.player=player;e.reply=reply;e.worldSeed=seed;e.layer=leaf.day;
    e.position={leaf.x,leaf.y,leaf.z};
    std::memcpy(&e.depth,leaf.name,8);
    std::memcpy(&e.deepest,leaf.name+8,8);
    return e;
}
inline NamedPlace namedPlaceFromPage(const ServerUpdates::ScarPassage &e) {
    NamedPlace leaf;
    std::memcpy(leaf.name,&e.depth,8);
    std::memcpy(leaf.name+8,&e.deepest,8);
    leaf.day=e.layer;leaf.x=int(e.position[0]);leaf.y=int(e.position[1]);leaf.z=int(e.position[2]);
    return leaf;
}
constexpr int VigilPage=0x5649474c;
constexpr int JourneyLifePage=0x4a524e4c, JourneyCompanionPage=0x4a524e43, JourneyPartingPage=0x4a524e50;
// Low five bits are the life ledger. The next byte is the species plus one.
#define NOVA_JOURNAL_COMPANION_STUDY 1
constexpr unsigned JourneyUnnamed=1u<<13;
constexpr unsigned companyDetails(unsigned memories,int species,bool unnamed) {
    return (memories&31u)|(unsigned(species+1)<<5)|(unnamed?JourneyUnnamed:0);
}
constexpr int companySpecies(unsigned details) {return int((details>>5)&255)-1;}
inline bool validCompanyDetails(unsigned details) {
    const int species=companySpecies(details);
    return !(details>>14) && (species<0 || isPet(species)) &&
        (species>=0 || !(details&JourneyUnnamed));
}
inline ServerUpdates::ScarPassage lastLightPage(const LastLight &leaf,long long player,int seed) {
    return namedPlacePage(leaf,player,seed,LastLightPage);
}
inline LastLight lastLightFromPage(const ServerUpdates::ScarPassage &e) {
    return namedPlaceFromPage(e);
}
} }
