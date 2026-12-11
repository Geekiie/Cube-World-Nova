#pragma once
#include "cube/Block.h"
#include <algorithm>
#include <cmath>

namespace cube { namespace gallery_fossils {
enum Family { Shell, Trilobite, Crinoid, Count };
// A 13 by 13 section of mineral seam. X is shell, o is an incised segment.
inline constexpr const char *plates[Count][13]={
    {"    oXXXXo   ","  oXXooooXX  "," XXo     ooX "," Xo oXXXo  oX","Xo XXoooXX  X","X oXo   oXo X","X Xo oXX Xo X","X Xo XoX Xo X","oX Xo XX X oX"," Xo XXooXX X ","  XXoXXXXoX  ","   oXXooXX   ","     oXXo    "},
    {"      X      ","    oXXXo    ","   XooXooX   ","  XooXXXooX  "," oXXooXooXXo "," XooXXXXXooX "," oXXooXooXXo "," XooXXXXXooX ","  XXooXooXX  ","  oXXXXXXXo  ","   XXoXoXX   ","    oXXXo    ","      X      "},
    {" X  X   X  X "," oX oX Xo XX ","  Xo X X oX  ","X  XXoXoXX  X","oXX oXXXo XXo","  oXXXoXXXo  ","     oXo     ","      X      ","     oXo     ","      X      ","     oXo     ","    oXXXo    ","   XXo oXX   "}
};
inline constexpr unsigned char mineral[Count][2][3]={
    {{218,177,113},{174,141,98}},{{139,174,170},{93,125,129}},{{202,149,125},{156,111,106}}
};
inline char impression(int kind,int along,int height) {
    return kind>=0 && kind<Count && std::abs(along)<=6 && std::abs(height)<=6 ?
        plates[kind][6-height][6+along] : ' ';
}
inline int family(const Block &block) {
    if (block.blockType()!=BlockRock || !(block.type&(1<<BlockFlagInterior))) return -1;
    for(int k=0;k<Count;++k) for(const auto &rgb:mineral[k])
        if(block.color[0]==rgb[0] && block.color[1]==rgb[1] && block.color[2]==rgb[2]) return k;
    // The original amber spiral was blended with this gallery's baked limestone tone.
    for(const auto &rgb:mineral[Shell]) {
        const int light=(3*rgb[0]+6*rgb[1]+rgb[2])/10;
        constexpr int tone[]={255,244,224};
        bool same=true;
        for(int i=0;i<3;++i)
            same &= block.color[i]==(13*rgb[i]+3*(std::min)(255,light*tone[i]/200))/16;
        if(same) return Shell;
    }
    return -1;
}
// Trace a small fan from the reader's eye. Every ray stops at its first opaque block.
// Two independently visible mineral pixels keep single flecks of colored stone out of the book.
template<class Sample>
inline int rubbing(float ex,float ey,float ez,plasma::Vector<3,float> forward, Sample sample) {
    using Vec=plasma::Vector<3,float>;
    if(forward.squaredLength()<.01f) return -1;
    forward.normalize();
    Vec right(forward[1],-forward[0],0);
    if(right.squaredLength()<.01f) right=Vec(1,0,0);
    else right.normalize();
    const Vec up(-forward[2]*right[1],forward[2]*right[0],forward[0]*right[1]-forward[1]*right[0]);
    int previous[Count][3]={};bool seen[Count]={};
    for(int v:{0,-1,1,-2,2})for(int u:{0,-1,1,-2,2}) {
        Vec dir=forward+right*(.10f*float(u))+up*(.10f*float(v)); dir.normalize();
        for(float s=.25f;s<=12.f;s+=.25f) {
            const int x=int(std::floor(ex+s*dir[0])),y=int(std::floor(ey+s*dir[1])),z=int(std::floor(ez+s*dir[2]));
            const auto block=sample(x,y,z);
            if(!block.isSolid()) continue;
            const int k=family(block);
            if(k>=0) {
                if(seen[k] && (previous[k][0]!=x || previous[k][1]!=y || previous[k][2]!=z)) return k;
                seen[k]=true;previous[k][0]=x;previous[k][1]=y;previous[k][2]=z;
            }
            break;
        }
    }
    return -1;
}
}} // namespace cube::gallery_fossils
