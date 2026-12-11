// Standalone character file and SQLite slot fixture. Works only inside a temporary directory.
#include "cube/Creature.h"
#include "cube/Serializer.h"
#include "cube/Database.h"
#include "cube/QuickBelt.h"
#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace cube;
static void check(bool ok,const char *msg){if(!ok){std::fprintf(stderr,"Failed: %s\n",msg);std::exit(1);}}
static bool load(Database &db,const char *slot,Creature &hero) {
    BytesIO b;return db.read(slot,b) && b.tryDecompress() && Serializer(&b).tryLoadCreature(&hero);
}
int main() {
    Creature source(1);source.m_playerData=new Creature::PlayerData;
    auto &p=*source.m_playerData;
    std::snprintf(source.m_entityData.name,sizeof(source.m_entityData.name),"Minnow");source.m_entityData.level=12;
    source.m_inventory.m_inventoryTabs.resize(5);source.m_inventory.m_copperBalance=347;
    ItemStack food;food.item.category=ItemCategoryConsumable;food.item.id=ConsumableLifePotion;food.quantity=3;
    source.m_inventory.m_inventoryTabs[1].push_back(food);p.knownFormulas.push_back(food.item);
    p.lastWorld={16,"Estuary"};p.worldPositions[p.lastWorld]={Fixed(321),Fixed(322),Fixed(-4)};
    p.quickChoice=food.item;p.lifeways.songs=3;
    BytesIO bytes;Serializer(&bytes).saveCreature(&source);bytes.m_offset=0;
    Creature visitor(2);check(Serializer(&bytes).tryLoadCreature(&visitor),"complete save");
    check(visitor.m_playerData->worldPositions.at(p.lastWorld)[2].raw==Fixed(-4).raw &&
          visitor.m_inventory.m_inventoryTabs.size()==5 && visitor.m_playerData->knownFormulas.size()==1 &&
          belt::same(visitor.m_playerData->quickChoice,food.item) && visitor.m_playerData->lifeways.songs==3,"preserved record and compatible trailers");
    const char atlas[]={'W','A','S','1'};
    const auto firstJournal=std::search(bytes.m_data.begin(),bytes.m_data.end(),atlas,atlas+4);
    check(firstJournal!=bytes.m_data.end(),"journal boundary");
    BytesIO legacy;legacy.m_data.assign(bytes.m_data.begin(),firstJournal);
    Creature old(3);check(Serializer(&legacy).tryLoadCreature(&old) &&
        old.m_entityData.level==12 && old.m_playerData->quickChoice.category==ItemCategoryNone &&
        old.m_playerData->worldPositions.count(p.lastWorld),"original character without Nova trailers");
    const char world[]="Estuary";const auto found=std::search(bytes.m_data.begin(),bytes.m_data.end(),world,world+7);
    check(found!=bytes.m_data.end(),"world in record");
    const int stop=int(found-bytes.m_data.begin())+2;
    for(int end:{0,5,100,stop}) {
        BytesIO cut;cut.m_data.assign(bytes.m_data.begin(),bytes.m_data.begin()+end);
        auto *before=visitor.m_playerData;visitor.m_entityData.level=19;
        check(!Serializer(&cut).tryLoadCreature(&visitor) && visitor.m_playerData==before &&
              visitor.m_entityData.level==19 && visitor.m_inventory.m_copperBalance==347,"failed read leaves live character intact");
    }
    source.m_inventory.m_inventoryTabs[1][0].item.spiritCount=Item::SpiritCapacity+1;
    BytesIO incompleteItem;Serializer(&incompleteItem).saveCreature(&source);incompleteItem.m_offset=0;
    check(!Serializer(&incompleteItem).tryLoadCreature(&visitor) && visitor.m_entityData.level==19,
          "invalid carried-item shape preserves the previous traveler");
    Database db;check(db.open("slots.db"),"scratch database");bytes.compress();check(db.write("0",bytes),"first slot");
    BytesIO broken=bytes;broken.m_data.pop_back();check(db.write("1",broken),"interrupted second slot");
    check(!load(db,"1",visitor) && load(db,"0",visitor),"one unreadable slot leaves its neighbor usable");
    BytesIO same;check(db.read("1",same) && same.m_data==broken.m_data,"browsing preserves unreadable bytes");
    check(db.write("1",bytes) && load(db,"1",visitor) && visitor.m_entityData.level==12,"retry after restore");
    std::puts("PASS complete character, journal and belt, multiple short reads, untouched current traveler, independent slots and retry.");
    return 0;
}
