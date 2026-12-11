#pragma once
// Patch 712 (the player: "all enemies need to have a set minimum level based on what they'd be expected to be
// difficulty-wise (this changing based on world difficulty) like I fought a crocodile and it was level 1 which felt
// really weird. Something that big and tough shouldn't have a level that low"): every kind of enemy has a least
// level. A land's or a floor's own level stands wherever it is higher; where it is lower, the creature is raised to
// its kind's least level when the host first thinks for it (FoeTactics.inl active), keeping its share of health.
//                  Story  Normal  Hard  Brutal
//   least level     x.5     x1    x1.35  x1.75   (rounded, never under 1)
// Floor keepers, legends and the other set-piece bosses keep the levels their fights were built for.
#include "cube/RaceIds.h"

namespace cube { namespace foe_floor {
// The least level of an Alpha kind on a Normal world.
inline int ofRace(int race)
{
    switch (race) {
    case RaceWolf: case RaceHornet: case RaceSkeleton: case RaceZombie: case RaceBandit: case RaceGnoll:
    case RacePolarGnoll: case RaceSpikeCreature: case RaceSpitter: case RaceBiter: case RaceBat: case RaceCrab:
    case RaceSeaCrab: case RacePiranha: case RaceBarkBeetle: case RaceFireBeetle: case RaceSnoutBeetle:
    case RaceLemonBeetle: case RaceImp: case RacePlantCreature:
        return 2;
    case RaceTurtle: case RacePanther: case RaceLizardmanMale: case RaceLizardmanFemale: case RaceInsectoid:
    case RaceInsectGuard: case RaceSkullBull: case RaceFrightener: case RaceSandHorror: case RaceWizard:
    case RaceWitch: case RaceHorus: case RaceMawFish: case RaceJester:
        return 3;
    case RaceCrocodile: case RaceDevourer: case RaceAnubis: case RaceDjinn: case RaceSpectrino:
        return 4;
    case RaceWerewolf: case RaceVampire: case RaceShark:
        return 5;
    case RaceOgre: case RaceMinotaur: case RaceYeti: case RaceMammoth:
        return 6;
    case RaceTroll: case RaceGolem: case RaceSnowGolem: case RaceSaurian:
        return 7;
    case RaceDarkTroll: case RaceEmberGolem: case RaceCyclops:
        return 8;
    case RaceLich:
        return 9;
    case RaceRuneGiant: case RaceHellDemon:
        return 10;
    case RaceDragon:
        return 12;
    default:
        return 1;
    }
}
// A dungeon roster kind with a body of its own: by its girth, and its rank (1 elite, 2 mini-boss).
inline int ofBody(float girth, int rank)
{
    const int size = girth < 1.3f ? 1 : girth < 1.9f ? 2 : girth < 2.6f ? 3 : girth < 3.4f ? 4 : 5;
    return size + (rank >= 2 ? 3 : rank == 1 ? 1 : 0);
}
// The world's difficulty: 0 Story, 1 Normal, 2 Hard, 3 Brutal.
inline int scaled(int least, int difficulty)
{
    constexpr float scale[] = {.5f, 1.f, 1.35f, 1.75f};
    const float f = difficulty >= 0 && difficulty < 4 ? scale[difficulty] : 1.f;
    const int v = int(float(least) * f + .5f);
    return v < 1 ? 1 : v;
}
} }
