#include "cube/FieldBench.h"
#include "cube/WollayCrafting.h"
#include "cube/Region.h"
#include <cstdio>
#include <cstdlib>
#include <memory>

using namespace cube;
namespace {
void require(bool valid,const char *why) {
    if(!valid){std::fprintf(stderr,"FAIL %s\n",why);std::exit(1);}
}
Item material(int id,int quantity=1) {
    Item i;i.category=ItemCategoryMaterial;i.id=static_cast<unsigned char>(id);i.level=static_cast<short>(quantity);return i;
}
void bankAndDoor(World &w,Creature &person) {
    auto *region=new Region;auto *zone=new Zone;
    w.m_regions[0][0]=region;region->m_zones[0][0]=zone;
    for(int x=58;x<=74;++x)for(int y=56;y<=72;++y) {
        auto &f=zone->m_fields[256*y+x];f.m_baseZ=2;f.resize(2,0);
        f.m_blocks[0]=Block({80,100,65},BlockGround);
        f.m_blocks[1]=Block({72,110,60},x==66 && y==64?BlockWater:BlockGrass);
    }
    auto &e=person.m_entityData;e.position={Fixed(64.5f),Fixed(64.5f),Fixed(5)};e.appearance.size={1,1,2};
    fieldcraft::WorkPoint source;Formula fill;fill.workstationRequired=WorkstationWater;
    require(fieldcraft::atWork(w,person,fill,&source) && int(source[0])==66 && int(source[2])==4,"flask reaches actual exposed surface from dry bank");
    e.position[2]=Fixed(11);require(!fieldcraft::atWork(w,person,fill),"high bridge above water");
    e.position[2]=Fixed(5);
    zone->m_objects.reserve(2);
    auto &portal=zone->m_objects.emplace_back();portal.type=StaticObjectDoor;portal.active=true;
    portal.position={Fixed(65.5f),Fixed(64.5f),Fixed(4)};portal.size={.5f,8.f,6.f};
    require(!fieldcraft::atWork(w,person,fill),"closed door between hand and water");
    portal.active=false;
    auto &bench=zone->m_objects.emplace_back();bench.position={Fixed(67),Fixed(64.5f),Fixed(4)};
    bench.size={1.4f,1.2f,1.2f};
    w.getCellObjects(8,8)->emplace_back(&bench,plasma::Vector<3,int>(0,0,1));
    Formula hammer;
    for(const auto station:{WorkstationAnvil,WorkstationWorkbench,WorkstationSaw,WorkstationFurnace,WorkstationSpinningWheel,WorkstationLoom,WorkstationCampfire}) {
        hammer.workstationRequired=station;bench.type=fieldcraft::benchType(station);
        portal.active=false;require(fieldcraft::atWork(w,person,hammer,&source) && source==bench.position,"reachable native station");
        portal.active=true;require(!fieldcraft::atWork(w,person,hammer),"closed door blocks the same station");
    }
    e.flags|=1<<CreatureFlagInWater;
    require(fieldcraft::atWork(w,person,fill),"old wading access");
    e.flags=0;portal.active=false;
    auto &wet=zone->m_fields[256*64+64];wet.m_blocks[1]=Block({74,80,90},BlockWet);
    require(fieldcraft::atWork(w,person,fill,&source) && int(source[0])==64,"old wet-ground access");
    std::puts("PASS dry bank, real surface, bridge, wading, wet soil and seven stations behind closed and open doors.");
}
void recipeBook(World &w,Creature &person) {
    auto fiber=material(MaterialItemFiber),log=material(MaterialItemLog),bottle=material(MaterialItemWaterFlask);
    Formula thread;thread.workstationRequired=WorkstationLoom;
    thread.result=material(MaterialItemWaterFlask,3);thread.ingredients={{fiber,2},{log,1},{fiber,3}};
    person.m_entityData.level = thread.result.level; // Meet the recipe level gate before testing delivery.
    const auto recipe=wollay::recipeForBook(thread);
    require(recipe.ingredients.size()==2 && recipe.ingredients[0].quantity==5,"duplicate line amounts combined");
    auto &bag=person.m_inventory;
    for(int i=0;i<12;++i)bag.add(fiber,i%2?InventoryTabMaterials:InventoryTabGeneral);
    for(int i=0;i<9;++i)bag.add(log);
    require(wollay::batchesInBag(bag,recipe)==2,"batch count across two tabs");
    auto alternate=recipe;
    alternate.ingredients[0].quantity=4;require(!wollay::sameRecipe(recipe,alternate),"same output different bill");
    alternate=recipe;alternate.workstationRequired=WorkstationAnvil;
    require(!wollay::sameRecipe(recipe,alternate) && wollay::sameRecipe(recipe,recipe),"station distinguishes held work");
    Item made;bool extra=false;
    require(wollay::completeRecipe(w,person,recipe,made,extra)==wollay::Crafted && wollay::unitsInBag(bag,bottle)==3,"multi-unit promise delivered");
    require(wollay::batchesInBag(bag,recipe)==1 && wollay::unitsInBag(bag,fiber)==7,"book and payment agree");
    int cap=0;
    while(person.canTakeItem(bottle) && cap++<1000)bag.add(bottle);
    require(cap<1000,"native cap available for test");
    for(auto &tab:bag.m_inventoryTabs)for(auto &stack:tab)if(stack.item==bottle && stack.quantity>1)--stack.quantity;
    const int before=wollay::unitsInBag(bag,bottle);
    require(wollay::completeRecipe(w,person,recipe,made,extra)==wollay::InventoryFull &&
            wollay::unitsInBag(bag,fiber)==7 && wollay::unitsInBag(bag,log)==8 &&
            wollay::unitsInBag(bag,bottle)==before,"half-delivered batch rolls back all ingredients and output");
    thread.ingredients[0].quantity=0;
    require(wollay::recipeForBook(thread).ingredients.empty() && wollay::completeRecipe(w,person,thread,made,extra)==wollay::MissingIngredients,"invalid ingredient cannot give free material");
    std::puts("PASS repeated ingredients, split tabs, changed plans, guaranteed yield, carrying limit and all-or-nothing work.");
}
}
int main() {
    auto world=std::make_unique<World>(nullptr,false);Creature walker(42);
    bankAndDoor(*world,walker);recipeBook(*world,walker);return 0;
}
