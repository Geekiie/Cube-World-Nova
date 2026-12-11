#pragma once
#include "cube/Block.h"

namespace cube { namespace angling {
using IceColor = plasma::Vector<3,unsigned char>;
inline const IceColor *icePalette()
{
    // First entry is the original floe color, retained for saved blocks.
    static const IceColor palette[]={{149,201,216},{135,184,226},{174,212,241},{203,226,247},
        {229,243,250},{105,157,207},{155,197,230}};
    return palette;
}
inline bool fishingIce(const Block &block)
{
    if (block.blockType()!=BlockSnow) return false;
    for (int i=0; i<7; ++i)
        if (block.color==icePalette()[i]) return true;
    return false;
}
inline IceColor floeColor(int x,int y,unsigned seed)
{
    // Linked pressure cracks cross two pale plates. Wind packs a white rim
    // along the upwind edge. Reflection/rotation varies by school.
    static const char *plate[]={
        "00000400000","00114433200","01512223220","01151222330","15115122234",
        "21111555234","21126225134","01222621550","01233226130","00344333200","00000300000"};
    if (seed&1u) x=-x;
    for (unsigned i=0;i<((seed>>1)&3u);++i) {int t=x;x=-y;y=t;}
    return icePalette()[plate[y+5][x+5]-'0'];
}
} }
