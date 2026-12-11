// The fifty overworld places: five kinds for each of the ten kinds of country (roadsurf::Ground), each
// one of the seventeen layouts (WildPlaceShapesA.inl, WildPlaceShapesB.inl) in that country's own stone,
// light, growth and people. Shared by the game (WildPlaces.inl) and the offline viewer.
#include <string>

namespace wildshape {
enum Layout { Halls, LavaGrotto, GlowCave, Cistern, Galleries, Mine, Foundry, SteppedTomb, Sinkhole,
              RuinedKeep, GiantHollow, Wreck, Spire, StiltVillage, SunkenManor, BoneDen, Labyrinth, LayoutCount };
enum { Biomes = 10, KindsPerBiome = 5 };

struct Kind {
    const char *title;      // %s is the place's own name
    int layout;
    Theme theme;
    int foes[3];            // the common sort, a second, and the rarer strong one
    int boss;
    const char *bossName;
};

// Theme: wall, wallDark, floorA, floorB, trim, pillar, glow, accent, rock, moss, flora, variant.
inline const Kind &kindOf(int biome, int index) {
    using namespace cube;
    static const Kind kinds[Biomes][KindsPerBiome] = {
        {   // meadow
            {"Halls of %s", Halls, {{214,200,170},{150,136,112},{200,188,164},{178,166,144},{234,222,192},{242,234,212},{255,196,96},{90,150,230},{146,134,116},{96,170,70},Meadowy,0}, {RaceSkeleton, RaceGoblinMale, RaceSpikeCreature}, RaceRuneGiant, "Keeper of the Halls"},
            {"%s Hedge Maze", Labyrinth, {{62,140,58},{46,116,48},{218,202,164},{204,188,150},{238,230,208},{238,230,208},{255,214,120},{236,96,130},{146,134,116},{104,178,74},Meadowy,0}, {RaceOnionling, RaceHornet, RaceWitch}, RaceMinotaur, "Warden of the Maze"},
            {"%s Keep", RuinedKeep, {{210,200,176},{164,154,134},{194,182,158},{176,164,142},{232,222,200},{224,214,194},{255,180,90},{208,70,60},{146,134,116},{96,170,70},Meadowy,0}, {RaceBandit, RaceGoblinMale, RaceOrcMale}, RaceOgre, "Robber Baron"},
            {"%s Mine", Mine, {{156,132,102},{116,98,76},{146,124,98},{128,108,86},{182,156,120},{166,142,110},{255,200,110},{232,150,70},{140,122,100},{126,112,88},Bare,0}, {RaceGnobold, RaceRockling, RaceGolem}, RaceGolem, "Heart of the Vein"},
            {"%s Grotto", GlowCave, {{130,140,160},{96,104,124},{150,158,172},{130,138,152},{190,200,214},{200,210,224},{120,230,255},{190,140,255},{112,124,150},{86,160,110},Ferny,0}, {RaceBat, RaceBlueSlime, RaceSpectrino}, RaceTroll, "Troll of the Grotto"},
        },
        {   // forest
            {"The %s Hollow Oak", GiantHollow, {{126,90,56},{100,70,44},{180,140,92},{152,114,74},{204,164,108},{152,112,72},{255,220,130},{66,156,62},{120,110,96},{76,150,62},Ferny,0}, {RaceGoblinMale, RaceHornet, RaceWitch}, RaceWerewolf, "Lord of the Hollow"},
            {"The Green Halls of %s", Halls, {{156,174,146},{106,124,100},{164,176,154},{144,156,134},{200,212,184},{218,226,204},{160,255,170},{240,200,90},{112,120,104},{70,150,60},Ferny,0}, {RaceSkeleton, RaceLizardmanMale, RaceSpikeCreature}, RaceRuneGiant, "Keeper of the Halls"},
            {"The %s Galleries", Galleries, {{182,166,136},{128,114,92},{176,162,136},{156,142,118},{214,200,170},{236,228,204},{255,190,100},{90,170,110},{112,120,104},{70,150,60},Ferny,0}, {RaceGnobold, RaceBat, RaceSkeleton}, RaceVampire, "Lord of the Deep"},
            {"%s Hollow", Sinkhole, {{150,140,120},{110,102,88},{160,150,130},{140,130,112},{190,180,156},{200,190,166},{130,240,200},{255,230,120},{128,120,104},{84,160,70},Ferny,0}, {RaceFrogmanMale, RaceBat, RaceCrocodile}, RaceTroll, "Troll of the Hollow"},
            {"%s Canopy", StiltVillage, {{176,134,88},{110,78,50},{190,150,100},{162,124,82},{204,164,108},{150,110,70},{255,210,120},{226,182,84},{120,110,96},{72,152,62},Ferny,0}, {RaceGoblinMale, RaceGoblinFemale, RaceOrcMale}, RaceOrcMale, "Chief of the Canopy"},
        },
        {   // snow
            {"The %s Spire", Spire, {{150,210,246},{104,170,226},{208,234,250},{182,216,244},{240,250,255},{240,250,255},{140,240,255},{255,255,255},{150,164,184},{236,242,250},Frosty,0}, {RacePolarGnoll, RaceSnowGolem, RaceYeti}, RaceYeti, "Warden of the Spire"},
            {"Wreck of the %s", Wreck, {{156,108,72},{108,72,50},{194,154,106},{168,130,90},{126,134,146},{150,110,70},{255,200,110},{222,72,62},{150,164,184},{236,242,250},Frosty,1}, {RacePolarGnoll, RaceSkeleton, RaceBandit}, RaceUndeadMale, "The Frozen Captain"},
            {"%s Ice Caves", GlowCave, {{160,196,230},{120,156,196},{200,220,240},{180,204,230},{230,242,252},{236,246,255},{150,235,255},{200,170,255},{150,190,226},{226,240,252},Frosty,0}, {RaceBat, RaceSnowGolem, RacePolarGnoll}, RaceYeti, "Old Man of the Ice"},
            {"%s Vaults", Galleries, {{180,204,228},{124,150,180},{204,220,238},{180,200,222},{238,246,254},{246,250,255},{130,220,255},{255,200,120},{150,164,184},{236,242,250},Frosty,0}, {RaceSkeleton, RacePolarGnoll, RaceSpectrino}, RaceLich, "Keeper of the Vaults"},
            {"Fort %s", RuinedKeep, {{200,210,224},{150,162,180},{196,206,220},{176,188,204},{238,244,252},{224,232,244},{255,190,110},{70,124,224},{150,164,184},{236,242,250},Frosty,0}, {RacePolarGnoll, RaceSnowGolem, RaceYeti}, RaceOgre, "Marauder Chief"},
        },
        {   // desert
            {"Tomb of %s", SteppedTomb, {{236,208,144},{198,166,106},{228,202,146},{208,182,126},{250,232,172},{246,228,178},{255,180,70},{60,172,192},{206,170,112},{236,214,150},Dry,0}, {RaceSkeleton, RaceSandHorror, RaceDjinn}, RaceUndeadMale, "The Buried King"},
            {"Wreck of the %s", Wreck, {{164,116,76},{112,78,52},{198,160,112},{172,136,94},{130,120,108},{150,110,70},{255,200,110},{244,236,214},{206,170,112},{236,214,150},Dry,0}, {RaceNomadMale, RaceBandit, RaceSandHorror}, RaceNomadMale, "Master of the Wreck"},
            {"%s Cenote", Sinkhole, {{226,196,140},{186,154,104},{224,198,146},{204,178,128},{246,226,170},{240,220,170},{110,235,220},{255,220,120},{214,176,116},{236,214,150},Dry,0}, {RaceLizardmanMale, RaceCrocodile, RaceSandHorror}, RaceSaurian, "The Old Saurian"},
            {"%s Cistern", Cistern, {{226,198,142},{182,152,102},{220,196,146},{200,176,128},{248,228,172},{242,222,172},{255,190,90},{60,150,204},{206,170,112},{236,214,150},Dry,0}, {RaceLizardmanMale, RaceSkeleton, RaceDjinn}, RaceDjinn, "Djinn of the Cistern"},
            {"The Sand Halls of %s", Halls, {{230,198,134},{186,152,98},{224,196,142},{204,176,124},{248,226,166},{250,234,186},{255,170,60},{222,82,62},{206,170,112},{236,214,150},Dry,0}, {RaceSkeleton, RaceInsectoid, RaceSpikeCreature}, RaceRuneGiant, "Keeper of the Halls"},
        },
        {   // swamp
            {"%s Manor", SunkenManor, {{228,216,188},{172,160,134},{180,154,116},{154,130,98},{124,94,66},{208,198,172},{255,210,130},{156,90,176},{104,110,92},{96,130,70},Reedy,0}, {RaceZombie, RaceFrogmanMale, RaceWitch}, RaceVampire, "The Last Heir"},
            {"%s Sluices", Cistern, {{150,170,140},{104,124,100},{160,176,150},{140,156,132},{196,210,180},{206,218,192},{150,255,170},{96,150,96},{104,110,92},{96,130,70},Reedy,0}, {RaceFrogmanMale, RaceCrocodile, RaceGreenSlime}, RaceFrogmanMale, "King of the Sluices"},
            {"%s Mire Caves", GlowCave, {{130,146,124},{94,108,90},{150,164,140},{130,144,122},{186,200,170},{196,210,180},{170,255,120},{255,230,110},{96,110,96},{88,140,80},Fungal,0}, {RaceGreenSlime, RaceFrogmanMale, RaceBat}, RaceDarkTroll, "Troll of the Mire"},
            {"The %s Mangrove", GiantHollow, {{116,100,74},{90,76,56},{176,146,104},{150,122,86},{196,166,116},{140,116,84},{190,255,140},{72,136,72},{104,110,92},{96,130,70},Reedy,2}, {RaceFrogmanMale, RaceHornet, RaceWitch}, RaceWitch, "The Bog Witch"},
            {"%s Stilts", StiltVillage, {{156,130,92},{90,72,52},{176,146,102},{150,122,84},{196,166,116},{140,116,84},{255,210,120},{206,182,100},{104,110,92},{96,130,70},Reedy,1}, {RaceFrogmanMale, RaceFrogmanFemale, RaceLizardmanMale}, RaceFrogmanMale, "Chief of the Stilts"},
        },
        {   // mountain
            {"%s Eyries", StiltVillage, {{176,170,160},{120,110,100},{194,164,114},{152,120,80},{214,206,190},{240,236,220},{255,190,100},{150,110,70},{150,146,140},{168,164,154},Bare,2}, {RaceGnoll, RaceBat, RaceOgre}, RaceCyclops, "Lord of the Eyries"},
            {"%s Lode", Mine, {{136,136,150},{100,100,114},{150,150,162},{130,130,144},{180,180,196},{160,160,176},{120,220,255},{190,120,255},{124,124,136},{120,120,128},Bare,0}, {RaceGnobold, RaceRockling, RaceGolem}, RaceGolem, "Heart of the Lode"},
            {"%s Cauldron", LavaGrotto, {{146,128,120},{100,86,82},{166,150,140},{142,126,118},{196,180,164},{182,164,150},{255,120,30},{255,220,90},{100,88,86},{120,104,98},Ashen,0}, {RaceImp, RaceFireBeetle, RaceEmberGolem}, RaceHellDemon, "Lord of the Cauldron"},
            {"%s Watch", RuinedKeep, {{194,194,202},{146,146,156},{186,186,194},{166,166,176},{228,228,236},{214,214,224},{255,180,90},{80,176,96},{140,140,146},{150,160,130},Bare,0}, {RaceOrcMale, RaceGoblinMale, RaceOgre}, RaceOgre, "Warlord of the Watch"},
            {"The %s Delve", Galleries, {{176,166,154},{124,116,106},{180,170,158},{160,150,140},{214,204,190},{230,224,212},{255,200,120},{206,156,64},{140,140,146},{150,160,130},Bare,0}, {RaceGnobold, RaceSkeleton, RaceGolem}, RaceRuneGiant, "Keeper of the Delve"},
        },
        {   // ash
            {"%s Foundry", Foundry, {{160,100,78},{108,68,56},{138,118,110},{118,100,94},{210,154,94},{176,126,100},{255,130,30},{255,200,80},{78,68,70},{74,66,66},Ashen,0}, {RaceImp, RaceEmberGolem, RaceFireBeetle}, RaceHellDemon, "Master of the Forge"},
            {"The %s Molten Lake", LavaGrotto, {{130,108,112},{90,74,80},{150,130,130},{128,110,112},{186,160,150},{170,146,140},{255,110,20},{255,210,80},{84,72,76},{96,80,80},Ashen,0}, {RaceImp, RaceFireBeetle, RaceEmberGolem}, RaceEmberGolem, "The Molten One"},
            {"%s Ashvault", Galleries, {{132,112,120},{92,78,86},{150,132,136},{130,114,118},{196,170,160},{214,198,190},{255,150,60},{206,64,54},{78,68,70},{74,66,66},Ashen,0}, {RaceSkeleton, RaceImp, RaceSpectrino}, RaceLich, "Keeper of the Ashvault"},
            {"Ribs of %s", BoneDen, {{120,100,96},{90,74,72},{130,112,106},{112,96,92},{196,180,156},{218,204,180},{255,140,50},{156,64,54},{84,72,74},{74,66,66},Ashen,0}, {RaceImp, RaceSkeleton, RaceFireBeetle}, RaceDarkTroll, "The Bone Picker"},
            {"The %s Shard", Spire, {{104,76,140},{70,50,100},{140,116,160},{118,96,140},{206,140,100},{206,140,100},{255,120,40},{255,200,100},{78,68,70},{74,66,66},Ashen,0}, {RaceImp, RaceEmberGolem, RaceFireBeetle}, RaceHellDemon, "Warden of the Shard"},
        },
        {   // savanna
            {"Ribs of %s", BoneDen, {{190,160,116},{150,122,86},{200,172,128},{180,152,110},{226,216,190},{242,234,208},{255,190,90},{182,124,72},{170,140,100},{200,186,96},Meadowy,0}, {RaceGnoll, RaceHornet, RaceOgre}, RaceGnoll, "Mother of the Pack"},
            {"%s Waterhole", Sinkhole, {{200,168,120},{160,130,90},{206,178,132},{186,158,114},{232,208,160},{226,202,156},{120,230,210},{255,220,120},{184,150,106},{200,186,96},Meadowy,0}, {RaceCrocodile, RaceLizardmanMale, RaceGnoll}, RaceSaurian, "The Old Saurian"},
            {"Wreck of the %s", Wreck, {{160,112,74},{110,76,50},{196,158,110},{170,134,92},{128,124,118},{150,110,70},{255,200,110},{242,192,62},{170,140,100},{200,186,96},Meadowy,1}, {RaceBandit, RaceGnoll, RaceNomadMale}, RaceBandit, "Captain of the Wreck"},
            {"%s Outpost", RuinedKeep, {{230,200,150},{186,156,112},{216,190,146},{196,170,128},{246,226,180},{236,216,172},{255,180,90},{234,142,52},{170,140,100},{200,186,96},Meadowy,0}, {RaceGnoll, RaceBandit, RaceOgre}, RaceOgre, "Brute of the Outpost"},
            {"The %s Steps", SteppedTomb, {{218,164,114},{178,128,86},{214,170,124},{194,150,106},{240,196,144},{236,200,150},{255,180,70},{72,164,124},{170,140,100},{200,186,96},Meadowy,0}, {RaceSkeleton, RaceLizardmanMale, RaceInsectoid}, RaceMinotaur, "Bull of the Steps"},
        },
        {   // spore
            {"%s Caps", StiltVillage, {{238,228,208},{200,186,166},{194,164,124},{166,138,102},{214,204,186},{238,228,208},{150,255,220},{224,82,94},{120,104,130},{136,120,170},Fungal,3}, {RaceInsectoid, RaceHornet, RaceInsectGuard}, RaceInsectGuard, "Queen of the Caps"},
            {"%s Glowcaves", GlowCave, {{150,130,170},{110,94,130},{164,146,184},{144,128,164},{206,190,224},{214,200,230},{120,255,200},{255,130,220},{112,98,134},{140,112,172},Fungal,0}, {RacePinkSlime, RaceBat, RaceSpectrino}, RaceTroll, "Troll of the Glowcaves"},
            {"The %s Toadstool", GiantHollow, {{238,228,208},{214,202,182},{204,174,134},{176,148,112},{222,212,192},{255,250,238},{160,255,230},{228,72,84},{120,104,130},{136,120,170},Fungal,1}, {RaceInsectoid, RaceHornet, RaceWitch}, RaceInsectGuard, "The Sporemother"},
            {"%s Sporewells", Cistern, {{176,156,196},{128,110,150},{184,168,200},{164,148,182},{220,206,236},{226,214,240},{170,255,210},{224,94,164},{120,104,130},{136,120,170},Fungal,0}, {RacePinkSlime, RaceFrogmanMale, RaceSpectrino}, RaceWitch, "Witch of the Wells"},
            {"%s Fungus Maze", Labyrinth, {{194,124,204},{154,94,174},{210,200,184},{194,184,168},{236,226,240},{236,226,240},{160,255,220},{255,164,224},{120,104,130},{136,120,170},Fungal,1}, {RaceInsectoid, RaceOnionling, RaceHornet}, RaceMinotaur, "Warden of the Maze"},
        },
        {   // jungle
            {"%s Cenote", Sinkhole, {{160,164,136},{116,122,98},{170,174,146},{150,154,128},{206,208,178},{214,214,188},{110,240,220},{255,220,110},{124,128,104},{60,150,60},Ferny,0}, {RaceLizardmanMale, RaceCrocodile, RaceBat}, RaceSaurian, "The Old Saurian"},
            {"Tomb of %s", SteppedTomb, {{190,194,164},{142,148,122},{186,188,160},{166,170,144},{224,224,194},{226,224,198},{255,200,90},{228,182,62},{124,128,104},{60,150,60},Ferny,0}, {RaceLizardmanMale, RaceSkeleton, RaceInsectoid}, RaceGolem, "The Stone Guardian"},
            {"The %s Great Tree", GiantHollow, {{136,106,72},{106,80,54},{184,146,98},{156,120,80},{206,168,112},{150,116,78},{255,224,130},{44,154,72},{124,128,104},{60,150,60},Ferny,3}, {RaceHornet, RaceLizardmanMale, RaceWerewolf}, RaceTroll, "Old Man of the Tree"},
            {"The Vine Halls of %s", Halls, {{180,184,154},{128,134,108},{176,180,152},{156,160,134},{216,218,186},{228,228,202},{150,255,160},{240,190,70},{124,128,104},{60,150,60},Ferny,0}, {RaceLizardmanMale, RaceSkeleton, RaceSpikeCreature}, RaceRuneGiant, "Keeper of the Halls"},
            {"%s Estate", SunkenManor, {{238,228,198},{184,172,144},{184,156,116},{156,130,96},{116,90,64},{214,204,178},{255,210,130},{56,160,150},{124,128,104},{60,150,60},Ferny,0}, {RaceLizardmanMale, RaceZombie, RaceHornet}, RaceVampire, "The Last Heir"},
        },
    };
    return kinds[biome < 0 || biome >= Biomes ? 0 : biome][index < 0 || index >= KindsPerBiome ? 0 : index];
}

inline void draw(int layout, Grid &g, const Theme &t) {
    switch (layout) {
    case Halls: halls(g, t); break;
    case LavaGrotto: lavaGrotto(g, t); break;
    case GlowCave: glowCave(g, t); break;
    case Cistern: cistern(g, t); break;
    case Galleries: galleries(g, t); break;
    case Mine: mine(g, t); break;
    case Foundry: foundry(g, t); break;
    case SteppedTomb: steppedTomb(g, t); break;
    case Sinkhole: sinkhole(g, t); break;
    case RuinedKeep: ruinedKeep(g, t); break;
    case GiantHollow: giantHollow(g, t); break;
    case Wreck: wreck(g, t); break;
    case Spire: spire(g, t); break;
    case StiltVillage: stiltVillage(g, t); break;
    case SunkenManor: sunkenManor(g, t); break;
    case BoneDen: boneDen(g, t); break;
    default: labyrinth(g, t); break;
    }
    g.settle();
}
// How far the ground may rise and fall across a layout's site: what stands on the land wants it nearly level.
inline int reliefLimit(int layout) {
    switch (layout) {
    case RuinedKeep: case Labyrinth: case SunkenManor: case SteppedTomb: return 7;
    case GiantHollow: case Spire: case Wreck: return 9;
    case StiltVillage: case BoneDen: return 12;
    default: return 16;
    }
}
// A place's own name, in the manner of Wollay's ("Halls of Ledor").
inline std::string properName(unsigned key) {
    static const char *first[] = {"Le", "Ka", "Mo", "Tha", "Ri", "Ve", "Do", "Sa", "Ny", "Bra", "El", "Go", "Hy", "Ix", "Ju", "Qua",
                                  "Or", "Um", "Za", "Fen", "Tor", "Wyn", "Ash", "Cal", "Dru", "Eir", "Gal", "Har", "Isk", "Lor", "Myr", "Nor"};
    static const char *mid[] = {"do", "ra", "li", "the", "mu", "na", "ri", "ko", "la", "ve", "ghi", "so", "da", "me", "ro", "tu"};
    static const char *last[] = {"r", "n", "th", "s", "l", "m", "x", "rn", "ld", "sk", "ra", "or", "en", "ar", "is", "um"};
    std::string name = first[key & 31u];
    if ((key >> 5) % 3u) name += mid[(key >> 8) & 15u];
    name += last[(key >> 12) & 15u];
    return name;
}
inline std::string titleOf(const Kind &k, unsigned key) {
    const std::string pattern = k.title, name = properName(key);
    const size_t at = pattern.find("%s");
    return at == std::string::npos ? pattern : pattern.substr(0, at) + name + pattern.substr(at + 2);
}
} // namespace wildshape
