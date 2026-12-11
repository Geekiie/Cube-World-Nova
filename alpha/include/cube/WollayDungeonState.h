#pragma once
#include "cube/Region.h"

namespace cube {
namespace wollay {
inline bool hasDungeon(int kind)
{
    return kind != Region::Record::SceneryNone && kind != Region::Record::SceneryCity &&
           kind != Region::Record::SceneryPortal;
}
// Dungeon kills have no tally in Alpha. Negative values timestamp the clear in
// the existing saved and replicated field. A legacy completed tally gets dated
// on first read, so upgrading an old world preserves its reward claim.
inline void stampClear(MissionState &state, int day)
{
    state.killCount = -1 - day;
}
inline bool prepareDungeon(Region::Record &site, int day)
{
    MissionState &state = site.mission;
    if (!hasDungeon(site.kind)) return false;
    if (state.kind == MissionDungeon && state.progress == MissionCompleted) {
        if (state.killCount >= 0) { stampClear(state,day); return true; }
        if (static_cast<long long>(day) + 1 + state.killCount < 2) return false;
    } else if (state.kind == MissionDungeon && state.level == site.level && state.seed == site.seed) {
        return false;
    }
    state = MissionState();
    state.seed = site.seed;
    state.kind = MissionDungeon;
    state.level = site.level;
    state.rarity = static_cast<unsigned char>(site.rarity);
    state.targetZone = plasma::Vector<2,int>((int)site.center[0] / 256, (int)site.center[1] / 256);
    return true;
}
}
}
