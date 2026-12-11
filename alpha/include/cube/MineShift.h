#pragma once
#include "cube/TownDepths.h"
#include <array>

namespace cube::town_depths {
using MinePad=std::array<int,2>;
struct MineShiftPlan {std::array<MinePad,4> stops;MinePad facing;};
inline MineShiftPlan mineShift(Role role) {
    switch(role) {
    case Surveyor:return {{MinePad{-37,16},MinePad{-38,19},MinePad{-39,22},MinePad{-37,20}},MinePad{-39,24}};
    case Quartermaster:return {{MinePad{-22,19},MinePad{-23,20},MinePad{-22,21},MinePad{-23,21}},MinePad{-20,22}};
    case LakeGuide:return {{MinePad{0,31},MinePad{-2,29},MinePad{-3,26},MinePad{-2,28}},MinePad{-6,26}};
    default:return {{MinePad{2,43},MinePad{1,41},MinePad{0,39},MinePad{2,41}},MinePad{0,37}};
    }
}
inline int mineShiftPhase(int tag) {
    return marked(tag) && (tag&0xe0)==0x80 ? ((tag>>3)&3)+1 : 0;
}
inline int mineShiftTag(int tag,Role role,int phase) {
    return (tag&~255)|int(role)|(phase?0x80|((phase-1)<<3):0);
}
}
