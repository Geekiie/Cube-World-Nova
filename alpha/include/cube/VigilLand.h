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
// A district spans nine streamed native zones. Landmarks, routes and
// stations are measured from the middle of the central zone in blocks.
struct Pad {int x,y;};
constexpr int Reach=384;
constexpr bool core(int i,int zx,int zy) {
    return unsigned(i)<Count&&zx==sites[i].x()/256&&zy==sites[i].y()/256;
}
// Positive lateral coordinates always face east or south, independently
// of which end the traveler arrived from.
constexpr int seam(int road) {
    constexpr int edge[Roads]={76,0,0,-170,-96,244,-184,212,-50,143,236,-198,
        94,-34,173,-182,153,0,74,0,0,94,-117,0,-104,0,210,154,-66,0,0};
    return unsigned(road)<Roads?edge[road]:0;
}
constexpr Pad campPad(int i) {
    constexpr Pad fire[Count]={
        {-190,101},{-4,56},{-210,285},{-242,275},{-286,-157},
        {-134,288},{-292,262},{-293,-166},{237,-282},{-48,289},
        {123,290},{-312,211},{-283,-189},{88,286},{-55,303},
        {157,289},{289,-161},{286,140},{185,289},{69,284},
        {-200,284},{174,291},{294,87},{-140,280},{-222,279},
        {-297,-103},{-239,274},{202,289},{-284,164},{-78,293}};
    return fire[i];
}
constexpr Pad coffer(int i) {
    constexpr Pad chest[Count]={
        {135,219},{-42,-124},{-275,139},{146,14},{-219,117},
        {197,-91},{179,144},{-167,53},{193,144},{-213,14},
        {162,-59},{126,-112},{-97,-206},{218,126},{-241,83},
        {207,15},{57,-218},{145,211},{239,5},{-180,114},
        {-103,105},{-207,160},{125,190},{133,132},{-224,30},
        {198,114},{102,89},{-223,127},{-171,-85},{-191,-69}};
    return chest[i];
}
constexpr Pad relic(int i) {
    constexpr Pad pickup[Count]={
        {-132,213},{-108,156},{76,188},{-121,182},{177,43},
        {-212,86},{-212,-124},{175,195},{114,-112},{156,207},
        {-97,38},{176,196},{57,176},{48,-151},{126,-198},
        {-189,158},{208,-89},{94,-192},{-190,-85},{205,-171},
        {132,167},{150,79},{157,-115},{-188,-93},{153,-145},
        {-118,118},{201,-67},{-180,-196},{117,180},{153,98}};
    return pickup[i];
}
constexpr Pad npc(int i,int k) {
    if(i==1) {
        constexpr Pad hall[]={{5,49},{0,-68},{68,15},{-66,-22},{21,-16},{-4,22},{68,15}};
        return unsigned(k)<7?hall[k]:hall[0];
    }
    switch(i) {
    case 2:return {-149,103};       // lower cell
    case 3:return {262,-121};      // platform below the giant's tower
    case 4:return k?Pad{-173,-103}:Pad{-182,-108};
    case 5:return k==0?Pad{-118,148}:k==2?Pad{-86,143}:Pad{178,-23};
    case 7:return {-88,133};
    case 9:return k==0?Pad{-147,71}:k==2?Pad{129,158}:Pad{110,-179};
    case 11:return {206,-118};
    case 12:return {88,174};
    case 13:return {0,-5};
    case 20:return {12,-9};
    case 21:return k?Pad{-51,192}:Pad{40,10};
    case 22:return {231,67};
    case 23:return {28,-128};
    case 24:return k?Pad{-206,267}:Pad{-137,53};
    case 26:return {8,163};
    case 27:return k?Pad{-120,154}:Pad{88,38};
    default:return {10,48};
    }
}
constexpr Pad lever(int i) {
    return i==11?Pad{236,-102}:i==15?Pad{35,-145}:i==21?Pad{66,-171}:Pad{150,84};
}
constexpr Pad shard(int i) {
    switch(i) {
    case 1:return {-41,23};
    case 2:return {75,94};
    case 3:return {-105,111};
    case 4:return {153,100};
    case 5:return {-231,159};
    case 6:return {-77,172};
    case 8:return {-174,34};
    case 10:return {-32,-54};
    case 11:return {-75,86};
    case 15:return {42,23};
    case 16:return {153,-93};
    default:return {-60,-32};
    }
}
constexpr Pad outpost(int i,int k) {
    switch(i) {
    case 2:return {-144,197};
    case 3:return k?Pad{-206,-55}:Pad{54,185};
    case 4:return k?Pad{101,162}:Pad{-191,-94};
    case 5:return k?Pad{182,-68}:Pad{-124,132};
    case 6:return k?Pad{112,-103}:Pad{-52,96};
    case 7:return {51,146};
    case 8:return k?Pad{-119,99}:Pad{207,76};
    case 9:return k?Pad{-145,59}:Pad{-83,121};
    case 11:return {-234,164};
    case 14:return {-157,133};
    case 15:return {145,55};
    case 17:return {19,-195};
    case 18:return {-119,-174};
    case 21:return k?Pad{-76,198}:Pad{-192,93};
    case 23:return {15,199};
    case 25:return {135,121};
    case 26:return {192,-27};
    case 27:return {-143,96};
    default:return {0,0};
    }
}
constexpr Pad brazier(int n) {
    return n==0?Pad{-199,144}:n==1?Pad{126,149}:Pad{-172,-89};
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
    case 2:return {19,-87};
    case 5:return {-108,141};
    case 11:return {77,-153};
    case 13:return {-77,-174};
    case 15:return {52,-154};
    case 20:return {-186,271};
    case 23:return {17,-74};
    case 25:return {0,-78};
    default:return {0,-76};
    }
}
// The survey reads these from the same authored survey points. Ground
// must still be checked against actual installed fields and objects.
int routeCount(int i);
bool onFootpath(int i,int x,int y);
Pad routePoint(int i,int index);
// t is the eased fraction between the centers of the boarding plates.
// Lift the carriage beyond the flat sill before the steep descent. The
// four flights drop 47–59 blocks. All clear a 3.28 by 3.9 by 7.9 cage.
inline float carriageRise(int road,float t) {
    return (elevator(road)?21.f:0.f)*4.f*t*(1.f-t);
}
}
