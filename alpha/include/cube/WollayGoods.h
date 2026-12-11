#pragma once
#include "cube/Item.h"
#include "cube/WollayAngling.h"
#include "cube/WollayEcology.h"
#include "cube/WollayJourneyRules.h"
#include "cube/RaceIds.h"

namespace cube { namespace wollay {
enum Millinery { WayfarerHat, RiverBandanna, BrassSpectacles, FlowerCrown, StagAntlers,
                 KingCrown, QueenCrown,   // patch 731: worn by a grand capital's king and queen only (tools/royal_attire.py)
                 LastHat = QueenCrown };

inline bool fitsHead(int style, int race)
{
    switch (style) {
    case WayfarerHat: return race >= RaceElfMale && race <= RaceHumanFemale;
    case RiverBandanna: return race == RaceGoblinMale || race == RaceGoblinFemale ||
        race == RaceLizardmanMale || race == RaceLizardmanFemale ||
        race == RaceFrogmanMale || race == RaceFrogmanFemale;
    case BrassSpectacles: return (race >= RaceDwarfMale && race <= RaceOrcFemale) ||
        race == RaceUndeadMale || race == RaceUndeadFemale || (race >= 184 && race <= 195);
    case FlowerCrown: case StagAntlers: case KingCrown: case QueenCrown: return true;
    default: return false;
    }
}

inline const wchar_t *goodsName(const Item &item)
{
    if(item.category==ItemCategoryNeck && item.modifier==ecology::ChimeMark) return L"Waywatch Chime";
    if (item.category == ItemCategoryHeadgear && item.id <= LastHat) {
        const wchar_t *labels[] = {L"Wayfarer Hat (Elf / Human)",L"River Bandanna (Goblin / Lizard / Frog)",
            L"Brass Spectacles (Dwarf / Orc / Undead / Sylph)", L"Wildflower Crown", L"Festival Antlers",
            L"King's Crown", L"Queen's Crown"};
        return labels[item.id];
    }
    if (item.category == ItemCategoryConsumable && item.id >= ConsumableSavannaHash && item.id <= ConsumableFocusDraught) {
        const wchar_t *labels[] = {L"Savanna Hash",L"Glowcap Broth",L"Vigor Tonic",L"Focus Draught"};
        return labels[item.id-ConsumableSavannaHash];
    }
    if (item.category==ItemCategorySpecial && item.id==angling::ReedRod) return L"Split-cane fishing rod";
    if (item.category==ItemCategoryMaterial && item.id==angling::GlowPaste) return L"Glowcap bait";
    if (item.category==ItemCategoryConsumable && angling::dishId(item.id))
        return angling::dishName(item.id-angling::FirstDish);
    if(item.category==ItemCategoryMaterial && item.id==90) return L"Moonblossom pollen";
    if(item.category==ItemCategorySpecial && item.id==journey::Hook) return L"Cliff hook";
    if(item.category==ItemCategorySpecial && item.id==journey::Wing) return L"Votive wing";
    if(item.category==ItemCategoryWeapon && (item.flags&journey::Awake)) {
        if(journey::nightSpirit(journey::fingerprint(item)))
            return (item.flags&journey::Form)?L"Nightskein, the Unfolded Edge":L"Nightskein | The dark between the watchfires";
        return (item.flags&journey::Form)?L"Dawncleft, the Unfolded Blade":L"Dawncleft | The old steel remembers first light";
    }
    if(item.category==ItemCategoryMaterial && item.id==87) return L"Wind-plume";
    if(item.category==ItemCategoryMaterial && item.id==88) return L"Sun opal";
    if(item.category==ItemCategoryMaterial && item.id==angling::catchId(angling::Lantern) && item.rarity==ItemRarityYellow)
        return L"Spectral Koi";
    if(item.category==ItemCategoryMaterial && item.id==angling::catchId(angling::Perch)) return L"Perch";   // patch 723: every breed
    if(item.category==ItemCategoryMaterial && item.id==angling::catchId(angling::Deep)) return L"Char";
    if (item.category==ItemCategoryMaterial && item.id>=angling::FirstCatch && item.id<angling::FirstCatch+angling::SpeciesCount) {
        const wchar_t *labels[]={L"Storm Fish",L"Lantern Koi",L"Abyss Fish",L"Sky Fish",L"Tide Leviathan"};
        return labels[item.id-angling::FirstCatch];
    }
    if (item.category == ItemCategoryMaterial && item.id >= MaterialArtifactSeal && item.id <= MaterialRestoredArtifact) {
        const wchar_t *labels[] = {L"Artifact Fragment: Seal",L"Artifact Fragment: Spindle",
            L"Artifact Fragment: Lens", L"Restored Ancient Artifact"};
        return labels[item.id-MaterialArtifactSeal];
    }
    if (item.category == ItemCategoryChest && item.material >= ItemMaterialSteel && item.material <= ItemMaterialMail) {
        const wchar_t *labels[] = {L"Imperial Steel Cuirass",L"Imperial Filament Coat",
            L"Imperial Rivet Jacket",L"Imperial Mail Hauberk"};
        return labels[item.material-ItemMaterialSteel];
    }
    return nullptr;
}
} }
