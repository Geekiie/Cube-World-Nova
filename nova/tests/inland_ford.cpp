#include <algorithm>
#include <array>
#include <cassert>
#include <cmath>
#include <map>
#include <utility>
#include "cube/FishingIce.h"

namespace test {
using namespace cube;
namespace angling=cube::angling;
enum class Site { None,Ford };
struct Zone {
    std::array<int,2> m_position{0,0};
    struct {Site kind=Site::None;int x=0,y=0,z=0;} m_skyFeature;
};
enum class Banks { Low,Cliffs,OpenChannel,Deep };
struct World {
    Banks banks=Banks::Low;
    int level=130;
    bool transverse=false,tributary=true,continuousRiver=false;
    std::map<std::pair<int,int>,Block> frozen;
    int bed(int x,int y) const {
        const int u=transverse?y:x;
        if(banks==Banks::OpenChannel || (u>=54 && u<=61))
            return level-(banks==Banks::Deep?7:3);
        return level+(banks==Banks::Cliffs?5:1);
    }
    Block getBlock(int x,int y,int z,Zone *) const {
        const int ground=bed(x,y);
        const int type=z<=ground?BlockGrass:z<=level?BlockWater:BlockAir;
        return Block({56,122,115},type);
    }
    float riverDistance(int,int,Zone *) const {return tributary?.009f:.15f;}
};
namespace river { bool continuous(const World &w) {return w.continuousRiver;} }
int surface(Zone &,int,int);
World *current;
int surface(Zone &,int x,int y) {return current->bed(x,y);}
bool wildGround(int type) {return type==BlockGrass;}
void addCell(World &w,Zone &,int x,int y,int z,const Block &water,const Block &ice) {
    assert(z==w.level && water.blockType()==BlockWater && angling::fishingIce(ice));
    assert(w.frozen.emplace(std::make_pair(x,y),ice).second);
}
#include "../src/cube/RiverIce.inl"

void run() {
    for (const bool continuous:{false,true}) for (const bool transverse:{false,true}) {
        World w;Zone z;current=&w;w.transverse=transverse;w.continuousRiver=continuous;
        findInlandFord(w,z,417u);
        assert(z.m_skyFeature.kind==Site::Ford && z.m_skyFeature.z==130);
        assert(w.frozen.size()>=40 && w.frozen.size()<=56);
        for(int u=54;u<=61;++u) {
            const int x=transverse?z.m_skyFeature.x:u,y=transverse?u:z.m_skyFeature.y;
            assert(w.frozen.count({x,y})==1);
        }
    }
    for(const auto banks:{Banks::Cliffs,Banks::OpenChannel,Banks::Deep}) {
        World w;Zone z;current=&w;w.banks=banks;
        findInlandFord(w,z,417u);
        assert(w.frozen.empty() && z.m_skyFeature.kind==Site::None);
    }
    World w;Zone z;current=&w;
    w.tributary=false;assert(!inlandFord(w,z,0,57,57,130));
    w.level=0;w.tributary=true;assert(!inlandFord(w,z,0,57,57,0));
}
}
int main() {test::run();}
