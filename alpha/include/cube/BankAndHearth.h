#pragma once
#include "cube/WollayAngling.h"
namespace cube { namespace angling {
struct WaterRun {
    float restBeat,bodyTurn,tailSweep,fightBeat,crossing,dive;
};
inline constexpr WaterRun runs[SchoolCount]={
    {.0096f,4.4f,30.f,2.75f,3.35f,-.28f}, // storm, hard lateral burst
    {.0045f,2.1f,17.f,1.52f,2.15f,.10f},  // koi, broad turning circle
    {.0039f,1.8f,14.f,1.68f,1.55f,-.51f}, // abyss, dives below its lamp
    {.0078f,4.3f,23.f,2.35f,2.7f,.32f},   // sky, folded into the mesh
    {.0028f,2.7f,18.f,1.33f,5.6f,-.38f},  // leviathan, heavy bow wake
    {.0108f,3.2f,27.f,2.22f,2.75f,.05f},  // perch, short quick reversals
    {.0063f,3.5f,21.f,1.84f,2.55f,-.36f}  // char, lower bank run
};
} namespace wollay {
inline constexpr int EatingAtMat=240,MatMealMs=1380;
} }
