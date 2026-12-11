// Standalone release-object fight. Terrain, creatures, hit resolution, encounter
// timers, footprints, equipment and health all go through their production types.
#include "cube/World.h"
#include "cube/Spawn.h"
#include "cube/ServerUpdates.h"
#include "cube/BytesIO.h"
#include "cube/Serializer.h"
#include "cube/CavernGuard.h"
#if __has_include("cube/DeepTownWorks.h")
#include "cube/DeepTownWorks.h"
#if __has_include("cube/LowerCourtTools.h")
#include "cube/LowerCourtTools.h"
#endif
#include "cube/TownGuildGoods.h"
#endif
#if __has_include("cube/CavernHitLight.h")
#include "cube/CavernHitLight.h"
#endif
#include "cube/TownDepths.h"
#if __has_include("cube/MineCorner.h")
#include "cube/MineCorner.h"
#endif
#include "cube/CavernRelief.h"
#include "cube/Fieldcraft.h"
#include "cube/WollayScar.h"
#include "cube/CreatureIds.h"
#include "cube/RaceIds.h"
#include <algorithm>
#include <tuple>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#if __has_include("cube/ImpactFracture.h")
#include "cube/ImpactFracture.h"
#if __has_include("cube/ImpactGallery.h")
#include "cube/ImpactGallery.h"
#endif
#include "cube/WollayCaves.h"
#include "cube/WorldBlocks.h"
#include <queue>
#include <tuple>
#endif
#if __has_include("cube/GuildSurveyFinds.h")
#include "cube/GuildSurveyFinds.h"
#include "cube/GuildContracts.h"
#include "cube/TravelerIdentity.h"
#endif
#include <iterator>
#include <memory>
#include <stdexcept>
#include <vector>

using namespace cube;
using Point=plasma::Vector<3,Fixed>;
struct XY {float x,y;};
static float gap(XY a,XY b) {return std::hypot(a.x-b.x,a.y-b.y);}
static XY xy(const Point &p) {return {float(p[0]),float(p[1])};}
constexpr int Step=50;

static void equipTraveler(Creature &hero,int floor) {
    auto &e=hero.m_entityData;
    e.hostilityType=HostilityPlayer;
    const int level=80+floor;
    const char *path=floor==100?std::getenv("NOVA_QA_SCAR_100_CHARACTER"):
                     floor==300?std::getenv("NOVA_QA_SCAR_300_CHARACTER"):nullptr;
    if(path) {
        std::ifstream input(path,std::ios::binary);
        if(!input)throw std::runtime_error("cannot open supplied captured traveler");
        BytesIO bytes;
        bytes.m_data.assign(std::istreambuf_iterator<char>(input),std::istreambuf_iterator<char>());
        Serializer(&bytes).loadCreature(&hero);
        if(e.level!=level || e.equipment.weaponRight.id!=WeaponGreatmace)
            throw std::runtime_error("expected a level-matched captured greatmace warrior");
        return;
    }
    e.level=level;e.classType=ClassWarrior;
#ifdef NOVA_CAVERN_GUARD_GROUNDED
    e.race=RaceHumanMale;fillAppearance(e.race,e.appearance,nullptr);
#endif
    auto item=[&](int category,int id,int material) {
        Item v;v.category=category;v.id=id;v.material=material;v.level=level;v.rarity=3;return v;
    };
    auto &kit=e.equipment;
    kit.weaponRight=item(ItemCategoryWeapon,WeaponGreatmace,2);
    kit.neck=item(ItemCategoryNeck,0,12);
    kit.chest=item(ItemCategoryChest,0,1);kit.feet=item(ItemCategoryFeet,0,1);
    kit.hands=item(ItemCategoryHands,0,1);kit.shoulder=item(ItemCategoryShoulder,0,1);
    kit.ringLeft=item(ItemCategoryRing,0,12);kit.ringRight=item(ItemCategoryRing,0,11);
    Item potion;potion.category=ItemCategoryConsumable;potion.id=ConsumableLifePotion;potion.level=level;
    for(int n=0;n<5;++n)hero.m_inventory.add(potion);
}

static Creature &actor(World &w,int id) {
    auto *c=new Creature(id);
    c->reset();w.m_creatures[id]=c;
    return *c;
}

static void stand(Creature &c,float x,float y) {
    float center=31.f;
#ifdef NOVA_CAVERN_GUARD_GROUNDED
    center+=c.m_entityData.appearance.size[2]*.5f;
#endif
    c.m_entityData.position={Fixed(x),Fixed(y),Fixed(center)};
}

static void dressGuardian(World &w,Creature &boss,int floor) {
    const auto crown=wollay::crownPlan(6618,true);
    const int theme=caverns::scar(crown.key,floor).rock.theme;
    constexpr int races[]={RaceGolem,RaceMinotaur,RaceSeaCrab,RaceDevourer,RaceEmberGolem,RaceLich};
    Spawn s;s.hostilityType=HostilityEnemy;s.rarity=2;s.level=80+floor;
    s.race=races[theme];s.questZone={floor,theme,wollay::ScarGuardian};
#ifdef NOVA_CAVERN_GUARD_GROUNDED
    fillAppearance(s.race,s.appearance,nullptr);w.equip(&s,false);
#endif
    wollay::dressScar(s);
    auto &e=boss.m_entityData;e.hostilityType=s.hostilityType;e.level=s.level;
    e.race=s.race;e.rarity=s.rarity;e.questZone=s.questZone;e.multipliers=s.multipliers;
    e.appearance=s.appearance;
    e.hp=boss.maxHP();stand(boss,128.5f,128.5f);
}

// Pick an unlit part of the ground from the actual packets a player would see.
// Include a footprint margin for the traveler's width and the two-block stencil.
static XY shelter(XY current,XY boss,const std::vector<XY> &lights) {
    XY best=current;float score=1e9f;
    for(int y=-9;y<=9;++y)for(int x=-9;x<=9;++x) {
        XY p{boss.x+x,boss.y+y};
        const float range=gap(p,boss);
        if(range<1.6f || range>10)continue;
        if(std::any_of(lights.begin(),lights.end(),[&](XY lamp){return gap(lamp,p)<2.6f;}))continue;
        const float cost=gap(current,p)+std::max(0.f,range-2.6f)*.35f;
        if(cost<score) {best=p;score=cost;}
    }
    return best;
}

struct Result {int time=0,tells=0,finalFlashes=0,shoulderSparks=0,signatures=0,swings=0,suppressed=0,contacts=0,potions=0,rolls=0;
    float health=0,guardian=0,incoming=0,startHealth=0,startGuardian=0;};

