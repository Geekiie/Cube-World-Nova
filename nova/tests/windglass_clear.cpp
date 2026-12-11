// The tall current at the natural redwood must reach open sky. The R30 landing
// at local X14/Y6 stopped the player against real leaves at relative Z10.92.
#include "src/server/ExpeditionSurvey.h"
#include <cassert>
#include <cstdio>
#include <memory>

int main() {
    using namespace cube;
    using namespace expedition_survey;
    auto world=std::make_unique<World>(nullptr,false);
    world->m_spriteManager.loadSprites("");
    world->setup(2015,"the-cranes-opening",LayoutSource::RegionalHost);
    world->generateZone(32566,32769);
    Zone &z=*world->zone(32566,32769);
    const auto &s=z.m_omen;
    assert(s.kind==omen::Fracture);
    auto sky=omen::window(world->m_generationSeed,39,700*60000);
    assert(sky.kind==omen::Fracture && sky.strength>.99f);
    omen::tick(*world,z,sky,false,nullptr);
    Location arrival{},eye{};
    assert(inspect(*world,z,"fracture-current",{},arrival,eye));
    assert(standing(*world,z,arrival));
    Creature traveler(42);
    for(int h=7;h<29;++h) {
        for(int y=-1;y<=1;++y) for(int x=-1;x<=1;++x)
            assert(!world->getBlock(eye.x+x,eye.y+y,s.z+h,&z).isSolid());
        traveler.m_entityData.position={Fixed(eye.x)+.5f,Fixed(eye.y)+.5f,Fixed(s.z+h)};
        assert(omen::draft(*world,traveler,sky)>30.f || h>=28);
    }
    traveler.m_entityData.position={Fixed(s.x+14),Fixed(s.y)-2.f,Fixed(s.z+14)};
    assert(omen::draft(*world,traveler,sky)<0.f);
#ifdef NOVA_WINDGLASS_RETURN
    omen::Window quiet;
    // A second visitor on the old bank never provides a cold-return claim.
    traveler.m_entityData.appearance.size={.86f,.86f,1.8f};
    traveler.m_entityData.position={Fixed(s.x+14),Fixed(s.y+s.windLane),Fixed(s.z+16)};
    assert(s.windSign>=0 && s.windSign<int(s.cells.size()));
    omen::tick(*world,z,quiet,true,nullptr);
    assert(z.m_omen.revision>0 && omen::draft(*world,traveler,quiet)<0.f);
    omen::tick(*world,z,quiet,false,nullptr);
    assert(z.m_omen.revision==0 && omen::draft(*world,traveler,quiet)==0.f);
    omen::tick(*world,z,quiet,true,nullptr,false);
    assert(z.m_omen.revision==0);
    omen::tick(*world,z,quiet,true,nullptr,true);
    assert(z.m_omen.revision>0 && omen::draft(*world,traveler,quiet)<0.f);
    traveler.m_entityData.position[2]=Fixed(s.z)+1.5f;
    assert(omen::draft(*world,traveler,quiet)==0.f);
    omen::tick(*world,z,quiet,false,nullptr);
    assert(z.m_omen.revision==0);
#endif
    std::printf("Seed 2015. Foot %d %d %d, clear silver eye %d %d, lateral offset %d, native headroom to the crown and opposite lee.\n",
                s.x,s.y,s.z,eye.x,eye.y,s.windLane);
}
