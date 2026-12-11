#include "cube/Field.h"
#include "cube/WollayLands.h"
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <queue>
#include <set>
#include <utility>

namespace cube { namespace wollay {
struct Zone { std::unique_ptr<Field[]> m_fields{new Field[256*256]}; };
struct CaveSite { int blastX,blastY,floorZ; };
#include "tide_carver.inc"

void walk(int floor)
{
    Zone zone;
    CaveSite site{60,91,floor};
    // Initialize implicit bedrock under a real surface, including the old
    // seven-wide gallery and the side passage to the surviving fishing pool.
    for(int x=59;x<=103;++x)for(int y=72;y<=103;++y) {
        auto &f=zone.m_fields[x+y*256];
        f.m_baseZ=floor+11;
        f.resize(5,0);
        for(int j=0;j<f.m_size;++j) f.m_blocks[j]=Block(Color(72,80,81),BlockRock);
        if(std::abs(y-91)<=3 || (std::abs(x-89)<=3 && y>=91))
            room(zone,x,y,floor,5,false);
    }
    carveTideSeam(zone,site);
    auto read=[&](int x,int y,int z) {
        auto &f=zone.m_fields[x+y*256];
        return f.getBlock(z-f.m_baseZ);
    };
    auto walkable=[&](int x,int y) {
        if(!read(x,y,floor).isSolid())return false;
        for(int h=1;h<=3;++h) {
            const auto block=read(x,y,floor+h);
            if(block.blockType()!=BlockAir || !block.isInterior())return false;
        }
        return true;
    };
    std::set<std::pair<int,int>> seen;
    std::queue<std::pair<int,int>> pending;
    auto add=[&](int x,int y) {
        if(x>=60 && x<=101 && y>=74 && y<=101 && walkable(x,y) && seen.emplace(x,y).second)
            pending.emplace(x,y);
    };
    add(65,91);
    while(!pending.empty()) {
        auto [x,y]=pending.front();pending.pop();
        add(x-1,y);add(x+1,y);add(x,y-1);add(x,y+1);
    }
    // Three abreast can reach the lip, turn and walk out again.
    for(int x=81;x<=83;++x)for(int y=80;y<=82;++y)assert(seen.count({x,y}));
    assert(seen.count({89,101}) && seen.count({101,91}));
    for(int h=1;h<=4;++h)assert(read(82,77,floor+h).isSolid());
    assert(read(82,77,floor+1).color!=read(82,77,floor+4).color);
    std::printf("floor %d: %zu walkable columns, exposed face, open pool and east gallery\n",floor,seen.size());
}
} }
int main() {
    cube::wollay::walk(80);
    cube::wollay::walk(-21);
}
