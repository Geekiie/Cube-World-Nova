#include "cube/VigilRosterSpec.h"
#include "cube/PackHunt.h"
#include "cube/VigilCombat.h"
#include "cube/VigilPosts.h"
#include "cube/World.h"
#include "cube/Spawn.h"
#include "cube/CreatureIds.h"
#include "cube/RaceIds.h"
#include <memory>

namespace cube { namespace vigil {
namespace {
// Empty posts are deliberate. A cast id describes the body and manner of fighting,
// a post id is its permanent key in a particular world, even after a rest.
using namespace atelier;
constexpr int cast[Count][LastActorSlot+1]={
    {  0, 32, 33, 32, 34, 32, 33, 34, 32, 35, 32, 33, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}, // 0
    { -1, 36, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}, // 1
    {  2, 37, 41, 38, 33, 40, 39, 34, 44, 37, 42, 45, 41, 46, 38, 48, 43, 33, 37, 47, 44, 49, -1, -1, -1}, // 2
    {  3, 50, 34, 51, 56, 53, 52, 54, 55, 57, 50, 56, 58, 59, 55, 61, 50, 53,180, 60, 57, 34, -1, -1, -1}, // 3
    {  4, 62, 63, 62, 64, 65, 34, 68,137, 70, 67, 66, 71, 78, 62, 68, 42, 78, 63, 34, 65, -1,162,161,160}, // 4
    {  5, 80, 79, 80, 81, 34, 56, 79, 54, 83, 85, 84, 89, 48, 82, 87, 88, 85, 56,182, 79, 85,165,164,163}, // 5
    {  6, 72, 77, 73, 74, 77, 76, 72, 75, 64, 65, 49, 49, 67, 66, 76, 78, 74, 71, 72, 75,181, -1,167,166}, // 6
    {  7, 90, 91, 92, 93, 90, 94, 95, 90, 96, 91, 92, 94, 93, 58, 59,183, 91, 95, 95, 92, 48, -1, -1, -1}, // 7
    {  8, 67, 66, 98, 73, 99, 71, 97,100, 72, 77,101, 97, 98, 76, 58, 59, 73, 48,101, 72, 69, -1, -1, -1}, // 8
    {  9,102,103,106,104,105,103,107,106,108,108,110,109,103,104,105,106,184,103,106,112,102, -1, -1,168}, // 9
    { 10,109,110,111, 85, 85, 89, 88,112,109,111,110, 85, 89, 89, 89,112,110, 85, -1, -1, -1, -1, -1, -1}, // 10
    { -1,113,115,114,113,115, 58, 59,114,119, 48, 76,113,113,113,115, 58,185, 48,113, 76, 58, -1, -1, -1}, // 11
    { 12,116,118,117, 88,114,113,116,119, 58,115,116, 48, 48,113,117,118,116,113,115,117, -1, -1, -1, -1}, // 12
    { 13, 43, 37, 41, 39, 44, 42, 45, 43, 33, 44,120, 46, 37, 48, 45, 47, -1, -1, -1, -1, -1, -1, -1, -1}, // 13
    { 14,121,120, 44, 45, 33,122, 43, 47, 37,120,121,123, 60, 45,120, 47, 43, 48, 44,122, 33, -1,179,178}, // 14
    { 15,127,124,125, 56,124,126,116,116,125,128,191,192,123,123,123,124, 56,126, 45,120, 44, -1, -1,169}, // 15
    { 16, 83, 43, 84, 89, 79, 83, 43, 89, 80, 84, 79,126, 43, 83, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}, // 16
    { 17, 32, 33, 34, 35, 79, 32, 34, 33, 35, 32, 34, 79, 71,101,186,101, -1, -1, -1, -1, -1, -1, -1, -1}, // 17
    { 18,129,129,130,131,129,132,129, 47,132,130,129,132,131,129,130,132,129,130, -1, -1, -1, -1, -1, -1}, // 18
    { 19,129,130,131,133,129,132,130,129, 47,134,132,132,131,129,133,130,129,132, -1, -1, -1, -1, -1,170}, // 19
    { 20, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}, // 20
    { -1,136,137,138,139,139,140,146,141,142,143,143,144,145,143,147,146,141,142,139,137, 86, -1, -1, -1}, // 21
    { 22,136,137,138,146,139,139, 66, 66,146,137,138,136,139,146, -1, -1, -1, -1, -1, -1, -1,173,172,171}, // 22
    { 23,143,144,145,147,147,147,143,145,146,141,137,138,147,147,143,144, -1, -1, -1, -1, -1, -1, -1,174}, // 23
    { -1,148,148,149,148,151,121,150,152,153,149,148,150, 56,149,148,151,153,148,149,148, -1, -1, -1, -1}, // 24
    { 25, 56,152,153,148,150,138,152,153,148,149, 56, 56,150,148,149,150,148,149, -1, -1, -1, -1, -1,175}, // 25
    { -1,157,159,159,154,155,150,158,158,187,155,157,154,150,150,158,159,188,154,155,190,158, -1, -1, -1}, // 26
    { 27,154,155,159,159,150,158,157,155,154,159,156,150,158,154,155,189,156,154,135, -1, -1, -1,177,176}, // 27
    { 28,154,155,159,158,159,154,156,158, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}, // 28
    { 29,156, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1}, // 29
};
constexpr bool validCast() {
    bool seen[CastCount]{};
    for(int i=0;i<Count;++i)for(int n=0;n<=LastActorSlot;++n) {
        int k=cast[i][n];
        if(k<0)continue;
        if(k>=CastCount || !castList[k].name)return false;
        if(!n && k!=i)return false;
        if(n && (k<FirstRegular || (n<=LastRegularSlot)!=(k<FirstSubordinate || k>=FirstInvader)))return false;
        seen[k]=true;
    }
    for(int k=0;k<CastCount;++k)if(castList[k].name && !seen[k])return false;
    return true;
}
static_assert(validCast(),"Invalid district post or unplaced actor");

// Use the native animal races for interaction, sounds and species rules.
// The host supplies the joint seats and body bounds to every observer.
constexpr int species(Form f) {
    switch(f) {
    case Form::Toad:return RaceFrog;
    case Form::Plume:case Form::Wyvern:case Form::Briarback:return RaceDragon;
    case Form::Raven:return RaceCrow;
    case Form::Owl:return RaceOwl;
    case Form::Crane:return RacePeacock;
    case Form::Gryphon:return RaceLeafRunner;
    case Form::Mammoth:return RaceMammoth;
    case Form::Boar:return RacePig;
    case Form::Ram:return RaceSheep;
    case Form::Stag:return RaceCinderHart;
    case Form::Pangolin:return RaceTurtle;
    case Form::Porcupine:return RacePorcupine;
    case Form::Bat:return RaceBat;
    case Form::Mole:return RaceMole;
    case Form::Rat:return RaceSquirrel;
    case Form::Crab:return RaceCrab;
    case Form::Spider:case Form::Beetle:return RaceBarkBeetle;
    case Form::Locust:case Form::Mantis:return RaceSnoutBeetle;
    case Form::Fly:return RaceFly;
    case Form::Wasp:return RaceHornet;
    case Form::Moth:case Form::Butterfly:return RaceLumenMoth;
    case Form::Salamander:case Form::Lizard:case Form::Basilisk:
    case Form::Rock:case Form::Eel:return RaceCrocodile;
    case Form::Frostwolf:case Form::Wolf:case Form::Hound:case Form::Lycan:return RaceWolf;
    case Form::Lynx:case Form::Beast:return RacePanther;
    case Form::OldRoot:case Form::Birch:return RacePlantCreature;
    case Form::Marrowbinder:case Form::Wheel:case Form::Boulder:
    case Form::Cage:return RaceFrightener;
    case Form::Grub:case Form::Slug:case Form::Worm:return RaceGreenSlime;
    default:return RaceSandHorror;
    }
}
void rig(Spawn &s,int k,const ActorSpec &spec) {
    const auto f=spec.form;
    using V=plasma::Vector<3,float>;
    const bool drake=f==Form::Wyvern || f==Form::Briarback || f==Form::Plume;
    const bool bird=f==Form::Crane || f==Form::Owl || f==Form::Raven;
    const bool broad=f==Form::Toad || f==Form::Crab || f==Form::Spider;
    s.race=species(f);
    fillAppearance(s.race,s.appearance,nullptr);
    auto &a=s.appearance;
    a.hairModel=-1;
    a.handsRotation={0,0,0};a.feetRotation=0;a.chestRotation=0;
    a.appearanceFlags=(1<<AppearanceFlagUnarmored)|(1<<AppearanceFlagBiteAttack);
    // Walking and flying are controlled by the encounter script. A winged
    // race must not drift off its route because the native rig can fly.
    a.size={1.09f,1.16f,2.16f};
    a.handsPosition={8.6f,1.4f,.2f};a.feetPosition={3.f,1.f,-10.4f};
    a.chestPosition={0,0,-4.7f};a.headPosition={0,.5f,5.5f};
    a.headScale=1.f;a.handsScale=.94f;a.feetScale=.95f;
    a.chestScale=1.f;a.weaponScale=1.f;
    if(crawler(f)) {
        const bool compactBody=broad || f==Form::Basilisk || f==Form::Rock ||
            f==Form::Rat || f==Form::Mole || f==Form::Beetle;
        a.appearanceFlags|=1<<AppearanceFlagQuadruped;
        a.size=drake?V(1.95f,2.9f,2.2f):broad?V(1.8f,1.85f,2.1f):
            compactBody?V(1.79f,2.15f,1.94f):bird?V(1.48f,1.64f,2.1f):
            f==Form::Mammoth?V(1.86f,2.51f,2.24f):V(1.58f,2.29f,1.98f);
        a.chestPosition={0,-1.f,-.45f};
        a.chestScale=drake?.79f:broad?.88f:.85f;
        a.headPosition=drake?V(0,f==Form::Plume?5.7f:6.6f,2.6f):
            f==Form::Toad?V(0,3.7f,1.f):compactBody?V(0,3.4f,.55f):V(0,5.7f,1.45f);
        a.headScale=drake?.63f:f==Form::Toad?.76f:compactBody?.68f:.73f;
        a.feetScale=.78f;a.handsScale=.78f;
        a.feetPosition={4.1f,-5.f,compactBody?-3.85f:-4.5f};
        a.handsPosition={4.6f,3.5f,compactBody?-3.85f:-4.5f};
        if(f==Form::Crab || f==Form::Mantis)a.handsPosition={6.3f,5.f,-1.1f};
        if(f==Form::Toad)a.handsPosition={4.6f,2.4f,-4.5f};
        if(f==Form::Mammoth) {
            a.headPosition={0,5.4f,2.2f};a.headScale=.68f;
            a.handsScale=a.feetScale=.96f;
        }
        if(bird) {
            a.headPosition={0,2.85f,f==Form::Crane?5.1f:3.7f};
            a.feetPosition={2.95f,-1.f,-5.f};
        }
    } else if(f==Form::Marrowbinder || f==Form::OldRoot || f==Form::Birch) {
        a.size={1.35f,1.35f,2.16f};
        a.chestPosition={0,-1.f,-2.2f};a.headPosition={0,1.f,5.4f};
        a.handsPosition={10.f,4.5f,-2.f};a.feetPosition={5.f,2.f,-6.4f};
        a.headScale=.85f;a.handsScale=1.13f;a.chestScale=.89f;
    } else if(f==Form::Orra) {
        a.chestPosition={0,0,-2.5f};a.headScale=.74f;a.chestScale=.83f;
    }
    if(longTail(f)) {
        a.tailPosition=crawler(f)?V(0,f==Form::Plume?-6.8f:-5.8f,-.25f):V(0,-3.2f,-4.7f);
        a.tailScale=f==Form::Rat?.67f:f==Form::Orra?1.18f:f==Form::Wasp?.54f:1.f;
        a.tailRotation=0;
    }
    if(winged(f)) {
        a.wingsPosition=crawler(f)?V(3.f,-2.f,2.2f):V(3.5f,-2.5f,-1.6f);
        a.wingScale=drake?.72f:f==Form::Butterfly?1.15f:
                    f==Form::Mantis || f==Form::Fly?.39f:f==Form::Moth?.87f:.62f;
        a.wingsRotation=17.f;
    }
    if(f==Form::Rat)pack_hunt::seat(a,1.61f);
    a.size*=spec.scale;
    s.classType=spec.style==Role::Mage?ClassMage:spec.style==Role::Archer?ClassRanger:
        spec.style==Role::Shade || spec.style==Role::Blade?ClassRogue:
        spec.style==Role::Beast?ClassNone:ClassWarrior;
    if(k<FirstRegular) {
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
    return marked(t) && area(t)<Count && slot(t)<=LastActorSlot ? cast[area(t)][slot(t)] : -1;
}
Role role(int t) {
    const int k=kind(t);
    return k<0?Role::Guard:castList[k].style;
}
const char *actorName(int t) {
    const int k=kind(t);
    return k<0?"":castList[k].name;
}
void speakerRig(Spawn &s) {
    using art::Friend;
    const Friend f=art::traveler(s.questZone[2]);
    s.equipment.head=Item{};
    s.equipment.neck=Item{};
    auto &a=s.appearance;
    // Model units match a native player joint. Keep the hand free of the
    // silhouette when a guest turns toward another player to speak.
    a.handsPosition={f==Friend::Knight?9.f:f==Friend::Smith?8.2f:7.7f,.7f,0.f};
    a.feetPosition={3.f,1.f,-10.5f};
    if(f==Friend::Keeper) {
        // Both hands come forward to offer the flame. A small gap keeps
        // their separate silhouettes clear of the folds and chest clasp.
        a.handsPosition={8.4f,1.8f,0.f};
        a.feetPosition={3.f,1.65f,-10.5f};
    }
    a.chestPosition={0,0,-5.f};
    a.headPosition={0,.5f,5.f};
    a.handsScale=f==Friend::Smith?1.08f:1.f;
    a.chestScale=f==Friend::Smith?1.08f:f==Friend::Painter?.92f:1.f;
    a.headScale=f==Friend::Knight?.94f:f==Friend::Smith?.93f:1.f;
    a.feetScale=.98f;
    a.weaponScale=.95f;
}
void populate(World &w,Zone &zone) {
    if(!active(w))return;
    const int i=district(zone.m_position[0],zone.m_position[1]);
    if(unsigned(i)>=Count)return;
    const auto &site=sites[i];
    int first=0;
    while(first<=LastActorSlot && (cast[i][first]<0 || !station::belongs(zone,i,first)))++first;
    if(first>LastActorSlot)return;
    station::Floor floor(zone,i);
    // Allocate defeated posts as well. Zone save indices must survive a
    // changed encounter state, and resting can reactivate any ordinary post.
    for(int n=first;n<=LastActorSlot;++n) {
        const int k=cast[i][n];
        if(k<0 || !station::belongs(zone,i,n))continue;
        const auto &spec=castList[k];
        auto s=std::make_unique<Spawn>();
        s->setName(spec.name);
        s->level=siteLevel(i)+(n==Boss?1:0);
        s->rarity=n==Boss?((i==20 || i==23 || i>=25)?ItemRarityPurple:ItemRarityBlue):
            spec.scale>=1.5f?ItemRarityGreen:ItemRarityWhite;
        s->questZone={site.x(),site.y(),tag(i,n)};
        s->creatureId=0x5647000000000000LL|tag(i,n);
        s->spawnRadius=n==Boss || n>LastRegularSlot?142.f:94.f;
        rig(*s,k,spec);
        const auto post=floor.choose(n,*s,spec.style==Role::Archer || spec.style==Role::Mage);
        s->position={Fixed(site.x()+post.x)+.5f,Fixed(site.y()+post.y)+.5f,Fixed(post.z)};
        s->rotation=k==2?180.f:static_cast<float>(post.yaw);
        s->m_behavior=combatBehavior();
        zone.m_spawns.push_back(s.release());
    }
}
} }
