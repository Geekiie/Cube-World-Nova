// Uses the release server's creature, spawn dressing, item curves and equipment stats.
#include "cube/CavernGuard.h"
#include "cube/CavernRelief.h"
#include "cube/Serializer.h"
#include "cube/BytesIO.h"
#include "cube/Creature.h"
#include "cube/Spawn.h"
#include "cube/TownDepths.h"
#include "cube/WollayScar.h"
#include "cube/CreatureIds.h"
#include "cube/RaceIds.h"
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <queue>
#include <set>
#include <vector>
using namespace cube;

static bool measureSavedLoadout(int floor,const char *path) {
    std::ifstream input(path,std::ios::binary);
    if(!input)return false;
    BytesIO bytes;
    bytes.m_data.assign(std::istreambuf_iterator<char>(input),std::istreambuf_iterator<char>());
    if(bytes.size()<4096)return false;
    Creature hero(12);
    hero.reset();
    hero.m_entityData.hostilityType=HostilityPlayer;
    Serializer(&bytes).loadCreature(&hero);
    const int level=80+floor;
    auto crown=wollay::crownPlan(6618,true);
    const int theme=caverns::scar(crown.key,floor).rock.theme;
    constexpr int races[]={RaceGolem,RaceMinotaur,RaceSeaCrab,RaceDevourer,RaceEmberGolem,RaceLich};
    Spawn spawn;
    spawn.hostilityType=HostilityEnemy;
    spawn.level=level;
    spawn.race=races[theme];
    spawn.rarity=2;
    spawn.questZone={floor,theme,wollay::ScarGuardian};
    wollay::dressScar(spawn);
    Creature boss(13);
    boss.reset();
    auto &e=boss.m_entityData;
    e.hostilityType=spawn.hostilityType;e.level=spawn.level;e.race=spawn.race;
    e.rarity=spawn.rarity;e.questZone=spawn.questZone;e.multipliers=spawn.multipliers;
    const float defense=theme==1 || theme==3?hero.armor():hero.resistance();
    const auto pace=guard::cadence(floor,true,true);
#ifdef NOVA_CAVERN_GUARD_ROTATIONS
    const float signature=guard::signature(boss.attackPower(),defense,pace,0,true);
#else
    const float signature=(std::max)(1.f,boss.attackPower()*pace.force*1.28f-.37f*defense);
#endif
    std::printf("Seed 2015 Scar %d, native saved level %d: hero HP %.1f, attack %.1f, armor %.1f, resistance %.1f; guardian HP %.1f, attack %.1f, signature packet %.1f before hit resolution.\n",
                floor,hero.m_entityData.level,hero.maxHP(),hero.attackPower(),hero.armor(),hero.resistance(),boss.maxHP(),boss.attackPower(),signature);
    return hero.m_entityData.level==level && hero.m_entityData.equipment.chest.level==level &&
           hero.maxHP()>0 && hero.attackPower()>0 && hero.armor()>0 && hero.resistance()>0;
}

