// Damage generated arrival columns in an isolated host, then exercise the ordinary starter resolver.
#include "cube/World.h"
#include "cube/WorldBlocks.h"
#if __has_include("cube/FollowCamera.h")
#include "cube/FollowCamera.h"
#if __has_include("cube/ShrineView.h")
#include "cube/ShrineView.h"
#endif
#endif
#include "cube/WollayLands.h"
#ifdef NOVA_REACHABLE_ARRIVAL_STREETS
#include "cube/TownApproach.h"
#include "cube/WollayRanger.h"
#include "cube/WollayScar.h"
#include "cube/SleepingHill.h"
#include "cube/WollayLegends.h"
#include "cube/Zone.h"
#include "cube/CreatureIds.h"
#include "cube/ServerUpdates.h"
#include "cube/Spawn.h"
#include <algorithm>
#endif
#include <cassert>
#include <cstdio>
#include <memory>

using namespace cube;
using Arrival=plasma::Vector<3,Fixed>;

enum class Damage { Cellar, CaveRoof, Chasm, LowerFloor };
static void corrupt(World &world,const Arrival &point,Damage type)
{
    const int x=int(point[0]),y=int(point[1]),surface=int(point[2])-1;
    auto *zone=world.zone(x/256,y/256);
    const Block dressed({139,120,106},BlockBuilding);
    const Block limestone({139,120,106},BlockRock);
    switch(type) {
    case Damage::Cellar:
        world.setBlock(x,y,surface+4,dressed,zone);
        break;
    case Damage::CaveRoof:
        world.setBlock(x,y,surface+12,limestone,zone);
        break;
    case Damage::Chasm:
        for(int z=surface-30;z<=surface;++z)world.setBlock(x,y,z,airCube,zone);
        break;
    case Damage::LowerFloor:
        for(int z=surface-12;z<=surface;++z)world.setBlock(x,y,z,airCube,zone);
        world.setBlock(x,y,surface-13,Block({130,113,99},BlockRoad),zone);
        break;
    }
}

#ifdef NOVA_REACHABLE_ARRIVAL_STREETS
static void closeMiddleAvenues(World &w)
{
    auto *record=w.getRecord(int(w.m_spawnPoint[0])/2048,int(w.m_spawnPoint[1])/2048);
    assert(record && record->kind==Region::Record::SceneryCity);
    const auto town=wollay::townPlan(record->seed,int(record->center[0]),int(record->center[1]),record->radius);
    for(int side=0;side<4;++side)for(int across=-8;across<=8;++across) {
        const auto local=wollay::gatePoint(side,town.extent+4,across);
        const int x=wollay::wardX(town,local),y=wollay::wardY(town,local);
        if(!w.zone(x/256,y/256))w.generateZone(x/256,y/256);
        const int street=wollay::townPublicFloor(town,int(record->height))+wollay::terrace(town,local.v);
        for(int h=1;h<=5;++h)w.setBlock(x,y,street+h,Block({89,81,77},BlockBuilding),w.zone(x/256,y/256));
    }
    w.prepareArrival();
    const auto bank=w.m_arrivalPosition;
    const int x=int(bank[0]),y=int(bank[1]),z=int(bank[2]);
    assert(z>1 && w.getBlock(x,y,z-1,nullptr).blockType()==BlockRoad);
    assert(!w.isBlocked(bank+Arrival(0,0,1.44f),{1.2f,1.2f,2.78f},true));
    w.prepareArrival();assert(w.m_arrivalPosition==bank);
    std::printf("Four barred approaches, alternate native road (%d,%d,%d), clear body and repeat.\n",x,y,z);
}

