// Standalone console checks with scratch characters and native voxel and door geometry.
#include "cube/WollayAtlas.h"
#include "cube/WorldBlocks.h"
#include "cube/Serializer.h"
#include "cube/BytesIO.h"
#include "cube/Lifeways.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;
using namespace cube::wollay;
namespace {
void expect(bool ok,const char *why){if(!ok){std::fprintf(stderr,"FAIL %s\n",why);std::exit(1);}}
void cave(World &w) {
    auto *r=new Region;auto *zone=new Zone;w.m_regions[0][0]=r;r->m_zones[0][0]=zone;
    for(int x=56;x<=78;++x)for(int y=58;y<=72;++y){
        auto &f=zone->m_fields[256*y+x];f.m_groundZ=10;f.m_baseZ=2;f.resize(10,0);
        for(int i=0;i<10;++i)f.m_blocks[i]=Block({72,65,60},BlockAir);
        f.m_blocks[0]=Block({80,74,70},BlockRock);
        f.m_blocks[6]=Block({75,80,72},BlockRock);
    }
    Survey s;
    recordVisible(w,s,64,64,10);
    expect(s.tiles.count({68,64,8}) && !s.tiles.count({68,64,2}),"only upper passage visible upstairs");
    auto &door=zone->m_objects.emplace_back();door.type=StaticObjectDoor;door.active=true;
    door.position={Fixed(66),Fixed(64.5f),Fixed(3)};door.size={.6f,8.f,5.f};
    recordVisible(w,s,64,64,4);
    expect(!s.tiles.count({68,64,2}),"closed passage stays unexplored");
    door.active=false;
    recordVisible(w,s,64,64,4);
    expect(s.tiles.count({68,64,2}) && s.tiles.count({68,64,8}),"two stacked passages belong on one chart");
    Survey::Tile floor;
    expect(pencilFooting(w,65,65,3.1,floor) && floor==Survey::Tile{64,64,2},"pencil on actual lower floor");
    expect(pencilFooting(w,65,65,9.,floor) && floor==Survey::Tile{64,64,8},"same junction upstairs");
    expect(!pencilFooting(w,65,65,6.,floor),"jumping in open air");
    std::puts("PASS two stacked passages, a closed and open gate, walked floor and unsupported air.");
}
void leaves() {
    const std::pair<int,std::string> local{2015,"alder"},remote{2015,"remote/fern/alder"};
    Creature hero(1);hero.m_playerData=new Creature::PlayerData;
    auto &data=*hero.m_playerData;auto &s=data.atlas[local];
    hero.m_inventory.m_inventoryTabs.resize(5);hero.m_inventory.m_copperBalance=103;
    s.tiles[{40,48,3}]=litCode(88,120,188);data.lifeways.myths=8;
    const Survey::Tile at{40,48,3},above{40,48,11};
    for(int i=0;i<8;++i)expect(compassBearing(i*45)==i && compassBearing(i*45-360)==i,"eight bearings and wrap");
    expect(pencil(s,at,3)==PencilResult::Drawn && pencil(s,at,4)==PencilResult::Turned &&
           pencil(s,at,4)==PencilResult::Erased && s.arrows.empty(),"draw, rotate, erase");
    pencil(s,at,7);pencil(s,above,2);pencil(data.atlas[remote],at,4);
    BytesIO save;Serializer(&save).saveCreature(&hero);save.m_offset=0;
    Creature other(2);Serializer(&save).loadCreature(&other);
    auto &rest=*other.m_playerData;
    expect(rest.atlas.at(local).arrows==s.arrows && rest.atlas.at(local).tiles==s.tiles &&
           rest.atlas.at(remote).arrows.at(at)==4 && rest.lifeways.myths==8 &&
           other.m_inventory.m_copperBalance==103,"cold character reload, same seed, two realms and legacy traits");
    BytesIO optional;writePencil(optional,data.atlas);int after=optional.size();lifeway::write(optional,data.lifeways);
    optional.m_offset=0;lifeway::Record old;lifeway::read(optional,old);
    expect(old.myths==8,"old reader skips the pencil and reads lifeways");
    optional.m_offset=after;readPencil(optional,data.atlas);
    expect(optional.m_offset==after,"old character has no pencil section");
    // The last bearing in PEN1 is invalid. No parsed realm can be committed.
    optional.m_data[after-1]=44;optional.m_offset=0;Atlas baseline;baseline[local];baseline[remote];
    readPencil(optional,baseline);
    expect(!hasPencil(baseline) && optional.m_offset==after,"malformed section is ignored as a unit");
    lifeway::Record kept;lifeway::read(optional,kept);expect(kept.myths==8,"later valid section survives damage");
    Survey crowded;for(int i=0;i<PencilLimit;++i)pencil(crowded,{2*i,10,1},0);
    expect(pencil(crowded,{0,12,1},1)==PencilResult::Full && crowded.arrows.size()==PencilLimit &&
           pencil(crowded,{0,10,1},1)==PencilResult::Turned,"full chart keeps old marks and can edit them");
    recordFall(s,80,82,8);recordFall(s,81,82,9);expect(s.deathX==80 && s.deathZ==8,"first fall position");
    revisitGrave(s,80,82,8);expect(s.hasDeath,"standing up at first marker");
    revisitGrave(s,99,82,8);revisitGrave(s,81,82,8);expect(!s.hasDeath,"walk away then return");
    std::puts("PASS eight bearings, edits, two floors, two realms, character round trip, damaged and absent trailers, full chart and returning to a grave.");
}
}
int main(){auto world=std::make_unique<World>(nullptr,false);cave(*world);leaves();}
