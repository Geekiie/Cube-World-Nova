#pragma once
#include "cube/Field.h"

namespace cube::open_water {
constexpr int Missing=-100000;
// Return the height of the last water voxel, matching World's implicit ocean and sealed air.
inline int surface(const Field *field) {
    if (!field || !field->m_blocks || field->m_size<=0) return Missing;
    const int last=field->m_baseZ+field->m_size-1;
    if (last<0) return 0;
    bool airAbove=true;
    for (int i=field->m_size-1;i>=0;--i) {
        const Block &b=field->m_blocks[i];
        const int z=field->m_baseZ+i, type=b.blockType();
        if (type==BlockWater || (type==BlockAir && z<=0 && !b.isInterior()))
            return airAbove && !b.isInterior()?z:Missing;
        if (type!=BlockAir && type!=BlockTree && type!=BlockLeaves) break;
        airAbove=type==BlockAir;
    }
    return Missing;
}
}
