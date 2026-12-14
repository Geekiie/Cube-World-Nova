#pragma once
#include <algorithm>
#include <cstdlib>
namespace cube::camp_ground {
// Check the entire camp and a walkable verge, including the space between
// tents. A safe center and four corners cannot rule out a trench.
template<class Read>
inline bool pad(int x,int y,int radius,int center,Read read,int &height) {
    int previous[19]{};
    if(radius<1 || radius>9)return false;
    int lo=center,hi=center;
    for(int dy=-radius;dy<=radius;++dy) {
        int last=0;
        for(int dx=-radius;dx<=radius;++dx) {
            int z=0;
            if(!read(x+dx,y+dy,z))return false;
            lo=(std::min)(lo,z);hi=(std::max)(hi,z);
            if(hi-lo>2 || (dx>-radius && std::abs(last-z)>1) ||
               (dy>-radius && std::abs(previous[dx+radius]-z)>1))return false;
            previous[dx+radius]=last=z;
        }
    }
    height=hi;
    return true;
}
}