static void gatesAndFault(World &w)
{
    const int zx=int(w.m_arrivalPosition[0])/256,zy=int(w.m_arrivalPosition[1])/256;
    Zone &room=*w.zone(zx,zy);
    const int x=zx*256+110,y=zy*256+110;
    auto *field=w.getField(x,y,&room);
    const int rock=field->m_baseZ+field->m_size+36;
    const Arrival origin={Fixed(x)+.5f,Fixed(y)+.5f,Fixed(rock)+2.f};
    // Alter a single existing object in this private zone so the ordinary
    // ray uses the same object manager and dimensions as the real doorway.
    const bool insertedDoor=room.m_objects.empty();
    if(insertedDoor)room.m_objects.emplace_back();
    Zone::Object &door=room.m_objects.front();const auto originalDoor=door;
    door.type=StaticObjectDoor;door.size={.6f,3.5f,3.f};
    door.active=StaticObjectActive;door.rotation=0;door.position=origin+Arrival(2,0,-1);
    const Arrival opposite=origin+Arrival(4,0,0);
    assert(!w.interactionLine(origin,opposite,5.f));
    assert(w.canTouch(origin,door,4.f));
    assert(!w.interactionLine(door.position+Arrival(0,0,4),door.position+Arrival(0,0,-1),6.f));
    door.active=StaticObjectInactive;assert(w.interactionLine(origin,opposite,5.f));
#ifdef NOVA_RANGER_CAREGIVER_RETICLE
    const long long passenger=121,healer=122,traveler=123;
    wollay::ranger::ReticleHits reach;
    reach.observe(12.f,healer);reach.observe(1.f,passenger);
    assert(reach.first==passenger && reach.second==healer);
    reach.observe(7.f,traveler);assert(reach.second==traveler);
    reach.observe(5.f,0);assert(reach.second==0);
    reach={};reach.observe(1.f,passenger);
    door.active=StaticObjectActive;
    reach.observe(w.interactionLine(origin,opposite,5.f) ? 12.f : -1.f,healer);
    assert(reach.first==passenger && reach.second==0);
    door.active=StaticObjectInactive;
    reach.observe(w.interactionLine(origin,opposite,5.f) ? 12.f : -1.f,healer);
    assert(reach.second==healer);
    Creature patient(411);patient.reset();patient.m_entityData.level=1;
    patient.m_entityData.hp=patient.maxHP();
    for(auto state:{wollay::ranger::Condition::Bound,wollay::ranger::Condition::Released,wollay::ranger::Condition::Carried}) {
        patient.m_entityData.hp=patient.maxHP();
        wollay::ranger::settle(w,patient,state,nullptr);
        assert(std::abs(patient.m_entityData.hp-.58f*patient.maxHP())<.01f);
    }
    patient.m_entityData.hp=patient.maxHP()*.25f;
    wollay::ranger::settle(w,patient,wollay::ranger::Condition::Released,nullptr);
    assert(std::abs(patient.m_entityData.hp-.25f*patient.maxHP())<.01f);
    wollay::ranger::settle(w,patient,wollay::ranger::Condition::Healed,nullptr,true);
    assert(patient.m_entityData.hp==patient.maxHP() && patient.m_entityData.currentAbility==AbilityNone);
#endif
    door=originalDoor;
    const int lever=wollay::ScarMark|int(wollay::ScarStation::Mouth);
    assert(wollay::scarLabel(lever,79).find(L"admission plate")!=std::wstring::npos);
    assert(wollay::scarLabel(lever,80)==wollay::scarLabel(lever));
    assert(wollay::scarMessage(wollay::ScarReply::RankPlate,0,0,0,0,0,false).find(L"eightieth")!=std::wstring::npos);

    // The same native tell crosses a two-step rise, then stops against the
    // tall pier. It must never paint the flat datum through the pier.
    for(int dx=-2;dx<=34;++dx)for(int dy=-2;dy<=2;++dy) {
        const int top=rock+(dx<5?0:dx<9?1:2);
        for(int z=rock;z<=top;++z)w.setBlock(x+dx,y+dy,z,Block({93,112,105},BlockRock),&room);
        if(dx==15)for(int z=top+1;z<=top+6;++z)w.setBlock(x+dx,y+dy,z,Block({83,75,70},BlockBuilding),&room);
    }
    Creature boss(813333),walker(813334);boss.reset();walker.reset();
    Spawn giant{};giant.questZone={zx,zy,hill::BossTag};legends::dress(giant);
    assert(giant.appearance.size[0]==16.f && giant.appearance.size[1]==23.f);
    assert(giant.appearance.appearanceFlags&(1<<AppearanceFlagQuadruped));
    assert(giant.appearance.handsPosition[1]>0 && giant.appearance.feetPosition[1]<0);
    unsigned bands=0;
    for(int y=-24;y<=24;++y)for(int x=-20;x<=20;++x)
        bands|=1u<<hill::riseBand(x,y);
    assert(bands==(1u<<hill::PeelBands)-1 && hill::riseBand(0,20)<hill::riseBand(0,-20));
    boss.m_entityData.questZone={zx,zy,hill::BossTag};boss.m_entityData.appearance.size={8.f,8.f,6.f};
    boss.m_entityData.position=origin+Arrival(0,0,2.f);boss.m_entityData.hp=boss.maxHP();
    walker.m_entityData.position=origin+Arrival(24,0,2.f);walker.m_entityData.appearance.size={1,1,2};
    walker.m_entityData.hp=100;walker.m_entityData.hostilityType=HostilityPlayer;
    w.m_creatures[boss.m_id]=&boss;w.m_creatures[walker.m_id]=&walker;
    auto *seed=new Spawn;seed->creatureId=boss.m_id;room.m_spawns.push_back(seed);
    auto prior=room.m_sleepingHill;auto &site=room.m_sleepingHill;site={};
    site.heart=0;site.spawn=int(room.m_spawns.size())-1;site.phase=hill::Fighting;
    site.attackMs=7599;door.unused38=hill::HeartTag|hill::Fighting;
    ServerUpdates out;std::set<Zone*> changes;
    hill::tick(w,room,200,out,changes);
    bool first=false,raised=false;
    for(const auto &spark:out.particles) {
        int dx=int(spark.position[0])-x;
        if(dx==4 && int(spark.position[2])==rock+1)first=true;
        if(dx==12 && int(spark.position[2])==rock+3)raised=true;
        assert(dx<15);
    }
    assert(first && raised);
    room.m_sleepingHill=prior;door=originalDoor;room.m_spawns.pop_back();delete seed;
    w.m_creatures.erase(boss.m_id);w.m_creatures.erase(walker.m_id);
    if(insertedDoor)room.m_objects.pop_back();
}
#endif

