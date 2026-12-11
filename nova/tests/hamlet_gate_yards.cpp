#include "cube/HamletGateYards.h"
#include "cube/Serializer.h"
#include "cube/World.h"
#include "cube/WorldBlocks.h"
#include <cassert>
#include <cstdio>
#include <memory>

using namespace cube;
using namespace cube::wollay;

int main()
{
    for(int seed:{2015,2017,48136}) {
        auto world=std::make_unique<World>(nullptr,false);
        auto &w=*world;
        w.m_spriteManager.loadSprites("");
        w.setup(seed,"frontage-in-town",LayoutSource::FoldedHost);
        w.prepareArrival();
        const int x=int(w.m_spawnPoint[0]),y=int(w.m_spawnPoint[1]);
        auto *r=w.getRecord(x/BlocksPerSceneryRecord,y/BlocksPerSceneryRecord);
        assert(r && r->kind==Region::Record::SceneryCity);
        const auto town=townPlan(r->seed,int(r->center[0]),int(r->center[1]),r->radius);
        if(!w.zone(x/256,y/256))w.generateZone(x/256,y/256);
        auto z=w.zone(x/256,y/256);
        assert(z);
        int saw=-1,store=-1;
        for(int i=0;i<int(z->m_objects.size());++i) {
            const auto &object=z->m_objects[i];
            if(!gateYardFixture(object.unused38))continue;
            const bool garden=object.unused38==GateYardStore;
            if(garden)store=i;else saw=i;
            const auto p=gateYard(town,garden);
            const int h=int(object.position[2])-1;
            assert(w.getBlock(int(object.position[0]),int(object.position[1]),h,z).isSolid());
            if(garden) {
                assert(object.type==StaticObjectChest && object.active==StaticObjectStockedChest);
                int produce=0,wood=0,plants=0;
                for(const auto &tab:object.inventory.m_inventoryTabs)for(const auto &stack:tab) {
                    if(stack.item.category!=ItemCategoryMaterial)continue;
                    if(stack.item.id==MaterialItemLog && stack.item.material==ItemMaterialWood)wood+=stack.quantity;
                    if(stack.item.id==MaterialItemPumpkin || stack.item.id==MaterialItemPineapple)produce+=stack.quantity;
                }
                for(const auto &plant:z->m_plants) {
                    auto local=wardLocal(town,int(plant.position[0]),int(plant.position[1]));
                    if(magnitude(local.u-p.station)<=6 && local.v*p.hand>=9 && local.v*p.hand<=24 &&
                       (plant.type==PlantSunflower || plant.type==PlantPumpkinLeaves || plant.type==PlantPineappleLeaves))++plants;
                }
                assert(wood==1 && produce==1 && plants>=12);
            } else {
                assert(object.type==StaticObjectSaw);
                auto rear=p.at(-4,14);
                assert(w.getBlock(wardX(town,rear),wardY(town,rear),h+5,z).isSolid());
            }
            // Raw centerline stays free, and the inspector can turn off it and
            // walk up to the real tool or garden store without a climbing action.
            int prior=-1;
            for(int b=-9;b<=8;++b) {
                const auto wp=p.at(gatePathAlong(p,b),b);
                int wx=wardX(town,wp),wy=wardY(town,wp);
                int floor=h+1;
                while(floor>h-3 && !w.getBlock(wx,wy,floor,z).isSolid())--floor;
                if(b<=-4)assert(w.getBlock(wx,wy,floor,z).blockType()==BlockRoad);
                if(floor<h-1 || (prior!=-1 && magnitude(prior-floor)>1))std::printf("Bad ingress seed %d, garden %d, b %d, floor %d, prior %d, fixture grade %d.\n",seed,int(garden),b,floor,prior,h);std::fflush(stdout);
                assert(floor>=h-1 && (prior==-1 || magnitude(prior-floor)<=1));
                for(int above=1;above<=3;++above)assert(w.getBlock(wx,wy,floor+above,z).blockType()==BlockAir);
                prior=floor;
            }
        }
        std::printf("Seed %d at %d,%d, radius %.0f, saw slot %d, food store %d.\n",seed,x,y,r->radius,saw,store);std::fflush(stdout);
        if(seed==2015) {
            assert(saw>=0 && store>=0);
            // The real old flag-only prefix still restores when the two current
            // fixtures are added. An empty store from a new save stays empty.
            const auto tail=z->m_objects;
            const int prefix=(std::min)(saw,store);
            assert(prefix>0 && int(tail.size())==prefix+2);
            z->m_objects.resize(prefix);
            z->m_objects[prefix-1].active=StaticObjectInactive;
            BytesIO old;Serializer(&old).saveZone(z);
            z->m_objects=tail;z->m_objects[prefix-1].active=StaticObjectActive;
            old.m_offset=0;Serializer(&old).loadZone(&w,z);
            assert(z->m_objects[prefix-1].active==StaticObjectInactive);
            assert(z->m_objects[store].active==StaticObjectStockedChest);
            z->m_objects[store].active=StaticObjectInactive;
            BytesIO now;Serializer(&now).saveZone(z);z->m_objects=tail;
            now.m_offset=0;Serializer(&now).loadZone(&w,z);
            assert(z->m_objects[store].active==StaticObjectInactive);
        }
    }
}
