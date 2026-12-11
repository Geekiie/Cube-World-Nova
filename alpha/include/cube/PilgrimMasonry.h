#pragma once
#include <array>

namespace cube::wollay {
struct MasonryBlock {int u=0,v=0,h=0;};
struct MasonryCourse {std::array<MasonryBlock,3> blocks{};int count=0;};
constexpr int MasonryView=1<<10;
inline int masonryShift(int stage,int phase){return 2*(3*stage+phase-1);}
inline int handworkView(int view,unsigned work) {
    const int stage=view&7,phase=(view>>6)&3;
    if(!(view&8) || stage>=5 || !phase)return view;
    return view|MasonryView|int(((work>>masonryShift(stage,phase))&3u)<<8);
}
}