static Result fight(int floor,bool readGround) {
    auto world=std::make_unique<World>(nullptr,false);
    auto &w=*world;w.m_livingGeography=true;
    auto *region=new Region;
    auto *zone=new Zone;
    w.m_regions[0][0]=region;region->m_zones[0][0]=zone;
    // The dry rock ends at Z30. Real World::getBlock and ray queries resolve this floor.
    for(int i=0;i<65536;++i)zone->m_fields[i].m_baseZ=31;
    auto &hero=actor(w,12);auto &boss=actor(w,13);
    equipTraveler(hero,floor);dressGuardian(w,boss,floor);
    auto &h=hero.m_entityData;auto &b=boss.m_entityData;
    w.m_localPlayer=&hero;
    stand(hero,130.5f,128.5f);
#ifdef NOVA_CAVERN_GUARD_GROUNDED
    const float separation=float(b.position[2]-h.position[2]);
    if(floor==100 && separation<6.6f)throw std::runtime_error("missing seed-2015 Ash Bellows racial collision height");
    if(readGround)std::printf("Scar %d grounded native centers differ by %.2f blocks at equal floor elevation.\n",floor,separation);
#endif
    h.hp=hero.maxHP();h.timeSinceAbility=10000;hero.m_stamina=1.f;
    Result result;result.startHealth=h.hp;result.startGuardian=b.hp;
    std::set<Zone*> changed;
    std::vector<XY> lights;
    XY goal=xy(h.position);
    int sighted=-10000,attackWait=0,nextContact=0,drink=0;
    Item potion;ItemStack *bottles=nullptr;
    for(auto &tab:hero.m_inventory.m_inventoryTabs)for(auto &stack:tab)
        if(stack.item.category==ItemCategoryConsumable && stack.item.id==ConsumableLifePotion && stack.quantity>0) {
            bottles=&stack;potion=stack.item;
        }
    if(!bottles || bottles->quantity!=5 || potion.level!=h.level)throw std::runtime_error("expected five rank-matched life potions");
    for(int t=0;t<360000 && h.hp>0 && b.hp>0;t+=Step) {
        result.time=t;
        ServerUpdates out;
        h.stunTime=std::max(0,h.stunTime-Step);
        h.rollTime=std::max(0,h.rollTime-Step);
        hero.m_stamina=std::min(1.f,hero.m_stamina+Step*.0001f);
#ifdef NOVA_CAVERN_GUARD_BREATHING
        // Standalone counterpart of the native free-skill timer loop in WorldUpdate.
        for(auto &entry:hero.m_skillCooldowns)entry.second=std::max(0,entry.second-Step);
#endif
        h.timeSinceAbility+=Step;h.timeSinceHit+=Step;
        if(h.timeSinceHit>4000)h.hitCombo=0;
        float before=h.hp;
        const int timer=boss.m_fieldcraftTime;
        fieldcraft::encounter(w,boss,Step,out,changed);
#if __has_include("cube/CavernHitLight.h")
        int shoulders=0;
        for(const auto &mark:out.particles)if(mark.size==.16f || mark.size==.19f) {
            bool foot=false;
            for(const auto &ground:out.particles)if(ground.size>=.23f &&
                ground.position[0].raw==mark.position[0].raw && ground.position[1].raw==mark.position[1].raw &&
                std::abs(float(mark.position[2]-ground.position[2])-(mark.size==.16f?.82f:1.65f))<.001f)foot=true;
            if(!foot)throw std::runtime_error("raised warning left its actual footprint");
            ++shoulders;
        }
        if(shoulders>12)throw std::runtime_error("too many upper sparks in a warning");
        result.shoulderSparks+=shoulders;
#endif
        if(h.hp<before) {++result.signatures;result.incoming+=before-h.hp;}
        if(timer==0 && boss.m_fieldcraftTime>0) {
            lights.clear();sighted=t;++result.tells;
            for(const auto &mark:out.particles) if(mark.count==1)lights.push_back(xy(mark.position));
            if(lights.empty())throw std::runtime_error("missing projected telegraph");
            goal=shelter(xy(h.position),xy(b.position),lights);
        }
        for(const auto &mark:out.particles)if(
#if __has_include("cube/GuardianSubstance.h")
            mark.type==guardian_substance::Closing
#else
            mark.size>.32f && mark.color[0]>.96f
#endif
        ) {
            ++result.finalFlashes;
            const XY p=xy(h.position);
            const bool lit=std::any_of(lights.begin(),lights.end(),[&](XY lamp){return gap(lamp,p)<2.8f;});
            if(readGround && lit && !h.rollTime && !h.stunTime && !drink && hero.m_stamina>=.25f) {
                h.rollTime=RollDurationMs;hero.m_stamina-=.25f;h.currentAbility=AbilityNone;++result.rolls;
            }
            break;
        }
        if(h.hp<=0)break;
        if(readGround && !drink && h.stunTime==0) {
            XY p=xy(h.position);
            auto pace=guard::cadence(floor,true,b.hp<=boss.maxHP()*.5f);
            if(boss.m_fieldcraftTime<=0) {
                // Counter at the end of a chain, step outside ordinary contact afterward.
                const bool counter=guard::exposed(boss.m_fieldcraftTime,boss.m_cavernBeat,pace);
                float dx=p.x-float(b.position[0]),dy=p.y-float(b.position[1]),d=std::max(.01f,std::hypot(dx,dy));
                const float range=counter || boss.m_cavernBeat?2.4f:4.5f;
                goal={float(b.position[0])+dx*range/d,float(b.position[1])+dy*range/d};
            }
            if(t-sighted>=350 || boss.m_fieldcraftTime<=0) {
                const float d=gap(p,goal),step=std::min(d,(h.rollTime>0?12.f:6.f)*Step/1000.f);
                if(d>.01f) {h.position[0]=Fixed(p.x+step*(goal.x-p.x)/d);h.position[1]=Fixed(p.y+step*(goal.y-p.y)/d);}
            }
        }
        if(!drink && !h.rollTime && readGround && h.hp<hero.maxHP()*.40f && bottles->quantity && boss.m_fieldcraftTime< -2150) {
            bottles->removeOne();drink=potion.cooldown();++result.potions;
        }
        if(drink) {
            drink-=Step;
            if(drink%200==0) {
                // WorldUpdate's native drink schedule: one item, movement and attacks
                // suspended, one proportional dose per 200 ms of its own cooldown.
                HitPacket heal;heal.position=h.position;heal.attackerId=hero.m_id;heal.targetId=hero.m_id;
                heal.damage=-potion.effectValue()*200.f/potion.cooldown();w.applyHit(heal,&out,&changed);
            }
        }
        if(!drink && !h.stunTime && !h.rollTime && gap(xy(h.position),xy(b.position))<=3.6f && t>=attackWait) {
            auto skill=hero.nextAttackSkill();h.currentAbility=skill;h.timeSinceAbility=0;
            const float variance=1.25f-.5f*std::rand()/float(RAND_MAX);
            const float damage=hero.damageScale(skill)*hero.attackPower()*variance;
            if(w.attackCreature(&boss,&hero,damage,hero.rollCritical(),false,0,b.position,{0,0,0},&out,&changed,false,skill,nullptr,true)) {
                ++h.hitCombo;h.timeSinceHit=0;++result.swings;
            }
            attackWait=t+std::max(Step,hero.attackDuration());
        }
        if(b.hp<=0)break;
        if(!h.rollTime && t>=nextContact && gap(xy(h.position),xy(b.position))<=3.3f) {
            // A real normal monster strike, with the diagnostic movement/range fixed
            // across the two runs. Never inject HP loss or bypass combat protection.
            b.currentAbility=AbilityHeadbutt;b.timeSinceAbility=0;
            before=h.hp;
            const float raw=boss.damageScale(AbilityHeadbutt)*boss.attackPower();
            const auto pace=guard::cadence(floor,true,b.hp<=boss.maxHP()*.5f);
            bool held=guard::holdsContact(boss.m_fieldcraftTime,boss.m_cavernBeat,pace);
            w.attackCreature(&hero,&boss,raw,false,false,0,h.position,{0,0,0},&out,&changed,false,AbilityHeadbutt,nullptr,true);
            if(held && h.hp<before)throw std::runtime_error("contact overlapped ground beat");
            if(held)++result.suppressed;
            if(h.hp<before) {++result.contacts;result.incoming+=before-h.hp;}
#ifdef NOVA_CAVERN_GUARD_BREATHING
            // Repeated contacts at a beam's 200ms interval must not stack during one opening.
            nextContact=t+200;
#else
            nextContact=t+std::max(1050,boss.attackDuration());
#endif
        }
    }
    result.health=h.hp;result.guardian=b.hp;
    // The flat arena lives only in memory, and has no persistent regional record.
    w.m_regions[0][0]=nullptr;delete region;
    return result;
}

static bool partyOpening() {
    auto world=std::make_unique<World>(nullptr,false);
    auto &w=*world;w.m_livingGeography=true;
    auto *region=new Region;auto *zone=new Zone;
    w.m_regions[0][0]=region;region->m_zones[0][0]=zone;
    for(int y=100;y<=156;++y)for(int x=100;x<=156;++x)zone->m_fields[x+y*256].m_baseZ=31;
    auto &first=actor(w,12),&second=actor(w,14),&boss=actor(w,13);
    equipTraveler(first,100);equipTraveler(second,100);dressGuardian(w,boss,100);
    auto &a=first.m_entityData,&b=second.m_entityData,&guardian=boss.m_entityData;
    a.hp=first.maxHP();b.hp=second.maxHP();w.m_localPlayer=&first;
    stand(first,130.f,128.f);stand(second,128.f,132.f);
    const float solo=boss.maxHP();
    ServerUpdates out;std::set<Zone*> changed;
    HitPacket hit;hit.targetId=boss.m_id;hit.attackerId=first.m_id;hit.position=guardian.position;hit.damage=80;
    w.applyHit(hit,&out,&changed);
    hit.attackerId=second.m_id;hit.damage=10;w.applyHit(hit,&out,&changed);
    const float party=boss.maxHP();
    const bool paid=std::abs(party-1.5f*solo)<.1f && std::abs(party-guardian.hp-90)<.1f;
    bool firstAim=false,secondAim=false;
    for(int t=0;t<4000 && !secondAim;t+=Step) {
        int was=boss.m_fieldcraftTime;
        fieldcraft::encounter(w,boss,Step,out,changed);
        if(was==0 && boss.m_fieldcraftTime>0) {
            if(boss.m_cavernBeat==0)firstAim=gap(xy(boss.m_fieldcraftAim),xy(a.position))<.01f;
            if(boss.m_cavernBeat==1)secondAim=gap(xy(boss.m_fieldcraftAim),xy(b.position))<.01f;
        }
    }
    for(int t=0;t<2500 && boss.m_cavernBeat!=0;t+=Step)fieldcraft::encounter(w,boss,Step,out,changed);
    float before=guardian.hp;hit.damage=100;hit.attackerId=first.m_id;
    w.applyHit(hit,&out,&changed);
    const float counter=before-guardian.hp;
    std::printf("Two matched expedition members: HP %.1f -> %.1f, first 90 damage preserved %d, top and secondary aim %d/%d, exhausted incoming 100 resolved to %.1f.\n",
        solo,party,int(paid),int(firstAim),int(secondAim),counter);
    w.m_regions[0][0]=nullptr;delete region;
    return paid && firstAim && secondAim && std::abs(counter-128)<.1f;
}

#ifdef NOVA_CAVERN_WORKSHOP_REFUGE
static bool outpostCombat() {
    auto world=std::make_unique<World>(nullptr,false);auto &w=*world;
    w.m_livingGeography=true;
    auto *region=new Region;auto *zone=new Zone;
    w.m_regions[0][0]=region;region->m_zones[0][0]=zone;
    zone->m_cavernRelief=true;zone->m_depthTownX=128;zone->m_depthTownY=128;
    zone->m_depthGrade=125;zone->m_depthPlan.count=14;
    auto &hero=actor(w,12),&hunter=actor(w,13),&worker=actor(w,14),&pet=actor(w,15);
    auto &survivor=actor(w,16),&pursuer=actor(w,17);
#ifdef NOVA_VISITOR_WORKSHOP_REFUGE
    auto &second=actor(w,18);
    second.m_entityData.hostilityType=HostilityPlayer;
#endif
    auto &h=hero.m_entityData,&enemy=hunter.m_entityData,&crew=worker.m_entityData;
    w.m_localPlayer=&hero;
    h.hostilityType=HostilityPlayer;enemy.hostilityType=HostilityEnemy;
    crew.hostilityType=HostilityFriendlyNpc;pet.m_entityData.hostilityType=HostilityPet;
    pet.m_entityData.ownerId=hero.m_id;
    survivor.m_entityData.hostilityType=HostilityFriendlyNpc;pursuer.m_entityData.hostilityType=HostilityEnemy;
    survivor.m_entityData.questZone={128,128,0x4744000a};pursuer.m_entityData.questZone={128,128,0x4744000b};
    bool ok=true;
    for(int f=0;f<14;++f) {
        const int direction=f%2?-1:1;
        auto pos=[&](int x,int y,int rise=2) {return Point{Fixed(128+direction*x)+.5f,Fixed(128+y)+.5f,Fixed(125-36-36*f+rise)};};
        const int tag=town_depths::ActorMark|(1<<12)|(f<<8);
        enemy.questZone={128,128,tag|town_depths::Wanderer};crew.questZone={128,128,tag|town_depths::Quartermaster};
        h.position=pos(-30,21);crew.position=pos(-22,19);enemy.position=pos(-29,9);pet.m_entityData.position=pos(2,0);
        h.hp=crew.hp=enemy.hp=100;h.currentAbility=0;
        ServerUpdates out;std::set<Zone*> changed;
        HitPacket hit;hit.attackerId=hunter.m_id;hit.targetId=worker.m_id;hit.damage=25;
        w.applyHit(hit,&out,&changed);
        ok &= crew.hp==100 && worker.m_aggro.empty() && !w.areEnemies(&hunter,&worker) && !w.isHostile(&hero,&hunter);
        ok &= !w.areEnemies(&pet,&hunter) && town_depths::campTruce(w,&pursuer,&worker);
        // Players also cannot fire into the mine or order a pet attack from cover.
        hit.attackerId=hero.m_id;hit.targetId=hunter.m_id;w.applyHit(hit,&out,&changed);
        ok &= enemy.hp==100 && hunter.m_aggro.empty();
        h.position=pos(-49,36);ok &= !w.isHostile(&hunter,&hero);
        h.position=pos(27,24);survivor.m_entityData.position=h.position;pursuer.m_entityData.position=pos(29,24);
        ok &= w.isHostile(&hunter,&hero) && w.areEnemies(&pursuer,&survivor) && w.isHostile(&pursuer,&hero);
        enemy.questZone[2]=tag|town_depths::Sentinel;
#ifdef NOVA_TOWN_MINE_COUNTRY
        ok &= !w.isHostile(&hunter,&hero);h.position=pos(-30,21);ok &= !w.isHostile(&hero,&hunter);
        h.position=pos(-30,21,38);ok &= !w.areEnemies(&hunter,&hero);
#else
        ok &= w.isHostile(&hunter,&hero);h.position=pos(-30,21);ok &= !w.isHostile(&hero,&hunter);
        h.position=pos(-30,21,38);ok &= w.areEnemies(&hunter,&hero);
#endif
#ifdef NOVA_VISITOR_WORKSHOP_REFUGE
        // The R43 Brass Works customer was attacked by a field species and
        // two denizens that had followed her down from the earlier galleries.
        h.position=pos(-23,20);second.m_entityData.position=pos(-29,9);
        enemy.position=pos(-23,19);
        for(const int identity:{fieldcraft::Wild+30,0, (tag&~0xf00)|(((f+1)%14)<<8)|town_depths::Wanderer}) {
            enemy.questZone[2]=identity;
            second.m_entityData.hp=h.hp=100;
            hit.attackerId=hunter.m_id;hit.targetId=hero.m_id;
            w.applyHit(hit,&out,&changed);
            ok &= h.hp==100 && !w.isHostile(&hunter,&hero) && !w.isHostile(&hero,&hunter);
            const auto sent=out.hits.size();
            hit.targetId=second.m_id;w.applyHit(hit,&out,&changed);
            ok &= out.hits.size()==sent+1 && second.m_entityData.hp==100 && w.isHostile(&hunter,&second);
            if(out.hits.size()==sent+1) {
                const auto packet=out.hits.back();
                w.m_client=true;w.m_localPlayer=&second;
                w.applyHit(packet,&out,&changed);
                ok &= packet.targetId==second.m_id && second.m_entityData.hp==75 && h.hp==100;
                w.m_localPlayer=&hero;w.m_client=false;
            }
            ok &= !town_depths::campTruce(w,&hunter,&survivor);
        }
        h.position=pos(39,0);
        ok &= w.isHostile(&hunter,&hero);
#endif
    }
    std::printf("Workshop and stair shelter, 14 alternating floors: worker damage, reciprocal player and pet attacks, hostile rescue, guardian arena and vertical separation %s.\n",ok?"passed":"FAILED");
#ifdef NOVA_VISITOR_WORKSHOP_REFUGE
    std::printf("42 mixed-origin predator visits: counter customer, exposed second player, rescue party and outer court %s.\n",ok?"passed":"FAILED");
#endif
    w.m_regions[0][0]=nullptr;delete region;return ok;
}
#endif

