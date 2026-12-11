#pragma once
#include "cube/Item.h"
#include <algorithm>
namespace cube::boot_wear {
constexpr unsigned Plain=0x57450000u,Smith=0x534d0000u,SmithWear=0xf804u;
constexpr int PerScuff=20,Last=3*PerScuff;
inline bool plain(const Item &i){return i.category==ItemCategoryFeet && (unsigned(i.formulaCategory)&0xffffff00u)==Plain;}
inline bool tempered(const Item &i){return i.category==ItemCategoryFeet && (unsigned(i.formulaCategory)&0xffff0000u)==Smith;}
inline int miles(const Item &i) {
    const unsigned f=unsigned(i.formulaCategory);
    if(plain(i))return (std::min)(Last,int(f&3)*PerScuff+int((f>>2)&31));
    if(tempered(i))return (std::min)(Last,int((f>>11)&31)+int((f&4)<<3));
    return 0;
}
inline int stamp(int formula,int count) {
    const unsigned f=unsigned(formula);count=std::clamp(count,0,Last);
    if((f&0xffff0000u)==Smith)
        return int((f&~SmithWear)|(unsigned(count&31)<<11)|(unsigned(count&32)>>3));
    if(!f || (f&0xffffff00u)==Plain)
        return count?int(Plain|unsigned(count/PerScuff)|(unsigned(count%PerScuff)<<2)):0;
    return formula;
}
inline int identity(const Item &i) {
    if(plain(i))return 0;
    if(tempered(i))return int(unsigned(i.formulaCategory)&~SmithWear);
    return i.formulaCategory;
}
}
