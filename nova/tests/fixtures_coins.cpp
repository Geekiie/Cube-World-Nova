// Standalone model, contact and purse checks. No graphics or world initialization.
#include "cube/NearbyFixtures.h"
#include "cube/CoinDrop.h"
#include "cube/DropSelection.h"
#include "cube/WollayGrovePortal.h"
#include <cassert>
#include <cstdio>
#include <cmath>
#undef assert
#define assert(cond) do { if(!(cond)) { std::printf("Check failed at line %d: %s\n",__LINE__,#cond); return 1; } } while(false)
using namespace cube;
using namespace cube::fixtures;

// No zone builder or streaming thread. Use only the vectors under test.
Zone::Zone() {}
Zone::~Zone() {}
struct FixtureWorld {
    Zone sample;
    Zone *zone(int x,int y) {
        return x==sample.m_position[0] && y==sample.m_position[1]?&sample:nullptr;
    }
};

int main() {
    // Nearly 2^23 blocks away, a single float loses the narrow gaps.
    const Point at{Fixed(8388763)+.5f,Fixed(8388614)+.5f,Fixed(-512)};
    const Size actor{.84f,.84f,1.90f};
    const int types[]={StaticObjectTable,StaticObjectTable14,StaticObjectStoneTable,StaticObjectDesktop,
        StaticObjectCounter,StaticObjectAnvil,StaticObjectBedTable,StaticObjectMarketStand1,StaticObjectMarketStand2,
        StaticObjectMarketStand3,StaticObjectWorkbench,StaticObjectCustomizationBench,StaticObjectBench,
        StaticObjectSleepingMat,StaticObjectTent,StaticObjectRuneStone,StaticObjectCampfire};
    for(int type:types)for(int turn=0;turn<4;turn++) {
        Zone::ObjectState o;
        o.type=type;o.position=at;o.rotation=turn;o.size={2.25f,2.25f,5.f};
        auto b=bounds(o);
        if(type==StaticObjectDesktop)assert(std::abs(b.span[turn%2]-2.25f)<.001f);
        for(int axis=0;axis<2;axis++)for(float sign:{-1.f,1.f}) {
            Point p=at;
            p[2]+=Fixed(.96f);
            p[axis]+=Fixed(sign*((b.span[axis]+actor[axis])*.5f-.02f));
            assert(enters(b,p,actor,axis,-sign*.08f));
            assert(!enters(b,p,actor,axis,sign*.08f));
            p[axis]+=Fixed(.03f*sign);
            assert(!enters(b,p,actor,axis,-sign*.08f));
            p[axis]-=Fixed(.03f*sign);
            p[2]+=Fixed(b.span[2]);
            assert(!enters(b,p,actor,axis,-sign*.08f));
            p[2]-=Fixed(.03f);
            assert(enters(b,p,actor,2,-.24f));
        }
    }
    Zone::ObjectState door;door.type=StaticObjectDoor;door.active=0;
    assert(!solid(door));door.active=1;assert(solid(door));
    Zone::Plant plant;
    plant.position=at;plant.scale=.09f;
    Box b;
    for(int type:{int(PlantFlowers),int(PlantGrass),int(PlantCaveGrowth),PlantCaveGrowth+7*6+1}) {
        plant.type=type;assert(!rock(plant,b));
    }
    for(int slot:{8,26,44,101,229+1}) {
        plant.type=PlantCaveGrowth+slot;assert(rock(plant,b));
        assert(b.span[0]>.25f && b.span[0]<=1.02f && b.span[2]>.35f);
    }
    for(int i=1;i<=10;++i)
        assert(wollay::groveScenery(wollay::runePortalNode-4+i)==(i==1 || i==3 || i==4 || i==7));
    FixtureWorld w;
    w.sample.m_position={int(at[0])/256,int(at[1])/256};
    Zone::Object stone;
    stone.type=StaticObjectRuneStone;stone.rotation=0;stone.size={2.25f,2.25f,5.f};
    stone.position=at;
    w.sample.m_objects.push_back(stone);
    std::vector<Zone::CellRecord> picked;
    nearby(w,at,12,picked);
    assert(picked.size()==1 && picked.front().id[2]==0);
    w.sample.m_objects.front().position[0]+=Fixed(32);
    nearby(w,at,12,picked);
    assert(picked.empty());
    std::vector<Box> boxes;
    collect(w,at+Point{32,0,0},12,boxes);
    assert(boxes.size()==1 && boxes[0].span[2]==5.f);
    for(int metal=0;metal<3;++metal)for(int n:{1,99,100,32767}) {
        const int cost=coin_drop::units[metal]*n;
        std::vector<Interaction> queue;
        coin_drop::Selection s{true,metal,n};
        int from=cost-1;
        assert(!coin_drop::pay(s,from,queue) && from==cost-1 && queue.empty());
        from=cost+17;
        assert(coin_drop::pay(s,from,queue));
        assert(!coin_drop::pay(s,from,queue) && from==17 && queue.size()==1);
        Item coin;
        assert(coin_drop::decode(queue[0],coin));
        Inventory recipient;
        Zone::ZoneItem pile;
        pile.item=coin;pile.position=at;pile.spawnKey=876;
        assert(pile.availableTo(2,"friend") && pile.availableTo(1,"sender"));
        w.sample.m_items.push_back(pile);
        Interaction take;
        take.type=InteractionPickUp;take.position={0,0,0};
        take.item=coin;take.pickupKey=pile.pickupKey();take.unused12a=drop_selection::mark(pile);
        const int index=drop_selection::resolve(w.sample,take);
        assert(index==0);
        recipient.add(w.sample.m_items[index].item);
        w.sample.m_items.erase(w.sample.m_items.begin()+index);
        assert(drop_selection::resolve(w.sample,take)==-1);
        assert(recipient.m_copperBalance==cost && recipient.m_platinumCoins==0);
        queue[0].item.level=-1;
        assert(!coin_drop::decode(queue[0],coin));
        queue[0].item.level=1;queue[0].item.category=ItemCategoryPlatinumCoin;
        assert(!coin_drop::decode(queue[0],coin));
        queue[0].item.category=ItemCategoryCoin;queue[0].item.material=ItemMaterialIron;
        assert(!coin_drop::decode(queue[0],coin));
    }
    std::puts("Passed 17 furniture types x 4 turns, rock and plant selection, grove tags and 12 coin transfers.");
}