#ifdef NOVA_CAVERN_LANDMARK_LIGHTS
static bool realGalleryLamps(World &w,Zone &z) {
    int lamps=0,themes=0;
    for(int f=0;f<z.m_depthPlan.count;++f) {
        const int theme=z.m_depthPlan.themes[f];
        if(theme==2)continue;
        const int sign=f%2?-1:1;
        const int bed=z.m_depthGrade-caverns::toe-f*caverns::pitch;
        // Both foundations are part of the unopened physical treasury wall.
        for(int y:{38,47}) {
            if(!w.getBlock(z.m_depthTownX+24*sign,z.m_depthTownY+y,bed+3,&z).isSolid()) {
                std::fprintf(stderr,"Vault shell floor %d at %d,%d,%d opened early\n",f,z.m_depthTownX+24*sign,z.m_depthTownY+y,bed+3);return false;
            }
        }
        for(int side=2;side<4;++side) {
            const auto lamp=town_depths::crossingLamp(z,f,side);
            const int x=int(lamp.position[0]),y=int(lamp.position[1]+Fixed(1)),h=int(std::floor(float(lamp.position[2])));
            const Block &b=w.getBlock(x,y,h,&z);
            if(b.blockType()!=BlockBuilding || lamp.radius<15.f || lamp.radius>23.f) {
                std::fprintf(stderr,"Unlit floor %d side %d at %d,%d,%d material %d\n",f,side,x,y,h,b.blockType());
                return false;
            }
            for(int i=0;i<3;++i)if(std::abs(int(b.color[i])-int(lamp.color[i]*252.f+.5f))>5) {
                std::fprintf(stderr,"Wrong glowing cell floor %d side %d at %d,%d,%d, channel %d actual %d expected %.1f\n",f,side,x,y,h,i,int(b.color[i]),lamp.color[i]*252.f);return false;
            }
            ++lamps;themes|=1<<theme;
        }
    }
    std::printf("Both real glowing terrain cells and both sealed masonry corners on %d floor-landmarks across five habitats.\n",lamps);
    return (themes&59)==59;
}
#endif
#ifdef NOVA_TOWN_GUARDIAN_CLEARANCE
#ifdef NOVA_TOWN_MINE_COUNTRY
#include "mine_stair_walk.inl"
#endif
static bool guardianCourt() {
    auto world=std::make_unique<World>(nullptr,false);auto &w=*world;
    w.m_name="court";w.m_livingGeography=true;w.m_generationSeed=6618;
    auto *region=new Region;auto *zone=new Zone;w.m_regions[0][0]=region;region->m_zones[0][0]=zone;
    zone->m_position={0,0};
    Region::Record settlement{};settlement.kind=Region::Record::SceneryCity;
    settlement.center={128,128};settlement.height=135;settlement.radius=704;settlement.level=1;
    town_depths::build(w,*zone,settlement);
#ifdef NOVA_TOWN_MINE_COUNTRY
    auto *outer=new Zone;outer->m_position={0,1};region->m_zones[0][1]=outer;
    town_depths::build(w,*outer,settlement);
#endif
#ifdef NOVA_CAVERN_LANDMARK_LIGHTS
    if(!realGalleryLamps(w,*zone))return false;
#endif
    auto &hero=actor(w,12),&boss=actor(w,13);equipTraveler(hero,1);w.m_localPlayer=&hero;
    const int races[]={RaceGolem,RaceMinotaur,RaceSeaCrab,RaceDevourer,RaceEmberGolem,RaceLich};
    ServerUpdates out;std::set<Zone*> changed;bool ok=zone->m_depthPlan.count>=3;
    for(int f:{0,zone->m_depthPlan.count-1})for(int biome=0;biome<6;++biome) {
        const int dir=f%2?-1:1;
        int ground=zone->m_depthGrade-caverns::toe-f*caverns::pitch;
        Spawn spawn;spawn.race=races[biome];spawn.hostilityType=HostilityEnemy;spawn.level=45;spawn.rarity=2;
        spawn.questZone={128,128,town_depths::ActorMark|((biome+1)<<12)|(f<<8)|town_depths::Sentinel};
        spawn.position={Fixed(128+40*dir)+.5f,Fixed(128)+.5f,Fixed(ground+1)};
#ifdef NOVA_TOWN_MINE_COUNTRY
        const int theme=zone->m_depthPlan.themes[f];
        const auto seed=caverns::hash(caverns::hash(128,128,zone->m_depthPlan.salt),f,theme);
        const auto &country=mine_country::country(seed,theme,true);
        const auto den=country.keeper();
        ground+=mine_country::column(country,den.x,den.y).ground;
        spawn.position={Fixed(128+dir*den.x)+.5f,Fixed(128+den.y)+.5f,Fixed(ground+1)};
#endif
        fillAppearance(spawn.race,spawn.appearance,nullptr);w.equip(&spawn,false);town_depths::dress(spawn);
        if(!town_depths::rollPosition(w,*zone,spawn))return false;
        auto &b=boss.m_entityData;b.appearance=spawn.appearance;b.questZone=spawn.questZone;b.race=spawn.race;
        b.hostilityType=HostilityEnemy;b.level=45;b.multipliers=spawn.multipliers;b.hp=boss.maxHP();
        const float half=b.appearance.size[2]*.5f;b.position=spawn.position+Point(0,0,half+.1f);
        const auto original=b.position;w.resolveCollisions(&boss);ok &= std::abs(float(b.position[2]-original[2]))<.02f;
        Point roofAim{Fixed(128+60*dir),Fixed(100),Fixed(ground+50)},land;
        if(!town_depths::sentinelLanding(w,b.questZone,b.appearance.size,roofAim,land))return false;
        ok &= std::abs(float(land[2])-half-(ground+1.1f))<.02f && !w.isBlocked(land,b.appearance.size,true);
        b.position=original;b.position[2]=Fixed(ground+25);w.resolveCollisions(&boss);
        ok &= std::abs(float(b.position[2]-original[2]))<.02f;
        auto &h=hero.m_entityData;const float width=h.appearance.size[0];
        h.position={b.position[0]-Fixed((b.appearance.size[0]+width)*.5f+.12f),b.position[1],Fixed(ground)+1.1f+Fixed(h.appearance.size[2]*.5f)};
        const float range=b.appearance.size[0]*.7f+width*1.5f;
        const float dz=std::abs(float(h.position[2]-b.position[2]));
        const bool reachable=std::abs(float(b.position[0]-h.position[0])-width*1.5f)<range &&
            dz<half+h.appearance.size[2]+width*1.5f && w.inRange(h.position,b.position,true,200.f);
        const float before=b.hp;
        if(reachable)w.attackCreature(&boss,&hero,hero.attackPower(),false,true,0,h.position,{0,0,0},&out,&changed,false,AbilityTwoHandedSwing,nullptr,false);
        const bool wounded=b.hp<before;ok &= reachable && wounded;
        std::printf("Court floor %d race %d: %.2f-block body, sole %.2f over ground, above-roof blink placed %.2f, grounded melee %s.\n",
            f+1,spawn.race,half*2,float(original[2])-half-ground,float(land[2])-half-ground,wounded?"hit":"MISSED");
    }
    w.m_regions[0][0]=nullptr;delete region;return ok;
}

