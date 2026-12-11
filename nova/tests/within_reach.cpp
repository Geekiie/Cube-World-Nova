#include "cube/WorldBlocks.h"
#include "cube/DropSelection.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;
namespace pick=cube::drop_selection;
static void check(bool yes,const char *what){if(!yes){std::fprintf(stderr,"Failed: %s\n",what);std::exit(1);}}
int main() {
    auto zone=std::make_unique<Zone>();auto &z=*zone;
    Creature p(12);std::snprintf(p.m_entityData.name,16,"Fin");
    Item ore;ore.category=ItemCategoryMaterial;ore.id=MaterialItemNugget;ore.material=ItemMaterialIron;ore.level=47;
    p.m_inventory.add(ore);ore.level=3;check(p.canTakeItem(ore) && !p.canTakeItem(ore,2),"bundle counted in base units");
    p.m_inventory.m_cursor=Inventory::unpack(ore);p.m_inventory.m_cursor.quantity=1;
    check(!p.canTakeItem(ore),"pointer also counts");p.m_inventory.m_cursor=ItemStack{};
    Item pet;pet.category=ItemCategoryPetFood;pet.level=2;check(!p.canTakeItem(pet),"one pet food");
    Item spirit=ore;spirit.id=MaterialItemSpirit;spirit.level=12;
    auto stone=Inventory::unpack(spirit);check(stone.quantity==1 && stone.item.level==12,"spirit rank preserved");
    Zone::ZoneItem a,b,c;a.position={Fixed(30),Fixed(30),Fixed(19)};a.spawnKey=234;a.item=ore;
    b=a;b.spawnKey=235;c=a;c.spawnKey=236;z.m_items={a,b,c};
    Interaction use;use.position={0,0,2};use.item=c.item;use.pickupKey=c.pickupKey();use.unused12a=pick::mark(c);
    z.m_items.erase(z.m_items.begin());check(pick::resolve(z,use)==1,"friend picks first piece");
    use.unused12a=short(static_cast<unsigned short>(pick::mark(c))|0x8000u);check(pick::resolve(z,use)==1,"bonus stays on ground when full");
    use.unused12a=1;check(pick::resolve(z,use)<0,"older request keeps slot semantics");
    a.spawnKey=b.spawnKey=0;b.position[2]+=10;z.m_items={a,b};
    use.position[2]=0;use.pickupKey=b.pickupKey();use.unused12a=pick::mark(b);
    check(a.pickupKey()==b.pickupKey() && pick::resolve(z,use)==1,"generated ore on separate floors");
    z.m_items.push_back(b);check(pick::resolve(z,use)<0,"ambiguous piece left in place");
    a.reservationMs=1500;a.reservedId=13;std::snprintf(a.reservedName,16,"Vesa");
    check(!pick::offer(p,a),"friend's reserved piece cannot take focus");a.reservationMs=0;check(pick::offer(p,a),"now public");
    a.hiddenTimeRemaining=200;check(!pick::offer(p,a),"regrowing crop");
    std::puts("PASS: reserved and hidden drops, encoded bundle capacity, pointer stacks, spirit ranks, pet food, co-op pile shifts, older requests, two floors and ambiguous keys.");
}
