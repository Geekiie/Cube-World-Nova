// check_traveling_camp.py supplies the production camp methods and definitions.
#include <cassert>
#include <cstdio>
#include <cstring>
#include <memory>
#include <set>
#include <vector>
#include "cube/TravelCamp.h"
#include "cube/BytesIO.h"

namespace cube {
struct World {
    struct Store {
        std::vector<unsigned char> bytes;
        bool isOpen() { return true; }
        bool busy=false;
        bool readOptional(const char *, BytesIO &value,bool &found) {
            if(busy)return false;
            found=!bytes.empty();value.m_data.assign(bytes.begin(),bytes.end());value.m_offset=0;
            return true;
        }
        bool read(const char *, unsigned char *&value, int &size) {
            if (bytes.empty()) return false;
            size=int(bytes.size()); value=new unsigned char[size]; std::memcpy(value,bytes.data(),size); return true;
        }
        bool insertIfMissing(const char *, const char *data, int size) {
            if (bytes.empty()) bytes.assign(data,data+size);
            return true;
        }
    } m_database;
};
namespace wollay {
#include "camp_methods.inc"
} }
using namespace cube;
using namespace cube::wollay;
int main()
{
    World world;
    std::vector<Camp> camps;
#ifdef NOVA_CAMP_JOURNEY_FURNISHINGS
    bool absent=false;
    world.m_database.busy=true;
    assert(!readCamps(world,camps,true,&absent) && !absent && world.m_database.bytes.empty());
    world.m_database.busy=false;
    assert(!readCamps(world,camps,false,&absent) && absent);
#endif
    assert(!readCamps(world,camps,false));
    assert(readCamps(world,camps,true) && camps.empty());
    Camp camp;
    camp.owner[0]=73; camp.x=1000; camp.y=900; camp.revision=9;
    std::set<std::pair<int,int>> positions;
    for (int i=0;i<CampRoles;++i) {
        camp.elevation[i]=27;
        auto object=station(camp,i);
        assert(isTravelCamp(object) && campRole(object)==i && campRevision(object)==9);
        assert(object.size[0]>0 && object.size[1]>0 && object.size[2]>0);
        assert(positions.emplace(int(object.position[0]),int(object.position[1])).second);
    }
    assert(station(camp,Hearth).type==StaticObjectCampfire);
    assert(station(camp,FirstBed).type==StaticObjectSleepingMat && station(camp,SecondBed).type==StaticObjectSleepingMat);
    assert(station(camp,LaunchRack).occupantId==0);
    camp.upgrade=1;
    assert(station(camp,LaunchRack).occupantId==1);
    Item food; food.category=ItemCategoryMaterial; food.id=MaterialItemShimmerMushroom;
    for (int region=0;region<TeaCount;++region) {
        Item tea;
        assert(brewTea(food,region,13,tea) && campTea(tea) && tea.id==FirstTea+region && tea.level==13);
        assert(campGoods(tea)!=nullptr);
    }
    Item pollen; pollen.category=ItemCategoryMaterial; pollen.id=90;
    for(int region=0;region<TeaCount;++region) {
        Item cup; assert(brewTea(pollen,region,31,cup) && blossomTea(cup));
        assert(cup.id==FirstTea+region && cup.modifier==OrchardCupMark && cup.level==31);
        assert(std::wstring(campGoods(cup))==L"Moonblossom Orchard Tea");
    }
    Item invalid; assert(!brewTea(invalid,0,3,food));
    for (int i=0;i<Slots;++i) { food.modifier=i+1; assert(storeItem(camp,food)); }
    assert(!storeItem(camp,food));
    camp.souvenir=food; camp.souvenirRegion=2; camp.dreamed=1; camp.song=3;
    auto keepsake=station(camp,Keepsake);
    assert((keepsake.occupantId&1)==1 && keepsake.type==StaticObjectStoneTable);
#ifdef TEST_SOUVENIR_DISPLAY
    Item appearance; food.id=255; food.material=193; food.modifier=0xf3792a67u; food.rarity=4;
    camp.souvenir=food; camp.dreamed=0;
    const auto undeciphered=station(camp,Keepsake);
    assert(!rememberedDream(undeciphered) && campSpecimen(undeciphered,appearance));
    assert(appearance.category==food.category && appearance.id==food.id && appearance.material==food.material &&
           appearance.modifier==food.modifier && appearance.rarity==food.rarity);
    camp.souvenir=Item(); camp.dreamed=1;
    const auto emptyStand=station(camp,Keepsake);
    assert(rememberedDream(emptyStand) && !campSpecimen(emptyStand,appearance));
    assert(!campSpecimen(station(camp,LaunchRack),appearance));
    camp.souvenir=food;
#endif
    camp.x=camp.y=-1; // A packed camp preserves its cargo, learned melody and memories.
    LedgerHeader header; header.count=1;
    auto &saved=world.m_database.bytes;
    saved.resize(sizeof(header)+sizeof(camp));
    std::memcpy(saved.data(),&header,sizeof(header)); std::memcpy(saved.data()+sizeof(header),&camp,sizeof(camp));
    assert(readCamps(world,camps,false) && camps.size()==1);
    auto &restored=camps.front();
    assert(restored.x==-1 && restored.owner==camp.owner && restored.song==3 && restored.dreamed);
    for (int i=Slots;i>0;--i) { assert(takeItem(restored,food) && food.modifier==i); }
    assert(!takeItem(restored,food));
    saved.pop_back();
    assert(!readCamps(world,camps,true));
    std::puts("PASS camp prop layout, packed cargo, foreign/truncated ledger protection, upgrades, regional tea and mementos");
}