#if __has_include("cube/GuildSurveyFinds.h")
static bool towerRailAndDeskLight(World &w,Zone &zone) {
    const int x=zone.m_depthTownX,y=zone.m_depthTownY,g=zone.m_depthGrade;
    auto block=[&](int dx,int dy,int z)->const Block& {return w.getBlock(x+dx,y+dy,z,&zone);};
    auto space=[&](int dx,int dy,int floor) {
        if(!block(dx,dy,floor).isSolid())return false;
        for(int h=1;h<=3;++h)if(block(dx,dy,floor+h).blockType()!=BlockAir)return false;
        return true;
    };
    int walls=0,lands=0,steps=0;
    bool ok=true;
    for(int bed:{g-27,g-18,g-9}) {
        const int side=bed==g-18?-1:1;
        for(int dy=-8;dy<=8;++dy)for(int dx=-13;dx<=-10;++dx) {
            if(dx!=-13 && std::abs(dy)!=8)continue;
            const auto &low=block(side*dx,dy,bed+1),&cap=block(side*dx,dy,bed+2);
            const int red=dy==0 || std::abs(dy)==7?182:153;
            if(low.blockType()==BlockBuilding && low.color[0]==137 && cap.blockType()==BlockBuilding && cap.color[0]==red)++walls;
        }
        for(int dx=-12;dx<=-9;++dx)for(int dy=-7;dy<=7;++dy)if(space(side*dx,dy,bed))++lands;
    }
    int z=g-36;
    for(int flight=0;flight<4;++flight) {
        const int dy=flight%2?-4:4;
        for(int n=0;n<=20;++n) {
            const int dx=flight%2?n-10:10-n;
            const int next=g-36+9*flight+std::clamp((n)/2,0,9);
            // The native treads start their first rise beyond the three-wide landing.
            int actual=z;
            if(space(dx,dy,z+1))actual=z+1;
            if(!space(dx,dy,actual) || actual>next+1 || actual<next-1)ok=false;
            z=actual;++steps;
        }
        if(z!=g-36+9*(flight+1))ok=false;
        int turn=flight%2?10:-10;
        for(int yy=-4;yy<=4;++yy)if(!space(turn,yy,z))ok=false;
    }
#if __has_include("cube/MineCorner.h")
    // Two original west rails, four retained end stones at the old east bridge,
    // and a new handrail seven blocks farther out on the east balcony.
    constexpr int stoneSupports=50;
    for(int dy=-8;dy<=8;++dy)
        ok &= block(18,dy,g-16).blockType()==BlockBuilding;
    for(int dx=12;dx<=17;++dx)for(int dy=-7;dy<=7;++dy)
        ok &= space(dx,dy,g-18);
    for(int dx=19;dx<=25;++dx)for(int dz=-15;dz<=-12;++dz)
        ok &= block(dx,0,g+dz).blockType()==BlockAir;
    // Actual street travel through all four arches and down the open stair.
    for(int dx=-12;dx<=12;++dx)ok &= space(dx,2,g);
    for(int dy=-12;dy<=12;++dy)ok &= space(-2,dy,g);
    for(int dx=0;dx<=6;++dx)ok &= block(dx,-8,g+2).blockType()==BlockBuilding;
    for(int dx=7;dx<=9;++dx)ok &= space(dx,-8,g);
    ok &= block(7,-11,g+1).blockType()==BlockBuilding && block(-6,-12,g+5).blockType()==BlockAir;
    ok &= block(5,-12,g+5).blockType()==13 && block(6,-8,g+4).blockType()==13;
    for(auto viewport:{std::pair<int,int>{1920,1080},{1280,720},{800,600},{640,360},{320,240}}) {
        const auto corner=wollay::mineCorner(viewport.first,viewport.second);
        ok &= corner.left>=0 && corner.right<=viewport.first && corner.left<corner.right;
        ok &= corner.top<corner.bottom && corner.bottom<=viewport.second;
        ok &= corner.captionTop+30.f*corner.scale+6.f<=corner.top && corner.compassY+corner.compassRadius<corner.top;
    }
    constexpr int eastWickX=18,eastWickHeight=-14;
#else
    constexpr int stoneSupports=69;
    constexpr int eastWickX=13,eastWickHeight=-15;
#endif
    ok &= walls==stoneSupports && lands==180 && steps==84 && z==g;
#ifdef NOVA_CAVERN_STAIR_LANTERNS
    for(auto [wx,wy,wz]:{std::tuple<int,int,int>{-13,5,g-6},{eastWickX,-5,g+eastWickHeight},{-13,-5,g-24}}) {
        ok &= block(wx,wy,wz).blockType()==13 && block(wx,wy,wz-1).isSolid();
        const int walkX=wx>0?wx-1:wx+1;
        auto &column=zone.m_fields[((y+wy)&255)*256+((x+walkX)&255)];
        town_depths::illuminate(zone,column,x+walkX,y+wy);
        ok &= block(walkX,wy,wz).blockType()==BlockAir && block(walkX,wy,wz).color[0]>=200;
    }
    for(auto [wx,wy]:{std::pair<int,int>{58,-35},{60,-11},{56,12},{58,35}}) {
        const int ground=g-caverns::toe+caverns::stairHeight(wy);
        ok &= block(wx,wy,ground+8).blockType()==13 && block(wx,wy,ground+9).isSolid();
        for(int h=1;h<=7;++h)ok &= block(wx,wy,ground+h).blockType()==BlockAir;
        auto &column=zone.m_fields[((y+wy)&255)*256+((x+wx)&255)];
        town_depths::illuminate(zone,column,x+wx,y+wy);
        ok &= block(wx,wy,ground+7).color[0]>=202;
    }
#endif
    // The party enters and leaves through this same east face at two other elevations.
    for(int bed:{g-36,g})for(int dy=-2;dy<=2;++dy) {
        ok &= space(12,dy,bed);
        for(int h=1;h<=3;++h)
            ok &= block(13,dy,bed+h).blockType()==BlockAir;
    }
    int dimmest=255;
    for(const auto &desk:zone.m_objects) {
        if(!guild::surveyFind(desk.unused38))continue;
        const int px=int(desk.position[0]),py=int(desk.position[1]),pz=int(desk.position[2]);
        for(int distance:{0,1,2}) {
            auto &col=zone.m_fields[((py-distance)&255)*256+(px&255)];
            auto &sample=col.m_blocks[pz-col.m_baseZ];
            if(sample.blockType()!=BlockAir || !sample.isInterior()){ok=false;continue;}
            auto edit=std::find_if(zone.m_blockChanges.begin(),zone.m_blockChanges.end(),[&](const auto &change){return change.position==plasma::Vector<3,int>(px,py-distance,pz);});
            ok &= edit!=zone.m_blockChanges.end() && edit->block.color[0]>=192-12*distance;
            sample.color[0]=0;
            town_depths::illuminate(zone,col,px,py-distance);
            int value=sample.color[0];dimmest=std::min(dimmest,value);
            ok &= value>=192-12*distance;
        }
    }
    std::printf("Switchback: %d/%d old rail supports, %d/180 landing cells, %d tread samples, four turns and both east exits. Faintest desk/reader worklight %d/255; %s.\n",walls,stoneSupports,lands,steps,dimmest,ok?"passed":"FAILED");
    return ok;
}
static bool inspectCartography(World &w,Zone &zone) {
    auto &reader=actor(w,15);auto &player=reader.m_entityData;
    player.hostilityType=HostilityPlayer;player.hp=100;reader.m_legacySeal[0]=15;
    reader.m_guildActive=1;
    const auto key=traveler::key("nova/guild/v1/",reader.m_legacySeal.data());
    town_depths::furnishSurveyFinds(zone);
    auto readProgress=[&]() {
        BytesIO data;bool found=false;guild::Book loaded;
        if(!w.m_database.readOptional(key,data,found) || !found || data.size()!=sizeof(loaded))return -1;
        std::memcpy(&loaded,data.data(),sizeof(loaded));
        return loaded.jobs[3].progress;
    };
    int count=0;
    bool ok=true;
    for(const auto &desk:zone.m_objects) {
        if(!guild::surveyFind(desk.unused38))continue;
        const int floor=guild::surveyFloor(desk.unused38),theme=guild::surveyTheme(desk.unused38);
        guild::Book offer;
        auto &job=offer.jobs[3];job.kind=guild::Survey;job.floor=floor;job.x=zone.m_depthTownX;job.y=zone.m_depthTownY;
        job.flags=(theme+1)<<3;job.needed=1;job.reward=8;
        if(!w.m_database.write(key,reinterpret_cast<const char*>(&offer),sizeof(offer)))return false;
        ServerUpdates reading;
        player.position=desk.position+Point{0,-2,-1};
        guild::tick(w,reader,1500,reading);
        ok &= town_depths::inSurvey(w,player.position,job.x,job.y,floor) && readProgress()==0;
        player.position=desk.position+Point{3,-5,-1};
        guild::inspectSurvey(w,zone,reader,desk,reading);
        ok &= readProgress()==0;
        player.position=desk.position+Point{0,-2,-1};
        guild::inspectSurvey(w,zone,reader,desk,reading);
        ok &= readProgress()==1 && !reading.scarPassages.empty();
        if(!reading.scarPassages.empty()){
            auto &receipt=reading.scarPassages.back();
            ok &= receipt.player==reader.m_id && receipt.move==theme+1 && receipt.reply==guild::Reply+guild::ReadSurvey
                && guild::line(receipt)==guild::surveyFinds[theme].reading;
        }
        guild::inspectSurvey(w,zone,reader,desk,reading);
        ok &= readProgress()==1 && reading.sounds.size()==2;
        ++count;
    }
    std::set<std::wstring> readings,questions;
    for(auto &find:guild::surveyFinds){readings.insert(find.reading);questions.insert(find.question);}
    ok &= count==zone.m_depthPlan.count && readings.size()==6 && questions.size()==6;
    std::printf("Cartography: %d physical desks, six questions and readings; entry, range, examination and repeat %s.\n",count,ok?"passed":"FAILED");
    return ok;
}
#endif
static bool minePassageReplay() {
    auto world=std::make_unique<World>(nullptr,false);
    auto &w=*world;
    w.m_name="mine-replay";
    w.m_generationSeed=6618;
    w.m_livingGeography=true;
    if(!w.m_database.open(":memory:"))return false;
    auto *region=new Region;
    auto *zone=new Zone;
    w.m_regions[0][0]=region;
    region->m_zones[0][0]=zone;
    zone->m_position={0,0};
    Region::Record settlement{};
    settlement.kind=Region::Record::SceneryCity;
    settlement.center={128,128};
    settlement.radius=180;
    settlement.height=129;
    settlement.level=1;
    town_depths::build(w,*zone,settlement);
    town_depths::restore(w,*zone);
    auto &guardian=actor(w,12);
    guardian.m_entityData.spawnSlot={0,0,0};
    ServerUpdates live;
    for(int f=0;f<zone->m_depthPlan.count;++f) {
        const int theme=zone->m_depthPlan.themes[f];
        guardian.m_entityData.questZone={128,128,town_depths::ActorMark|((theme+1)<<12)|(f<<8)|town_depths::Sentinel};
        town_depths::defeat(w,guardian,live);
    }
    const int mask=(1<<zone->m_depthPlan.count)-1;
    bool ok=zone->m_depthCleared==mask && (zone->m_depthSurveys&(1<<(zone->m_depthPlan.count-1)));
    // Server::addServerUpdates sends the complete journal to a newly connected
    // peer. An immediate observer received live.blocks during the same cuts.
    auto same=[](const Zone::CubeChange &a,const Zone::CubeChange &b) {
        return a.position==b.position && a.day==b.day && a.block.type==b.block.type && a.block.color==b.block.color;
    };
    const auto &journal=zone->m_blockChanges;
    ok &= !live.blocks.empty() && journal.size()==live.blocks.size() &&
          std::equal(live.blocks.begin(),live.blocks.end(),journal.begin(),same);
    const auto savedCount=journal.size();
    BytesIO save;
    Serializer(&save).saveZone(zone);
    auto *reloaded=new Zone;
    reloaded->m_position={0,0};
    region->m_zones[0][0]=reloaded;
    town_depths::build(w,*reloaded,settlement);
    save.m_offset=0;
    Serializer(&save).loadZone(&w,reloaded);
    town_depths::restore(w,*reloaded);
    ok &= reloaded->m_depthCleared==mask && reloaded->m_blockChanges.size()==savedCount &&
          std::equal(journal.begin(),journal.end(),reloaded->m_blockChanges.begin(),same);
    std::printf("Town: %d floors, %zu live block edits, %zu late-join edits, %zu cold-replay edits, %s.\n",
                zone->m_depthPlan.count,live.blocks.size(),savedCount,reloaded->m_blockChanges.size(),ok?"passed":"FAILED");
#if __has_include("cube/GuildSurveyFinds.h")
    ok &= inspectCartography(w,*reloaded);
    ok &= towerRailAndDeskLight(w,*reloaded);
#endif
    delete zone;
    w.m_regions[0][0]=nullptr;
    delete region;
    return ok;
}