#if __has_include("cube/FollowCamera.h")
static void cameraBeneathStone(World &world)
{
    using namespace follow_camera;
    const int zx=int(world.m_arrivalPosition[0])/256,zy=int(world.m_arrivalPosition[1])/256;
    auto *room=world.zone(zx,zy);
    const int x=zx*256+128,y=zy*256+128,h=(std::max)(512,int(world.m_arrivalPosition[2])+120);
    const Block air({0,0,0},BlockAir),rock({82,79,70},BlockRock);
    auto clear=[&] {
        for(int u=-2;u<=14;++u)for(int v=-2;v<=2;++v)for(int k=0;k<=5;++k)
            world.setBlock(x+u,y+v,h+k,air,room);
    };
    auto wall=[&](int first,int last,int low,int high) {
        for(int u=first;u<=last;++u)for(int v=-2;v<=2;++v)for(int k=low;k<=high;++k)
            world.setBlock(x+u,y+v,h+k,rock,room);
    };
    plasma::Matrix<float> turn;turn.identity();turn.rotateY(-90.f);
    const Direction back{1,0,0};
    const Point body{Fixed(x)+.38f,Fixed(y)+.5f,Fixed(h)+1.f};
    const Point focus=body+Point(0,0,1.52f);
#if __has_include("cube/ShrineView.h")
    auto memory=shrine_view::at(body,114.f,-398.f,9.f);
    assert(memory.belongs(body) && memory.yaw==-38.f && !memory.belongs(body+Point(0,0,7)));
    auto closeView=shrine_view::at(body,84.f,21.f,0.f);
    assert(shrine_view::arrival(world,body,focus,closeView,true).zoom==0.f);
    Zone::Object icon;icon.type=StaticObjectStatue;icon.rotation=0;icon.size={2.f,2.f,8.f};icon.position=body;
    bool upper=false,lower=false;
    shrine_stone::surfaces(icon,[&](const door_ray::Volume &v){
        upper|=door_ray::intercept(v,body+Point(-3,0,2.4f),back,6.f)<6.f;
        lower|=door_ray::intercept(v,body+Point(-3,-.7f,.55f),back,6.f)<6.f;
    });
    assert(upper && !lower);
#endif
    const auto atFocus=[&](const Point &point) {
        return point[0].raw==focus[0].raw && point[1].raw==focus[1].raw && point[2].raw==focus[2].raw;
    };
    clear();
    wall(-2,14,-1,-1);
    auto normal=fit(world,body,body,focus,turn,back,11.f);
    assert(normal.distance==11.f && atFocus(normal.focus));
    assert(fit(world,body,body,focus,turn,back,0.f).distance==0.f);
    assert(std::abs(fit(world,body,body,focus,turn,back,.36f).distance-.36f)<.01f);
    // A smoothed view could rise right through this single-block roof. It
    // must stay attached to the traveler on the underside even after a dash.
    wall(-1,2,2,2);
    for(float height:{1.6f,2.16f,2.65f}) {
        auto view=fit(world,body,body,body+Point(0,0,height*.5f+1.25f),turn,back,11.f);
        assert(view.focus[2].raw<Fixed(h+2).raw && view.distance>9.f);
    }
    clear();wall(2,9,2,3);
    auto under=fit(world,body,body,focus,turn,back,11.f);
    assert(under.distance>10.f && under.focus[2].raw==body[2].raw);
    clear();wall(1,1,0,4);
    auto close=fit(world,body,body,focus,turn,back,11.f);
    assert(close.distance>.3f && close.distance<.8f && atFocus(close.focus));
    clear();wall(4,4,0,5);
    const Point runner=body+Point(7,0,0);
    auto fromOtherSide=fit(world,runner,runner,focus,turn,back,11.f);
    assert(fromOtherSide.focus[0].raw>Fixed(x+5).raw);
    clear();
    Zone::Object gate;gate.type=StaticObjectDoor;gate.active=true;gate.rotation=0;
    gate.position={Fixed(x+4)+.5f,Fixed(y)+.5f,Fixed(h)};
    gate.size={.4f,3.f,4.f};room->m_objects.push_back(gate);
    auto closed=fit(world,body,body,focus,turn,back,11.f);
    assert(closed.distance>3.f && closed.distance<4.4f);
    auto &panel=room->m_objects.back();
    assert(!world.interactionLine(focus,focus+Point(10,0,0),11.f));
    panel.type=StaticObjectBigDoor;panel.rotation=1;
    auto rotated=fit(world,body,body,focus,turn,back,11.f);
    assert(rotated.distance>2.f && rotated.distance<3.f && rotated.distance<closed.distance);
    panel.active=false;
    assert(fit(world,body,body,focus,turn,back,11.f).distance==11.f);
    assert(world.interactionLine(focus,focus+Point(10,0,0),11.f));
    panel.active=true;panel.type=StaticObjectStoneTable;
    assert(fit(world,body,body,focus,turn,back,11.f).distance==11.f);
    panel.type=StaticObjectDoor;panel.position[0]+=Fixed(20);
    assert(fit(world,body,body,focus,turn,back,11.f).distance==11.f);
    room->m_objects.pop_back();
}
#endif
int main()
{
    for(int seed:{2015,2017,48136}) {
        auto world=std::make_unique<World>(nullptr,false);
        World &w=*world;
        w.m_spriteManager.loadSprites("");
        w.setup(seed,"private-starting-road",LayoutSource::FoldedHost);
        w.prepareArrival();
        for(auto defect:{Damage::Cellar,Damage::CaveRoof,Damage::Chasm,Damage::LowerFloor}) {
            const auto invalid=w.m_arrivalPosition;
            corrupt(w,invalid,defect);
            w.prepareArrival();
            const auto good=w.m_arrivalPosition;
            const int x=int(good[0]),y=int(good[1]),z=int(good[2]);
            assert(int(invalid[0])!=x || int(invalid[1])!=y);
            assert(w.getBlock(x,y,z-1,nullptr).blockType()==BlockRoad);
            for(int head=0;head<5;++head)assert(w.getBlock(x,y,z+head,nullptr).blockType()==BlockAir);
            const auto land=wollay::landAt(w.m_generationSeed,x,y,true,true);
            assert(land.boundary>320);
            std::printf("Seed %d, rejected defect %d at %d %d %d; returned road %d %d %d, margin %d.\n",
                        seed,int(defect),int(invalid[0]),int(invalid[1]),int(invalid[2]),x,y,z,land.boundary);
        }
#ifdef NOVA_REACHABLE_ARRIVAL_STREETS
        closeMiddleAvenues(w);
        if(seed==2015)gatesAndFault(w);
#if __has_include("cube/FollowCamera.h")
        if(seed==2015)cameraBeneathStone(w);
#endif
#endif
    }
}
