// Real seed-2015 guardian spawns, warning shapes, earned class equipment and clear ownership.
#include "cube/World.h"
#include "cube/ScarWorks.h"
#include "cube/WollayScar.h"
#include "cube/Fieldcraft.h"
#include "cube/Spawn.h"
#include <cassert>
#include <cstdio>
#include <memory>
#include <set>
using namespace cube;
using namespace cube::wollay;
int main() {
    auto owned=std::make_unique<World>(nullptr,false);
    auto &w=*owned;w.m_spriteManager.loadSprites("");w.setup(2015,"workers",LayoutSource::TradingHost);
    assert(w.m_database.open(":memory:"));
    auto crown=crownPlan(w.m_generationSeed,true);
    auto &hero=*new Creature(9137);w.m_creatures[hero.m_id]=&hero;
    hero.m_entityData.hostilityType=HostilityPlayer;hero.m_entityData.classType=ClassMage;
    strcpy_s(hero.m_entityData.name,"Ash");hero.m_legacySeal[0]=1;hero.m_playerData=new Creature::PlayerData;
    std::set<std::vector<bool>> allPatterns;
    for(int depth:{10,20,30,40,50,60,70,80,90,100,300}) {
        int work=(depth/10-1)%10;
        const auto &family=scarworks::works[work];
        const auto pos=scarZoneAt(crown,depth);w.generateZone(pos.u,pos.v);
        auto &z=*w.zone(pos.u,pos.v);assert(z.m_scarBasin==depth && z.m_scarBiome==family.habitat && z.m_scarGate==1);
        int guardian=-1;std::set<int> species;
        for(int i=0;i<int(z.m_spawns.size());++i) {
            auto *s=z.m_spawns[i];
            if(s->questZone[0]!=depth)continue;
            if(s->questZone[2]==ScarGuardian){assert(guardian<0);guardian=i;continue;}
            if(s->questZone[2]==ScarDenizen){
                const int n=fieldcraft::kind(s->questZone);assert(n>=0 && n/10==family.habitat);species.insert(n);
            }
        }
        assert(guardian>=0 && species.size()>=2);
        const auto &s=*z.m_spawns[guardian];
        const int first=depth==300?AbilityStomp:family.attack,second=depth==300?AbilityRockFist:family.answer;
        assert(s.race==(depth==300?RaceRuneGiant:family.race) && scarworks::read(s.questZone[1])==work);
        assert(std::find(s.specialSkills.begin(),s.specialSkills.end(),first)!=s.specialSkills.end() &&
               std::find(s.specialSkills.begin(),s.specialSkills.end(),second)!=s.specialSkills.end());
        std::vector<bool> pattern;
        for(int beat=0;beat<3;++beat) {
            int danger=0;
            for(int x=-16;x<=16;x+=2)for(int y=-16;y<=16;y+=2) {
                bool hit=scarworks::struck(work,beat,float(x),float(y),9.f);
                pattern.push_back(hit);danger+=hit;
            }
            assert(danger>=5 && danger<140);
        }
        if(depth<=100)assert(allPatterns.insert(pattern).second);
        for(int job=ClassWarrior;job<=ClassRunekeeper;++job) {
            auto trophy=scarworks::keepsake(work,s.level,job);
            assert(trophy.fitsClass(job) && trophy.price()>0 && trophy.hp()>0 &&
                   std::wstring(fieldcraft::name(trophy))==scarworks::mantleNames[work]);
        }
        Creature body(909);auto &e=body.m_entityData;e.questZone=s.questZone;e.race=s.race;
        e.level=s.level;e.hostilityType=HostilityEnemy;e.spawnSlot={pos.u,pos.v,guardian};e.position=s.position;
        body.m_aggro[hero.m_id]=99.f;hero.m_entityData.position=e.position;
        std::set<Zone*> changed;w.dropLoot(&body,&changed);
        auto trophies=[&](){return std::count_if(z.m_items.begin(),z.m_items.end(),[&](const auto &drop){
            return scarworks::mantle(drop.item)==work && drop.reservedId==hero.m_id && drop.reservationMs>0;
        });};
        assert(trophies()==1 && changed.count(&z));
        clearScarBoss(w,body);assert(z.m_scarGate==2);
        w.dropLoot(&body,&changed);assert(trophies()==1);
        std::printf("Seed 2015, landing %d: %s, race %d, skills %d/%d, %zu regional species, one mantle.\n",depth,s.name,s.race,first,second,species.size());
        w.removeZone(pos.u,pos.v);
    }
    assert(allPatterns.size()==10 && scarworks::index(41,3)==-1 && scarworks::read(4)==-1);
}