#endif

#ifdef NOVA_CAVERN_GUARD_BREATHING
static bool deliveryAndDefense(int floor) {
    auto world=std::make_unique<World>(nullptr,false);
    World &w=*world;
    auto &hero=actor(w,12),&remote=actor(w,14),&guardian=actor(w,13),&pet=actor(w,16),&foe=actor(w,17);
    equipTraveler(hero,floor);equipTraveler(remote,floor);dressGuardian(w,guardian,floor);
    auto &h=hero.m_entityData,&r=remote.m_entityData,&g=guardian.m_entityData;
    r.classType=ClassMage;r.specialization=SpecializationWater;
    r.equipment.weaponRight.id=WeaponWand;r.equipment.weaponRight.material=ItemMaterialWood;
    r.skillLevels[SkillClassAbilityFirst]=80;r.skillLevels[SkillClassAbilitySecond]=80;
    for(auto *piece:{&r.equipment.chest,&r.equipment.feet,&r.equipment.hands,&r.equipment.shoulder})piece->material=25;
    for(auto *piece:{&r.equipment.chest,&r.equipment.feet,&r.equipment.hands,&r.equipment.shoulder,
        &r.equipment.weaponRight,&r.equipment.neck,&r.equipment.ringLeft,&r.equipment.ringRight})piece->rarity=4;
    h.hp=hero.maxHP();r.hp=remote.maxHP();
    pet.m_entityData.hostilityType=HostilityPet;
    foe.m_entityData.hostilityType=HostilityEnemy;
    pet.m_entityData.level=foe.m_entityData.level=h.level;
    pet.m_entityData.hp=pet.maxHP();foe.m_entityData.hp=foe.maxHP();
    stand(hero,130,130);stand(remote,131,130);stand(pet,132,131);stand(foe,131,131);
    ServerUpdates out;std::set<Zone*> changed;
    bool ok=true;
    auto hit=[&](Creature &target,Creature &from,float raw,int kind) {
        out.hits.clear();
        return w.attackCreature(&target,&from,raw,false,false,0.f,target.m_entityData.position,{0,0,0},
            &out,&changed,true,kind,nullptr,true);
    };
    auto packets=[&](int type) {
        return std::count_if(out.hits.begin(),out.hits.end(),[&](const HitPacket &v){return v.hitType==type;});
    };
    for(bool hosted:{false,true}) {
        w.m_localPlayer=hosted?&hero:nullptr;
        guardian.m_fieldcraftTime=-500;guardian.m_cavernBeat=0;
        remote.m_skillCooldowns[guard::ContactRecovery]=0;
        const float before=r.hp;
        hit(remote,guardian,guardian.attackPower()*2,AbilityHeadbutt);
        ok &= packets(HitTypeDamage)==1 && r.hp==before;
        hit(remote,guardian,guardian.attackPower()*2,AbilityHeadbutt);
        ok &= out.hits.empty();
        // The other party member has an independent contact gate.
        hero.m_skillCooldowns[guard::ContactRecovery]=0;
        float leaderHP=h.hp;
        hit(hero,guardian,guardian.attackPower()*2,AbilityHeadbutt);
        ok &= packets(HitTypeDamage)==1 && (hosted?h.hp<leaderHP:h.hp==leaderHP);
        hit(remote,hero,hero.attackPower()*1.4f,AbilityTwoHandedSwing);
        ok &= packets(HitTypeDamage)==1 && r.hp==before;
        // Pets and wild opponents have their HP on the authority.
        float monsterHP=foe.m_entityData.hp;
        hit(foe,pet,std::min(monsterHP*.2f,20.f)+foe.resistance(),AbilityHeadbutt);
        ok &= packets(HitTypeDamage)==1 && foe.m_entityData.hp<monsterHP;
        remote.m_entityData.blockPower=1.f;remote.m_entityData.currentAbility=AbilityBlock;
        hit(remote,guardian,guardian.attackPower(),guard::GroundPulse);
        ok &= packets(HitTypeBlock)==1 && packets(HitTypeDamage)==0 && r.hp==before;
        r.currentAbility=AbilityNone;
        std::printf("Scar %d %s: remote player, player duel, companion and block packet counts %s.\n",
            floor,hosted?"local host":"dedicated",ok?"passed":"FAILED");
    }
    // Now the target owns its health. Use the native shield, native replenishment,
    // timed ground strength, native defences, and a one-use ranked bottle.
    w.m_localPlayer=&remote;r.hp=remote.maxHP();r.mp=.5f;
    const auto pace=guard::cadence(floor,true,false);
    const int opening=guard::recoveryOpening(pace);
    const float raw=guard::signature(guardian.attackPower(),0,pace,0,true);
    w.applyBuffSkill(&remote,AbilityManaShield,&out);
    float shield=0;for(const auto &buff:remote.m_buffs)if(buff.type==BuffManashield)shield+=buff.strength;
    float initial=r.hp,mana=r.mp;
    hit(remote,guardian,raw,guard::GroundPulse);
    const float protectedDamage=initial-r.hp;
    ok &= shield>0 && packets(HitTypeMana)==1 && protectedDamage<initial*.35f && r.mp==mana;
    remote.m_buffs.clear();
    float second=r.hp;hit(remote,guardian,raw,guard::GroundPulse);
    const float bare=second-r.hp;
    ok &= bare>protectedDamage && bare>initial*.05f && bare<initial*.48f;
    // Aim the ground spell at the caster's own feet. Its ordinary channel commits
    // up to eight pulses, including its actual MP debit, lockout and HP receipt.
    const float streamHP=r.hp,startingMana=r.mp;
    r.currentAbility=AbilityHealingStream;r.timeSinceAbility=0;r.attackRotation={0.f,0.f,0.f};
    int channel=remote.anticipationTime()+remote.strikeTime();
    for(int t=0;t<channel;t+=Step) {
        r.timeSinceAbility=t;
        w.updateCombatArt(&remote,Step,&out,&changed);
    }
    const float streamHeal=r.hp-streamHP,spent=startingMana-r.mp;
    ok &= spent>0 && spent<=startingMana+.001f && streamHeal>0;
    const float afterStream=r.hp;
    hit(remote,guardian,raw,guard::GroundPulse);
    ok &= r.hp<afterStream;
    std::printf("Scar %d actual ground-directed healing stream: %dms, mana %.3f to %.3f, HP +%.1f.\n",
        floor,channel,startingMana,r.mp,streamHeal);
    Item potion;potion.category=ItemCategoryConsumable;potion.id=ConsumableLifePotion;potion.level=r.level;
    // A full one-bottle drink runs on 200ms pulses from the original cooldown.
    int elapsed=0;float recovered=0;
    for(;elapsed+200<=std::min(opening,potion.cooldown());elapsed+=200) {
        const float old=r.hp;
        HitPacket heal;heal.attackerId=remote.m_id;heal.targetId=remote.m_id;
        heal.damage=-potion.effectValue()*200.f/potion.cooldown();w.applyHit(heal,&out,&changed);
        recovered+=r.hp-old;
    }
    ok &= elapsed>=1800 && recovered>bare*.4f;
    std::printf("Scar %d rank %d water mage: HP %.1f, mana %.2f, shield %.1f at %dms recast, protected hit %.1f, unshielded %.1f, %dms quiet opening, %d/%dms drinking recovered %.1f, %s.\n",
        floor,r.level,initial,mana,shield,remote.m_skillCooldowns[AbilityManaShield],protectedDamage,bare,opening,elapsed,potion.cooldown(),recovered,ok?"passed":"FAILED");
    return ok;
}
#endif

