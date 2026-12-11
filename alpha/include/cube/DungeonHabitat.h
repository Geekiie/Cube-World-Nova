#pragma once
#include "cube/Block.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace cube::dungeon_habitat {
// Foot height is floor-local. Check the whole actor after dressing, against the same World::getBlock
// read used in movement. Missing sectors count as obstructed. An animal can balance on a natural slope.
template<class BlockAt>
bool stance(int &foot,int dxHalf,int dyHalf,int tall,bool flying,bool bank,BlockAt blockAt)
{
    const int initial=foot;
    const int offsets[]={0,1,-1,2,-2,3,-3,4,-4};
    for(int dz:offsets) {
        const int z=initial+dz;
        int supported=0;
        bool centerSupported=false,clear=true;
        for(int y=-dyHalf;y<=dyHalf && clear;++y)for(int x=-dxHalf;x<=dxHalf && clear;++x) {
            if(!flying) {
                const Block *bottom=blockAt(x,y,z-1);
                if(!bottom){clear=false;break;}
                if(bottom->isSolid()){++supported;if(!x && !y)centerSupported=true;}
            }
            for(int k=0;k<tall;++k) {
                const Block *b=blockAt(x,y,z+k);
                if(!b || (b->blockType()!=BlockAir && !(bank && b->blockType()==BlockWater))){clear=false;break;}
            }
        }
        const int area=(2*dxHalf+1)*(2*dyHalf+1);
        if(clear && (flying || (centerSupported && supported*3>=area))) {foot=z;return true;}
    }
    return false;
}
}
