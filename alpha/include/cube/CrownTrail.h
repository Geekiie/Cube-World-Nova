#pragma once
#include "cube/Frontier.h"
#include <cmath>
#include <string>

// A lost brassworker's mark. Keep the bearing, post and bird signs in agreement
// without putting a quest, a target or any new persistent data on the chart.
namespace cube::crown_trail {
inline unsigned mix(unsigned n) {
    n ^= n >> 16; n *= 0x7feb352du; n ^= n >> 15; n *= 0x846ca68bu;
    return n ^ (n >> 16);
}
inline bool outOnRoad(int x, int y) {
    const double u = double(x) - wollay::StarterX, v = double(y) - wollay::StarterY;
    const double a = double(x) - wollay::WorldMidpoint, b = double(y) - wollay::WorldMidpoint;
    return u*u + v*v > 3300.0*3300.0 && a*a + b*b > 1100.0*1100.0;
}
inline double heading(int x, int y) {
    return std::atan2(double(wollay::WorldMidpoint) - y, double(wollay::WorldMidpoint) - x);
}
inline const wchar_t *compass(int x, int y) {
    static const wchar_t *const names[] = {L"east", L"northeast", L"north", L"northwest",
                                           L"west", L"southwest", L"south", L"southeast"};
    return names[(8 + int(std::lround(heading(x, y) * 4.0 / 3.141592653589793))) % 8];
}
inline bool marked(unsigned seed, int x, int y) {
    if (!outOnRoad(x, y)) return false;
    const unsigned key = mix(seed ^ 0x6ba355u ^ mix(unsigned(x)) ^ (unsigned(y) * 0x9e3779b9u));
    return key % (frontier::distance(x, y) < 4 ? 23u : 17u) == 0;
}
inline std::wstring inscription(int x, int y, int hour) {
    const wchar_t *first = hour < 6 || hour >= 19 ? L" A swallow of dark brass faces " :
        hour < 9 ? L" A brass swallow catches the light, facing " :
        frontier::distance(x, y) >= 12 ? L" A green brass swallow still faces " :
        L" A tiny brass swallow faces ";
    return std::wstring(first) + compass(x, y) + L".";
}
inline std::wstring hearsay(int x, int y, unsigned voice, unsigned turn, int day, int hour) {
    const unsigned key = mix(voice ^ (unsigned(day) * 0x85ebca6bu));
    if ((key + turn) % 9u || !outOnRoad(x, y)) return {};
    const int distance = frontier::distance(x, y);
    const std::wstring direction = compass(x, y);
    switch ((key >> 12) % 5u) {
    case 0: return L"Even in a gale, the brass swallows here face " + direction + L".";
    case 1:
        if (hour < 6 || hour >= 19) return L"They say the lamps in the middle of the world burn all night.";
        if (hour < 9) return L"Up early? Sometimes a whole flight of swallows goes " + direction + L" at dawn.";
        return L"A carter told me all the old mileposts were counted from the same square.";
    case 2: return distance < 4 ? L"Those little brass birds? My gran said they all look homeward." :
                  L"The old brassworkers called the middle of the world their roost.";
    case 3:
        if (distance >= 96) return L"My atlas wore through at the fold. Right where they drew the towers.";
        if (distance >= 32) return L"The oldest maps have a little crown stamped right in the middle.";
        if (distance >= 12) return L"They say the bell foundries lie far to the " + direction + L".";
        if (distance >= 4) return L"The post riders say the same bird marks the roads on the far side of the world.";
        return L"My grandfather made hinges. His brother cast swallows for the cart roads.";
    default:
        if (hour >= 16 && hour < 20) return L"When the swallows turn " + direction + L", the horses get restless.";
        return L"Ever look under a brass swallow? There's a tiny crown on its belly.";
    }
}

// Share the local migration calendar, leaving individual wingbeats to the
// renderer. One crossing at most in any dawn, noon or dusk window.
struct Passage {
    unsigned window = 0;
    int formation = 0, count = 0;
};
inline Passage passage(unsigned seed, int x, int y, int day, int time) {
    const int minutes = time / 60000;
    if (minutes < 330 || minutes >= 1170 || !outOnRoad(x, y)) return {};
    const int distance = frontier::distance(x, y);
    const bool midday = minutes >= 660 && minutes < 780;
    if (minutes >= 510 && minutes < 990 && !(midday && distance >= 12)) return {};
    const unsigned window = 1u + unsigned(day)*3u + (minutes < 510 ? 0u : midday ? 1u : 2u);
    const unsigned key = mix(seed ^ (window * 0x9e3779b9u) ^
                             mix(unsigned(x / BlocksPerRegion)) ^ (unsigned(y / BlocksPerRegion) * 0x85ebca6bu));
    const int rank = (distance >= 4) + (distance >= 12) + (distance >= 32) + (distance >= 96);
    if (key % 100u >= unsigned(9 + 4 * rank)) return {};
    return {window, 1 + int((key >> 12) % unsigned(1 + rank)), 3 + rank};
}
}