#if __has_include("cube/ImpactFracture.h")
static bool meteorGallery(int altitude) {
    auto world=std::make_unique<World>(nullptr,false);auto &w=*world;
    w.m_name="meteor-fracture";w.m_generationSeed=6618;w.m_livingGeography=true;w.m_hasMarketWard=true;
    int zx=0,zy=1;
    for(;zx<64;++zx){
        unsigned key=wollay::landHash(unsigned(w.m_generationSeed)^0x515ad3u,zx,zy);
        if(key%11<=2 && sky::Site(1+(key/11)%6)==sky::Site::FallVault)break;
    }
    if(zx==64 || !w.m_database.open(":memory:"))return false;
    auto *region=new Region;auto *zone=new Zone;
    w.m_regions[0][0]=region;region->m_zones[zx][zy]=zone;zone->m_position={zx,zy};
    for(int index=0;index<256*256;++index){
        auto &col=zone->m_fields[index];
        col.resize(1,0);col.m_baseZ=altitude;
        col.m_blocks[0]=Block({86,115,74},BlockGrass);
    }
    sky::seedSite(w,*zone,false,4);
    const auto &f=zone->m_skyFeature;if(!f.fracture || zone->m_spawns.size()!=1)return false;
    const int sx=sky::fracture::sign(f.x),sy=sky::fracture::sign(f.y);
    auto traversable=[&](int u,int v) {
        const auto t=sky::fracture::section(u,v);if(!t.open())return false;
        int x=f.x+sx*u,y=f.y+sy*v,ground=f.z+t.floor;
        const auto under=w.getBlock(x,y,ground,zone);
        if(!under.isSolid() || wollay::isCaveLava(under))return false;
        for(int h=1;h<=3;++h)if(w.getBlock(x,y,ground+h,zone).blockType()!=BlockAir)return false;
        return true;
    };
    int area[2]{};
    for(int pass=0;pass<2;++pass) {
        std::queue<std::pair<int,int>> todo;std::set<std::pair<int,int>> reached;
        todo.push({2,0});reached.insert({2,0});
        while(!todo.empty()){
            auto here=todo.front();todo.pop();int u=here.first,v=here.second;
            for(const auto d:{std::pair<int,int>{0,1},{0,-1},{-1,0},{1,0}}) {
                int a=u+d.first,b=v+d.second;
                if(b==13 && (pass==0?a>=23:a<23))continue;
                if(!traversable(a,b) || std::abs(sky::fracture::section(a,b).floor-sky::fracture::section(u,v).floor)>1)continue;
                if(reached.insert({a,b}).second)todo.push({a,b});
            }
        }
        area[pass]=int(reached.size());if(!reached.count({sky::fracture::OreU,sky::fracture::OreV}))return false;
    }
    auto *seam=zone->m_spawns.front();bool ok=seam->questZone[2]==sky::SkyMineral;
    const auto at=seam->position;int x=int(at[0]),y=int(at[1]),h=int(at[2]);
    ok &= h==altitude-22 && sky::fracture::occupies(f,x,y,h) && !sky::fracture::occupies(f,f.x,f.y-4,f.z+2);
    ServerUpdates out;sky::Sky rain;rain.weather=sky::Weather::Meteor;rain.minute=1201;
    sky::Sky dawn;dawn.minute=240;dawn.day=1;
    auto open=[&](){return !w.getBlock(f.x,f.y-3,f.z+2,zone).isSolid();};
    sky::moveWeather(w,*zone,rain,&out,false);ok&=open();
    sky::moveWeather(w,*zone,dawn,&out,true);ok&=open() && sky::mineralPresent(w,sky::SkyMineral,x,y,dawn);
    ServerUpdates late;sky::snapshotSkyGate(w,*zone,late);
    ok&=std::any_of(late.blocks.begin(),late.blocks.end(),[&](const auto &b){
        return b.position==plasma::Vector<3,int>(f.x,f.y-3,f.z+2) && !b.block.isSolid();
    });
    auto &miner=actor(w,13);miner.m_entityData.hostilityType=HostilityPlayer;
    auto &ore=actor(w,14);ore.m_entityData.position=seam->position;ore.m_entityData.questZone=seam->questZone;
    std::set<Zone*> changed;sky::mineGlass(w,ore,&miner,&changed);
    ok&=!zone->m_items.empty() && sky::relicIndex(zone->m_items.back().item)==sky::Glass;
    sky::moveWeather(w,*zone,dawn,&out,false);ok&=!open() && !sky::mineralPresent(w,sky::SkyMineral,x,y,dawn);
    int closedSide=0;
    for(int u=5;u<=9;++u)for(int v:{-3,3})if(w.getBlock(f.x+u*sx,f.y+v*sy,f.z+1,zone).isSolid())++closedSide;
    ok&=closedSide==10;
#if __has_include("cube/ImpactGallery.h")
    using Room=sky::fracture::Room;
    int sites=0,facets=0,brightSpills=0;
    auto part=[&](int u,int v,int height) {
        return sky::fracture::roomAt(f,f.x+u*sx,f.y+v*sy,f.z+height);
    };
    for(const auto &sample:std::initializer_list<std::tuple<int,int,Room>>{
        {0,0,Room::Barrow},{12,0,Room::Stair},{28,6,Room::UpperGallery},
        {18,14,Room::MinersLedge},{30,14,Room::EastRift},{28,24,Room::VesperBasin}}) {
        int u=std::get<0>(sample),v=std::get<1>(sample);
        auto room=part(u,v,sky::fracture::section(u,v).floor+1);
        if(room==std::get<2>(sample) && *sky::fracture::roomName(room))++sites;
    }
    ok &= part(0,0,6)==Room::Outside && part(28,6,sky::fracture::section(28,6).roof+1)==Room::Outside;
    for(const auto &facet:sky::fracture::lamps) {
        int h=sky::fracture::lampHeight(facet);
        const int lx=f.x+sx*facet.u,ly=f.y+sy*facet.v;
        auto &field=zone->m_fields[(ly&255)*256+(lx&255)];
        sky::lightFracture(*zone,field,lx,ly);
        const auto &glow=w.getBlock(lx,ly,f.z+h,zone);
        if(glow.isInterior() && !glow.isSolid() && glow.color[0]>=220)++brightSpills;
        if(facet.faceU==facet.u && facet.faceV==facet.v) {
            ok &= wollay::isCaveLava(w.getBlock(lx,ly,f.z+h-1,zone));continue;
        }
        const auto &tip=w.getBlock(f.x+sx*facet.faceU,f.y+sy*facet.faceV,f.z+h,zone);
        if(tip.isSolid() && tip.blockType()==13 && tip.color==plasma::Vector<3,unsigned char>(facet.red,facet.green,facet.blue))++facets;
    }
    const int unlit=sky::fracture::brightness(21,0,sky::fracture::section(21,0).floor+2);
    plasma::Vector<4,float> front,back,fog;
    ok &= sky::fracture::exposure(3,front,back,fog)<1.f && front[2]>front[0];
    ok &= sky::fracture::exposure(25,front,back,fog)<1.f && front[0]>front[1];
    ok &= sites==6 && facets==4 && brightSpills==5 && unlit<115;
    std::printf("Meteor at %d: %d named rooms, %d colored solid facets, %d native work lights, inter-pool brightness %d/255, %s.\n",altitude,sites,facets,brightSpills,unlit,ok?"passed":"FAILED");
#endif
    w.m_regions[0][0]=nullptr;delete region;
    std::printf("Meteor at surface %d: independent walks %d/%d dry cells to ore at Z%d; side collar %d/10, late gate and dawn exit %s.\n",altitude,area[0],area[1],h,closedSide,ok?"passed":"FAILED");
    return ok;
}
#endif

