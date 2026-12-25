#pragma once
#include "cube/Wick.h"

namespace cube::wick {
// Height is the first free voxel, before scenery. Coordinates are in world blocks.
int ground(int worldX, int worldY);
bool hazard(int site, int worldX, int worldY);
// t is the eased fraction between the centers of the boarding plates.
// At the Hold the track has to clear twelve flat blocks before the drop.
inline float carriageRise(int road,float t) {
    return (road==6?22.f:12.f)*4.f*t*(1.f-t);
}
}
