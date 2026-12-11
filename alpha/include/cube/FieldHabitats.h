#pragma once
#include "cube/Block.h"
#include "cube/WollayLands.h"

namespace cube { namespace fieldcraft {
enum SurfaceHabitat { Wetland=6, Alpine=7, Dryland=8, Woodland=9 };

constexpr SurfaceHabitat surfaceHabitat(wollay::Biome land,int ground,float heat,float moisture,
                                        bool waterBank,int fallingSlopes) {
    if(ground==BlockSnow)return Alpine;
    if(land==wollay::Swamp)return Wetland;
    if(land==wollay::Savanna || land==wollay::DeadLands)return Dryland;
    if(heat<.27f || (heat<.42f && fallingSlopes>=2))return Alpine;
    if(waterBank)return Wetland;
    if(ground==BlockSand || (heat>.40f && moisture<.28f))return Dryland;
    return Woodland;
}
}}
