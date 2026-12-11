#include "cube/CompanionBite.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;
namespace bond=companion_bite;
static void check(bool ok,const char *why){if(!ok){std::fprintf(stderr,"Failed: %s\n",why);std::exit(1);}}
int main() {
    auto space=std::make_unique<World>(nullptr,false);auto &w=*space;w.m_livingGeography=true;w.m_marketTerritories=7;
    w.m_regions[0][0]=new Region;auto *z=new Zone;w.m_regions[0][0]->m_zones[0][0]=z;z->m_position={0,0};
    Creature hare(17),one(18),two(19);
    for(Creature *c:{&hare,&one,&two}) {
        c->m_entityData.position={Fixed(30)+.5f,Fixed(30)+.5f,Fixed(6)+.5f};
        c->m_entityData.appearance.size={1,1,2};c->m_entityData.hp=20;c->m_entityData.level=6;
        c->m_entityData.hostilityType=HostilityPlayer;c->m_entityData.currentAbility=AbilityOfferPetFood;
        c->m_legacySeal[0]=static_cast<unsigned char>(c->m_id);
    }
    hare.m_entityData.hostilityType=HostilityEnemy;hare.m_entityData.race=RaceTurtle;
    hare.m_entityData.level=9;hare.m_entityData.xp=44;hare.m_entityData.questZone={0,0,0};
    Item food;food.category=ItemCategoryPetFood;food.id=RaceTurtle;food.modifier=39;
    for(auto *p:{&one,&two})p->m_entityData.equipment.pet=food;
    check(bond::inReach(w,hare,one),"close, living, matching");
    one.m_entityData.position[0]+=8;check(!bond::inReach(w,hare,one),"walked away during animation");
    one.m_entityData.position[0]-=6;
    for(int height=5;height<10;++height)w.setBlock(31,30,height,solidCube,z);
    check(!bond::inReach(w,hare,one),"stone between animal and hand");one.m_entityData.position=hare.m_entityData.position;
    one.m_entityData.equipment.pet.id++;check(!bond::inReach(w,hare,one),"changed food");one.m_entityData.equipment.pet=food;
    hare.m_entityData.ownerId=two.m_id;check(!bond::inReach(w,hare,one),"already owned");hare.m_entityData.ownerId=0;
    for(int n=1;n<=5;++n) {
        check(bond::nextBite(hare,one)==n && bond::nextBite(hare,two)==1,"individual visits");
        Creature::Buff b;b.type=BuffTameness;b.sourceId=one.m_id;b.strength=n*.2f;b.timeRemaining=5000;hare.setBuff(b);
    }
    hare.findBuff(BuffTameness)->timeRemaining=0;check(bond::nextBite(hare,one)==1,"expired interest");
    check(w.m_database.open("world.db"),"world book");ServerUpdates out;
    check(bond::promise(w,one,hare,out) && !bond::promise(w,one,hare,out),"one promised animal");
    auto g=bond::unpack(out.scarPassages.front());check(g.valid() && g.level==6 && g.race==RaceTurtle && g.xp==44,"native pet identity and capped level");
    w.m_database.close();check(w.m_database.open("world.db"),"cold world");out.scarPassages.clear();
    bond::remind(w,two,out);check(out.scarPassages.empty(),"another traveler");
    bond::remind(w,one,out);check(out.scarPassages.size()==1 && bond::unpack(out.scarPassages.front()).book==g.book,"reconnect without animal in world");
    Database db;check(db.open("character.db"),"scratch character");bool equipped=false;int saves=0;
    auto save=[&](const std::string &key,BytesIO &b){++saves;return db.write(key,b.data(),b.size());};
    check(!bond::receive(db,one,g,[](const auto &,auto &){return false;},equipped) && one.m_entityData.equipment.pet==food,"failed save rolls back food");
    check(bond::receive(db,one,g,save,equipped) && equipped && saves==1 && one.m_entityData.equipment.pet.modifier==44,"immediate pet and receipt");
    db.close();check(db.open("character.db"),"cold character");
    check(bond::receive(db,one,g,save,equipped) && !equipped && saves==1,"one exchange across reconnect");
    auto ack=bond::receipt(g);std::memcpy(ack.homeOwner,two.m_legacySeal.data(),16);bond::acceptReceipt(w,one,ack);
    out.scarPassages.clear();bond::remind(w,one,out);check(out.scarPassages.size()==1,"another seal cannot close the entry");
    std::memcpy(ack.homeOwner,one.m_legacySeal.data(),16);bond::acceptReceipt(w,one,ack);out.scarPassages.clear();
    bond::remind(w,one,out);check(out.scarPassages.empty(),"ack closed entry");
    auto pet=one.m_entityData.equipment.pet;one.m_entityData.equipment.pet=food;
    check(bond::promise(w,one,hare,out),"next journey");auto next=bond::unpack(out.scarPassages.front());
    one.m_entityData.equipment.pet=pet;check(!bond::receive(db,one,next,save,equipped),"unrelated pet kept");
    one.m_inventory.add(food);auto &stack=one.m_inventory.m_inventoryTabs[InventoryTabPets].front();stack.quantity=3;
    check(!bond::receive(db,one,next,[](const auto &,auto &){return false;},equipped) &&
          one.m_inventory.m_inventoryTabs[InventoryTabPets][0].quantity==3,"old pocket rollback");
    check(bond::receive(db,one,next,save,equipped) && !equipped && one.m_inventory.m_inventoryTabs[InventoryTabPets].size()==2 &&
          one.m_inventory.m_inventoryTabs[InventoryTabPets][0].quantity==2,"one ration from a stored stack");
    bond::acceptReceipt(w,one,ack);out.scarPassages.clear();bond::remind(w,one,out);
    check(out.scarPassages.size()==1 && bond::unpack(out.scarPassages.front()).number==next.number,"old receipt cannot release later animal");
    std::puts("PASS: bite reach, blocked and changed offerings, five personal bites, owner-specific cold delivery and receipt, immediate equipped exchange, old pocket stacks and failed-save rollback.");
}
