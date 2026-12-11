#include "cube/Spawn.h"
#include "cube/RaceIds.h"
#include "cube/WalkPathBehavior.h"
#include "cube/WollayMarket.h"
#include "cube/SeaShips.h"

namespace cube::freight {
namespace {
Point deckPoint(const Landing &pier,int u,int v) {
    return {Fixed(pier.x+u*pier.ux-v*pier.uy)+.5f,Fixed(pier.y+u*pier.uy+v*pier.ux)+.5f,Fixed(pier.water+3)};
}
int cargoOnDesk(World &world,const Landing &pier) {
    const auto point=deckPoint(pier,6,-2);
    auto *zone=world.zone(int(point[0])/256,int(point[1])/256);
    if(zone)for(const auto &object:zone->m_objects)if(object.unused38==WaterDesk && object.position==point)
        return int(object.occupantId);
    return 0;
}
class DockWorker final : public Behavior {
public:
    DockWorker(const Landing &pier,int hand):pier(pier),hand(hand){}
    Behavior *clone() override {return new DockWorker(pier,hand);}
    bool Update(Creature *crew,World *world,int elapsed,ServerUpdates *out) override {
        if(world->m_client)return true;
        elapsedMs+=elapsed;if(elapsedMs<320)return true;
        const int step=elapsedMs;elapsedMs=0;
        auto &body=crew->m_entityData;const auto q=body.questZone;
        const bool wet=wollay::wardRaining(world->m_generationSeed,world->m_day,world->m_time,q[0],q[1]);
        const int stock=cargoOnDesk(*world,pier);
        const auto stop=deckDuty(pier,hand,world->m_day,world->m_time,wet,stock);
        const auto destination=deckPoint(pier,stop.u,stop.v);
        body.questZone[2]=dutyTag(hand,stop.task,stock);
        if(plasma::Vector<3,float>(body.position-destination).squaredLength()>1.1f) {
            if(body.currentAbility==AbilitySit)body.currentAbility=AbilityNone;
            WalkPathBehavior walk(1.f);walk.m_timer=0;walk.m_path.push_back(destination);walk.Update(crew,world,step,out);
        } else {
            crew->clearPath();body.acceleration={0,0,0};
            const int face=stop.task==CountScales || stop.task==CoverCargo?-1:1;
            body.rotation[2]=std::atan2(float(face*pier.uy),float(face*pier.ux))*57.2957795f;
            if(stop.task==RestWatch && body.currentAbility!=AbilitySit) {
                body.currentAbility=AbilitySit;body.timeSinceAbility=0;
            }
        }
        return true;
    }
private:
    Landing pier;
    int hand,elapsedMs=0;
};
// 2.2.12: the shipwright keeps the landward end of a sea port's deck, facing the berth; the two
// sailors work the pier head and walk the deck between the lines and the bollards.
class PortHand final : public Behavior {
public:
    PortHand(const Landing &pier,int hand):pier(pier),hand(hand){}
    Behavior *clone() override {return new PortHand(pier,hand);}
    bool Update(Creature *crew,World *world,int elapsed,ServerUpdates *out) override {
        if(world->m_client)return true;
        elapsedMs+=elapsed;if(elapsedMs<400)return true;
        const int step=elapsedMs;elapsedMs=0;
        auto &body=crew->m_entityData;
        const int beat=(world->m_time/240000+hand)%3;
        const int u=hand==2?3:hand==3?(beat==0?pier.span-6:pier.span-2):(beat==1?8:pier.span/2);
        const int v=hand==2?3:hand==3?-2:2;
        const auto destination=deckPoint(pier,u,v);
        if(plasma::Vector<3,float>(body.position-destination).squaredLength()>1.1f) {
            if(body.currentAbility==AbilitySit)body.currentAbility=AbilityNone;
            WalkPathBehavior walk(1.f);walk.m_timer=0;walk.m_path.push_back(destination);walk.Update(crew,world,step,out);
        } else {
            crew->clearPath();body.acceleration={0,0,0};
            // Face the water beside the deck (the berth, for the shipwright).
            const int face=hand==3?-1:1;
            body.rotation[2]=std::atan2(float(face*pier.ux),float(-face*pier.uy))*57.2957795f;
        }
        return true;
    }
private:
    Landing pier;
    int hand,elapsedMs=0;
};
}
void crewQuay(World &world,Zone &zone,const Region::Record &r,const Landing &pier) {
    if(!pier.ux && !pier.uy)return;
    const int x=int(r.center[0]),y=int(r.center[1]);
    const unsigned key=wollay::wardKinKey(world.m_generationSeed,x,y);
    for(int hand=0;hand<2;++hand) {
        const auto p=deckPoint(pier,hand?pier.span-2:5,hand?2:-1);
        if(int(p[0])/256!=zone.m_position[0] || int(p[1])/256!=zone.m_position[1])continue;
        auto *s=new Spawn;
        s->position=p;s->spawnRadius=100.f;s->hostilityType=HostilityFriendlyNpc;
        s->race=hand?(key&1?RaceDwarfFemale:RaceHumanMale):(key&2?RaceHumanFemale:RaceElfMale);
        s->level=(std::max)(1,r.level);s->classType=ClassNone;s->creatureId=crewId(x,y,hand);
        s->setName(wollay::wardKinName(key,1500+hand).c_str());
        s->questZone={x,y,dutyTag(hand,hand?CheckLines:CountScales,0)};
        fillAppearance(s->race,s->appearance,nullptr);
        s->equipment.chest.category=ItemCategoryChest;
        s->equipment.chest.material=hand?ItemMaterialLinen:ItemMaterialCotton;
        s->equipment.chest.modifier=key%10000;
        s->equipment.chest.level=1;
        s->equipment.feet.category=ItemCategoryFeet;s->equipment.feet.material=ItemMaterialLinen;
        s->equipment.feet.modifier=key%7000;s->equipment.feet.level=1;
        s->m_behavior=new DockWorker(pier,hand);
        if(!zone.m_harborCrewCount)zone.m_harborCrewFirst=zone.m_baseSpawnCount;
        zone.m_spawns.insert(zone.m_spawns.begin()+zone.m_baseSpawnCount,s);
        ++zone.m_baseSpawnCount;++zone.m_harborCrewCount;
    }
    // 2.2.12: a sea port (its pier on the open sea) keeps a shipwright and two sailors, appended
    // after the dock crew. The shipwright builds what the town can: a sloop anywhere, a brig at a
    // town, a galleon at a city (SeaShips.h spec().tier).
    if(pier.water!=0 || !seas(world.m_livingGeography,world.m_marketTerritories,world.shownWorld()))return;
    const auto plan=wollay::townPlan(r.seed,x,y,r.radius);
    const int tier=plan.size==wollay::Capital?3:plan.size==wollay::City?2:plan.size==wollay::TradingVillage?1:0;
    for(int hand=2;hand<=4;++hand) {
        const auto p=deckPoint(pier,hand==2?3:hand==3?pier.span-2:8,hand==2?3:hand==3?-2:2);
        if(int(p[0])/256!=zone.m_position[0] || int(p[1])/256!=zone.m_position[1])continue;
        auto *s=new Spawn;
        s->position=p;s->spawnRadius=100.f;s->hostilityType=HostilityFriendlyNpc;
        s->race=hand==2?(key&4?RaceDwarfMale:RaceHumanMale):hand==3?(key&8?RaceHumanFemale:RaceElfMale):(key&16?RaceOrcMale:RaceHumanMale);
        s->level=(std::max)(1,r.level);s->classType=ClassNone;s->creatureId=sea_ships::wrightId(x,y,hand);
        s->setName(wollay::wardKinName(key,1600+hand).c_str());
        s->questZone={x,y,hand==2?sea_ships::WrightTag|tier:sea_ships::SailorTag|hand};
        fillAppearance(s->race,s->appearance,nullptr);
        s->equipment.chest.category=ItemCategoryChest;
        s->equipment.chest.material=hand==2?ItemMaterialCotton:ItemMaterialLinen;
        s->equipment.chest.modifier=(key>>3)%10000;
        s->equipment.chest.level=1;
        s->equipment.feet.category=ItemCategoryFeet;s->equipment.feet.material=ItemMaterialLinen;
        s->equipment.feet.modifier=(key>>5)%7000;s->equipment.feet.level=1;
        s->m_behavior=new PortHand(pier,hand);
        if(!zone.m_harborCrewCount)zone.m_harborCrewFirst=zone.m_baseSpawnCount;
        zone.m_spawns.insert(zone.m_spawns.begin()+zone.m_baseSpawnCount,s);
        ++zone.m_baseSpawnCount;++zone.m_harborCrewCount;
    }
}
std::wstring pierWords(World &world,const Creature &c,bool addressed) {
    const auto &q=c.m_entityData.questZone;const int tag=q[2];
    if(sea_ships::wright(tag)) {
        // 2.2.12: the shipwright and the sailors of a sea port.
        static const wchar_t *const yard[]={
            L"Every plank in her came off this coast. Tar, oakum, and a winter's patience.",
            L"A sloop turns on a coin and runs in shallow water. Bigger hulls want deep water and a long harbour.",
            L"Keep her off the sand and she'll outlive us both."};
        static const wchar_t *const idle[]={L"Needs another coat on the bow.",L"Hm. That seam's dry.",L"Good tide today."};
        return addressed?yard[(world.m_time/600000+unsigned(q[0]))%3]:idle[(world.m_time/900000)%3];
    }
    if(sea_ships::sailor(tag)) {
        static const wchar_t *const sea[]={
            L"Past the shallows the water turns dark. That's where the sharks keep house.",
            L"There are islands out there no road will ever reach.",
            L"Ease the sails before the shore, or she'll find the sand for you.",
            L"Gulls ahead mean land, or fish. Either will do."};
        static const wchar_t *const idle[]={L"Make that fast.",L"Line's slack.",L"Wind's coming round."};
        return addressed?sea[(world.m_time/480000+unsigned(tag))%4]:idle[(world.m_time/700000+unsigned(tag))%3];
    }
    if(!isCrew(tag))return {};
    const int hand=tag&1,stock=dockStock(tag);
    const auto ascii=wollay::wardKinName(wollay::wardKinKey(world.m_generationSeed,q[0],q[1]),1500+(1-hand),true);
    const std::wstring other(ascii.begin(),ascii.end());
    if(duty(tag)==RestWatch)return addressed?other+L" has the lantern until the next watch. My boots are staying here a while.":L"Wake me when the lantern comes back.";
    if(duty(tag)==TendLamp)return addressed?L"Keep this light astern when you turn. The low steps lie just inside the last pair of piles.":L"Line clear. Bring her along the light.";
    if(duty(tag)==CoverCargo)return addressed?L"The damp reaches the bottom of a case first. "+other+L" keeps a dry tally under the awning.":L"Under cover with that one.";
    if(stock>0 && ((stock-1)&7)<=4) {
        std::wstring goods=rawName((stock-1)&7);
        return hand?L"The last load was "+goods+L". "+other+L" counted it in before I moved it.":
                    L"That last bill was for "+goods+L". We've entered "+std::to_wstring(stock/8)+(stock/8==1?L" load.":L" loads.");
    }
    // 2.2.9: with the freight round retired (RegionalFreight.h) the crew speak of the boat and
    // the river, not of scales that are no longer on the deck.
    if(retired(world.m_livingGeography,world.m_marketTerritories)) {
        if(hand)return addressed?L"I keep a line ready on the water side. The current pulls hardest just past the last piles.":L"Slack on the spring line, "+other+L".";
        return addressed?L"The river brings us fish and driftwood more than cargo these days. "+other+L" minds the boat.":L"Coil that line, "+other+L".";
    }
    if(hand)return addressed?L"I keep a line ready on the water side. "+other+L" takes the stamped freight at the scales.":L"Slack on the spring line, "+other+L".";
    return addressed?L"Lay the sealed freight by the scales and present it. "+other+L" will mind the boat.":L"Shall I set out the weights, "+other+L"?";
}
}
