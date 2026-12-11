#include "cube/PackEquipment.h"
#include "cube/SkillTree.h"
#include <cstdio>
#include <cstdlib>
using namespace cube;
static void check(bool ok,const char *name) {
    if(!ok){std::fprintf(stderr,"Failed: %s\n",name);std::exit(1);}
}
static Item make(int category,int id,int marker) {
    Item i;i.category=category;i.id=id;i.modifier=marker;i.level=1;return i;
}
static int held(const Inventory &bag,const Item &i) {
    int total=0;for(const auto &tab:bag.m_inventoryTabs)for(const auto &s:tab)
        if(s.item==i && s.quantity>0)total+=s.quantity;
    return total;
}
int main() {
    Creature hero(1);hero.m_playerData=new Creature::PlayerData;
    auto &gear=hero.m_entityData.equipment;auto &bag=hero.m_inventory;
    bag.m_inventoryTabs.resize(InventoryTabCount);
    auto &equip=bag.m_inventoryTabs[InventoryTabEquipment];
    const Item club=make(ItemCategoryWeapon,WeaponGreatmace,1),sword=make(ItemCategoryWeapon,WeaponSword,2),
               shield=make(ItemCategoryWeapon,WeaponShield,3),bow=make(ItemCategoryWeapon,WeaponBow,4);
    equip.resize(1);equip[0].item=club;equip[0].quantity=2;equip.shrink_to_fit();
    gear.weaponRight=sword;gear.weaponLeft=shield;
    check(pack_equipment::equip(hero,equip[0],true),"packed bag swaps two-handed weapon");
    check(gear.weaponRight==club && gear.weaponLeft.category==ItemCategoryNone && held(bag,sword)==1 &&
          held(bag,shield)==1 && held(bag,club)==1,"both displaced items and remaining copy");
    auto use=[&](const Item &i,bool primary) {
        for(auto &tab:bag.m_inventoryTabs)for(auto &s:tab)
            if(s.quantity && s.item==i)return pack_equipment::equip(hero,s,primary);
        return false;
    };
    check(use(sword,false) && gear.weaponLeft==sword && gear.weaponRight.category==ItemCategoryNone &&
          held(bag,club)==2,"alternate hand returns greatmace");
    bag.add(bow);check(use(bow,true) && gear.weaponLeft==bow,"bow on left");
    check(use(sword,true) && gear.weaponRight==sword && gear.weaponLeft.category==ItemCategoryNone && held(bag,bow)==1,
          "replacing left-hand bow releases second hand");
    const Item ring=make(ItemCategoryRing,0,8);bag.add(ring);check(use(ring,false) && gear.ringLeft==ring,"left ring");
    bag.add(ring);check(use(ring,true) && gear.ringRight==ring,"right ring");
    const Item pet=make(ItemCategoryPet,1,9),bait=make(ItemCategoryPetFood,2,10);
    gear.pet=pet;bag.add(bait);check(use(bait,true) && gear.pet==bait && held(bag,pet)==1,"first bait swaps pet");
    bag.add(bait);check(!use(bait,true) && held(bag,bait)==1,"same bait keeps its stack");
    const Item hat=make(ItemCategoryHeadgear,wollay::WayfarerHat,11);
    hero.m_entityData.race=RaceGoblinMale;bag.add(hat);check(!use(hat,true) && held(bag,hat)==1,"hat fit");
    hero.m_entityData.race=RaceHumanMale;check(use(hat,true) && gear.head==hat,"matching hat");
    const Item tool=make(ItemCategorySpecial,0,12);bag.add(tool);hero.m_entityData.currentAbility=AbilityRidePet;
    check(use(tool,true) && gear.special==tool && hero.m_entityData.currentAbility==AbilityNone,"tool switch");
    skill_tree::noteBought(hero,sword,7);
    const int paid=skill_tree::sellPrice(hero,sword,90);
    check(paid==7,"discounted purchase caps later sale quote");
    shopping::PersonalSales book;book.record(5,"Walk",9,sword,paid);book.record(5,"Walk",9,club,0);
    book.record(5,"",9,sword,6);book.record(5,"Walk",9,club,-1);
    BytesIO b;book.write(b);b.m_offset=0;shopping::PersonalSales cold;cold.read(b);
    auto first=cold.find(5,"Walk",9,0),second=cold.find(5,"Walk",9,1);
    check(cold.recent.size()==2 && first!=cold.recent.end() && first->item==club && first->paid==0 &&
          second!=cold.recent.end() && second->item==sword && second->paid==paid,"exact two buyback prices survive");
    std::puts("PASS: equipment, stack growth, both hands, headwear, pets, travel gear and exact merchant receipts.");
    return 0;
}