#if __has_include("cube/BellCasting.h")
static bool bronzeFoundry() {
    namespace bell=cube::bellcasting;
    using namespace cube::wollay;
    auto world=std::make_unique<World>(nullptr,false);auto &w=*world;
    auto *region=new Region;auto *zone=new Zone;
    w.m_regions[0][0]=region;region->m_zones[0][0]=zone;zone->m_position={0,0};
    zone->m_scarBasin=bell::Sector;zone->m_scarGate=1;zone->m_archiveApparatus.first=0;
    for(int n=0;n<3;++n) {
        Zone::Object station;
        station.position={Fixed(128+bell::x(n))+.5f,Fixed(128+bell::y(n))+.5f,Fixed(31)};
        station.unused38=ScarMark|(int(ScarStation::TenorMould)+n);
        zone->m_objects.push_back(station);
    }
    auto &hero=actor(w,21),&helper=actor(w,22),&boss=actor(w,23),&stray=actor(w,24);
    equipTraveler(hero,22);equipTraveler(helper,22);w.m_localPlayer=&hero;
    boss.m_entityData.race=RaceEmberGolem;boss.m_entityData.level=39;
    boss.m_entityData.questZone[0]=bell::Sector;boss.m_entityData.questZone[2]=ScarGuardian;
    boss.m_entityData.hostilityType=HostilityEnemy;
    stray.m_entityData.hostilityType=HostilityEnemy;
    stray.m_entityData.questZone[0]=bell::Sector;stray.m_entityData.questZone[2]=ScarDenizen;
    for(auto *c:{&hero,&helper,&boss,&stray})c->m_entityData.hp=c->maxHP();
    auto *spawn=new Spawn;spawn->questZone=boss.m_entityData.questZone;spawn->creatureId=boss.m_id;zone->m_spawns.push_back(spawn);
    auto &low=zone->m_objects[0],&high=zone->m_objects[1],&wheel=zone->m_objects[2];
    hero.m_entityData.position=low.position;helper.m_entityData.position=wheel.position;
    boss.m_entityData.position=low.position+Point(4,8,0);stray.m_entityData.position=high.position;
    ServerUpdates out;std::set<Zone*> changed;
    auto work=[&](Creature &operatorActor,int station) {
        Interaction use;use.position={0,0,station};
        return workCasting(w,*zone,operatorActor,use,out,static_cast<ScarStation>(int(ScarStation::TenorMould)+station));
    };
    auto &state=zone->m_archiveApparatus;
    const float original=boss.m_entityData.hp,denizen=stray.m_entityData.hp,smith=hero.m_entityData.hp;
    auto failed=[&](const char *where) {
        std::fprintf(stderr,"Bell casting at %s: phase %d, mould %d, age %d, boss %.2f, smith %.2f, helper %.2f, denizen %.2f.\n",
                     where,state.phase,state.station,state.age,boss.m_entityData.hp,hero.m_entityData.hp,helper.m_entityData.hp,stray.m_entityData.hp);
        return false;
    };
    if(!work(helper,bell::Low) || state.phase!=bell::Cold)return failed("distant rim");
#ifdef NOVA_BELL_COURT_FOOTING
    auto &founder=boss.m_entityData;
    const Point originalPosition=founder.position;
    founder.appearance.size[2]=14.868f;
    auto stand=[&](float height) {
        founder.position[2]=wheel.position[2]+Fixed(height+founder.appearance.size[2]*.5f);
    };
    stand(13.f);
    if(!work(hero,bell::Low) || state.phase!=bell::Cold)return failed("upper gallery");
    stand(-13.f);
    if(!work(hero,bell::Low) || state.phase!=bell::Cold)return failed("lower gallery");
    founder.position[0]=wheel.position[0]+Fixed(59);
    stand(6.f);
    if(!work(hero,bell::Low) || state.phase!=bell::Cold)return failed("outside the court");
    founder.position[0]=originalPosition[0];
    // R35 native observation: golem sole 253, wheel 247, centre 260.434.
    stand(6.f);
    std::puts("Bell court: 14.868-block founder on its six-block mould, upper/lower galleries and far paving checked.");
#endif
    if(!work(hero,bell::Low) || state.phase!=bell::Wax)return failed("wax ringing");
    if(!work(helper,bell::Trough) || state.phase!=bell::Cooling || boss.m_entityData.hp!=original)return failed("early water");
    hero.m_entityData.position=high.position;
    if(!work(hero,bell::High) || state.phase!=bell::Cooling)return failed("cooling retry");
    bellCourtStep(w,boss,bell::SettleMs,out,changed);
    if(!work(hero,bell::High) || state.phase!=bell::Wax)return failed("other rim");
    if(!bellCourtStep(w,boss,2400,out,changed) || state.phase!=bell::Gold)return failed("gold pour");
    if(hero.m_entityData.hp>=smith || helper.m_entityData.hp!=helper.maxHP())return failed("flame line");
    if(!work(helper,bell::Trough) || state.phase!=bell::Pealing || boss.m_entityData.hp>=original ||
       stray.m_entityData.hp>=denizen || boss.m_entityData.stunTime!=bell::RingMs)return failed("first quench");
    const float after=boss.m_entityData.hp;
    if(!work(helper,bell::Trough) || boss.m_entityData.hp!=after)return failed("second quench");
    if(!bellCourtStep(w,boss,200,out,changed) || bellCourtStep(w,boss,bell::RingMs,out,changed) ||
       state.phase!=bell::Cooling)return failed("normal attack recovery");
    bellCourtStep(w,boss,bell::SettleMs,out,changed);
    hero.m_entityData.position=low.position;work(hero,bell::Low);
    hero.m_entityData.position=wheel.position;
    bellCourtStep(w,boss,bell::WaxMs,out,changed);bellCourtStep(w,boss,bell::GoldMs,out,changed);
    if(state.phase!=bell::Cooling || boss.m_entityData.hp!=after)return failed("expired gold");
    bellCourtStep(w,boss,bell::ReheatMs,out,changed);
    std::printf("Bell Moulds: distant strike declined, early quench cooled, alternate wax lit; caster %.1f -> %.1f, nearby denizen %.1f -> %.1f, smith %.1f -> %.1f; two operators, one peal, expired pour and reset.\n",
                original,after,denizen,stray.m_entityData.hp,smith,hero.m_entityData.hp);
    return state.phase==bell::Cold;
}
#endif
#if __has_include("cube/DeepTownWorks.h")
static bool lowerTownCourts() {
    auto world=std::make_unique<World>(nullptr,false);
    auto &w=*world;w.m_livingGeography=true;
    auto *region=new Region;auto *zone=new Zone;
    w.m_regions[0][0]=region;region->m_zones[0][0]=zone;
    for(int j=0;j<65536;++j)zone->m_fields[j].m_baseZ=31;
    auto &boss=actor(w,311),&aim=actor(w,312),&hit=actor(w,313),&safe=actor(w,314);
    for(auto *visitor:{&aim,&hit,&safe})equipTraveler(*visitor,1);
    w.m_localPlayer=&hit;
    std::set<std::set<std::pair<int,int>>> warnings;
    std::set<int> specimens;
    for(int i=0;i<12;++i) {
        const auto &court=deep_work::courts[i];
        const auto fail=[&](int line){std::fprintf(stderr,"%s failed its court check at line %d.\n",court.keeper,line);return false;};
        const int theme=i%6,index=i<6?8:13;
        if(deep_work::which(index,theme)!=i || deep_work::which(3,theme)>=0)return fail(__LINE__);
        const int tag=town_depths::ActorMark|((theme+1)<<12)|(index<<8)|town_depths::Sentinel;
        Spawn s;s.level=5+index*3;s.race=court.race;s.hostilityType=HostilityEnemy;s.rarity=2;
        s.questZone={128,128,tag};s.setName(court.keeper);
        fillAppearance(s.race,s.appearance,nullptr);w.equip(&s,false);town_depths::dress(s);
#if __has_include("cube/LowerCourtTools.h")
        const auto &fitting=keeper_tools::tools[i];
        using keeper_tools::Mount;
        const bool paired=fitting.mount==Mount::Hands;
        const bool hand=paired || fitting.mount==Mount::LeftHand || fitting.mount==Mount::RightHand;
        const int joint=hand?s.appearance.handsModel:fitting.mount==Mount::Head?s.appearance.headModel:s.appearance.chestModel;
        if(joint<0 || fitting.width<=0.f || fitting.height<=0.f || fitting.depth<=0.f)return fail(__LINE__);
        std::printf("%s: authored native tool mounts to %s (original sprite %d, %.2fx%.2fx%.2f of bone).\n",
                    court.keeper,paired?"both hands":fitting.mount==Mount::LeftHand?"left hand":
                    fitting.mount==Mount::RightHand?"right hand":fitting.mount==Mount::Head?"head":"chest",
                    joint,fitting.width,fitting.depth,fitting.height);
#endif
        if(std::find(s.specialSkills.begin(),s.specialSkills.end(),court.skill)==s.specialSkills.end())return fail(__LINE__);
        const int part=guild::trophyForRace(s.race);if(part<guild::FirstTrophy)return fail(__LINE__);
        specimens.insert(part);
        auto &b=boss.m_entityData;b.race=s.race;b.questZone=s.questZone;b.level=s.level;b.rarity=s.rarity;
        b.hostilityType=HostilityEnemy;b.appearance=s.appearance;b.multipliers=s.multipliers;b.hp=boss.maxHP();
        boss.m_aggro.clear();boss.m_aggro[aim.m_id]=4;boss.m_fieldcraftTime=0;boss.m_cavernBeat=0;boss.m_cavernSequence=0;
        stand(boss,128.5f,128.5f);stand(aim,136.5f,128.5f);
        for(auto *visitor:{&aim,&hit,&safe}) {
            visitor->m_entityData.hp=visitor->maxHP();visitor->m_entityData.rollTime=0;
            visitor->m_entityData.binaryToggles.dodge=false;
        }
        ServerUpdates start;std::set<Zone*> changed;
        fieldcraft::encounter(w,boss,Step,start,changed);
        if(start.sounds.empty() || start.sounds.back().sound!=court.call || start.particles.empty())return fail(__LINE__);
        std::set<std::pair<int,int>> marked;
        for(const auto &packet:start.particles) {
            if(std::abs(packet.color[0]-court.light[0]/255.f)>.004f)return fail(__LINE__);
            int x=int(packet.position[0])-128,y=int(packet.position[1])-128;
            if(!deep_work::stroke(i,0,float(x),float(y),8.f))return fail(__LINE__);
            marked.insert({x,y});
        }
        warnings.insert(marked);
        auto target=std::find_if(marked.begin(),marked.end(),[](const auto &cell) {
            return cell.first*cell.first+cell.second*cell.second>9;
        });
        if(target==marked.end())return fail(__LINE__);
        stand(hit,128.5f+target->first,128.5f+target->second);
        std::pair<int,int> escape{0,0};int distance=999;
        for(int y=-11;y<=11;++y)for(int x=-11;x<=11;++x) {
            const int dx=target->first-x,dy=target->second-y;
            if(!deep_work::stroke(i,0,float(x),float(y),8.f) && dx*dx+dy*dy<distance) {
                distance=dx*dx+dy*dy;escape={x,y};
            }
        }
        if(distance>25)return fail(__LINE__);
        stand(safe,128.5f+escape.first,128.5f+escape.second);
        const float h=hit.m_entityData.hp,safeHealth=safe.m_entityData.hp;
        bool last=false,heard=false,unsafe=false;
        for(int time=Step;time<2800 && hit.m_entityData.hp==h;time+=Step) {
            ServerUpdates next;fieldcraft::encounter(w,boss,Step,next,changed);
            for(const auto &impact:next.hits)if(impact.targetId==safe.m_id)unsafe=true;
            for(const auto &packet:next.particles)
                if(packet.color[0]>.96f && packet.color[1]>.78f && packet.color[2]<.50f)last=true;
            for(const auto &sound:next.sounds)if(sound.sound==court.blow)heard=true;
        }
        if(!last || !heard || unsafe || hit.m_entityData.hp>=h || safe.m_entityData.hp!=safeHealth) {
            std::fprintf(stderr,"Final cue %d, impact %d, unsafe packet %d, receiver %.1f to %.1f, other %.1f to %.1f.\n",last,heard,unsafe,h,hit.m_entityData.hp,safeHealth,safe.m_entityData.hp);return fail(__LINE__);
        }
#ifdef NOVA_LOWER_COURT_COMMITMENT
        if(i==7) {
            // Reproduce the lathe's distinct native rock-fist contacts and the
            // emitted signature. Exercise a local shield and a second remote fighter.
            auto contact=[&](Creature &who,int ability) {
                ServerUpdates out;
                w.attackCreature(&who,&boss,boss.attackPower()*8.f,false,false,0.f,
                    who.m_entityData.position,{1.f,0.f,0.f},&out,&changed,false,ability,nullptr,true);
                return out.hits;
            };
            auto packets=[](const auto &hits,int type) {
                return std::count_if(hits.begin(),hits.end(),[&](const HitPacket &packet){return packet.hitType==type;});
            };
            const auto pace=guard::cadence(index+1,false,false);
            for(int level:{42,180}) {
                auto &mage=actor(w,350+level);equipTraveler(mage,1);w.m_localPlayer=&mage;
                auto &h=mage.m_entityData;auto &kit=h.equipment;
                for(Item *piece:{&kit.weaponRight,&kit.neck,&kit.chest,&kit.feet,&kit.hands,&kit.shoulder,
                                &kit.ringLeft,&kit.ringRight})piece->level=level;
                h.level=level;h.classType=ClassMage;h.mp=.9f;h.hp=mage.maxHP();
                h.currentAbility=AbilityNone;h.blockPower=0;b.currentAbility=AbilityRockFist;b.hitCombo=0;
                boss.m_cavernBeat=0;
                for(int timer:{350,-pace.recovery,-pace.recovery+guard::LowerCourtOpening-1}) {
                    boss.m_fieldcraftTime=timer;mage.m_skillCooldowns[guard::ContactRecovery]=0;
                    if(!contact(mage,AbilityRockFist).empty())return fail(__LINE__);
                }
                boss.m_fieldcraftTime=-pace.recovery+guard::LowerCourtOpening+1;
                const float before=h.hp;
                if(packets(contact(mage,AbilityRockFist),HitTypeDamage)!=1 || h.hp<=0 || h.hp>=before)return fail(__LINE__);
                const float one=before-h.hp;
                for(int n=0;n<4;++n)if(!contact(mage,AbilityRockFist).empty())return fail(__LINE__);
                safe.m_skillCooldowns[guard::ContactRecovery]=0;
                safe.m_entityData.currentAbility=AbilityBlock;safe.m_entityData.blockPower=1.f;
                if(packets(contact(safe,AbilityRockFist),HitTypeBlock)!=1)return fail(__LINE__);
                safe.m_entityData.currentAbility=AbilityNone;
                mage.m_skillCooldowns[AbilityManaShield]=0;
                ServerUpdates buff;w.applyBuffSkill(&mage,AbilityManaShield,&buff);
                if(mage.m_buffs.empty())return fail(__LINE__);
                const float pre=h.hp;
                if(packets(contact(mage,guard::GroundPulse),HitTypeMana)!=1 || h.hp>pre)return fail(__LINE__);
                std::printf("Bronze Turner, rank %d: one native rock fist %.1f of %.1f HP; four repeat contacts held, other traveler blocked, mage shield answered the ground blow; %d ms reopening.\n",
                    level,one,before,guard::LowerCourtOpening);
            }
            w.m_localPlayer=&hit;
        }
#endif
        std::printf("%s / %s: race %d, native item %d, %zu marked cells, hit %.1f, adjacent safe cell %d,%d.\n",
                    court.gallery,court.keeper,s.race,part,marked.size(),h-hit.m_entityData.hp,escape.first,escape.second);
    }
    w.m_regions[0][0]=nullptr;delete region;
    return warnings.size()==12 && specimens.size()==12;
}
#endif

