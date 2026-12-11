#include "cube/QuickBelt.h"
#include "cube/Creature.h"
#include "cube/Serializer.h"
#include <cstdio>
#include <cstdlib>
using namespace cube;
static void check(bool v,const char *m){if(!v){std::fprintf(stderr,"%s\n",m);std::exit(1);}}
int main(){
    Creature c(1);c.m_playerData=new Creature::PlayerData;auto &bag=c.m_inventory;bag.m_inventoryTabs.resize(4);
    Item plain;plain.category=ItemCategoryConsumable;plain.id=ConsumableLifePotion;plain.level=3;
    Item special=plain;special.modifier=23819;special.flags=4;special.formulaCategory=11;special.addSpirit(1,2,3,4,12);
    auto add=[&](Item item,int n){ItemStack s;s.item=item;s.quantity=n;bag.m_inventoryTabs[1].push_back(s);};
    add(special,3);add(plain,6);add(special,2);auto sister=special;sister.spirits[0].level++;add(sister,7);
    int n=0;check(belt::find(bag,4,special,&n)[1]==0 && n==5,"exact siblings");
    c.m_playerData->quickChoice=special;c.m_playerData->lifeways.songs=7;BytesIO save;Serializer(&save).saveCreature(&c);
    save.m_offset=0;Creature back(2);Serializer(&save).loadCreature(&back);
    check(back.m_playerData && back.m_playerData->quickChoice==special && back.m_playerData->lifeways.songs==7,"character and following journal");
    bag.m_inventoryTabs[1][0].quantity=bag.m_inventoryTabs[1][2].quantity=0;
    check(belt::find(bag,4,back.m_playerData->quickChoice,&n)[0]<0 && !n,"depleted waits for exact refill");
    BytesIO old;unsigned length=6;unsigned char v=1;old.write(&belt::Tag,4);old.write(&length,4);old.write(&plain.id,1);
    old.write(&plain.rarity,1);old.write(&plain.material,1);old.write(&v,1);old.write(&plain.level,2);old.m_offset=0;
    bag.m_inventoryTabs[1][0].quantity=1;Item restored;belt::read(old,restored,&bag);check(restored==special,"legacy first stocked recipe");
    BytesIO bad;belt::write(bad,special);bad.m_data[23]=33;bad.m_offset=0;restored=Item{};belt::read(bad,restored);
    check(restored.category==ItemCategoryNone && bad.atEnd(),"damaged count skipped");std::puts("PASS: Exact recipe and grade, cold belt, depleted kind, legacy stack choice and damaged trailer passed.");
}
