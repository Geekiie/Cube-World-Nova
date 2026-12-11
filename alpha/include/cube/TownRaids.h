#pragma once
// 2.2.39 (the player: "town threat after a raid is mostly a guard line and a closed market"): what a fen
// raid leaves on a town, shared by the host (RaiderCamp.inl), the speech (WollayResidents.cpp) and the
// client's raven (GameController.cpp). See notes2239\towns.md.
//  - While the town is threatened, two of its watch stand on the field edge toward the raiders' camp
//    (runtime actors, never saved, tag WatchTag|i), beside the ward guard at the gate.
//  - The raid's wreckage (a burnt cart, the charred fence, ash and timber) is cleared day by day; a
//    stack of fresh planks and a sawhorse stand by the fence while it is mended, and the fence is
//    rebuilt in new timber post by post (it stays). On the third day a stone cairn with a timber marker
//    is raised for the border ranger the raiders killed (it stays; a town keeps up to five).
//  - A traveler who was at the town during the raid and is away when the repairs are done gets the
//    town's word by raven, once (TownWord passage).
namespace cube { namespace raids {
constexpr int WatchTag=0x54570000;                 // runtime watchmen: WatchTag | index
inline bool watchman(int tag) { return (tag&0xffff0000)==WatchTag; }
constexpr int TownWord=0x54570101;                 // ScarPassage reply: anchor = the town record's seed, move = 1 if a traveler lifted the raid
constexpr int WordDays=6;                          // the day after the raid's start when the repairs are done

inline const wchar_t *watchLine(int tag,int hour) {
    const bool night=hour<6 || hour>=20;
    switch((tag&3)) {
    case 0: return night ? L"Their fire's still burning out there. I'm staying out here until it goes out."
                         : L"The camp's out past the fields. We hold this edge so they can't get at the houses.";
    default: return night ? L"Keep your voice down. Sound carries over the fields at night."
                          : L"They came for the ranger first. They won't take the fields as well.";
    }
}
inline const wchar_t *townWord(bool relieved) {
    return relieved
        ? L"The fence on the far fields is mended in new timber, and we've raised a cairn for our ranger. Whoever drove the raiders off has a seat by our fire."
        : L"The raiders have gone. The fence is mended in new timber, and a cairn stands on the fields for our ranger.";
}
} }
