#include "WollayFishing.cpp"
#include <memory>
#include <cstdio>
#include <cstdlib>
using namespace cube;
static void check(bool v,const char *m){if(!v){std::fprintf(stderr,"%s\n",m);std::exit(1);}}
int main(){
    auto w=std::make_unique<World>(nullptr,false);w->m_livingGeography=true;w->m_marketTerritories=7;w->m_day=10;
    check(w->m_database.open("bank.db"),"open");
    auto *r=new Region;w->m_regions[0][0]=r;auto *home=new Zone;auto *bank=new Zone;
    home->m_position={0,0};bank->m_position={1,0};r->m_zones[0][0]=home;r->m_zones[1][0]=bank;
    w->setBlock(256,60,19,solidCube,bank);
    Creature player(8),fish(7);auto *s=new Spawn;s->creatureId=fish.m_id;s->questZone[2]=angling::FishTag|angling::Perch;
    s->position={245,60,18};home->m_spawns.push_back(s);fish.m_entityData.spawnSlot={0,0,0};fish.m_entityData.hp=5;
    player.m_entityData.position={255.85f,60.5f,20};std::snprintf(player.m_entityData.name,16,"Reed");player.m_legacySeal[0]=8;
    ServerUpdates out;std::set<Zone*> changes;const auto key=angler_book::ownerKey(player);
    check(w->m_database.write(key,"bad",3),"break page");
    check(!angling::finishedCatch(*w,player,fish,angling::Perch,changes,out) && changes.empty() && fish.m_entityData.hp==5 &&
        bank->m_items.empty() && home->m_items.empty(),"failed page rolls back exact bank");
    check(w->m_database.erase(key),"repair");
    check(angling::finishedCatch(*w,player,fish,angling::Perch,changes,out) && bank->m_items.size()==1 && home->m_items.empty() &&
        changes.count(bank) && changes.count(home) && fish.m_entityData.hp==0,"physical drop crosses bank boundary");
    const auto &drop=bank->m_items.front();check((drop.flags&bank_catch::CatchFlag) && drop.reservedId==player.m_id &&
        int(drop.position[0])==256 && out.scarPassages.size()==1,"reserved catch and signed page");
    check(!angling::finishedCatch(*w,player,fish,angling::Perch,changes,out) && bank->m_items.size()==1,"no second catch");
    std::puts("PASS: adjacent landing bank, absent page rollback, signed retry, complete school and no double catch.");
}
