#pragma once
#include "cube/WollayLands.h"
#include "cube/RaceIds.h"

namespace cube { namespace wollay {

int faunaSprite(const char *filename, int fallback);

struct Habitat {
    Biome biome;
    int elevation;
    bool nearWater, volcanic, ruins, settlement;
};

inline int encounterSpecies(const Habitat &site, unsigned key)
{
    if (site.settlement) return key % 7 == 0 ? RaceShepherdDog : -1;
    if (site.elevation < -3) return -1;
    if (site.nearWater && site.elevation <= 6) return RaceSeaCrab;
    if (site.elevation < 3) return -1;
    if (site.volcanic) return RaceCinderHart;
    if (site.ruins) return RaceRuneGiant;
    if (site.biome == Savanna) return key & 1 ? RaceMammothCalf : RaceCinderHart;
    if (site.biome == Mushroom) return RaceLumenMoth;
    if (site.biome == DeadLands) return key & 1 ? RaceRuneGiant : RaceMireOracle;
    if (site.biome == Swamp) return RaceMireOracle;
    return site.elevation >= 56 ? RaceDragon : -1;
}

inline bool isReconstructionBoss(int race)
{
    return race == RaceSeaCrab || race == RaceRuneGiant || race == RaceDragon ||
           race == RaceCinderHart || race == RaceMireOracle;
}

} }
