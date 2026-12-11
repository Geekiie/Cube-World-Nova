#pragma once
// Patch 731: the grand capital's wonders.
//
// The player, 2026-12-09: "Add at least 30 new unique kinds of structures to add to the grand cities, think like
// the grand pillars and colloseum and shit like that. Make sure they all vary wildly in size." Forty
// kinds, from a crier's rostrum six blocks across to a hall of heroes fifty-seven deep and a sky harbour
// with an airship at its mast. This header is the list alone (each kind's name, the half sizes of its
// ground across its front and from front to back, the ward it belongs in, and whether it is a great
// work); OrganicTown.h finds every one its ground and src/cube/GrandWonders.inl builds them.
//
// A great work stands on a street: it takes the houses' ground along the street's side (fillAlleys clears
// the lots it needs), so it is seen from the street and not shut in a back court. The others take the
// pockets left inside the blocks, as the squares and gardens do.
namespace cube { namespace wollay { namespace grandworks {

enum Kind {
    // great works
    HallOfHeroes, SunPyramid, GrandBazaar, HangingGardens, LegionKeep, GrandTheatre, GreatFoundry, ElderTree,
    TitansGate, GreatAviary, OrreryHall, SkyHarbour,
    // the blocks' own
    Caravanserai, HedgeMaze, Menagerie, GrandFountain, Brewhall, Stepwell, MosaicCourt, TrainingYard, SpiceMarket,
    Treasury, MoonShrine, GiantWindmill, CrystalGrotto, ChessCourt, BalloonField, GreatBeacon, RavenRoost, Cistern,
    BannerWalk, FlowerMarket, SpiritGate, HeroStatue, CompassRose, WishingWell, ObeliskCourt, Everflame, Rostrum,
    EagleRoost,
    Count
};
constexpr int GreatWorks = 12;   // the first twelve
constexpr int StreetWorks = 15;  // those that stand on a street: the great works and the three widest courts

struct Spec { const char *name; int across, deep, ward; };
// (ward: OrganicStreets.inl's Ward; -1 any.)
inline const Spec &spec(int kind)
{
    constexpr int Any = -1, Noble = 2, Arcane = 3, Merchant = 4, Artisan = 5, Commons = 6, Warrens = 7;
    static const Spec specs[Count] = {
        {"Hall of Heroes", 16, 28, Noble}, {"Sun Pyramid", 25, 25, Commons}, {"Grand Bazaar", 26, 18, Merchant},
        {"Hanging Gardens", 24, 20, Noble}, {"Legion Keep", 24, 20, Commons}, {"Grand Theatre", 20, 24, Noble},
        {"Great Foundry", 22, 18, Artisan}, {"Elder Tree", 20, 20, Commons}, {"Titan's Gate", 20, 7, Merchant},
        {"Great Aviary", 18, 18, Arcane}, {"Orrery Hall", 16, 16, Arcane}, {"Sky Harbour", 14, 14, Merchant},
        {"Caravanserai", 14, 12, Merchant}, {"Hedge Maze", 13, 13, Noble}, {"Menagerie", 13, 10, Noble},
        {"Grand Fountain", 11, 11, Any}, {"Brewhall", 11, 9, Artisan}, {"Stepwell", 10, 10, Commons},
        {"Mosaic Court", 10, 10, Noble}, {"Training Yard", 10, 8, Commons}, {"Spice Market", 10, 8, Merchant},
        {"Treasury", 9, 8, Merchant}, {"Moon Shrine", 9, 9, Arcane}, {"Giant Windmill", 9, 9, Artisan},
        {"Crystal Grotto", 9, 9, Arcane}, {"Chess Court", 8, 8, Noble}, {"Balloon Field", 8, 8, Artisan},
        {"Great Beacon", 7, 7, Any}, {"Raven Roost", 4, 4, Any}, {"Cistern", 6, 6, Warrens}, {"Banner Walk", 9, 3, Any},
        {"Flower Market", 6, 5, Any}, {"Spirit Gate", 6, 3, Arcane}, {"Hero Statue", 4, 4, Any},
        {"Compass Rose", 5, 5, Merchant}, {"Wishing Well", 4, 4, Any}, {"Obelisk Court", 4, 4, Arcane},
        {"Everflame", 3, 3, Any}, {"Rostrum", 3, 3, Any}, {"Eagle Roost", 7, 7, Warrens}};
    return specs[kind >= 0 && kind < Count ? kind : 0];
}
// The pocket a wonder needs: its longer half size and a walk round it.
inline int need(int kind) { const Spec &s = spec(kind); return (s.across > s.deep ? s.across : s.deep) + 2; }

}}}
