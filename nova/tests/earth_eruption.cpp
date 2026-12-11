// Exercise the ordinary charged-art authority handler against a real block
// shelf, a low roof, and a creature suspended above unsupported air.
#include "cube/Interaction.h"
#include "cube/RaceIds.h"
#include "cube/ServerUpdates.h"
#include "cube/WorldBlocks.h"
#include "cube/WollayJourney.h"
#include <cassert>
#include <cstdio>
#include <memory>
using namespace cube;
using Point=plasma::Vector<3,Fixed>;
int main() {
    auto world=std::make_unique<World>(nullptr,false);auto &w=*world;
    w.m_spriteManager.loadSprites("");w.setup(2015,"earth",LayoutSource::RegionalHost);
    constexpr int zx=32560,zy=32808,x=zx*256+60,y=zy*256+50,z=64;
    w.generateZone(zx,zy);auto *zone=w.zone(zx,zy);assert(zone);
    const Block granite({104,127,145},BlockRock);
    for(int u=-2;u<29;++u)for(int v=-3;v<=3;++v)w.setBlock(x+u,y+v,z,granite,zone);
    auto &p=*new Creature(1);w.m_creatures[1]=&p;p.m_playerData=new Creature::PlayerData;
    auto &e=p.m_entityData;e.race=RaceHumanMale;e.classType=ClassMage;e.hostilityType=HostilityPlayer;
    fillAppearance(e.race,e.appearance,nullptr);e.hp=p.maxHP();e.position={Fixed(x)+.5f,Fixed(y)+.5f,Fixed(z+1)+1.08f};
    e.equipment.weaponRight.category=ItemCategoryWeapon;e.equipment.weaponRight.id=WeaponStaff;
    e.flags|=1<<CreatureFlagOnGround;
    std::set<Zone*> changed;
    auto cast=[&](const journey::Vec &aim) {
        ServerUpdates out;Interaction action;action.position=plasma::Vector<3,int>(aim*1000.f);
        journey::tick(w,p,1200,out,changed);action.pickupKey=journey::Begin;journey::input(w,p,action,out,changed);
        journey::tick(w,p,820,out,changed);action.pickupKey=journey::Release;journey::input(w,p,action,out,changed);
        return out;
    };
    auto peaks=[&](const ServerUpdates &out,int ceiling) {
        int columns=0;float top=-1;
        for(const auto &packet:out.particles)if(packet.type==ParticleFishingLine) {
            float base=float(packet.position[2]);top=(std::max)(top,base+packet.acceleration[2]);
            assert(base>=z+1.f && top<=ceiling+.015f);++columns;
        }
        return std::pair<int,float>(columns,top);
    };
    const journey::Vec east(1,0,0);
    const auto field=peaks(cast(east),z+5);assert(field.first>=6 && field.second>z+4);
    for(int u=19;u<=25;++u)for(int v=-2;v<=2;++v)w.setBlock(x+u,y+v,z+3,granite,zone);
    const auto roof=peaks(cast(east),z+3);assert(roof.first>=6 && roof.second<field.second-1.f);
    auto &foe=*new Creature(2);w.m_creatures[2]=&foe;
    auto &other=foe.m_entityData;other.race=RaceSkeleton;other.hostilityType=HostilityEnemy;
    fillAppearance(other.race,other.appearance,nullptr);other.hp=foe.maxHP();
    other.position=e.position+Point(10,0,11);const float hp=other.hp;
    auto aim=journey::Vec(foe.sightPosition()-p.sightPosition());aim.normalize();
    const auto voidCast=cast(aim);assert(voidCast.particles.empty() && other.hp==hp);
    std::printf("Open shelf %d stone segments, peak %.2f; low roof %d segments, peak %.2f; unsupported target kept %.2f HP with no spires.\n",
                field.first,field.second,roof.first,roof.second,other.hp);
#if __has_include("cube/RestraintMotion.h")
    auto &second=*new Creature(3);w.m_creatures[3]=&second;
    second.m_entityData=other;second.m_entityData.position=e.position+Point(8,1,0);
    e.actionLockTime=e.stunTime=0;e.skillLevels[SkillClassAbilityFourth]=2;e.mp=1;
    auto begin=[&](int role,int spec,long long target) {
        e.currentAbility=AbilityNone;ServerUpdates idle;w.updateCombatArt(&p,1,&idle,&changed);
        p.m_art.cooldown=0;e.classType=role;e.specialization=spec;e.focusId=target;
        e.currentAbility=static_cast<unsigned char>(fourthArt(role,spec));e.timeSinceAbility=0;
        e.attackRotation={9,0,0};e.hp=p.maxHP();
        other.position=e.position+Point(9,0,0);other.hp=foe.maxHP();
        other.stunTime=second.m_entityData.stunTime=0;foe.m_bindHold={};second.m_bindHold={};
        ServerUpdates started;w.updateCombatArt(&p,1,&started,&changed);
        assert(p.m_art.active && !started.journeyCues.empty() && started.journeyCues.front().actor==p.m_id);
        return started;
    };
    for(const auto &pair:{std::pair<int,int>{ClassRanger,0},{ClassRanger,1},{ClassMage,0},{ClassMage,1},{ClassRogue,1},{ClassRunekeeper,1}}) {
        for(bool boss:{false,true}) {
            other.race=boss?RaceTroll:RaceSkeleton;
            auto events=begin(pair.first,pair.second,foe.m_id);
            w.updateCombatArt(&p,(std::max)(1,p.anticipationTime()),&events,&changed);
            assert(other.stunTime==schools::restraint(boss) && !second.m_entityData.stunTime && !second.m_bindHold.duration);
            assert(foe.m_bindHold.kind==schools::school(pair.first,pair.second) && foe.m_bindHold.grounded);
            const auto &hold=events.journeyCues.back();
            Creature observer(foe.m_id);journey::receiveWorldCue(w,observer,hold,false);
            assert(hold.actor==foe.m_id && observer.m_bindHold.anchor==foe.m_bindHold.anchor &&
                   observer.m_bindHold.duration==foe.m_bindHold.duration);
        }
    }
    for(bool moves:{false,true}) {
        auto missed=begin(ClassRanger,0,moves?foe.m_id:0);
        if(moves)other.position+=Point(30,0,0);
        w.updateCombatArt(&p,(std::max)(1,p.anticipationTime()),&missed,&changed);
        assert(!foe.m_bindHold.duration && !other.stunTime && !second.m_bindHold.duration && !second.m_entityData.stunTime);
        assert(p.m_bindCast.phase==binding::Spent && missed.journeyCues.back().actor==p.m_id);
    }
#endif
}
