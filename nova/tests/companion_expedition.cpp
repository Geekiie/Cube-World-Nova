// Drive the production pet tick and kill settlement in a generated seed-2015
// town. The four controlled scenes isolate weather, battle, supper and the
// authority action while keeping the original animal and equipped pet item.
#include "cube/Field.h"
#if __has_include("cube/CompanionWitness.h")
#include "cube/CompanionWitness.h"
#endif
#include "cube/KillPacket.h"
#include "cube/LivingCompanions.h"
#include "cube/ServerUpdates.h"
#include "cube/WildCompanion.h"
#include "cube/WollayEcology.h"
#include "cube/WollayMarket.h"
#include "cube/WorldBlocks.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <memory>
using namespace cube;
using namespace cube::wollay;
using Point=plasma::Vector<3,Fixed>;

int main() {
    auto world=std::make_unique<World>(nullptr,false);auto &w=*world;
    w.m_spriteManager.loadSprites("");w.setup(2015,"four-trails",LayoutSource::RegionalHost);
    const int zx=32580,zy=32772;w.generateZone(zx,zy);
    auto *zone=w.zone(zx,zy);assert(zone);
    Point fire;
    for(const auto &o:zone->m_objects) if(o.type==StaticObjectCampfire) {fire=o.position;break;}
    assert(fire[0]>0);
    int x=0,y=0,z=0;
    // Pick a genuine low-relief, roofless natural column from the generated map.
    for(int u=12;u<244 && !x;u+=8) for(int v=12;v<244 && !x;v+=8) {
        int a=zx*256+u,b=zy*256+v,h=int(std::ceil(w.terrainHeight(a,b,nullptr)));
        if(h<56 || ecology::sheltered(w,a,b,h))continue;
        int lower=0;
        for(auto d: {std::pair<int,int>{48,0},{34,34},{0,48},{-34,34},{-48,0},{-34,-34},{0,-48},{34,-34}})
            if(h-w.terrainHeight(a+d.first,b+d.second,nullptr)>=11)++lower;
        if(lower<3){x=a;y=b;z=h;}
    }
    assert(x);auto *field=w.getField(x,y);assert(field);
    auto &owner=*new Creature(1),&pet=*new Creature(2),&foe=*new Creature(3);
    w.m_creatures[1]=&owner;w.m_creatures[2]=&pet;w.m_creatures[3]=&foe;
    w.m_localPlayer=&owner;owner.m_playerData=new Creature::PlayerData;
    auto &p=owner.m_entityData,&s=pet.m_entityData,&f=foe.m_entityData;
    p.race=RaceHumanFemale;p.hostilityType=HostilityPlayer;p.level=10;owner.m_companionId=2;
    s.race=RaceGreenSlime;s.hostilityType=HostilityPet;s.ownerId=1;s.level=10;
    f.race=RaceBarkBeetle;f.hostilityType=HostilityEnemy;f.level=10;
    fillAppearance(p.race,p.appearance,0);fillAppearance(s.race,s.appearance,0);fillAppearance(f.race,f.appearance,0);
    p.hp=owner.maxHP();s.hp=pet.maxHP();f.hp=foe.maxHP();
    ServerUpdates out;std::set<Zone*> changed;
    auto move=[&](Point spot) {p.position=spot;s.position=spot+Point(.5f,0,0);f.position=spot+Point(1.5f,0,0);};
    auto step=[&] {w.m_clock+=500;updateCompanionBond(w,pet,500,&out,changed);};
    auto &item=p.equipment.pet;
    auto reset=[&] {item=Item();item.category=ItemCategoryPet;item.id=RaceGreenSlime;item.spiritCount=1;item.spirits[0].material='T';
        p.currentAbility=AbilityNone;pet.m_opponentId=0;w.m_time=13*MarketHour;field->firelands=0;};
#if __has_include("cube/CompanionWitness.h")
    // An isolated horizontal sightline above this generated zone. The actual
    // onKill settlement still requires a living, owned pet, an enemy and XP.
    {
        const int wx=zx*256+96,wy=zy*256+112,wz=460;
        const Point start(Fixed(wx)+.5f,Fixed(wy)+.5f,Fixed(wz)+.1f);
        const Block wall({94,100,112},BlockRock);
        auto witness=[&](int race,float length,int xp) {
            reset(); p.position=start; f.race=race;
            f.position=start+Point(length,0,0);
            w.onKill({owner.m_id,foe.m_id,race,xp});
            return item.formulaCategory;
        };
        p.equipment.weaponRight.category=ItemCategoryWeapon;p.equipment.weaponRight.id=WeaponWand;
        s.position=start+Point(1,0,0);
        assert(witness(RaceGolem,48,2)&BossMemory);
        const auto casterMemory=memoryBit(SlimeForm::Celestial,SlimeMemory::Battle);
        assert(item.formulaCategory&casterMemory);
        assert(!(witness(RaceBarkBeetle,48,2)&casterMemory));
        assert(witness(RaceBarkBeetle,5,2)&casterMemory);
        assert(!(witness(RaceGolem,64,2)&BossMemory));
        assert(!(witness(RaceGolem,48,0)&BossMemory));
        s.position=start+Point(0,11,0);assert(!(witness(RaceGolem,48,2)&BossMemory));
        s.position=start+Point(1,0,0);
        for(int dy=-1;dy<=1;++dy)for(int dz=-1;dz<=8;++dz)
            w.setBlock(wx+20,wy+dy,wz+dz,wall,zone);
        assert(!(witness(RaceGolem,48,2)&BossMemory));
        for(int dy=-1;dy<=1;++dy)for(int dz=-1;dz<=8;++dz)
            w.setBlock(wx+20,wy+dy,wz+dz,airCube,zone);
#ifdef NOVA_BONDED_RETREAT
        for(int dy=-1;dy<=1;++dy)for(int dz=-1;dz<=8;++dz)
            w.setBlock(wx+3,wy+dy,wz+dz,wall,zone);
        assert(!(witness(RaceBarkBeetle,5,2)&casterMemory));
        for(int dy=-1;dy<=1;++dy)for(int dz=-1;dz<=8;++dz)
            w.setBlock(wx+3,wy+dy,wz+dz,airCube,zone);
        assert(witness(RaceBarkBeetle,5,2)&casterMemory);
        reset();f.race=RaceGolem;f.position=s.position+Point(0,0,6);
        for(int dx=-1;dx<=1;++dx)for(int dy=-1;dy<=1;++dy)
            w.setBlock(wx+1+dx,wy+dy,wz+3,wall,zone);
        w.onKill({owner.m_id,foe.m_id,RaceGolem,2});assert(!(item.formulaCategory&BossMemory));
        for(int dx=-1;dx<=1;++dx)for(int dy=-1;dy<=1;++dy)
            w.setBlock(wx+1+dx,wy+dy,wz+3,airCube,zone);
        w.onKill({owner.m_id,foe.m_id,RaceGolem,2});assert(item.formulaCategory&BossMemory);
#endif
        s.hp=0;assert(!(witness(RaceGolem,48,2)&BossMemory));s.hp=pet.maxHP();
        s.ownerId=47;assert(!(witness(RaceGolem,48,2)&BossMemory));s.ownerId=owner.m_id;
        std::puts("Traveling pet witnessed its owner's distant great beast. Walls, distance, owner, health, XP and ordinary melee checked.");
    }
#endif
    int rainDay=0;while(rainDay<96 && !wardRaining(w.m_generationSeed,rainDay,13*MarketHour,x,y))++rainDay;
    assert(rainDay<96);w.m_day=rainDay;
    const Point clearing(Fixed(x)+.15f,Fixed(y)+.15f,Fixed(z)+.15f);
    const Block rock({98,105,116},BlockRock);
    // Rain and stars stop at the actual roof. The same open lowland does
    // qualify for rain and never masquerades as a ridge solely from its Z.
    reset();move(clearing);w.setBlock(x,y,z+4,rock,zone);step();
    assert(!(item.formulaCategory&memoryBit(SlimeForm::Storm,SlimeMemory::Journey)));
    w.m_time=23*MarketHour;step();assert(!(item.formulaCategory&memoryBit(SlimeForm::Celestial,SlimeMemory::Journey)));
    w.setBlock(x,y,z+4,airCube,zone);step();assert(!(item.formulaCategory&memoryBit(SlimeForm::Celestial,SlimeMemory::Journey)));
    const int meals[]={ConsumableSnowBerryMash,ConsumableMushroomSpit,ConsumableGinsengSoup,ConsumablePumpkinMuffin};
    const int weapons[]={WeaponShield,WeaponSword,WeaponBow,WeaponStaff};
    int crests[4]{};
    for(int i=0;i<4;++i) {
        const auto form=SlimeForm(i+1);reset();p.hp=owner.maxHP();s.hp=pet.maxHP();f.hp=foe.maxHP();
        move(clearing);
        if(i==0){
            w.setBlock(x,y,z-12,airCube,zone);move(clearing-Point(0,0,12));
#ifdef NOVA_BONDED_RETREAT
            w.setBlock(x,y,z-11,Block({122,103,90},BlockBuilding),zone);step();
            assert(!(item.formulaCategory&memoryBit(form,SlimeMemory::Journey)));
            w.setBlock(x,y,z-11,rock,zone);
#endif
        }
        if(i==1)field->firelands=.8f;
        if(i==3){w.m_time=23*MarketHour;w.setBlock(x,y,z+35,rock,zone);move(clearing+Point(0,0,36));}
        step();assert(item.formulaCategory&memoryBit(form,SlimeMemory::Journey));
        p.equipment.weaponRight.category=ItemCategoryWeapon;p.equipment.weaponRight.id=weapons[i];
        f.race=i==3?RaceCyclops:RaceBarkBeetle;
        w.onKill({owner.m_id,foe.m_id,f.race,2});assert(item.formulaCategory&memoryBit(form,SlimeMemory::Battle));
        if(i==3)assert(item.formulaCategory&BossMemory);
        p.actionItem.category=ItemCategoryConsumable;p.actionItem.id=meals[i];
        p.currentAbility=AbilityEat;p.timeSinceAbility=650;
        move(clearing);step();assert(slimeForm(item)==SlimeForm::Young);
        move(fire+Point(0,0,1));assert(atCompanionFire(w,owner));step();
        assert(slimeForm(item)==form && item.id==RaceGreenSlime && item.spirits[0].material=='T');
        crests[i]=s.appearance.tailModel;
        for(int j=0;j<i;++j)assert(crests[i]!=crests[j]);
#ifdef NOVA_BONDED_RETREAT
        assert(fittedSlimeForm(pet)==form);
        const auto hostilities=s.hostilityType;s.hostilityType=HostilityEnemy;
        assert(fittedSlimeForm(pet)==SlimeForm::Young);s.hostilityType=hostilities;
#endif
        p.currentAbility=AbilityNone;p.hp=owner.maxHP()*.5f;s.hp=pet.maxHP()*.5f;f.hp=foe.maxHP();
#ifdef NOVA_SHARED_OPPONENT_BOND
        // A pet joining the owner's battle has not personally hit anything.
        // A neutral bystander or an enemy behind a barrier cannot trigger it.
        owner.m_opponentId=foe.m_id;pet.m_opponentId=0;
        owner.m_aggro.clear();owner.m_hitCounts.clear();foe.m_aggro.clear();foe.m_opponentId=0;
        const auto nearTraveler=clearing+Point(0,0,24);
        move(nearTraveler);
        auto quiet=[&] {
            const auto sounds=out.sounds.size();const float before=f.hp;
            w.m_clock=(w.m_clock/7000+1)*7000-500;step();
            assert(out.sounds.size()==sounds && before==f.hp);
        };
        quiet();
        foe.m_aggro[owner.m_id]=1;f.position=nearTraveler+Point(12,0,0);quiet();
        f.position=nearTraveler+Point(5,0,0);
        const int cx=int(nearTraveler[0])+2,cy=int(nearTraveler[1]),cz=int(nearTraveler[2]);
        for(int dy=-1;dy<=1;++dy)for(int dz=-1;dz<=6;++dz)w.setBlock(cx,cy+dy,cz+dz,rock,zone);
        quiet();
        for(int dy=-1;dy<=1;++dy)for(int dz=-1;dz<=6;++dz)w.setBlock(cx,cy+dy,cz+dz,airCube,zone);
        move(nearTraveler);s.hp=pet.maxHP()*.20f;quiet();s.hp=pet.maxHP()*.5f;
#ifdef NOVA_BONDED_RETREAT
        pet.m_bondReturning=true;quiet();assert(s.appearance.tailRotation< -6.f);
        pet.m_bondReturning=false;
        if(form==SlimeForm::Celestial){p.hp=owner.maxHP();s.hp=pet.maxHP();quiet();}
#endif
#else
        pet.m_opponentId=foe.m_id;foe.m_aggro[owner.m_id]=1;
#endif
        p.currentAbility=AbilityNone;p.hp=owner.maxHP()*.5f;s.hp=pet.maxHP()*.5f;
        const float ownerBefore=p.hp,petBefore=s.hp,foeBefore=f.hp;
        const auto effects=out.particles.size();w.m_clock=(w.m_clock/7000+1)*7000-500;step();
        assert(out.particles.size()>effects && !out.sounds.empty());
        if(i==0 || i==2) {
            const int buff=i==0?BuffBulwark:BuffTempoBoost;
            auto received=[&](Creature &c) {for(const auto &b:c.m_buffs)if(b.type==buff && b.sourceId==pet.m_id)return true;return false;};
            assert(received(owner) && received(pet));
        } else if(i==1)assert(f.hp<foeBefore);
        else assert(p.hp>ownerBefore && s.hp>petBefore);
        std::printf("Form %d: actual journey, eligible XP kill, hearth meal, unique crest %d, joint effect and original name.\n",i+1,crests[i]);
        if(i==3)w.setBlock(x,y,z+35,airCube,zone);
    }
}
