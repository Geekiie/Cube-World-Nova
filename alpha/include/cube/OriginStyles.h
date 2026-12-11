#pragma once
// Patch 712 (the player: "10 new hairstyles for each race, and 3 new faces for each race"): Alpha's own eight
// races each gain three faces and ten hairstyles per gender beyond Wollay's, as the five folk of
// NovaFolk.h have theirs. The models are made on each race's own vanilla head by .nova-work/races/
// origins.py (wollay-combat/models <race>-<m|f>-face0..2, -hair0..9 and, where the skin differs, -hand0..2);
// lizards wear crests for hair and frogmen their eyes and markings, as in Alpha.
// A style keeps an added face or haircut as NewBase + its number, so Wollay's own numbers (and with them
// every saved character and every townsperson drawn from a hash) mean what they always did. The creation
// panel counts them on after his; some of the townsfolk drawn at random wear them too.
#include <string>
#include "Nova.h"
#include "RaceIds.h"
#include "SpriteIds.h"

namespace cube {
namespace origin_styles {
enum { Faces = 3, Haircuts = 10, NewBase = 1000 };

struct Range {
    const char *key;
    int firstFace, faces, firstHair, hairs;
};

inline bool range(int race, Range &r)
{
    switch (race) {
    case RaceHumanMale: r = {"human-m", SpriteHumanHeadM01, 6, SpriteHumanHairM01, 15}; return true;
    case RaceHumanFemale: r = {"human-f", SpriteHumanHeadF01, 6, SpriteHumanHairF01, 7}; return true;
    case RaceElfMale: r = {"elf-m", SpriteElfHeadM01, 4, SpriteElfHairM01, 10}; return true;
    case RaceElfFemale: r = {"elf-f", SpriteElfHeadF01, 6, SpriteElfHairF01, 10}; return true;
    case RaceDwarfMale: r = {"dwarf-m", SpriteDwarfHeadM01, 5, SpriteDwarfHairM01, 3}; return true;
    case RaceDwarfFemale: r = {"dwarf-f", SpriteDwarfHeadF01, 5, SpriteDwarfHairF01, 5}; return true;
    case RaceOrcMale: r = {"orc-m", SpriteOrcHeadM01, 5, SpriteOrcHairM01, 10}; return true;
    case RaceOrcFemale: r = {"orc-f", SpriteOrcHeadF01, 5, SpriteOrcHairF01, 4}; return true;
    case RaceGoblinMale: r = {"goblin-m", SpriteGoblinHeadM01, 5, SpriteGoblinHairM01, 6}; return true;
    case RaceGoblinFemale: r = {"goblin-f", SpriteGoblinHeadF01, 5, SpriteGoblinHairF01, 6}; return true;
    case RaceLizardmanMale: r = {"lizard-m", SpriteLizardHeadM01, 2, SpriteLizardHairM01, 6}; return true;
    case RaceLizardmanFemale: r = {"lizard-f", SpriteLizardHeadF01, 5, SpriteLizardHairM01, 6}; return true;
    case RaceUndeadMale: r = {"undead-m", SpriteUndeadHeadM01, 6, SpriteUndeadHairM01, 6}; return true;
    case RaceUndeadFemale: r = {"undead-f", SpriteUndeadHeadF01, 6, SpriteUndeadHairF01, 6}; return true;
    case RaceFrogmanMale: r = {"frogman-m", SpriteFrogmanHeadM01, 5, SpriteFrogmanHairM01, 5}; return true;
    case RaceFrogmanFemale: r = {"frogman-f", SpriteFrogmanHeadF01, 4, SpriteFrogmanHairF01, 4}; return true;
    default: return false;
    }
}
// How many faces and haircuts the race offers now (0 for a race this header does not cover).
inline int faces(int race) { Range r; return range(race, r) ? r.faces + Faces : 0; }
// Patch 718 (the player: "Haircuts 10 through 15 on the male frog man is ass. Remove them"): the frogman's men
// keep the first four of their ten added eye styles. Patch 721 (the player: "Remove haircut 7 on the frogman", "Remove
// elf haircut 12"): the second of the frogman's four goes too, and the second of the elf's men's ten. A style
// keeps the number of its model file, so the other haircuts of a saved character stay what they were; one saved
// with a removed style, or drawn with it at random, wears the next.
// Patch 721 (the player: "trim the amount of new ones you added for human"): humans have five added haircuts for
// each gender (their models are drawn again; a character saved with one of the old ten wears one of the five).
inline int haircutFiles(int race)
{
    return race == RaceFrogmanMale ? 4 : race == RaceHumanMale || race == RaceHumanFemale ? 5 : Haircuts;
}
inline int removedHaircut(int race) { return race == RaceFrogmanMale || race == RaceElfMale ? 1 : -1; }
inline int addedHaircuts(int race) { return haircutFiles(race) - (removedHaircut(race) >= 0 ? 1 : 0); }
// The model file of the creation panel's nth added haircut, and of a style's added haircut.
inline int addedHaircutFile(int race, int n)
{
    const int gone = removedHaircut(race);
    return gone >= 0 && n >= gone ? n + 1 : n;
}
inline int haircutFile(int race, int number)
{
    number %= haircutFiles(race);
    return number == removedHaircut(race) ? number + 1 : number;
}
// Patch 721 (the player: "Remove haircuts 8 9 and 10 for the orc. They're just all nothing. And then add the bald
// one to the end"): Alpha gives the orc's men ten haircut numbers and models for seven, so its 8th to 10th
// are three bare heads. The creation panel offers his seven, then the ten added, then one bare head last.
enum { OrcMaleOwn = 7 };
inline int haircuts(int race)
{
    Range r;
    if (race == RaceOrcMale)
        return OrcMaleOwn + Haircuts + 1;
    return range(race, r) ? r.hairs + addedHaircuts(race) : 0;
}

// The style value of the creation panel's nth face or haircut of the race (0-based, counted on past Wollay's).
inline int styleFace(int race, int position)
{
    Range r;
    return range(race, r) && position >= r.faces ? NewBase + position - r.faces : position;
}
inline int styleHaircut(int race, int position)
{
    Range r;
    if (race == RaceOrcMale && position >= OrcMaleOwn)
        return position < OrcMaleOwn + Haircuts ? NewBase + position - OrcMaleOwn : OrcMaleOwn;
    return range(race, r) && position >= r.hairs ? NewBase + addedHaircutFile(race, position - r.hairs) : position;
}

// The head, hair and hands of an added style of one of Alpha's races, after the race's own case has set
// the appearance; one of Wollay's own styles is left as that case made it.
template <class Appearance, class Style>
inline void apply(int race, Appearance &a, const Style &style)
{
    Range r;
    if (!range(race, r))
        return;
    if (style.face >= NewBase) {
        const std::string n = std::to_string((style.face - NewBase) % Faces);
        a.headModel = nova::modelSlot("wollay-combat", std::string(r.key) + "-face" + n + ".cub", r.firstFace);
        if (race == RaceHumanMale || race == RaceHumanFemale)
            a.handsModel = SpriteHand2;
        a.handsModel = nova::modelSlot("wollay-combat", std::string(r.key) + "-hand" + n + ".cub", a.handsModel);
    }
    if (style.haircut >= NewBase)
        a.hairModel = nova::modelSlot("wollay-combat",
                                      std::string(r.key) + "-hair" + std::to_string(haircutFile(race, style.haircut - NewBase)) + ".cub",
                                      r.firstHair);
}
}
}
