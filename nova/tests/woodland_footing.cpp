// Exercise the generated paths from the six seed-2015 encounters visited in play.
#include "src/server/ExpeditionSurvey.h"
#include <cassert>
#include <cstdio>
#include <memory>
#include <set>

int main() {
    using namespace expedition_survey;
    auto world=std::make_unique<World>(nullptr,false);
    world->m_spriteManager.loadSprites("");
    world->setup(2015,"woodland-paths",LayoutSource::RegionalHost);
    struct Visit { const char *name; int zx,zy,role,radius; };
    const Visit visits[]={
        {"canvas-maw",32587,32773,ecology::CampJaw,2},
        {"hollow-pollard",32577,32775,ecology::TreeJaw,1},
        {"toll-collector",32583,32771,ecology::PeddlerJaw,1},
        {"walking-croft",32585,32773,ecology::HouseJaw,3},
        {"lintel-maw",32582,32770,ecology::DoorJaw,0},
        {"giltjaw-coffer",32578,32774,ecology::HoardJaw,0},
    };
    for(const auto &site:visits) {
        world->generateZone(site.zx,site.zy);
        auto *zone=world->zone(site.zx,site.zy);
        assert(zone);
        Location arrival,subject;
        bool found=inspect(*world,*zone,site.name,{},arrival,subject);
        std::printf("%s %d %d: %s at %d %d %d, bank %d %d %d\n",site.name,site.zx,site.zy,
            found?"found":"missing",subject.x,subject.y,subject.z,arrival.x,arrival.y,arrival.z);
        std::fflush(stdout);
        assert(found && standing(*world,*zone,arrival));
        const Spawn *actor=nullptr;
        for(auto *s:zone->m_spawns)if(s->spawnRadius>0 && ecology::role(s->questZone[2])==site.role)actor=s;
        assert(actor && int(actor->position[2])==subject.z);
        if(site.radius) {
            for(int dx=-site.radius;dx<=site.radius;++dx)for(int dy=-site.radius;dy<=site.radius;++dy) {
                const int x=subject.x+dx,y=subject.y+dy;
                auto floor=world->getBlock(x,y,subject.z-1,zone);
                if(!floor.isSolid())floor=world->getBlock(x,y,subject.z-2,zone);
                assert(floor.isSolid() && !floor.isInterior() && floor.blockType()!=BlockTree);
                assert(world->getBlock(x,y,subject.z+1,zone).blockType()==BlockAir);
            }
            int reach=(std::max)(std::abs(subject.x-arrival.x),std::abs(subject.y-arrival.y));
            assert(reach>=8 && reach<=14);
        }
        world->removeZone(site.zx,site.zy);
    }
    // Blossoms grow on green tips with a dry harvesting floor under the lower bough.
    world->generateZone(32595,32767);
    auto *orchard=world->zone(32595,32767);
    assert(orchard && orchard->m_omen.kind==omen::Bloom);
    const auto &spot=orchard->m_omen;
    std::set<std::pair<int,int>> tips;
    for(const auto &cell:spot.cells)if(cell.ordinary.blockType()==BlockLeaves) {
        assert(cell.changed.blockType()==BlockLeaves && cell.ordinary.color!=cell.changed.color);
        assert(tips.insert({cell.x,cell.y}).second);
    }
    assert(tips.size()>=12);
    int pollen=0,hares=0;
    for(auto *s:orchard->m_spawns) {
        if(!s->spawnRadius || (s->questZone[2]!=omen::Pollen && s->questZone[2]!=omen::OrchardGuest))continue;
        auto p=blockPoint(s->position);
        assert(std::abs(p.z-spot.z)<=6 && standing(*world,*orchard,p));
        if(s->questZone[2]==omen::Pollen)++pollen;
        else ++hares;
    }
    assert(pollen==1 && hares==2);
    std::printf("%zu separate flowering tips and three grounded forest residents.\n",tips.size());
}
