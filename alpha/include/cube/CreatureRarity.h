// Rarity tiers for every creature that the world can place by itself.
//
// Each species has one tier, chosen from what the animal is: vermin, small
// game and livestock are common; large predators, armed bands and tough
// beasts are uncommon; elite brutes and magical creatures are rare; giants,
// golems, liches and demons are very rare; dragons, titans, wyrms, serpents
// and the other named legends are legendary.
//
// Two helpers apply a tier:
//  * pick(): a weighted choice among a list of candidate races (or catalogue
//    species), from ONE random value. Callers that used `list[rand()%n]`
//    therefore draw the same number of random values as before.
//  * keeps(): a fixed generated slot (a boss site, a disguised lair) stays
//    inhabited only one time in keepOneIn(tier). The caller keeps the slot at
//    zero radius otherwise so saved spawn ordinals never move.
// Both are pure functions of their inputs, identical on client and server.
#pragma once
#include "cube/RaceIds.h"

namespace cube { namespace rarity {
enum Tier { Common, Uncommon, Rare, VeryRare, Legendary, TierCount };

// Relative weight of a candidate in a mixed pick. Legendary creatures are
// never chosen by a generic table; they have their own placement rules.
constexpr unsigned PickWeight[TierCount]={100,30,8,2,0};
// A fixed site of this tier is inhabited one time in N.
constexpr unsigned KeepOneIn[TierCount]={1,2,3,4,8};

constexpr const char *name(Tier t) {
    return t==Common?"common":t==Uncommon?"uncommon":t==Rare?"rare":t==VeryRare?"very rare":"legendary";
}

constexpr Tier ofRace(int race) {
    switch(race) {
    // Legendary: dragons. (Titans, wyrms and serpents are legend roles drawn on
    // other rigs; see ofLegend.)
    case RaceDragon:
        return Legendary;
    // Very rare: giants, golems, liches, demons, oracles.
    case RaceLich: case RaceGolem: case RaceEmberGolem: case RaceSnowGolem: case RaceDarkTroll:
    case RaceHellDemon: case RaceRuneGiant: case RaceMireOracle:
        return VeryRare;
    // Rare: elite brutes and magical creatures.
    case RaceOgre: case RaceMinotaur: case RaceTroll: case RaceYeti: case RaceSaurian: case RaceCyclops:
    case RaceMammoth: case RaceDjinn: case RaceWizard: case RaceWitch: case RaceAnubis: case RaceHorus:
    case RaceJester: case RaceWerewolf: case RaceVampire: case RaceCinderHart: case RaceSeaCrab:
    case RaceFrightener:
        return Rare;
    // Uncommon: large predators, armed bands and tough beasts.
    case RaceWolf: case RacePanther: case RaceCrocodile: case RaceSkullBull: case RaceInsectGuard:
    case RaceRockling: case RaceSkeleton: case RaceGnoll: case RacePolarGnoll: case RaceSandHorror:
    case RaceDevourer: case RaceShark: case RaceMawFish: case RacePiranha: case RaceImp: case RaceSpectrino:
    case RaceSpikeCreature: case RaceInsectoid: case RaceBandit: case RaceMammothCalf: case RaceLumenMoth:
    case RaceHumanMale: case RaceHumanFemale: case RaceElfMale: case RaceElfFemale: case RaceDwarfMale:
    case RaceDwarfFemale: case RaceOrcMale: case RaceOrcFemale: case RaceLizardmanMale: case RaceLizardmanFemale:
    case RaceFrogmanMale: case RaceFrogmanFemale: case RaceUndeadMale: case RaceUndeadFemale:
    case RaceGoblinMale: case RaceGoblinFemale: case RaceNomadMale: case RaceNomadFemale:
    case RaceSylphMale: case RaceSylphFemale: case RaceMermaid: case RaceMerman:
        return Uncommon;
    // Everything else the world places by itself is wildlife, vermin,
    // livestock, slimes, fish and plants.
    default:
        return Common;
    }
}

// The six named legends (legends::Species order): sky whale, castle turtle,
// spirit fox, obsidian wyrm, sleeping hill titan, sounding coil serpent.
constexpr Tier ofLegend(int species) { return species>=0 && species<6?Legendary:Common; }

// The hundred fieldcraft catalogue species (FieldcraftCatalog.h order). The
// tenth animal of most habitats is its elite (colossus, saurian, wight, warden).
constexpr unsigned char SpeciesTier[100]={
    // crystal quarry
    Common,Common,Common,Common,Uncommon,Common,Common,Uncommon,Uncommon,Rare,
    // casting works
    Common,Common,Common,Common,Uncommon,Common,Uncommon,Uncommon,Common,VeryRare,
    // reed water
    Common,Common,Common,Common,Uncommon,Common,Common,Common,Uncommon,Rare,
    // root wood
    Uncommon,Common,Common,Common,Uncommon,Common,Common,Common,Uncommon,Rare,
    // kiln and spore country
    Common,Common,Common,Common,Uncommon,Common,Common,Common,Common,Rare,
    // archive and crypt
    Common,Uncommon,Common,Common,Uncommon,Common,Common,Common,Uncommon,Rare,
    // fen
    Common,Common,Common,Common,Uncommon,Common,Common,Common,Uncommon,Rare,
    // high snow
    Common,Uncommon,Common,Common,Uncommon,Common,Common,Common,Common,VeryRare,
    // dune
    Common,Common,Common,Common,Uncommon,Common,Common,Common,Uncommon,Rare,
    // hedgerow and wildwood
    Common,Common,Common,Common,Uncommon,Uncommon,Common,Common,Uncommon,Rare,
};
constexpr Tier ofSpecies(int index) {
    return index>=0 && index<100?Tier(SpeciesTier[index]):Common;
}

// A well-mixed copy of the roll so neighbouring callers with sequential keys
// do not line up on the same weighted band.
constexpr unsigned mix(unsigned v) {
    v^=v>>16;v*=0x7feb352du;v^=v>>15;v*=0x846ca68bu;v^=v>>16;return v;
}

// Weighted choice among `count` candidates from one random value. Falls back
// to a uniform choice when every candidate is legendary.
template<class TierOf>
inline int pickIndex(int count,unsigned roll,TierOf tierOf) {
    if(count<=0)return -1;
    unsigned total=0;
    for(int i=0;i<count;++i)total+=PickWeight[tierOf(i)];
    if(!total)return int(roll%unsigned(count));
    unsigned at=mix(roll)%total;
    for(int i=0;i<count;++i) {
        const unsigned weight=PickWeight[tierOf(i)];
        if(at<weight)return i;
        at-=weight;
    }
    return count-1;
}
inline int pickRace(const int *races,int count,unsigned roll) {
    const int i=pickIndex(count,roll,[&](int n){return ofRace(races[n]);});
    return i<0?-1:races[i];
}
// One of the ten catalogue species of a habitat (biome*10 .. biome*10+9).
inline int pickSpecies(int biome,unsigned roll) {
    return biome*10+pickIndex(10,roll,[&](int n){return ofSpecies(biome*10+n);});
}

constexpr unsigned keepOneIn(Tier t) { return KeepOneIn[t]; }
// Whether a fixed site of this tier is inhabited, from a per-site hash that
// the caller derives independently of the site's other choices.
constexpr bool keeps(Tier t,unsigned siteHash) { return mix(siteHash)%KeepOneIn[t]==0; }
} }
