#include "cube/WickRoster.h"
#include "cube/WickCombat.h"
#include "cube/WickPosts.h"
#include "cube/World.h"
#include "cube/Spawn.h"
#include "cube/CreatureIds.h"
#include "cube/RaceIds.h"
#include <memory>

namespace cube { namespace wick {
namespace {
// Empty posts are deliberate. A cast id describes the body and manner of fighting,
// a post id is its permanent key in a particular world, even after a rest.
constexpr signed char cast[Count][13]={
    { 0,-1,14,15,14,15,-1,14,15,-1,-1,-1,25},
    {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1},
    { 2,16,17,16,17,16,16,17,17,16,-1,14,16},
    { 3,18,19,18,18,17,19,16,18,18,19,17,18},
    { 4,20,20,21,21,20,21,20,15,21,-1,20,21},
    { 5,22,23,22,22,23,22,23,23,22,-1,21,22},
    { 6,24,25,25,24,25,23,24,24,25,24,22,25},
    { 7,26,27,27,16,26,27,26,27,27,26,24,17},
    { 8,29,29,28,28,29,29,25,28,29,28,18,29},
    { 9,30,31,30,30,31,31,28,31,30,31,30,29},
    {10,32,33,32,32,33,26,32,33,33,32,24,33},
    {11,34,35,34,35,34,34,35,35,34,34,18,35},
    {12,36,37,36,37,36,37,37,36,37,36,35,33},
    {-1,38,39,38,38,39,39,38,39,38,39,32,30}
};
struct ActorSpec {
    const char *name;
    Role style;
    float scale,health,power,armor;
    int weapon,offhand=-1;
};
constexpr ActorSpec castList[]={
    {"Keeper Vale",Role::Maul,1.84f,298,15,1.10f,WeaponGreatmace},
    {},
    {"Auric Regent",Role::Guard,1.68f,340,14,1.36f,WeaponSword,WeaponShield},
    {"Sir Osprey",Role::Pike,1.96f,376,17,1.23f,WeaponGreatsword},
    {"Nell of Shears",Role::Blade,1.38f,323,14,.87f,WeaponDagger,WeaponDagger},
    {"Saffron Maw",Role::Beast,3.42f,390,18,.93f,-1},
    {"Toll of Oars",Role::Pike,2.17f,414,18,1.2f,WeaponGreatmace},
    {"Winterglass",Role::Mage,1.91f,422,19,.95f,WeaponStaff},
    {"Turnkey Jude",Role::Maul,3.24f,427,19,1.34f,WeaponGreatmace},
    {"Red Anvil",Role::Guard,2.58f,442,19,1.42f,WeaponAxe,WeaponShield},
    {"Mother Rain",Role::Mage,2.15f,421,19,1.05f,WeaponStaff},
    {"Elder Plume",Role::Beast,4.12f,468,20,1.3f,-1},
    {"Last Witness",Role::Shade,2.36f,501,21,1.12f,WeaponSword,WeaponDagger},
    {},
    {"Root Lancer",Role::Pike,1.f,77,10,1,WeaponLongsword},
    {"Mourner",Role::Shade,.96f,67,9,.7f,WeaponDagger},
    {"Die Warden",Role::Guard,1.03f,101,10,1.23f,WeaponSword,WeaponShield},
    {"Assayer",Role::Archer,.96f,72,11,.84f,WeaponCrossbow},
    {"Wind Pike",Role::Pike,1.06f,94,12,1.1f,WeaponGreatsword},
    {"Keep Breaker",Role::Maul,1.76f,133,14,1.24f,WeaponGreatmace},
    {"Rag Cutter",Role::Blade,1.f,79,10,.82f,WeaponDagger,WeaponDagger},
    {"Stringer",Role::Archer,.98f,70,10,.8f,WeaponBow},
    {"Reed Toad",Role::Beast,.95f,86,12,.69f,-1},
    {"Fen Doctor",Role::Mage,1.01f,81,12,.79f,WeaponWand},
    {"Keel Walker",Role::Guard,1.17f,113,12,1.18f,WeaponMace,WeaponShield},
    {"Drowned Page",Role::Shade,.94f,83,11,.62f,WeaponDagger},
    {"Ice Scribe",Role::Mage,1.f,91,13,.81f,WeaponWand},
    {"Glaze Scout",Role::Archer,1.f,80,12,.96f,WeaponBow},
    {"Bolt Giant",Role::Maul,2.4f,155,16,1.21f,WeaponGreatmace},
    {"Razor Bailiff",Role::Blade,1.08f,90,13,1.1f,WeaponSword,WeaponDagger},
    {"Coal Bearer",Role::Guard,1.14f,110,12,1.3f,WeaponAxe,WeaponShield},
    {"Ingotsmith",Role::Maul,1.26f,124,15,1.24f,WeaponGreatmace},
    {"Font Lancer",Role::Pike,1.07f,102,14,1.08f,WeaponLongsword},
    {"Rain Cantor",Role::Mage,1.f,86,13,.74f,WeaponStaff},
    {"Cliff Whelp",Role::Beast,1.32f,116,14,.9f,-1},
    {"Quill Archer",Role::Archer,.98f,86,13,.75f,WeaponBow},
    {"Far Shadow",Role::Shade,1.03f,97,14,.84f,WeaponDagger},
    {"Half Light",Role::Blade,1.12f,105,15,1.03f,WeaponSword,WeaponSword},
    {"Sluice Guard",Role::Guard,1.06f,118,13,1.32f,WeaponMace,WeaponShield},
    {"Well Diviner",Role::Mage,1.02f,94,13,.81f,WeaponStaff}
};
static_assert(sizeof(castList)/sizeof(*castList)==40);
constexpr bool validCast() {
    for(int i=0;i<Count;++i)for(int n=0;n<13;++n) {
        int k=cast[i][n];
        if(k>=0 && (k>=40 || !castList[k].name || (n==0?k!=i:k<14)))return false;
    }
    return true;
}
static_assert(validCast());

Item equipWeapon(const Spawn &s,int k,int id) {
    Item item;
    if(id<0)return item;
    item.category=ItemCategoryWeapon;
    item.id=static_cast<unsigned char>(id);
    item.material=id==WeaponStaff || id==WeaponWand || id==WeaponCrossbow || id==WeaponBow ?
        ItemMaterialWood:ItemMaterialIron;
    item.rarity=s.rarity;
    item.modifier=unsigned(k*151+id*7);
    item.level=static_cast<short>(s.level);
    return item;
}
void rig(Spawn &s,int k,const ActorSpec &spec) {
    const bool drake=k==11 || k==34, toad=k==5 || k==22;
    s.race=drake?RaceDragon:toad?RaceFrog:
        k==4 || k==7 || k==10 || k==21 || k==26 || k==33?RaceHumanFemale:RaceHumanMale;
    fillAppearance(s.race,s.appearance,nullptr);
    auto &a=s.appearance;
    a.hairModel=-1;
    // Animation::addSprites uses 11.2 joint units across the collision box.
    // Scale through width once, preserving the distance from each foot to the ground.
    a.handsPosition={8.6f,1.4f,.2f};
    a.feetPosition={3.f,1.f,-10.4f};
    a.chestPosition={0,0,-4.7f};
    a.headPosition={0,.5f,5.5f};
    a.headScale=1.f;
    a.handsScale=.94f;
    a.feetScale=.95f;
    if(drake || toad) {
        a.appearanceFlags=(1<<AppearanceFlagQuadruped)|(1<<AppearanceFlagBiteAttack)|(1<<AppearanceFlagUnarmored);
        a.size=drake?plasma::Vector<3,float>(1.95f,2.9f,2.2f):plasma::Vector<3,float>(1.8f,1.85f,2.1f);
        a.chestPosition={0,-1.f,-.45f};
        a.chestScale=drake?.79f:.88f;
        a.headPosition=drake?plasma::Vector<3,float>(0,5.7f,2.3f):plasma::Vector<3,float>(0,3.7f,1.f);
        a.headScale=drake?.61f:.76f;
        a.feetScale=.78f;a.handsScale=.78f;
        a.feetPosition={4.1f,-5.f,-4.5f};
        a.handsPosition={4.6f,2.4f,-4.5f};
        a.tailPosition={0,-6.8f,-.25f};a.tailScale=1.f;
        a.wingsPosition={3.f,-2.f,2.2f};a.wingScale=.72f;
        a.wingsRotation=17.f;
    }
    a.size*=spec.scale;
    s.classType=spec.style==Role::Mage?ClassMage:spec.style==Role::Archer?ClassRanger:
        spec.style==Role::Shade || spec.style==Role::Blade?ClassRogue:
        spec.style==Role::Beast?ClassNone:ClassWarrior;
    s.equipment.weaponRight=equipWeapon(s,k,spec.weapon);
    s.equipment.weaponLeft=equipWeapon(s,k,spec.offhand);
    // Let the normal worn-gear drop choose a native equivalent. Even the two
    // weaponless guardians carry a tangible trophy at their own level.
    if(k==5 || k==11) {
        Item &neck=s.equipment.neck;
        neck.category=ItemCategoryNeck;
        neck.level=static_cast<short>(s.level);neck.material=ItemMaterialSilver;
        neck.modifier=k*17;neck.rarity=s.rarity;
    }
    s.multipliers.hp=spec.health;
    s.multipliers.armor=spec.armor;
    s.multipliers.resistance=spec.style==Role::Mage?1.3f:.9f;
    s.multipliers.damage=spec.power;
}
}

int kind(int t) {
    return marked(t) && area(t)<Count && slot(t)<=12 ? cast[area(t)][slot(t)] : -1;
}
Role role(int t) {
    const int k=kind(t);
    return k<0?Role::Guard:castList[k].style;
}
const char *actorName(int t) {
    const int k=kind(t);
    return k<0?"":castList[k].name;
}
void populate(World &w,Zone &zone) {
    if(!active(w))return;
    for(int i=0;i<Count;++i) {
        const auto &site=sites[i];
        if(site.x()/256!=zone.m_position[0] || site.y()/256!=zone.m_position[1])continue;
        if(i==1)return;
        station::Floor floor(zone,i);
        // Allocate defeated posts as well. Zone save indices must survive a
        // changed encounter state, and resting can reactivate any ordinary post.
        for(int n=0;n<=12;++n) {
            const int k=cast[i][n];
            if(k<0)continue;
            const auto &spec=castList[k];
            auto s=std::make_unique<Spawn>();
            s->setName(spec.name);
            s->level=siteLevel(i)+(n==Boss?1:0);
            s->rarity=n==Boss?(i==12?ItemRarityPurple:ItemRarityBlue):
                spec.scale>=1.5f?ItemRarityGreen:ItemRarityWhite;
            s->questZone={site.x(),site.y(),tag(i,n)};
            s->creatureId=0x574b000000000000LL|tag(i,n);
            s->spawnRadius=n==Boss?142.f:94.f;
            rig(*s,k,spec);
            const auto post=floor.choose(n,*s,spec.style==Role::Archer || spec.style==Role::Mage);
            s->position={Fixed(site.x()+post.x)+.5f,Fixed(site.y()+post.y)+.5f,Fixed(site.z)};
            s->rotation=static_cast<float>(post.yaw);
            s->m_behavior=combatBehavior();
            zone.m_spawns.push_back(s.release());
        }
        break;
    }
}
} }
