#include "cube/CrownGatehouse.h"
#include "cube/WollayCrown.h"
#include "cube/WollayHome.h"
#include "cube/World.h"
#include "cube/ServerUpdates.h"
#include "cube/BytesIO.h"
#include <array>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <memory>
using namespace cube;

static void advance(crownentry::Lane &g,const crownentry::Traffic &view,int ticks) {
    for(int t=0;t<ticks;++t) {
        crownentry::advance(g,view);
        assert(g.raise[0]>=0 && g.raise[1]>=0);
        assert(g.raise[0]<=crownentry::Lift && g.raise[1]<=crownentry::Lift);
        assert(!g.raise[0] || !g.raise[1]);
    }
}
static void bothWickets() {
    namespace entry=crownentry;
    entry::Traffic two;
    entry::observe(two,-1,0,2,80);
    entry::observe(two,-1,0,2,79);
    entry::Lane cart,side;
    advance(cart,two,37);
    assert(cart.raise[entry::Street]==entry::Lift && cart.raise[entry::City]==0);
    entry::Traffic senior;
    entry::observe(senior,-1,0,2,80);
    advance(side,senior,2*entry::Lift);
    assert(side.raise[entry::City]==entry::Lift && cart.raise[entry::City]==0);
    // A second character following very closely still occupies the street sill.
    cart=entry::Lane{};
    entry::Traffic tail=senior;
    entry::observe(tail,entry::Front+.1f,0,2,2);
    advance(cart,tail,30);assert(cart.raise[entry::Street]==entry::Lift);
    advance(cart,two,30);assert(!cart.raise[entry::City]);
    advance(cart,senior,2*entry::Lift);assert(cart.raise[entry::City]==entry::Lift);
    // A returning traveler enters from inside, clears the inner sill, then leaves toward the street.
    entry::Traffic returning;
    entry::observe(returning,entry::Rear-3,0,2,85);
    advance(cart,returning,30);assert(cart.raise[entry::City]==entry::Lift);
    advance(cart,senior,2*entry::Lift);assert(cart.raise[entry::Street]==entry::Lift);
    for(int x=-8;x<=8;++x)if(entry::wicket(x)>=0) {
        assert(entry::sheet(x,2,0)!=entry::Clear);
        for(int h=1;h<=entry::Lift;++h)assert(entry::sheet(x,h,entry::Lift)==entry::Clear);
    }
}
// The released 2.1 cottage blob. Write this shape independently from today's
// private Cottage definition so a production format change cannot change the input.
struct OriginalCottage {
    unsigned format=0x4e480001;
    std::array<unsigned char,16> owner{};
    int revision=7,tier=2,count=2;
    Item stored[24],trophy,pet;
};
static void readHouse(World &w,OriginalCottage &h) {
    BytesIO data; bool found=false;
    assert(w.m_database.readOptional("nova/wollay-home/v1",data,found) && found && data.size()==sizeof(h));
    data.read(&h,sizeof(h));
}
static void cupboard() {
    auto w=std::make_unique<World>(nullptr,false);
    const char *file="the-old-cupboard.db";
    assert(w->m_database.open(file));
    OriginalCottage original;
    original.owner[0]=19;
    original.stored[0].category=ItemCategoryMaterial;original.stored[0].id=MaterialItemLog;
    original.stored[1].category=ItemCategoryConsumable;original.stored[1].id=ConsumableLifePotion;
    original.stored[1].level=7;original.stored[1].modifier=15597;
    original.trophy.category=ItemCategoryMaterial;original.trophy.id=MaterialItemSpirit;
    original.pet.category=ItemCategoryPet;original.pet.level=4;original.pet.modifier=77;
    const char *key="nova/wollay-home/v1";
    assert(w->m_database.write(key,reinterpret_cast<const char*>(&original),sizeof(original)));
    w->m_database.close();assert(w->m_database.open(file));
    auto z=std::make_unique<Zone>();
    Zone::Object drawer;
    drawer.unused38=0x484f0000|(2<<8)|wollay::Withdraw;
    drawer.position={Fixed(6),Fixed(6),Fixed(16)};
    z->m_objects.push_back(drawer);
    ServerUpdates updates;std::set<Zone*> changed;
    Creature owner(10);
    owner.m_entityData.hostilityType=HostilityPlayer;owner.m_entityData.hp=100;owner.m_entityData.position=drawer.position;
    Interaction use;use.position={0,0,0};use.homeRevision=7;use.homeOwner[0]=29;
    wollay::operateHome(*w,*z,owner,use,updates,changed);
    OriginalCottage cold;readHouse(*w,cold);
    assert(!std::memcmp(&original,&cold,sizeof(original)) && z->m_items.empty());
    std::memcpy(use.homeOwner,original.owner.data(),16);use.homeRevision=6;
    wollay::operateHome(*w,*z,owner,use,updates,changed);
    assert(z->m_items.empty());
    use.homeRevision=7;
    wollay::operateHome(*w,*z,owner,use,updates,changed);
    assert(z->m_items.size()==1 && z->m_items.front().item==original.stored[1]);
    assert(z->m_items.front().flags==wollay::HomeDeliveryFlag);
    w->m_database.close();assert(w->m_database.open(file));readHouse(*w,cold);
    assert(cold.owner==original.owner && cold.tier==2 && cold.revision==8 && cold.count==1);
    assert(cold.stored[0]==original.stored[0] && cold.pet==original.pet && cold.trophy==original.trophy);
    BytesIO zoneBytes;bool found=false;
    assert(w->m_database.readOptional("zone0_0",zoneBytes,found) && found && zoneBytes.size());
    assert(wollay::privateDelivery(*w,use));use.homeOwner[0]=29;
    assert(!wollay::privateDelivery(*w,use));
#ifdef NOVA_COTTAGE_DURABLE_PICKUP
    w->m_name="the-old-cupboard";
    const auto package=z->m_items.front();
    const bool dirty=z->m_modified;
    w->m_database.close();
    assert(!wollay::takeHomeDelivery(*w,*z,0));
    assert(z->m_items.size()==1 && z->m_items[0]==package && z->m_modified==dirty);
    assert(w->m_database.open(file) && wollay::takeHomeDelivery(*w,*z,0));
    assert(z->m_items.empty() && !wollay::takeHomeDelivery(*w,*z,0));
    w->m_database.close();assert(w->m_database.open(file));
    BytesIO storedZone;assert(w->m_database.readOptional("zone0_0",storedZone,found) && found);
    int zoneVersion=0,remaining=-1;
    storedZone.read(&zoneVersion,sizeof(zoneVersion));storedZone.read(&remaining,sizeof(remaining));
    assert(remaining==0);
#endif
    char broken=0;assert(w->m_database.write(key,&broken,1));
    use.homeRevision=8;use.homeOwner[0]=19;wollay::operateHome(*w,*z,owner,use,updates,changed);
    BytesIO saved;assert(z->m_homeRestorePending && w->m_database.readOptional(key,saved,found) && found && saved.size()==1);
}
#if defined(NOVA_CROWN_HOUSE_SHIFTS)
static void coldChainHeights() {
    namespace gate=crownentry;
    auto w=std::make_unique<World>(nullptr,false);
    const char *file="the-two-returning-grilles.db";
    std::remove(file);assert(w->m_database.open(file));
    w->m_livingGeography=true;w->m_generationSeed=6618;
    auto &state=w->m_journey;
    state.gateLoaded=state.gateDirty=true;
    state.gatehouse[2][1].raise[gate::Street]=0;
    state.gatehouse[2][1].raise[gate::City]=6;
    state.gatehouse[2][1].occupied=true;state.gatehouse[2][1].outward=true;
    wollay::saveCrownGatehouse(*w);assert(!state.gateDirty);
    w->m_database.close();state={};assert(w->m_database.open(file));
    auto z=std::make_unique<Zone>();z->m_crownGateFace=2;
    ServerUpdates out;std::set<Zone*> zones{z.get()};std::list<Creature*> absent;
    wollay::moveCrownGates(*w,absent,zones,out);
    const auto &restored=state.gatehouse[2][1];
    assert(state.gateLoaded && !state.gateDirty && restored.occupied && restored.outward);
    assert(restored.raise[gate::City]==6 && !restored.raise[gate::Street]);
    assert(state.gatehouse[2][0].raise[gate::Street]==gate::Lift);
    gate::Lane old=restored;
    assert(!gate::unpackLane(0x11,0,old) && !gate::unpackLane(0xf0,0,old) && !gate::unpackLane(2,4,old));
    w->m_generationSeed=6619;state={};wollay::moveCrownGates(*w,absent,zones,out);
    assert(state.gateReadOnly && state.gatehouse[2][1].raise[gate::Street]==gate::Lift);
}
#endif
int main() {
#if defined(NOVA_CROWN_HOUSE_SHIFTS)
    coldChainHeights();
#endif
    bothWickets();
    cupboard();
}
