#pragma once
#include "cube/ItemIds.h"
namespace cube::inlay {
// Iron is non-elemental. Its otherwise unused spirit level stores a tagged
// RGB swatch without adding fields to items, characters or network packets.
inline bool set(int material,int level) {
    return material==ItemMaterialIron && (unsigned(level)>>24)==0x49;
}
inline int shade(int kind,int r,int g,int b,int index) {
    constexpr int tones[]={0xffd57a,0x829dd4,0x48bfd6,0x8aca53,0xf7692a,0xaa78da,
                           0x69df82,0x96e5ff,0xffcd83,0xdbac56,0xc48758,0x9caac1,0xd28bff};
    const int dye=tones[kind>=0 && kind<13?kind:11];
    const int weight=index%3==0?72:index%3==1?30:51;
    const auto mix=[&](int base,int shift){return (((dye>>shift)&255)*weight+base*(100-weight))/100;};
    return 0x49000000|(mix(r,16)<<16)|(mix(g,8)<<8)|mix(b,0);
}
template<class Color> Color tint(int level,Color color) {
    for(int i=0;i<3;++i)color[i]*=float((level>>(16-i*8))&255)/255.f;
    return color;
}
}
