#include "cube/Network.h"
#include "cube/Serializer.h"
#include "cube/Spawn.h"
#include <cassert>
#include <algorithm>
#include <cstring>
#include <string>

using namespace cube;

int main()
{
    const char *authored="Brass-bound Strongbox";
    Spawn host;
    host.setName(authored);
    assert(host.fullTitle==authored && std::strlen(host.name)==15);
    Creature::EntityData before, actor, received;
    strncpy_s(actor.name,host.name,_TRUNCATE);
    actor.spawnSlot={32580,32772,32};
    actor.questZone={32580,32772,0x4543000c};
    BytesIO packet;
    writeEntityData(packet,before,actor,true);
    packet.m_offset=0;
    readEntityData(packet,received);
    assert(received.spawnSlot==actor.spawnSlot && received.questZone==actor.questZone);
    // Both peers build the original spawn slot from the world recipe. An active
    // mimic keeps its new title when its native name changes after a reveal.
    for(int visit=0;visit<2;++visit) {
        Spawn freshlyStreamed;
        freshlyStreamed.setName(authored);
        assert(!std::strcmp(received.name,freshlyStreamed.name) && freshlyStreamed.fullTitle==authored);
        Creature::EntityData revealed=actor;strcpy_s(revealed.name,"Giltjaw Coffer");
        BytesIO delta;writeEntityData(delta,actor,revealed,false);delta.m_offset=0;
        Creature::EntityData guest=received;readEntityData(delta,guest);
        assert(std::strcmp(guest.name,freshlyStreamed.name) && std::string(guest.name)=="Giltjaw Coffer");
    }
    std::memset(actor.name,'X',sizeof actor.name);
    BytesIO unterminated;writeEntityData(unterminated,before,actor,false);unterminated.m_offset=0;
    readEntityData(unterminated,received);assert(std::strlen(received.name)==15);

    Creature hero(1);hero.m_playerData=new Creature::PlayerData;
    hero.m_entityData.level=4;hero.m_inventory.m_inventoryTabs.resize(5);hero.m_inventory.m_copperBalance=137;
    const char *historical="River Two Bridges";const char *shortHeader="MigrationName";
    strcpy_s(hero.m_entityData.name,shortHeader);
    hero.m_playerData->worldPositions[{2015,"alder"}]={Fixed(101),Fixed(102),Fixed(103)};
    BytesIO saved;Serializer(&saved).saveCreature(&hero);
    auto pos=std::search(saved.m_data.begin(),saved.m_data.end(),shortHeader,shortHeader+std::strlen(shortHeader));
    assert(pos!=saved.m_data.end());const size_t offset=size_t(pos-saved.m_data.begin());
    int len=int(std::strlen(historical));
    std::memcpy(saved.m_data.data()+offset-4,&len,4);
    saved.m_data.erase(saved.m_data.begin()+offset,saved.m_data.begin()+offset+std::strlen(shortHeader));
    saved.m_data.insert(saved.m_data.begin()+offset,historical,historical+len);
    saved.m_offset=0;Creature restored(2);Serializer(&saved).loadCreature(&restored);
    assert(std::string(restored.m_entityData.name)==std::string(historical,15));
    assert(restored.m_entityData.level==4 && restored.m_inventory.m_copperBalance==137);
    assert(restored.m_playerData->worldPositions.count({2015,"alder"}));
    BytesIO again;Serializer(&again).saveCreature(&restored);again.m_offset=0;
    Creature roundtrip(3);Serializer(&again).loadCreature(&roundtrip);
    assert(std::string(roundtrip.m_entityData.name)==std::string(historical,15));
    assert(roundtrip.m_playerData->worldPositions.size()==1 && roundtrip.m_inventory.m_copperBalance==137);
}
