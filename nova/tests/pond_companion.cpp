// Generate the ordinary 2015 trading garden and inspect its public shop, soil
// and animal. A native pet item can only represent the original race.
#include "cube/ServerUpdates.h"
#include "cube/Spawn.h"
#include "cube/WildCompanion.h"
#include "cube/WorldBlocks.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <memory>
using namespace cube;
int main() {
    auto world=std::make_unique<World>(nullptr,false);auto &w=*world;
    w.m_spriteManager.loadSprites("");w.setup(2015,"reed-bed",LayoutSource::RegionalHost);
    const int zx=8340650/256,zy=8389725/256;
    w.generateZone(zx,zy);auto *zone=w.zone(zx,zy);assert(zone);
    const Spawn *keeper=nullptr,*slime=nullptr;
    for(auto *s:zone->m_spawns) {
        if(std::strcmp(s->name,"Nell Reed")==0)keeper=s;
        if(s->hostilityType==HostilityPet && s->race==RaceGreenSlime)slime=s;
    }
    assert(keeper && slime && slime->m_behavior);
    auto &pos=slime->position;
    const int x=int(pos[0]),y=int(pos[1]),z=int(pos[2]);
    const auto ground=w.getBlock(x,y,z-1,zone).blockType();
    assert(ground==BlockGrass || ground==BlockGround || ground==BlockSnow);
    assert(w.getBlock(x,y,z,zone).blockType()==BlockAir);
    const plasma::Vector<3,float> toKeeper(keeper->position-pos);
    assert(toKeeper.squaredLength()<150.f);
    const Item *jelly=nullptr;
    for(const auto &tab:keeper->inventory.m_inventoryTabs)for(const auto &stack:tab)
        if(stack.quantity>0 && stack.item.category==ItemCategoryPetFood && stack.item.id==PetFoodGreenJelly)
            jelly=&stack.item;
    assert(jelly);
    Creature wild(100);auto &e=wild.m_entityData;e.race=slime->race;
    assert(wollay::acceptsPetFood(e,*jelly));
    Item wrong=*jelly;wrong.id=PetFoodPinkJelly;assert(!wollay::acceptsPetFood(e,wrong));
    e.appearance.appearanceFlags|=1<<AppearanceFlagSummoned;
    assert(!wollay::acceptsPetFood(e,*jelly));
    e.appearance.appearanceFlags=0;
    for(int i=0;i<fieldcraft::Count;++i) {
        e.race=fieldcraft::species[i].rig; e.questZone[2]=fieldcraft::Wild|i;
        Item same=*jelly;same.id=e.race;
        assert(!wollay::acceptsPetFood(e,same));
    }
    std::printf("Nell's authentic green jelly and wild slime at %d %d %d; soil %d, reed bank; all 100 borrowed rigs and summoned slimes rejected.\n",x,y,z,int(ground));
}
