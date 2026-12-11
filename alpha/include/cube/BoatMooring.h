#pragma once
#include "cube/WorldBlocks.h"

namespace cube { namespace angling {
// A rope can settle onto the floor from a little above the waterline.
inline int anchorDrop(World &w,const plasma::Vector<3,Fixed> &position) {
    const auto start=toBlock(position);
    bool submerged=false;
    for(int d=0;d<=96;++d) {
        const auto &cell=w.getBlock(start[0],start[1],start[2]-d,nullptr);
        if(cell.blockType()==BlockWater) submerged=true;
        else if(cell.isSolid()) return submerged?d:0;
        else if(submerged || d>3) return 0;
    }
    return 0;
}
} }
