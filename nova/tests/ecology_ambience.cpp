// Production eligibility, save-state and original lantern volume; no game or graphics device.
#include "cube/WollayEcology.h"
#include "cube/MimicTells.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <set>
#include <vector>

using namespace cube::ecology;
int main() {
#ifdef NOVA_WILD_FOOTING
    for(int boundary:{-2048,-1024,0,1024,2048,8340480}) {
        const auto a=prevailing(2015,boundary-1,8389801),b=prevailing(2015,boundary,8389801);
        assert(std::hypot(a.x-b.x,a.y-b.y)<.005f);
        assert(std::hypot(a.x,a.y)<=1.001f);
    }
#endif
#ifdef NOVA_SOLE_WEATHER
    {
    using namespace cube;
    assert(voxelFloor(Fixed(-1.f))==-1 && voxelFloor(Fixed(-1.08f))==-2);
    const Fixed raisedBoot(139.25f),childBoot(137.75f);
    assert(voxelFloor(raisedBoot-Fixed(2.17f))==137);
    assert(voxelFloor(childBoot-Fixed(.68f))==137);
    assert(clothAbsorption(ItemMaterialSilk)>0 && clothAbsorption(ItemMaterialLinen)>0 &&
           clothAbsorption(ItemMaterialCotton)>clothAbsorption(ItemMaterialSilk));
    assert(clothAbsorption(ItemMaterialIron)==0 && clothAbsorption(ItemMaterialSilver)==0);
    }
#endif
    for (unsigned seed:{2015u,2017u,763429u}) {
        // Same first MSVC srand/rand value used by World::setup to derive m_generationSeed.
        unsigned world=((214013u*seed+2531011u)>>16)&32767u;
        std::array<int,7> sites{};
        for (int x=32740;x<32804;++x) for (int y=32740;y<32804;++y) {
            bool cave=(((y^world)&3)==0 && ((x^(world>>5))&3)==0);
            auto kind=habitat(world,x,y,false,y%8==4,cave); ++sites[kind];
            assert(habitat(world,x,y,true,true,cave)==Empty);
            assert(kind!=FalseDoor || cave);
            assert(kind!=Border || y%8==4);
        }
        for (int n:sites) assert(n>0);
        assert(sites[Empty]>3000);
        std::printf("Seed %u, zoning sample: %d quiet, %d meadow, %d border, %d nursery, %d rook, %d camp, %d cave candidates.\n",
            seed,sites[Empty],sites[Meadow],sites[Border],sites[Nursery],sites[Roost],sites[FalseCamp],sites[FalseDoor]);
    }
    Memory m; assert(!valid(m)); m.born=2; assert(valid(m) && !matures(m,4) && matures(m,5));
    m.wonUntil=14; m.taintUntil=8; m.revealed=1;
    Memory copy; std::memcpy(&copy,&m,sizeof m); assert(valid(copy) && copy.revealed && copy.wonUntil==14);
    copy.magic=0; assert(!valid(copy));
    assert(roosting(100) && !roosting(720));
    assert(!awakes(25.f,false,false) && awakes(25.f,true,false) && awakes(4.f,false,false));
    assert(awakes(121.f,false,true));
    assert(atDisguise(2.9f,0.f,1.3f,0.f,4.f,3.6f,2.58f,1.7f));
    assert(!atDisguise(4.f,0.f,1.3f,0.f,4.f,3.6f,2.58f,1.7f));
    assert(!atDisguise(0.f,0.f,5.f,0.f,4.f,3.6f,2.58f,1.7f));
    assert(atDisguise(0.f,3.4f,0.f,90.f,5.f,2.f,4.5f,1.7f));
    assert(role(tag(CampJaw,Revealed))==CampJaw && state(tag(Raider,Blighted))==Blighted && role(34)==None);
    for(int disguise=CampJaw;disguise<=HoardJaw;++disguise) {
        auto animal=role(tag(static_cast<Role>(disguise),Quiet));
        assert(mimic(animal) && int(animal)==disguise && state(tag(animal,Revealed))==Revealed);
    }
    assert(!mimic(Wolf) && !mimic(Rook));
    // Each attack has a different reachable footprint and leaves room to evade.
    std::set<std::vector<int>> lanes;
    for(int disguise=CampJaw;disguise<=HoardJaw;++disguise) {
        std::vector<int> struck;
        for(int y=-6;y<=6;++y)for(int x=-6;x<=9;++x)
            if(inMawSweep(Role(disguise),float(x),float(y)))struck.push_back((y+6)*16+x+6);
        assert(!struck.empty() && struck.size()<90 && lanes.insert(struck).second);
    }
    assert(inMawSweep(HouseJaw,4,0) && !inMawSweep(HouseJaw,0,0));
    assert(inMawSweep(PeddlerJaw,7,0) && !inMawSweep(PeddlerJaw,7,2));
    assert(inMawSweep(CampJaw,4,2.5f) && !inMawSweep(CampJaw,4,0));

    assert(track(true,true,false,false,true) && track(true,false,true,true,false));
    assert(!track(true,false,true,true,true) && !track(false,true,false,false,false));
    assert(insects(false,false,true,false,true,.60f,.38f));
    assert(!insects(true,false,true,false,true,.60f,.38f) && !insects(false,false,true,true,true,.60f,.38f));
    assert(!insects(false,true,true,false,true,.60f,.38f) && !insects(false,false,true,false,false,.60f,.38f));
    assert(wind(3,600,130,0)!=wind(3,600,130,5000));
    std::set<unsigned> shapes,colors;
    for (int s=0;s<4;++s) {
        assert(lightStyle(s+1,22)==s);
        unsigned hash=2166136261u; int lens=0,filled=0;
        for (int z=0;z<26;++z) for (int y=0;y<13;++y) for (int x=0;x<13;++x) {
            int value=lanternVoxel(s,x,y,z); assert(value>=0 && value<=3);
            hash=(hash^value)*16777619u; lens+=value==3; filled+=value!=0;
        }
        assert(lens>8 && filled>80 && shapes.insert(hash).second);
        auto c=glow(s); assert(colors.insert((unsigned(c.r)<<16)|(unsigned(c.g)<<8)|c.b).second);
        std::printf("Regional lantern %d: %d occupied voxels, %d lens voxels.\n",s+1,filled,lens);
    }
    std::puts("Ecology and ambience rules passed.");
}
