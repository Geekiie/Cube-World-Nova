#include "WollayResidents.cpp"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;
using namespace cube::wollay;
namespace meal=cube::wollay::cookorders;
static void check(bool ok,const char *why) {
    if(!ok){std::fprintf(stderr,"Failed: %s\n",why);std::exit(1);}
}
int main() {
    auto heap=std::make_unique<World>(nullptr,false);auto &w=*heap;
    w.m_livingGeography=true;w.m_marketTerritories=7;w.m_time=10*3600000;
    check(w.m_database.open("kitchen.db"),"scratch kitchen database");
    w.m_regions[0][0]=new Region;auto *z=new Zone;w.m_regions[0][0]->m_zones[0][0]=z;z->m_position={0,0};
    const auto town=townPlan(42,100,100,90,true);
    const auto stove=place(town,24,meal::station(Keeper));
    Creature guest(8),friendGuest(9),cook(10);
    auto prepare=[&](Creature &p,int side) {
        auto &e=p.m_entityData;e.hp=10;e.hostilityType=side;e.appearance.size={1,1,2};
        e.position=stove+Point(1,0,1);w.m_creatures[p.m_id]=&p;
    };
    prepare(guest,HostilityPlayer);prepare(friendGuest,HostilityPlayer);prepare(cook,HostilityFriendlyNpc);
    guest.m_legacySeal[0]=52;friendGuest.m_legacySeal[0]=53;
    cook.m_entityData.questZone={100,100,ResidentTag|(AtInn<<8)|Keeper};
    cook.m_entityData.spawnSlot={0,0,3};
    meal::Slip ticket;ticket.spot=cook.m_entityData.spawnSlot;ticket.role=Keeper;ticket.serial=1;
    ticket.ingredient.category=ItemCategoryMaterial;ticket.ingredient.id=MaterialItemSnowBerry;ticket.ingredient.modifier=23456;
    meal::OrderList wallet;wallet.book=73;wallet.serial=1;wallet.open.push_back(ticket);
    BytesIO paper;wallet.write(paper);paper.m_offset=0;meal::OrderList cold;
    check(cold.read(paper) && cold.open.size()==1 && cold.open[0].ingredient.modifier==23456,"exact deposited ingredient survives save");
    auto truncated=paper;truncated.m_offset=0;truncated.m_data.pop_back();
    check(!cold.read(truncated) && cold.open.size()==1,"damaged receipt cannot replace live list");
    ServerUpdates out;
    auto ask=[&](Creature &p,int serial=1) {
        Interaction a;a.type=InteractionGiveItem;a.position=ticket.spot;a.homeRevision=serial;a.pickupKey=73;
        a.unused12a=Keeper;a.item.category=ItemCategoryMaterial;a.item.id=ticket.ingredient.id;
        std::memcpy(a.homeOwner,p.m_legacySeal.data(),16);out.scarPassages.clear();
        meal::receiveOrder(w,p,a,out);check(out.scarPassages.size()==1,"one personal receipt");return out.scarPassages.back().move;
    };
    check(ask(guest)==meal::Preparing && ask(guest)==meal::Preparing && w.m_kitchen->orders.size()==1,"single accepted order on repeated send");
    check(ask(friendGuest)==meal::Returned && w.m_kitchen->orders.size()==1,"competing order keeps its ingredient");
    const auto reply=out.scarPassages.back();check(meal::matchesSlip(ticket,73,reply) && !meal::matchesSlip(ticket,74,reply),"wallet and order identity");
    w.m_kitchen.reset();w.m_database.close();check(w.m_database.open("kitchen.db"),"reopen");
    check(ask(guest)==meal::Preparing && w.m_kitchen->orders.size()==1,"accepted ingredient survives cold return");
    // Arrival reported from a different floor cannot cook a meal.
    cook.m_entityData.position=stove+Point(0,0,15);
    for(int i=0;i<10;++i){w.m_clock+=600;meal::work(w,cook,town,24,Keeper,true,0,out);}
    check(w.m_kitchen->orders.at(cook.m_id).phase==meal::ToStation,"wrong floor stays cold");
    cook.m_entityData.position=stove+Point(0,0,1);guest.m_entityData.position=stove+Point(65,0,1);
    WardPoint to{};
    for(int i=0;i<14;++i) {
        w.m_clock+=600;
        if(meal::steer(w,cook,town,24,Keeper,to,out))meal::work(w,cook,town,24,Keeper,true,0,out);
    }
    check(ask(guest)==meal::Waiting && out.pickedUpItems.empty(),"finished dish waits at its own cook");
    check(ask(friendGuest,2)==meal::Preparing,"another guest may order once a dish is set aside");
    w.m_kitchen.reset();guest.m_entityData.position=stove+Point(1,0,1);
    check(ask(guest)==meal::Served && ask(guest)==meal::Served,"same durable serving across retries");
    auto receipt=out.scarPassages.back();check(meal::matchesSlip(ticket,73,receipt),"own serving");
    cold.open.clear();BytesIO cleared;cold.write(cleared);cleared.m_offset=0;meal::OrderList received;
    check(received.read(cleared) && received.open.empty() && received.serial==1,"cleared claim cannot credit twice");
    check(ask(friendGuest)==meal::Returned,"refusal replays even when the oven is free");
    cook.m_entityData.position=stove+Point(17,0,1);ask(friendGuest,2);
    w.m_clock+=30000;meal::steer(w,cook,town,24,Keeper,to,out);
    check(ask(friendGuest,2)==meal::Returned,"blocked station returns ingredient");
    w.m_creatures.clear();
    std::puts("PASS: exact saved ingredient, cold kitchen, two guests, repeated and stale actions, real stove, counter collection, blocked path and cleared wallet.");
    return 0;
}
