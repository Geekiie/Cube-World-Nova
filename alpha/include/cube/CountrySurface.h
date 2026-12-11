#pragma once
#include "cube/Field.h"
#include <algorithm>
#include <array>
#include <cstdint>

namespace cube::country_view {
constexpr int regionSide=129, samples=32, pitch=8;
struct Column {
    int top=0, foot=0;
    unsigned char red=0,green=0,blue=0,kind=0;
    unsigned char sideRed=0,sideGreen=0,sideBlue=0;
};
struct Surface {
    std::array<Column,samples*samples> columns{};
    unsigned revision=0;
};

// Read actual uppermost materials. Looking under a sitting canopy matters on
// the skyline: a leaf or bridge parapet must not become a full-height pillar.
inline Column readField(Field &f) {
    int i=f.m_size-1;
    while(i>=0 && f.m_blocks[i].blockType()==BlockAir) --i;
    if(i<0 || (i+f.m_baseZ<0 && f.m_blocks[i].isAboveWater()==false))
        return {1,-2,61,108,158,BlockWater,56,95,139};
    const auto &b=f.m_blocks[i];
    const int top=f.m_baseZ+i+1;
    int foot=top-1;
    if(b.blockType()==BlockLeaves || b.blockType()==BlockTree || b.blockType()==BlockBuilding) {
        for(int j=i-1;j>=0 && i-j<=52 && f.m_blocks[j].isSolid();--j)foot=f.m_baseZ+j;
    }
    if(b.blockType()==BlockWater)return {top,foot,67,122,169,BlockWater,57,100,148};
    auto wall=b.color;
    if(b.blockType()==BlockBuilding) {
        for(int j=i-3;j>=0 && i-j<=24;--j) {
            const auto &under=f.m_blocks[j];
            if(under.blockType()!=BlockBuilding)continue;
            wall=under.color;break;
        }
    }
    return {top,foot,b.color[0],b.color[1],b.color[2],static_cast<unsigned char>(b.blockType()),
            wall[0],wall[1],wall[2]};
}
inline Column readSquare(Field *fields,int x,int y) {
    const int first=x*pitch+y*pitch*256;
    // The median excludes stray leaves and one-block signs, while even a
    // narrow coherent line of roof tiles survives reduction.
    Column a=readField(fields[first+2+2*256]), b=readField(fields[first+5+4*256]);
    Column c=readField(fields[first+3+6*256]);
    if(a.top>b.top)std::swap(a,b);
    if(b.top>c.top)std::swap(b,c);
    return a.top>b.top?a:b;
}
inline void refreshChunk(Surface &surface,Field *fields,int chunk) {
    const int ox=(chunk%8)*4, oy=(chunk/8)*4;
    for(int j=oy;j<oy+4;++j)for(int i=ox;i<ox+4;++i)
        surface.columns[j*samples+i]=readSquare(fields,i,j);
}
// Blocks of rendered country (and the fog scale outdoors). Alpha's fog ended at
// the loaded mesh radius, at most 640 blocks. The default 50 reaches 1,696
// blocks of continuous distant terrain; 100 reaches 2,496. (2.2.3 raised the
// default to 2,052 blocks: 1.45x the far tiles, ~1.24x the drawn plants and a
// longer creature range through the derived fades. 2.2.4 restores 2.2.1.)
inline int sight(int preference) {
    return 896+16*(std::clamp)(preference,0,100);
}
}
