#pragma once
#include <algorithm>
#include <cmath>
namespace cube::cinder_crossing {
constexpr int first=162,last=201,heatMemory=0x43494e44;
enum Face {Melt,Deck,Apron,Toe};
struct Tread {Face face;int relative;};
inline Tread at(int x,int y) {
    if(std::abs(y)<=2 && (x<180 || x>182))return {Deck,0};
    int bank=std::min(x-first,last-x),side=y<0?-1:1,a=std::abs(y);
    // The ragged ledges are fused into both banks. Descending ribbons lead
    // walkers around the missing span and also lead fallen travelers back up.
    int shore=std::min(9,2+std::max(0,bank));
    if(a>=shore-1 && a<=shore+2)return {Apron,-std::min(4,std::max(0,bank-1)/2)};
    // Low, attached toes reach into the hot bed. The broken nose on the west
    // and east has a landing directly below the edge that the player can see.
    int cadence=((x-first)+(side>0?2:5))%8;
    if((cadence<3 || (x>=177 && x<=185)) && a>=2 && a<shore)
        return {Toe,-4};
    return {Melt,-5};
}
inline bool pier(int x,int y,int height) {
    if(height<=-5)return true;
    if(x<=164 || x>=199)return true;
    // Twin masonry legs carry a lintel. On intervening columns the stream
    // and its shelves remain visible in the true open space under the span.
    int support=(x-first+2)%10;
    return height>=-1 || (std::abs(y)>=1 && (support==0 || support==1 ||
        (height>=-2 && (support<=3 || support>=8))));
}
inline int pumpTop(int bed,int localGrade,int dx,int dy) {
    const int rim=std::min({dx+8,8-dx,dy,3-dy});
    // Three broad front treads, a three-deep top and two long end landings.
    const int side=std::min(dx+8,8-dx);
    const int climb=std::max(0,std::min(side,dy));
    return rim<0?localGrade:std::clamp(bed+2,localGrade-climb,localGrade+climb);
}
}
