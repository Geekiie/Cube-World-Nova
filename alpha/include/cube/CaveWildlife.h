#pragma once
#include "cube/RaceIds.h"

// Land and air creatures for dry territory posts. Water-only creatures stay in
// the water spawner. Each look explicitly opts in, with no generic fallback.
namespace cube::cave_wildlife {
struct Habitat { int look, race[3]; };
inline constexpr Habitat habitats[] = {
    { 0, {RaceLeafRunner, RaceBarkBeetle, RacePlantCreature}}, // Overgrown Caverns
    { 4, {RaceBat, RaceSpitter, RaceRockling}}, // Dripstone Cave
    { 8, {RaceMidge, RaceLemonBeetle, RaceHornet}}, // Firefly Hollow
    { 9, {RaceOnionling, RacePinkSlime, RaceRadishCreature}}, // Mushroom Meadow
    {10, {RaceBat, RaceRockling, RaceSnoutBeetle}}, // Limestone Galleries
    {11, {RaceMidge, RaceSpitter, RaceBat}}, // Glowworm Grotto
    {12, {RaceMole, RaceBarkBeetle, RaceGnobold}}, // Mudroot Burrows
    {13, {RaceLemonBeetle, RaceBarkBeetle, RaceYellowSlime}}, // Amberstone Cave
    {17, {RaceRockling, RaceFireBeetle, RaceGolem}}, // The Brass Works
    {18, {RaceFrog, RaceSpitter, RaceTurtle}}, // Stillwater Reach
    {24, {RaceBiter, RaceGoblinMale, RaceGoblinFemale}}, // Goblin Warrens
    {25, {RaceBat, RaceBat, RaceFrightener}}, // The Bat Roost
    {26, {RaceSnoutBeetle, RaceBarkBeetle, RaceInsectGuard}}, // Beetle Hive
    {27, {RaceSandHorror, RaceYellowSlime, RaceDesertRunner}}, // Salt Flats
    {28, {RaceSpitter, RaceBlueSlime, RaceCrocodile}}, // Sunless River
    {33, {RaceBarkBeetle, RaceSpikeCreature, RacePlantCreature}}, // Thornroot Tangle
    {34, {RaceRockling, RaceSpikeCreature, RaceGolem}}, // Geode Hollows
    {35, {RaceBat, RaceSkeleton, RaceZombie}}, // Dripping Catacombs
    {44, {RaceFireBeetle, RaceImp, RaceEmberGolem}}, // Magma Depths
    {45, {RaceSnowRunner, RacePolarGnoll, RaceSnowGolem}}, // Frozen Caverns
    {47, {RaceSeaCrab, RaceSkeleton, RaceMerman}}, // Sunken City
    {49, {RaceOnionling, RaceGreenSlime, RaceSpitter}}, // Fungal Cathedral
    {52, {RaceBat, RaceSkeleton, RaceSpectrino}}, // Haunted Mineshaft
    {53, {RaceDesertOnionling, RaceDesertRunner, RaceSandHorror}}, // Glass Desert Hollow
    {64, {RaceCrab, RaceSeaCrab, RaceSpitter}}, // Coral Grotto
    {65, {RaceMosquito, RaceFrog, RaceGreenSlime}}, // Witchlight Bog
    {67, {RaceBiter, RaceOgre, RaceTroll}}, // Troll Kingdom
    {68, {RaceBat, RaceSkullBull, RaceMinotaur}}, // Minotaur Labyrinth
    {71, {RaceFly, RaceMidge, RaceSnoutBeetle}}, // Silkweb Hollows
    {72, {RaceFrightener, RaceSpectrino, RaceImp}}, // Void Gardens
    {76, {RaceRockling, RaceSpikeCreature, RaceGolem}}, // Crystal Cathedral
    {77, {RaceImp, RaceFireBeetle, RaceEmberGolem}}, // Heart of Magma
    {78, {RaceSkeleton, RaceZombie, RaceFrightener}}, // Dead King's Necropolis
    {81, {RaceSkeleton, RaceFrightener, RaceSkullBull}}, // Titans' Graveyard
    {85, {RaceBat, RaceVampire, RaceWerewolf}}, // Vampire Court
    {87, {RaceSpectrino, RaceSkeleton, RaceImp}}, // The Lich Library
    {95, {RaceSnowRunner, RaceSnowGolem, RacePolarGnoll}}, // Glacial Citadel
    {96, {RaceSeaCrab, RaceMerman, RaceMermaid}}, // The Kraken Deep
    {98, {RaceRockling, RaceSpectrino, RaceGolem}}, // Starfall Crater
    {99, {RaceLeafRunner, RacePlantCreature, RaceBarkBeetle}}, // The Worldroot
};
inline const Habitat *habitat(int look) {
    for(const auto &h:habitats)if(h.look==look)return &h;
    return nullptr;
}
inline bool nativeRace(int look,int race) {
    if(const auto *h=habitat(look))
        for(int r:h->race)if(r==race)return true;
    return false;
}
// Keep a plain Gnobold in Mudroot's mining settlement. The old generic
// Gnobold slots elsewhere get a local animal, including in the POI guards.
inline int resident(int look, int race, unsigned seed) {
    if(race!=RaceGnobold || look==12)return race;
    if(const auto *h=habitat(look))return h->race[seed%3u];
    return race;
}
} // namespace cube::cave_wildlife
