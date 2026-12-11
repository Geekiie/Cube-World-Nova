#include "cube/WollayWagonWitness.h"
#include "cube/BytesIO.h"
#include "cube/Behavior.h"
#include "cube/Creature.h"
#include "cube/World.h"
#include "cube/WorldBlocks.h"
#include "cube/Spawn.h"
#include "cube/ServerUpdates.h"
#include <cassert>
#include <cstdio>
#include <memory>

using namespace cube;
using namespace cube::wollay;

int main()
{
    using namespace roadwitness;
    // A saved subject-one sight or an older host packet must never supply directions.
    const Sight oldWhale{4*1440+200,SkyWhale,Culvert};
    assert(!valid(oldWhale) && importance(SkyWhale)==0 && tell(oldWhale,5*1440)==0);
    assert(!known(Word|SkyWhale) && words(Word|SkyWhale).empty());
    assert(remember(oldWhale,{4*1440+360,CartDriver,AlderFold}));
    assert(importance(SpiritFox)>importance(RedAxle));
    assert(!remember({4*1440+200,WalkingHill,Culvert},{4*1440+360,CartDriver,AlderFold}));
    assert(remember({4*1440+200,WalkingHill,Culvert},{6*1440+360,CartDriver,AlderFold}));
    assert(!known(17) && !known(Word|15));
    for(int visit=0;visit<2;++visit) {
        auto world=std::make_unique<World>(nullptr,false);
        auto &w=*world;w.m_spriteManager.loadSprites("");
        w.setup(2015,"dated-wagon",LayoutSource::TradingHost);
        assert(w.m_database.open("road-witness-regression.db"));
        w.m_day=visit?5:4;w.m_time=8*3600000;
        const auto p=crownPlan(w.m_generationSeed,true);
        const int u=siteU(p,0)+510;
        const auto road=crownWorld(p,u,0),seen=crownWorld(p,u+8,0),middle=crownWorld(p,u+4,0);
        const int z=pilgrimFloor(p,road.u,road.v)+1;
        auto zoneAt=[&](WardPoint at)->Zone*{
            if(!w.zone(at.u/256,at.v/256))w.generateZone(at.u/256,at.v/256);
            return w.zone(at.u/256,at.v/256);
        };
        zoneAt(road);zoneAt(seen);
        auto find=[&](WardPoint at,int role)->Spawn*{
            for(auto *s:zoneAt(at)->m_spawns)
                if(s && pilgrim(s->questZone[2]) && (s->questZone[2]&255)==role)return s;
            return nullptr;
        };
        auto *una=find(crownWorld(p,u,-2),WagonHost);
        auto *lio=find(crownWorld(p,u,+2),GlassTrader);
        auto *bandit=find(crownWorld(p,siteU(p,0)+529,14),Bandit);
        assert(una && lio && bandit);
        Creature host(una->creatureId);host.m_entityData.hp=100;
        host.m_entityData.position={Fixed(road.u)+.5f,Fixed(road.v)+.5f,Fixed(z)};
        auto routine=std::unique_ptr<Behavior>(una->m_behavior->clone());
        ServerUpdates news;
        if(!visit) {
            auto *axle=new Creature(bandit->creatureId);
            axle->m_entityData.hp=100;
            axle->m_entityData.position={Fixed(seen.u)+.5f,Fixed(seen.v)+.5f,Fixed(z)};
            w.m_creatures[axle->m_id]=axle;
            auto wall=w.getBlock(middle.u,middle.v,z+1,nullptr);
            w.setBlock(middle.u,middle.v,z+1,Block({90,88,84},BlockBuilding),nullptr);
            routine->Update(&host,&w,1,&news);
            assert(!known(host.m_entityData.questZone[1]));
            w.setBlock(middle.u,middle.v,z+1,wall,nullptr);
            w.m_time+=5*60000;
            routine->Update(&host,&w,1,&news);
            assert(words(host.m_entityData.questZone[1])==L"Today in the morning I saw Red Axle with his blade out by the old culvert.");
            axle->m_entityData.hp=0;
            ++w.m_day;
            routine->Update(&host,&w,1,&news);
        }else routine->Update(&host,&w,1,&news);
        const int actual=host.m_entityData.questZone[1];
        assert(words(actual)==L"Yesterday in the morning I saw Red Axle with his blade out by the old culvert. That was the last I saw.");
        BytesIO bytes;bool found=false;
        assert(w.m_database.readOptional("nova/living-world/wagon-sighting/una-v1",bytes,found) && found && bytes.size()==sizeof(Sight));
        Sight stored;bytes.read(&stored,sizeof(stored));
        assert(stored.minute==4*1440+8*60+5 && stored.reach==Culvert && stored.subject==RedAxle);
        Creature other(lio->creatureId);other.m_entityData.position=host.m_entityData.position;other.m_entityData.hp=100;
        auto merchant=std::unique_ptr<Behavior>(lio->m_behavior->clone());
        merchant->Update(&other,&w,1,&news);
        assert(!known(other.m_entityData.questZone[1]));
        w.m_day=11;routine->Update(&host,&w,1,&news);
        assert(!known(host.m_entityData.questZone[1]));
    }
    std::puts("Una saw the actual living bandit through open air. Her dated account outlived him and a cold restart. The wall hid him, Lio never saw him and day seven retired the directions.");
}
