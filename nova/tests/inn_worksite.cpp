#include "cube/BytesIO.h"
#include "cube/Serializer.h"
#include "cube/TravelCamp.h"
#include "cube/WollayLandGeneration.h"
#include "cube/WollayWard.h"
#include "cube/WorldBlocks.h"
#include <cassert>
#include <memory>

using namespace cube;

int main()
{
    auto world=std::make_unique<World>(nullptr,true);
    Region::Record town;
    town.kind=Region::Record::SceneryCity;
    town.seed=531415;
    town.center={Fixed(8340608),Fixed(8389760)};
    town.radius=180;
    town.height=136;
    Zone historical;
    historical.m_position={32580,32772};
    historical.m_objects.resize(2);
    historical.m_objects[0].active=0;
    historical.m_objects[1].active=2;
    BytesIO before;
    Serializer(&before).saveZone(&historical);

    Zone current;
    current.m_position=historical.m_position;
    current.m_objects.resize(2);
    wollay::furnishInnHearth(current,town);
    assert(current.m_innHearthSlot==2 && current.m_objects.size()==3 && current.m_plants.size()==1);
    const auto &fire=current.m_objects.back();
    const auto plan=wollay::townPlan(town.seed,int(town.center[0]),int(town.center[1]),town.radius);
    assert(fire.type==StaticObjectCampfire && fire.position[2].raw==Fixed(wollay::wardFloor(plan,136,{54,52})+1).raw);
    assert(wollay::wardVoxel(plan,{54,52},0)==wollay::WardMaterial::Flagstone);
    assert(wollay::wardVoxel(plan,{54,52},1)==wollay::WardMaterial::Air);
    before.m_offset=0;
    Serializer(&before).loadZone(world.get(),&current);
    assert(current.m_objects[0].active==0 && current.m_objects[1].active==2 && fire.active==StaticObjectActive);
    const auto &lamp=current.m_plants.front();
    assert((lamp.flags&(1<<PlantFlagEmissive)) && (lamp.flags&(1<<PlantFlagNeedsLitBracket)));
    int x=int(lamp.position[0]),y=int(lamp.position[1]),z=int(lamp.position[2]);
    assert(!wollay::lampFitted(*world,current,x,y,z));
    Zone::CubeChange fitted;
    fitted.day=-1;
    fitted.position={x,y,z+1};
    fitted.block=Block({252,195,92},BlockBuilding);
    current.m_blockChanges.push_back(fitted);
    world->setBlock(x,y,z+1,fitted.block,&current);
    assert(wollay::lampFitted(*world,current,x,y,z));
    wollay::prepareCamp(*world,current);
    assert(current.m_travelCampBase==3);
    BytesIO saved;
    Serializer(&saved).saveZone(&current);

    Zone returned;
    returned.m_position=historical.m_position;
    returned.m_objects.resize(2);
    wollay::furnishInnHearth(returned,town);
    world->m_day=15;
    saved.m_offset=0;
    Serializer(&saved).loadZone(world.get(),&returned);
    assert(returned.m_objects[0].active==0 && returned.m_objects[1].active==2);
    assert(returned.m_objects[2].type==StaticObjectCampfire && wollay::lampFitted(*world,returned,x,y,z));
    assert(returned.m_blockChanges.size()==1 && returned.m_blockChanges[0].day==-1);
}
