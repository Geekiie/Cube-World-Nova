#include "cube/BoatMooring.h"
#include "cube/WollayAngling.h"
#include "cube/CreatureIds.h"
#include "cube/RaceIds.h"
#include "cube/ServerUpdates.h"
#include <cstdio>
#include <memory>

using namespace cube;
int main() {
    auto world=std::make_unique<World>(nullptr,false);
    auto &w=*world;
    w.m_spriteManager.loadSprites("");
    w.setup(2015,"current",LayoutSource::RegionalHost);
    const int x=8335498,y=8398174;
    w.generateZone(x/256,y/256);
    auto &p=*new Creature(1);
    w.m_creatures[p.m_id]=&p;
    p.m_playerData=new Creature::PlayerData;
    auto &e=p.m_entityData;
    e.hostilityType=HostilityPlayer;e.race=RaceHumanMale;e.classType=ClassWarrior;
    fillAppearance(e.race,e.appearance,nullptr);
    e.position={Fixed(x)+.5f,Fixed(y)+.5f,Fixed(.9f)};e.origin=e.position;
    e.equipment.special.category=ItemCategorySpecial;e.equipment.special.id=SpecialItemBoat;
    e.currentAbility=AbilitySailBoat;e.flags|=1<<CreatureFlagInWater;
    e.hp=p.maxHP();e.skillLevels[SkillBoatDriving]=0;
    if(angling::anchorDrop(w,e.position)<20)return 2;
    w.m_localPlayer=&p;
    auto advance=[&](int n){for(int i=0;i<n;++i){ServerUpdates out;w.update(16,&out,nullptr);}};
    auto state=[&](const char *label) {
        std::printf("%s at (%.3f,%.3f,%.3f) horizontal velocity (%.4f,%.4f), ability %d\n",
                    label,toBlocks(e.position[0]),toBlocks(e.position[1]),toBlocks(e.position[2]),e.velocity[0],e.velocity[1],e.currentAbility);
    };
    advance(180);state("owner drifting in open water");
    if(!angling::drifting(e.velocity[0],e.velocity[1])) return 3;
    const auto lastOwner=e;
    e.setToggles(1<<CreatureToggleMoored,true);advance(35);state("owner anchored");
    if(angling::drifting(e.velocity[0],e.velocity[1])) return 4;
    // The socket's ordinary full-entity receive dispatch copies the owner's
    // position, flags and velocity before the next dedicated world tick.
    e=lastOwner;w.m_localPlayer=nullptr;advance(3);state("dedicated three ticks after latest owner packet");
    if(!angling::drifting(e.velocity[0],e.velocity[1]))return 5;
    if(e.position[0]<=lastOwner.position[0] || e.position[1]<=lastOwner.position[1])return 6;
    e.setToggles(1<<CreatureToggleMoored,true);advance(3);state("dedicated after anchor snapshot");
    return angling::drifting(e.velocity[0],e.velocity[1])?7:0;
}
