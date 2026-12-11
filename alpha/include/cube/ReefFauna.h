#pragma once
#include "cube/RaceIds.h"

namespace cube::reef {
constexpr int Tag=0x52460000, Sovereign=10;
struct Animal {const char *name;int race;float body,head,tail,speed,damage;};
inline constexpr Animal animals[]={
    {"Ribbon Sawfin",RaceShark,.84f,.74f,1.75f,1.18f,.82f},
    {"Urchin Puffer",RaceBlowfish,1.35f,1.18f,.62f,.78f,1.12f},
    {"Glass Needle",RaceSapphireFish,.72f,.79f,1.82f,1.38f,.77f},
    {"Amber Sea Drake",RaceSeahorse,1.38f,1.17f,1.36f,.88f,1.04f},
    {"Reef Scuttler",RaceSeaCrab,1.22f,.82f,1.f,1.12f,.98f},
    {"Lantern Gulper",RaceLanternFish,1.24f,1.69f,.78f,.82f,1.22f},
    {"Tide Snapper",RaceTurtle,1.48f,1.18f,.78f,.84f,1.17f},
    {"Copper Razorfish",RacePiranha,.91f,1.26f,1.19f,1.27f,.94f},
    {"Trenchjaw",RaceMawFish,1.45f,1.58f,.79f,.86f,1.31f},
    {"Sandbar Stalker",RaceCrocodile,1.08f,.86f,1.43f,1.03f,1.14f},
    {"Nerath Tidewake",RaceShark,3.8f,1.13f,1.58f,.92f,1.65f}
};
inline int kind(int tag){return tag>=Tag && tag<=Tag+Sovereign?tag-Tag:-1;}
}