int main() {
    Creature player(42);player.reset();
    auto &hero=player.m_entityData;hero.hostilityType=HostilityPlayer;hero.classType=ClassWarrior;hero.level=30;
    hero.equipment.chest.category=ItemCategoryChest;hero.equipment.chest.level=30;hero.equipment.chest.material=ItemMaterialIron;
    hero.equipment.feet.category=ItemCategoryFeet;hero.equipment.feet.level=30;hero.equipment.feet.material=ItemMaterialIron;
    const float defense=player.armor();
    constexpr int races[]={RaceGolem,RaceMinotaur,RaceSeaCrab,RaceDevourer,RaceEmberGolem,RaceLich};
    std::set<std::vector<bool>> shapes;
    int longestEscape=0;
    for(int kind=0;kind<10;++kind) {
        std::vector<bool> cells;
        for(int y=-17;y<=17;++y)for(int x=-17;x<=17;++x)cells.push_back(guard::threatened(kind,float(x),float(y),9.f));
        auto count=std::count(cells.begin(),cells.end(),true);
        if(count<18 || count>510)return 1;
        // Measure the shortest cardinal escape from every threatened cell on flat ground.
        std::vector<int> distance(cells.size(),-1);
        std::queue<int> frontier;
        for(int i=0;i<int(cells.size());++i) if(!cells[i]) {distance[i]=0; frontier.push(i);}
        while(!frontier.empty()) {
            int cell=frontier.front();
            frontier.pop();
            for(int next:{cell-35,cell+35,cell-1,cell+1}) {
                if(next<0 || next>=int(cells.size()) || std::abs(next%35-cell%35)>1 || distance[next]!=-1)continue;
                distance[next]=distance[cell]+1;
                frontier.push(next);
            }
        }
        if(std::find(distance.begin(),distance.end(),-1)!=distance.end())return 4;
        longestEscape=std::max(longestEscape,*std::max_element(distance.begin(),distance.end()));
        shapes.insert(cells);
    }
    if(shapes.size()!=10)return 2;
    for(bool scar:{false,true}) {
        float lastHP=0,lastForce=0,lastHit=0,lastEnemy=0;
        int lastRecovery=8000;
        for(int d=1;d<=(scar?100:14);++d) {
            int biome=(d+1)%6;
            float hp=0,force=0,enemy=0;
            for(bool boss:{false,true}) {
                Spawn s;s.hostilityType=HostilityEnemy;s.race=races[biome];
                s.rarity=boss?2:0;s.level=scar?80+d:8+3*(d-1)+(boss?2:0);
                s.questZone={scar?d:0,scar?biome:0,scar?(boss?wollay::ScarGuardian:wollay::ScarDenizen):
                    town_depths::ActorMark|((biome+1)<<12)|((d-1)<<8)|(boss?town_depths::Sentinel:town_depths::Wanderer)};
                if(scar)wollay::dressScar(s);else town_depths::dress(s);
                Creature creature(120+d);creature.reset();auto &e=creature.m_entityData;
                e.hostilityType=s.hostilityType;e.race=s.race;e.level=s.level;e.rarity=s.rarity;e.questZone=s.questZone;
                e.multipliers=s.multipliers;e.classType=d%2?ClassWarrior:ClassMage;
                if(boss){hp=creature.maxHP();force=creature.attackPower();}
                else enemy=creature.maxHP();
            }
            auto pace=guard::cadence(d,scar,true);
            float hit=std::max(1.f,force*pace.force*1.28f-defense*.37f);
            if(hp<=lastHP || force<=lastForce || hit<=lastHit || enemy<=lastEnemy || pace.recovery>lastRecovery) {
                std::fprintf(stderr,"Non-increasing combat budget at %s %d\n",scar?"Scar":"town",d);return 3;
            }
            lastHP=hp;lastForce=force;lastHit=hit;lastEnemy=enemy;lastRecovery=pace.recovery;
            if(d==1 || d==5 || d==10 || d==14 || d==50 || d==100)
                std::printf("%s %3d | foe HP %.1f | boss HP %.1f | boss attack %.1f | same armour strike %.1f | %d beats | %d ms recovery\n",
                    scar?"Scar":"Town",d,enemy,hp,force,hit,pace.beats,pace.recovery);
        }
    }
    if(longestEscape>7)return 5;
    std::printf("Production stats increase across all 14 ordinary and first 100 Scar floors against one level-30 armoured traveler. Ten distinct strike footprints; longest cardinal escape on flat ground: %d blocks.\n",longestEscape);
    if(const char *p=std::getenv("NOVA_QA_SCAR_100_CHARACTER"))if(!measureSavedLoadout(100,p))return 6;
    if(const char *p=std::getenv("NOVA_QA_SCAR_300_CHARACTER"))if(!measureSavedLoadout(300,p))return 7;
}
