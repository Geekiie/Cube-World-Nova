// Coupled native world, DB and interaction entry points. This is a regression fixture;
// its staged two charters are not evidence of an earned gameplay delivery.
#include "src/server/ExpeditionSurvey.h"
#include "cube/Interaction.h"
#include "cube/WollayLocal.h"
#include "cube/WollayPilgrims.h"
#include <cassert>
#include <memory>
using namespace cube;
using namespace cube::wollay;
int main()
{
    auto world=std::make_unique<World>(nullptr,false);auto &w=*world;
    w.m_spriteManager.loadSprites("");w.setup(2015,"shared-wayboard",LayoutSource::RegionalHost);
    assert(w.m_database.open("shared-wayboard.db"));
    const auto p=crownPlan(w.m_generationSeed,w.m_livingGeography);
    const auto shelf=townPos(p,0,-5,-8);w.generateZone(shelf.u/256,shelf.v/256);
    auto &z=*w.zone(shelf.u/256,shelf.v/256);const int index=z.m_accordBench;assert(index>=0);
    auto bench=[&]() -> Zone::Object& {return z.m_objects[index];};assert((bench().unused38&255)==Wayhouse);
    w.m_day=1;
    // West has a scheduled glass cart at minute 0 of every 180-minute cycle.
    w.m_time=9*MarketHour;const auto stopMinute=roadMinute(w.m_day,w.m_time);
    const auto leg=roadLeg(stopMinute,GlassTrader);assert(leg.port==0);
    w.m_journey.loaded=true;w.m_journey.checked=stopMinute;
    auto &s=w.m_journey.memory;s.safe=s.rescued=1;s.stock=6;s.lastRouteStop=leg.stop;
    for(auto &seat:s.town){seat.stage=5;seat.deeds=Rescue|Distant|Safe|Plans|Charter;}
    ServerUpdates events;
    updatePilgrimZone(w,z,events);assert(bench().occupantId==1 && s.stock==6);
    const auto lay=local::wagonLeg(stopMinute,2,0);const auto body=crownWorld(p,siteU(p,0)+lay.u,lay.v);
    Creature driver(0x5069000000000000LL+GlassTrader);driver.m_entityData.hp=100;
    driver.m_entityData.position={Fixed(body.u)+.5f,Fixed(body.v)+.5f,Fixed(pilgrimFloor(p,body.u,body.v)+1)};
    w.m_creatures[driver.m_id]=&driver;w.m_clock+=1600;
    updatePilgrimZone(w,z,events);assert(bench().occupantId==3 && s.stock==4);
    w.m_clock+=1500;updatePilgrimZone(w,z,events);assert(bench().occupantId==3 && s.stock==4);
    Creature guest(92101);guest.m_entityData.hostilityType=HostilityPlayer;guest.m_entityData.hp=10;
    guest.m_entityData.position=bench().position;guest.m_legacySeal[0]=0x23;
    strcpy_s(guest.m_entityData.name,"Tess");Interaction use;use.position={z.m_position[0],z.m_position[1],index};
    const auto initial=z.m_items.size();useRoadOffice(w,z,guest,use,events);
    assert(z.m_items.size()==initial+1 && z.m_items.back().item.id==ConsumableGinsengSoup);
    assert(z.m_items.back().reservedId==guest.m_id && bench().occupantId==2);
    // Re-reading the same cabinet from disk cannot award a second personal portion.
    z.m_accordLoaded=false;w.m_clock+=1500;updatePilgrimZone(w,z,events);
    useRoadOffice(w,z,guest,use,events);assert(z.m_items.size()==initial+1 && bench().occupantId==2);
    guest.m_legacySeal[0]=0x24;useRoadOffice(w,z,guest,use,events);
    assert(z.m_items.size()==initial+2 && bench().occupantId==1);
    w.m_creatures.erase(driver.m_id);
}