#ifdef NOVA_CHARGE_BODY_CONTACT
static bool chargeAcrossTheMine() {
    auto world=std::make_unique<World>(nullptr,false);
    auto &w=*world;
    auto &hero=actor(w,3520);equipTraveler(hero,1);w.m_localPlayer=&hero;
    const Point floor{Fixed(8340596)+.75f,Fixed(8387723)+.25f,Fixed(126)};
    auto place=[&](Creature &c,float x,float height) {
        c.m_entityData.position=floor+Point(Fixed(x),Fixed(0),Fixed(height+c.m_entityData.appearance.size[2]*.5f));
    };
    hero.m_entityData.hp=hero.maxHP();place(hero,0,0);
    if(w.chargeMeetsHostile(hero))return false; // self
    auto &opponent=actor(w,3521);auto &body=opponent.m_entityData;
    body.race=RaceHumanMale;fillAppearance(body.race,body.appearance,nullptr);
    body.hp=opponent.maxHP();body.hostilityType=HostilityEnemy;
    struct Trial {float x,grade;bool hit;};
    const Trial cases[]={{0,36,false},{0,-36,false},{0,72,false},{1.25f,1,true},
        {1.25f,-1,true},{1.25f,0,true},{0,8,false},{7,0,false},{131072.f,0,false}};
    for(const auto &trial:cases) {
        place(opponent,trial.x,trial.grade);
        if(w.chargeMeetsHostile(hero)!=trial.hit)return false;
    }
    place(opponent,1,0);body.hostilityType=HostilityFriendlyNpc;
    if(w.chargeMeetsHostile(hero))return false;
    body.hostilityType=HostilityEnemy;body.hp=0;
    if(w.chargeMeetsHostile(hero))return false;
    body.hp=opponent.maxHP();body.race=RaceGolem;
    fillAppearance(body.race,body.appearance,nullptr);body.appearance.size[2]=14.868f;
    place(opponent,1,0);
    if(!w.chargeMeetsHostile(hero) || !w.chargeMeetsHostile(opponent))return false;
    place(opponent,1,8);
    if(w.chargeMeetsHostile(hero) || w.chargeMeetsHostile(opponent))return false;
    std::puts("Charge at the actual mine coordinates: self, dead and friendly bodies passed, stacked +36/-36/+72, airborne +8 and a distant 131072-block foe passed, ordinary bodies and +/-1 stair contacts connected. The 14.868-block golem connected at equal feet from both sides, cleared the warrior when airborne.");
    return true;
}
#endif

#ifdef NOVA_FIELD_PULSE_DEFENCES
static bool fieldPulseDefences() {
    auto world=std::make_unique<World>(nullptr,false);auto &w=*world;w.m_livingGeography=true;
    auto *region=new Region;auto *zone=new Zone;
    w.m_regions[0][0]=region;region->m_zones[0][0]=zone;
    for(int i=0;i<65536;++i)zone->m_fields[i].m_baseZ=31;
    auto &animal=actor(w,5111),&hero=actor(w,5112),&remote=actor(w,5113);
    equipTraveler(hero,-38);equipTraveler(remote,-38);w.m_localPlayer=&hero;
    auto &h=hero.m_entityData;auto &r=remote.m_entityData;
    h.hp=hero.maxHP();r.hp=remote.maxHP();r.currentAbility=AbilityBlock;r.blockPower=1.f;
    std::set<Zone*> changed;
    auto pulse=[&](int species,bool canEscape) {
        Spawn s;s.level=42;s.hostilityType=HostilityEnemy;
        s.questZone={128,128,town_depths::ActorMark|(2<<12)|(13<<8)|town_depths::Wanderer};
        fieldcraft::identify(s,species);fillAppearance(s.race,s.appearance,nullptr);
        w.equip(&s,false);town_depths::dress(s);
        auto &b=animal.m_entityData;b.race=s.race;b.questZone=s.questZone;b.level=s.level;
        b.hostilityType=HostilityEnemy;b.appearance=s.appearance;b.multipliers=s.multipliers;
        b.hp=animal.maxHP();b.hitCombo=0;b.currentAbility=AbilityNone;
        stand(animal,128.5f,128.5f);stand(hero,135.5f,128.5f);stand(remote,135.5f,128.5f);
        animal.m_aggro.clear();animal.m_aggro[hero.m_id]=10;animal.m_aggro[remote.m_id]=1;
        animal.m_fieldcraftTime=0;
        ServerUpdates out;fieldcraft::encounter(w,animal,Step,out,changed);
        if(out.sounds.empty() || out.particles.empty())throw std::runtime_error("Missing field warning");
        if(canEscape)stand(hero,135.5f,133.5f);
        fieldcraft::encounter(w,animal,1600,out,changed);
        return out.hits;
    };
    auto count=[](const auto &hits,const Creature &who,int type) {
        return std::count_if(hits.begin(),hits.end(),[&](const HitPacket &p){return p.targetId==who.m_id && p.hitType==type;});
    };
    bool ok=true;
    for(int species:{10,15}) {
        h.hp=hero.maxHP();h.currentAbility=AbilityNone;h.blockPower=0;h.rollTime=0;hero.m_buffs.clear();
        r.currentAbility=AbilityBlock;r.blockPower=1.f;
        const float original=h.hp,remoteHP=r.hp;
        auto hits=pulse(species,false);const float exposed=original-h.hp;
        ok &= exposed>0 && count(hits,hero,HitTypeDamage)==1 && count(hits,remote,HitTypeBlock)==1 && r.hp==remoteHP;
        bool dazed=false;for(const auto &p:hits)if(p.targetId==hero.m_id && p.hitType==HitTypeDamage && p.stunTime==220)dazed=true;
        ok &= dazed;
        h.hp=original;h.classType=ClassMage;h.mp=.9f;
        hero.m_skillCooldowns[AbilityManaShield]=0;ServerUpdates ward;w.applyBuffSkill(&hero,AbilityManaShield,&ward);
        r.currentAbility=AbilityNone;r.blockPower=0;
        hits=pulse(species,false);
        const float remaining=original-h.hp;
        ok &= count(hits,hero,HitTypeMana)==1 && remaining<exposed && count(hits,remote,HitTypeDamage)==1 && r.hp==remoteHP;
        h.classType=ClassWarrior;hero.m_buffs.clear();h.hp=original;
        hits=pulse(species,true);ok &= h.hp==original && count(hits,hero,HitTypeDamage)==0;
        h.rollTime=380;hits=pulse(species,false);ok &= h.hp==original && count(hits,hero,HitTypeDamage)==0;
        std::printf("Field pulse %d (%s): exposed %.1f, shielded %.1f, real guard, relayed remote damage, sidestep and active roll %s.\n",
            species,fieldcraft::elementalPulse(species)?"resistance":"armour",exposed,remaining,ok?"passed":"FAILED");
    }
    w.m_regions[0][0]=nullptr;delete region;
    return ok;
}
#endif

int main() {
#ifdef NOVA_FIELD_PULSE_DEFENCES
    if(!fieldPulseDefences())return 37;
#endif
#ifdef NOVA_CHARGE_BODY_CONTACT
    if(!chargeAcrossTheMine())return 36;
#endif
#if __has_include("cube/DeepTownWorks.h")
    if(!lowerTownCourts())return 34;
#endif
#if __has_include("cube/BellCasting.h")
    if(!bronzeFoundry())return 7;
#endif
#if __has_include("cube/ImpactFracture.h")
    if(!meteorGallery(6) || !meteorGallery(173))return 6;
#endif
#ifdef NOVA_TOWN_GUARDIAN_CLEARANCE
#ifdef NOVA_TOWN_MINE_COUNTRY
    if(!mineStairWalk(8340608,8389760,531415,180.f) ||
       !mineStairWalk(8307840,8369280,494642812,400.f) ||
       !mineStairWalk(8340608,8387712,0,704.f))return 36;
#endif
    if(!guardianCourt() || !minePassageReplay())return 5;
#endif
#ifdef NOVA_CAVERN_WORKSHOP_REFUGE
    if(!outpostCombat())return 4;
#endif
#if __has_include("cube/CavernHitLight.h")
    if(guardian_light::flash(1.f,5.f,1.f)!=1.f || guardian_light::flash(.5f,12.499f,60.f)!=.5f ||
       guardian_light::flash(1.f,12.499f,10.f)>.25f || guardian_light::flash(1.f,12.499f,10.f)<.20f ||
       guardian_light::flash(0.f,12.499f,1.f)!=0.f)return 31;
#endif
    for(int floor:{1,40,100,300}) {
        Result styles[2];
        for(int read=0;read<=1;++read) {
            std::srand(2015+floor);
            Result r=fight(floor,read!=0);styles[read]=r;
            std::printf("Scar %d %s: %.1fs, hero %.0f/%.0f, guardian %.0f/%.0f, %d swings, %d tells (%d late flashes), %d signature hits, %d contacts (%d held), %.0f incoming, %d rolls, %d potions.\n",
                floor,read?"read and step":"hold attack",r.time/1000.f,r.health,r.startHealth,r.guardian,r.startGuardian,r.swings,r.tells,r.finalFlashes,r.signatures,r.contacts,r.suppressed,r.incoming,r.rolls,r.potions);
        }
        const Result &careful=styles[1],&still=styles[0];
#if __has_include("cube/CavernHitLight.h")
        if(floor==100 && careful.shoulderSparks<1)return 32;
        std::printf("Scar %d, moving warrior: %d raised contour sparks matched their original ground cell.\n",floor,careful.shoulderSparks);
#endif
        if(careful.health<=0 || careful.guardian>0 || careful.swings<5 || careful.finalFlashes<1 || still.suppressed<1)return 1;
        // The survivor can spend a finite potion and fights for far longer than
        // the stationary traveler. Compare incoming damage per second across exposures.
        if(floor>=100 && (still.health>0 || careful.incoming/careful.time>=still.incoming/still.time))return 2;
    }
#ifdef NOVA_CAVERN_GUARD_BREATHING
    if(!deliveryAndDefense(100) || !deliveryAndDefense(300))return 5;
#endif
    return partyOpening()?0:3;
}
