#pragma once
#include <algorithm>
#include <cstdlib>
namespace cube::chamber_banks {
inline int fault(int dx) {return dx/2+(dx<-6?-3:dx>5?2:0);}
struct Crystal {int x,y,height,lean,spread;};
constexpr Crystal crystals[]={{-12,-9,5,-1,1},{-10,-13,7,-2,2},{-8,-8,3,1,1},
    {-5,-6,4,-1,1},{2,5,3,1,1},{7,9,7,2,2},{10,10,11,-2,2},{12,9,6,-2,1},
    {9,7,4,1,1},{3,-10,5,-2,1},{-1,9,4,1,1}};
inline int facet(int x,int y,int z) {
    if(std::abs(y)<=3 || z<=0)return 0;
    int shade=0;
    for(auto &c:crystals) {
        if(z>c.height)continue;
        const int ax=x-c.x-c.lean*(z-1)/c.height,ay=y-c.y;
        const int radius=z==c.height?0:z<=c.height/2?c.spread:1;
        if(std::abs(ax)+std::abs(ay)<=radius)
            shade=(std::max)(shade,z==c.height?4:ax<0?2:ay>0?1:3);
    }
    return shade;
}
inline int shore(int x,int y,int width) {
    const int toe=(std::max)(0,5-std::abs(x-(y<0?-8:7))/2);
    return (std::min)(9,(std::min)(std::abs(y)-2,(std::max)(0,width-std::abs(y)-toe)));
}
inline bool upperSeep(int dx,int y,int width,int z) {
    return dx>=6 && y==width && z>=1 && z<=dx-4 && (z+dx)%4!=0;
}
}
