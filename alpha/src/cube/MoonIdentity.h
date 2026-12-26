#pragma once
#include "MoonGoods.h"

namespace cube::glade {
// Variant, disguise and reveal are all carried by the existing synchronized
// tag. Read it on each draw so a reveal changes the name and body together.
inline int visibleKind(int tag) {
    const int k=kind(tag);
    return k==False && !(tag&Active) ? Fawn : k;
}
inline std::wstring visibleName(int tag) {
    const int k=visibleKind(tag);
    if(k<0)return {};
    const std::string title=guide[k].name;
    return std::wstring(title.begin(),title.end());
}
}
