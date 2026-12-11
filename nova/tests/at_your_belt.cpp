#include "cube/QuickBelt.h"
#include "cube/Serializer.h"
#include "cube/Creature.h"
#include <cstdio>
#include <cstdlib>
#include <limits>
using namespace cube;
static void check(bool ok,const char *message){if(!ok){std::fprintf(stderr,"Failed: %s\n",message);std::exit(1);}}
static ItemStack provisions(int id,int level,int count) {
    ItemStack stack;stack.item.category=ItemCategoryConsumable;stack.item.id=id;
    stack.item.level=short(level);stack.quantity=count;return stack;
}
int main(){
    Creature hero(1);hero.m_playerData=new Creature::PlayerData;auto &p=*hero.m_playerData;
    std::snprintf(hero.m_entityData.name,sizeof(hero.m_entityData.name),"Reed");hero.m_entityData.level=8;
    auto &bag=hero.m_inventory;bag.m_inventoryTabs.resize(InventoryTabCount);
    auto &items=bag.m_inventoryTabs[InventoryTabGeneral];
    items={provisions(ConsumableBomb,1,1),provisions(ConsumableLifePotion,3,2),provisions(ConsumableLifePotion,3,5),
           provisions(ConsumableLifePotion,7,1),provisions(ConsumableManaPotion,9,2)};
    int quantity=0;check(belt::find(bag,8,p.quickChoice,&quantity)[1]==0 && quantity==1,"legacy belt starts on first usable");
    p.quickChoice=items[1].item;
    check(belt::find(bag,8,p.quickChoice,&quantity)[1]==1 && quantity==7,"counts matching stacks and grade");
    std::swap(items[0],items[2]);check(belt::find(bag,8,p.quickChoice,&quantity)[1]==0 && quantity==7,"rearranged bag");
    items[0].quantity=items[1].quantity=0;
    check(belt::find(bag,8,p.quickChoice,&quantity)[0]<0 && !quantity && !belt::bottle(bag,8,p.quickChoice),"empty belt never chooses bomb");
    items[1].quantity=3;
    check(belt::find(bag,8,p.quickChoice,&quantity)[1]==1 && quantity==3 && belt::bottle(bag,8,p.quickChoice)==unsigned(travel::Bottle::Life),"matching refill and visible bottle");
    check(belt::find(bag,8,items.back().item)[0]<0,"level restriction");
    check(belt::ring(-1,3)==2 && belt::ring(7,3)==1 && belt::ring(4,0)==-1 && belt::ring((std::numeric_limits<int>::min)(),3)==1,"wrap and empty ring");
    BytesIO legacy;Item blank;belt::read(legacy,blank);check(blank.category==ItemCategoryNone,"absent record");
    auto savedChoice=p.quickChoice;
    p.lifeways.songs=5;BytesIO saved;Serializer(&saved).saveCreature(&hero);
    saved.m_offset=0;Creature other(2);Serializer(&saved).loadCreature(&other);
    check(belt::same(other.m_playerData->quickChoice,savedChoice) && other.m_playerData->lifeways.songs==5,"choice shares character save with songs");
    BytesIO raw;belt::write(raw,savedChoice);raw.m_data.pop_back();raw.m_offset=0;
    belt::read(raw,blank);check(blank.category==ItemCategoryNone,"truncated record");
    std::puts("PASS selected belt type and grade, restacking, refills, depleted and ineligible supplies, co-op bottle, ring bounds and character save with songs.");
    return 0;
}
