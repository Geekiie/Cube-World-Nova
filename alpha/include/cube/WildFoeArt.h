#pragma once
#include "cube/CrownbackFooting.h"
#include "cube/FrontierEncounters.h"
#include "cube/RoadAmbush.h"
#include "cube/WildStories.h"
#include "cube/WildCamps.h"
#include "cube/VigilRosterArt.h"
#include "cube/Zone.h"
#include "cube/Spawn.h"
#include <cstring>

namespace cube::wild_art {
using namespace vigil::art::crests;
using vigil::art::Pigment;
using vigil::art::Clay;
struct Attire {Pair growth{};int region=0;bool chief=false;};

// WildPlaceKinds.inl order. A stronghold's animal residents wear their
// local growth on the shell. Its people carry the tools of the place.
struct Place { Pair master,band; };
inline constexpr Place places[]={
    {{Spire,Grate},{Helm,Collar}}, {{Branch,Thorns},{Buds,Fern}},
    {{Crown,Links},{Visor,Links}}, {{Quartz,Cairn},{Spike,Shale}}, {{Pins,Conk},{Pins,Buds}},
    {{Tines,Branch},{Holly,Husk}}, {{Fern,Spire},{Hood,Thorns}},
    {{Crescent,Links},{Tuft,Lantern}}, {{Branch,Conk},{Fins,Buds}}, {{Feather,Pennant},{Feather,Fern}},
    {{IceFan,Sleet},{Sleet,Quills}}, {{Tricorn,IceFan},{Hood,Sleet}},
    {{Sleet,Tines},{Sleet,Shale}}, {{Spire,IceFan},{Husk,IceFan}}, {{Helm,Ivory},{Hood,Ivory}},
    {{Crown,Sun},{Helm,Scroll}}, {{Turban,Pennant},{Turban,Links}},
    {{Comb,Shale},{Spur,Shale}}, {{Turban,Crescent},{Feather,Flask}}, {{Spire,Sun},{Tines,Scroll}},
    {{Crown,Bracken},{Hood,Bracken}}, {{Crown,Fins},{Tuft,Fins}},
    {{Bracken,Conk},{Buds,Flukes}}, {{Hood,Flask},{Husk,Pollen}}, {{Feather,Shell},{Braid,Shell}},
    {{Horns,Pennant},{Tuft,Wingnuts}}, {{Cairn,Quartz},{Spur,Quartz}},
    {{Scythe,Ember},{Comb,Ember}}, {{Watch,Visor},{Helm,Links}}, {{Helm,Lantern},{Visor,Grate}},
    {{Helm,Gear},{Ember,Gear}}, {{Coal,Clinker},{Comb,Clinker}},
    {{Spire,Coal},{Hood,Coal}}, {{Ivory,Grate},{Husk,Ivory}}, {{Quartz,Ember},{Coal,Spike}},
    {{EarTuft,Ivory},{Tuft,Tines}}, {{Sail,Ivory},{Comb,Husk}},
    {{Tricorn,Scroll},{Braid,Links}}, {{Visor,Pennant},{Husk,Collar}}, {{Horns,Sun},{Watch,Husk}},
    {{Crown,Conk},{Antennae,Husk}}, {{Pins,Morel},{Pins,Pollen}},
    {{Morel,Pollen},{Conk,Buds}}, {{Hood,Conk},{Husk,Conk}}, {{Tines,Morel},{Buds,Morel}},
    {{Flukes,Blossom},{Fins,Fern}}, {{Watch,Cairn},{Feather,Shale}},
    {{Branch,Blossom},{Buds,Bracken}}, {{Bracken,Spire},{Holly,Thorns}}, {{Crown,Blossom},{Hood,Blossom}}
};
static_assert(sizeof(places)/sizeof(*places)==50);

// FrontierEncounters.h, in the order of the six trails of each country.
// Both name AND the native species must match. A player or pet with the
// same name never passes the outer hostility and native spawn checks.
inline constexpr Pair captains[]={
    {Tuft,Husk},{Branch,Cairn},{Horns,Bracken},{Thorns,Fern},{Tines,Husk},{Horns,Buds},
    {Mace,Shale},{Ivory,Comb},{Quartz,Coal},{Comb,Shale},{Spike,Cairn},{Tines,Sleet},
    {EarTuft,Fern},{Tuft,Buds},{Scythe,Branch},{Holly,Fern},{Branch,Bracken},{Horns,Blossom},
    {Sleet,IceFan},{Bell,Sleet},{EarTuft,Shale},{Spike,IceFan},{Tines,IceFan},{Spire,Sleet},
    {Braid,Tines},{Crescent,Horns},{Husk,Thorns},{Antennae,Ember},{Ivory,Cairn},{Feather,Sun},
    {Helm,Links},{Quills,Grate},{Coal,Gear},{Scythe,Links},{Ivory,Scroll},{Ember,Sun},
    {Buds,Fins},{Scythe,Flukes},{Bracken,Fern},{Conk,Shale},{Comb,Thorns},{Hood,Lantern},
    {Quartz,Conk},{Morel,Buds},{Ivory,Pollen},{Husk,Pollen},{Tuft,Conk},{Crown,Morel},
    {Blossom,Sleet},{EarTuft,Buds},{Bell,IceFan},{Spike,Blossom},{Tines,Sleet},{Spire,Blossom},
    {Horns,Coal},{EarTuft,Husk},{Clinker,Ember},{Scythe,Branch},{Branch,Husk},{Tines,Ember}
};
static_assert(sizeof(captains)/sizeof(*captains)==10*frontier::Trails);

struct Company {Pair chief;Shape cap,guard,lookout,back;int region;};
inline constexpr Company companies[]={
    {{Feather,Links},Tuft,Helm,Hood,Collar,1},     // goblin camp
    {{Visor,Ivory},Comb,Helm,Watch,Links,6},      // war camp
    {{EarTuft,Tines},Tuft,Quills,Feather,Husk,7}, // den
    {{Feather,Fins},Comb,Sail,Tuft,Fins,9},      // stilt village
    {{Spire,Links},Hood,Visor,Tuft,Grate,10},    // barrow
    {{Branch,Ivory},Buds,Thorns,Fern,Conk,4},    // lair
    {{IceFan,Quills},Tuft,Sleet,Feather,Ivory,2},// frost lodge
    {{Turban,Sun},Braid,Helm,Turban,Scroll,3},   // dune camp
    {{Antennae,Husk},Pins,Spur,Wingnuts,Pollen,8}// hive
};
static_assert(sizeof(companies)/sizeof(*companies)==wildcamps::FactionCount);

inline constexpr Pigment land[]={
    {0x513948,0x9a6641,0xf5d08a,0xe8723f},  // meadow
    {0x37412e,0x748545,0xdab474,0xf67b55},  // forest
    {0x2f3957,0x7199bb,0xc6eff4,0x8beaff},  // ice
    {0x8b4845,0xcd8851,0xffda8b,0x48d8c7},  // sand
    {0x394631,0x678754,0xc4dd86,0xe99aff},  // bog
    {0x363544,0x726880,0xc5bdc4,0x70e8fd},  // mountain
    {0x452e36,0x8c4531,0xf7aa52,0xffde79},  // volcanic
    {0x62352f,0xa7633e,0xeec580,0xf59249},  // savanna
    {0x443450,0x945777,0xee9bbe,0x88ece8},  // mushroom
    {0x284c4b,0x52a06d,0xc1db6d,0xf88c4e},  // rainforest
    {0x382f47,0x74607e,0xd9c3aa,0xa8eea9},  // barrow
    {0x2e4053,0x408092,0x83d6d6,0xf5c575},  // reservoir
    {0x533b58,0x998dba,0xffc8de,0xabebf4}   // frostbloom
};

inline Attire named(int race,const char *name) {
    if(!name[0])return {};
    if(race==RaceBarkBeetle && !std::strncmp(name,"Spore Beetle",16))return {{Antennae,Conk},8};
    if(race==RaceRockling && !std::strncmp(name,"Facet Rockling",16))return {{Quartz,Shale},5};
    if(race==RaceFrog && !std::strncmp(name,"Blue Lake Frog",16))return {{Fins,Buds},11};
    if(race==RaceGolem && !std::strncmp(name,"Foundry Warden",16))return {{Helm,Gear},6,true};
    static constexpr int countries[]={0,3,9,2,7,10,4,8,12,6};
    for(int n=0;n<10;++n)for(int i=0;i<frontier::Trails;++i) {
        const auto &t=frontier::trail(n<8?night::Country(n):night::Meadow,
            n==8?wollay::Frostbloom:n==9?wollay::Emberpine:wollay::NoWildBiome,i);
        if(t.chief==race && !std::strncmp(name,t.name,16))return {captains[n*frontier::Trails+i],countries[n],true};
    }
    return {};
}

inline Attire gallery(int race,bool vault) {
    switch(race){
    case RaceBat:return {{EarTuft,vault?Fins:Husk},vault?11:8};
    case RaceBarkBeetle:return {{Spur,vault?Grate:Conk},vault?11:8};
    case RaceSnoutBeetle:return {{Spike,Buds},8};
    case RaceBlueSlime:return {{Buds,Fins},11};
    case RaceMole:return {{Tuft,Shale},5};
    case RaceInsectGuard:return {{Sail,Links},11};
    case RaceSpitter:return {{Antennae,Flukes},11};
    case RaceCrab:return {{Pins,Shell},11};
    case RaceSeaCrab:return {{Fins,Quartz},11};
    case RaceRockling:return {{Sleet,Shale},11};
    case RaceGolem:return {{IceFan,Quartz},11};
    case RaceSkeleton:return {{Helm,vault?Links:Lantern},vault?11:5};
    case RaceZombie:return {{Hood,Spur},5};
    case RaceCyclops:return {{Helm,Grate},11,true};
    default:return {};
    }
}

inline Pair local(Pair band,int race,int region) {
    // Kit worn by the keep's soldiers becomes natural armour or sensory
    // growth on the wildlife which shares their den.
    switch(race) {
    case RaceBat:return {EarTuft,region==8?Pollen:region==2?Sleet:Tuft};
    case RaceHornet:return {Antennae,region==8?Buds:region==7?Spur:Pollen};
    case RaceFireBeetle:return {Spur,region==5?Coal:Clinker};
    case RaceGreenSlime:case RacePinkSlime:case RaceBlueSlime:
        return {region==8?Conk:Buds,Fins};
    case RaceOnionling:return {region==8?Morel:Blossom,Husk};
    case RaceCrocodile:return {Comb,region==4?Fins:region==9?Flukes:Shale};
    case RaceSpikeCreature:return {Thorns,region==9?Bracken:Quills};
    case RaceSandHorror:return {Spur,Sail};
    case RaceRockling:return {Quartz,region==5?Cairn:Shale};
    case RaceSnowGolem:return {Sleet,IceFan};
    case RaceEmberGolem:return {Clinker,Ember};
    default:return band;
    }
}

inline Attire outfit(const Creature &actor) {
    const auto &d=actor.m_entityData;
    const int tag=d.questZone[2];
    if(wildcamps::actor(tag)) {
        const int n=wildcamps::factionOf(tag),role=wildcamps::roleOf(tag);
        if(n>=wildcamps::FactionCount || role>wildcamps::Chief)return {};
        const auto &c=companies[n];
        if(role==wildcamps::Chief)return {c.chief,c.region,true};
        return {{role==wildcamps::Lookout?c.lookout:role==wildcamps::Guard?c.guard:c.cap,
                 role==wildcamps::Sitter?Collar:c.back},c.region};
    }
    if(ambush::actor(tag)) {
        constexpr Pair kit[]={{Hood,Collar},{Feather,Husk},{Watch,Pennant},{Tuft,Flask},{Visor,Husk},{Braid,Links}};
        int n=ambush::roleOf(tag);
        if(n<=ambush::Robber)return {kit[n],7,n==ambush::Leader};
        return {};
    }
    if(wildstories::actor(tag)) {
        switch(wildstories::roleOf(tag)) {
        case wildstories::Crow:return {{Tuft,Feather},10};
        case wildstories::Goblin:return {{Braid,Collar},1};
        case wildstories::Wolf:return {{EarTuft,Tuft},5};
        case wildstories::Bandit:return {{Hood,Links},7};
        }
        return {};
    }
    if(tag)return {};
    // GalleryStops.inl. Slots 64..127 are reserved to the glade brood.
    if((static_cast<unsigned long long>(actor.m_id)>>48)==0x4741) {
        int i=int(actor.m_id&255);
        return i>=64 && i<128?Attire{}:gallery(d.race,i>=128);
    }
    const auto &s=d.spawnSlot;
    if(s[0]<0 || s[1]<0 || s[2]<0)return {};
    if(d.name[0]) {
        auto front=named(d.race,d.name);
        if(front.growth.head!=Bare)return front;
    }
    // Use the existing immutable home, not the actor's current zone. These
    // sites have untagged native spawns. Do not repurpose the quest field
    // (it controls pursuit range, refresh, dialogue and encounter rules).
    World *world=crown_footing::ground;
    if(!world)return {};
    Zone *z=world->zone(s[0],s[1]);
    if(!z || z->m_wildPlace<0 || z->m_wildPlace>=50 || z->m_wildPlaceFirstSpawn<0 ||
       s[2]<z->m_wildPlaceFirstSpawn || size_t(s[2])>=z->m_spawns.size())return {};
    const auto *post=z->m_spawns[s[2]];
    if(!post || post->race!=d.race || post->creatureId!=actor.m_id || post->spawnRadius!=64.f)return {};
    const auto &site=places[z->m_wildPlace];
    const bool master=d.rarity==ItemRarityPurple && d.name[0];
    const int region=z->m_wildPlace/5;
    return {master?site.master:local(site.band,d.race,region),region,master};
}

inline void dress(const Creature &actor,Sprite *&head,Sprite *&chest) {
    if(actor.m_entityData.hostilityType!=HostilityEnemy)return;
    auto set=outfit(actor);
    if(set.growth.head==Bare || (!head && !chest))return;
    auto decorate=[&](Sprite *&src,Shape what,bool dorsal) {
        const int key=1000+int(what)+ShapeCount*(set.region*4+int(set.chief)*2+int(dorsal));
        src=vigil::art::fitted(src,key,set.chief?7:5,[&](Clay &g,int l,int r,int b,int f,int,int) {
            const int cx=(l+r)/2,cy=dorsal?(3*b+f)/4:(b+f)/2;
            Mount::on(g,cx,cy).sprout(what,land[set.region],set.chief?5:3);
        });
    };
    // A few small species have one combined sprite. Fit the primary
    // feature to whichever joint actually carries that sprite.
    if(head)decorate(head,set.growth.head,false);
    if(chest)decorate(chest,head?set.growth.back:set.growth.head,head!=nullptr);
}
}
