#pragma once
#include <algorithm>

namespace cube::river {
struct Terrace {
    float ground,depth;
    int water,bed,firstWet;
    int wetLayers() const {return (std::max)(0,water-firstWet+1);}
};
// Shallow shoulders grade down to the full native pool depth at its center.
inline int poolDepth(const Terrace &pool,float edge) {
    return (std::min)(pool.wetLayers(),1+int((std::clamp)(edge*5.0f,0.0f,4.0f)));
}
inline Terrace column(float terrain) {
    const float ground=(std::max)(0.f,terrain);
    const int water=int(ground)/5*5;
    float depth=(ground-water)/5.f;
    if(depth<.5f)depth*=2.f;
    else {
        depth=1.f-(depth-.5f)*4.f;
        if(depth<0)depth=(depth+1.f)*(depth+1.f)-1.f;
    }
    const int bed=depth<0?int(water-depth*5.f):water;
    return {ground,depth,water,bed,int(water-depth*5.f+2.f)};
}
}
