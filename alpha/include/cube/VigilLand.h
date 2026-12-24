#pragma once
#include "cube/Vigil.h"

namespace cube::vigil {
// Height is the first free voxel, before scenery. Coordinates are in world blocks.
int ground(int worldX, int worldY);
bool hazard(int site, int worldX, int worldY);
int district(int zoneX, int zoneY);
// The host and each drawing client apply the same surface choice on the
// simulation thread, including after a late zone install. No actor is created.
constexpr int GreatwoodDrop=36;
bool setGreatwoodCourt(World &,bool broken);
unsigned greatwoodRevision();
// Local block offsets. A site's entry, banners and spent arena all share
// the site's datum even when a trail climbs over the intervening ridge.
struct Pad {int x,y;};
// These are found on the actual walkable surface, not the arena datum.
// In particular, use ground(x,y) to put the shard on the rafters, tiled
// roofs or balcony rather than among the supports below.
constexpr Pad shard(int i) {
    switch(i) {
    case 1:return {-41,23};
    case 2:return {75,-16};
    case 3:return {-41,34};
    case 4:return {42,24};
    case 5:return {-54,60};
    case 6:return {-40,-17};
    case 8:return {-74,-26};
    case 10:return {-32,-54};
    case 11:return {72,24};
    case 15:return {42,23};
    case 16:return {42,14};
    default:return {-60,-32};
    }
}
constexpr Pad outpost(int i,int k) {
    switch(i) {
    case 2:return {74,20};
    case 3:return k?Pad{57,-53}:Pad{-69,14};
    case 4:return k?Pad{58,-44}:Pad{-73,27};
    case 5:return k?Pad{70,-59}:Pad{-62,16};
    case 6:return k?Pad{-62,-48}:Pad{67,15};
    case 7:return {-65,-19};
    case 8:return k?Pad{66,-53}:Pad{-68,18};
    case 9:return k?Pad{62,-52}:Pad{-56,15};
    case 11:return {-70,14};
    case 14:return {64,-54};
    case 15:return {-64,-59};
    case 17:return {59,-60};
    case 18:return {-62,-47};
    case 21:return k?Pad{65,-48}:Pad{-71,31};
    case 23:return {66,-21};
    case 25:return {-62,-41};
    case 26:return {59,-55};
    case 27:return {-67,-46};
    default:return {0,0};
    }
}
constexpr Pad brazier(int n) {
    return n==0?Pad{-33,34}:n==1?Pad{46,-13}:Pad{-42,-49};
}
constexpr Pad throne(int n) {
    constexpr Pad seats[]={{-30,34},{-17,28},{9,28},{22,34}};
    return seats[n];
}
constexpr Pad bossFire(int i) {
    constexpr Pad hearths[]={
        {0,-47},{0,-46},{-5,-57},{6,-52},{-9,-43},
        {0,-62},{5,-55},{0,-38},{-6,-54},{0,-59},
        {6,-52},{0,-46},{0,-62},{-7,-55},{6,-49},
        {0,-62},{7,-50},{0,-47},{-5,-41},{0,-54},
        {0,-48},{-9,-42},{8,-55},{-6,-45},{8,-52},
        {0,-49},{5,-45},{0,-60},{-6,-45},{7,-51}
    };
    static_assert(sizeof(hearths)/sizeof(*hearths)==Count);
    return hearths[i];
}
constexpr Pad portal(int i) {
    switch(i) {
    case 1:return {0,-78};
    case 2:return {19,-78};
    case 5:return {-21,-74};
    case 11:return {14,-75};
    case 13:return {-19,-75};
    case 15:return {19,-75};
    case 20:return {0,-74};
    case 23:return {17,-74};
    case 25:return {0,-78};
    default:return {0,-76};
    }
}
// t is the eased fraction between the centers of the boarding plates.
// Lift the carriage beyond the flat sill before the steep descent. The
// four flights drop 47–59 blocks. All clear a 3.28 by 3.9 by 7.9 cage.
inline float carriageRise(int road,float t) {
    return (elevator(road)?21.f:0.f)*4.f*t*(1.f-t);
}
}
