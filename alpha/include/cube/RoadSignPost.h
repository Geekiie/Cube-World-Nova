#pragma once
#include <algorithm>
#include <string>
// A wooden signpost beside a cart road (revision 7 worlds). generateZone chooses the spot
// and keeps this record in the zone; the client draws it as a prop with the names lettered
// on its arms (RoadSignModel.inl) and reads it at the post (RoadSignReading.inl). Nothing here is saved or sent: client and
// host rebuild the same posts from the same roads.
namespace cube::roadsign {
// World revision (World::m_marketTerritories) from which cart roads carry signposts.
constexpr int Revision = 7;
constexpr int MaximumArms = 3;
struct Arm {
    int recordX = 0, recordY = 0; // the town's scenery record
    unsigned seed = 0;            // its record seed, for the name when the record is not loaded
    int distance = 0;             // blocks along the road to the town's middle
    int direction = 0;            // 0 is -y, clockwise in eighths; patch 725: the compass calls -y south, and the bubble's words follow the compass
    float dx = 0, dy = -1;        // the arm's pointing direction along the road (unit)
};
struct Post {
    int x = 0, y = 0, z = 0; // the ground block the post stands on
    int count = 0;
    Arm arms[MaximumArms];
    // 2.2.9: a guild fingerpost in a town (TownGuildHall.cpp plantGuildPosts): one guild-blue arm
    // lettered GUILD and the steps to the hall, drawn like the road posts but read through its
    // GuildPost object (the road reading skips it).
    bool guild = false;
};
// A distance in blocks to the nearest 10, with thousands grouped: "2,340".
inline std::wstring blocks(int distance)
{
    distance = (std::max)(10, (distance + 5) / 10 * 10);
    std::wstring text = std::to_wstring(distance);
    for (int i = int(text.size()) - 3; i > 0; i -= 3) text.insert(size_t(i), L",");
    return text;
}
}
