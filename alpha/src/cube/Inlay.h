#pragma once
#include "cube/ItemIds.h"
namespace cube::inlay {
// Iron is non-elemental. Its otherwise unused spirit level stores a tagged
// RGB swatch without adding fields to items, characters or network packets.
inline bool set(int material,int level) {
    return material==ItemMaterialIron && ((unsigned(level)>>24)==0x49||(unsigned(level)>>24)==0x4a);
}
inline int shade(int kind,int r,int g,int b,int index) {
    // The swatch is an exact sample, including very dark leather and pale metal.
    return 0x49000000|(r<<16)|(g<<8)|b;
}
template<class Color> Color tint(int level,Color color) {
    for(int i=0;i<3;++i)color[i]*=float((level>>(16-i*8))&255)/255.f;
    return color;
}
}
