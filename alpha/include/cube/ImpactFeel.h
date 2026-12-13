#pragma once
// Client-side weight for the main abilities of the four classes (2.2.5).
//
// Nothing here touches the simulation, the network or saves. It reads the hit
// packets the client already receives and the entity data it already draws:
//  * anticipation: a heavy ability opens with a brief white tell on the body of
//    whoever swings it (enemies telegraph), and the local player's own heavy art
//    gathers a few sparks of its class colour at the chest;
//  * hit-stop: the attacker's and the target's poses hold for 0-90 ms;
//  * screen shake scaled by the weight of the blow and the share of health it took,
//    only for blows the local player deals or takes;
//  * a characteristic burst per class (warrior grit and sparks, ranger splinters,
//    mage element motes, rogue slash streaks) and, on heavy blows, a layered sound;
//  * the target flashes white and is shoved and tipped along the blow, springing back.
// State is a fixed ring of 16 marks; per drawn creature the cost is 16 id compares.
#include "cube/GameController.h"
#include "cube/CombatCombos.h"
#include "cube/Creature.h"
#include "cube/CreatureIds.h"
#include "cube/HitPacket.h"
#include "cube/ParticleIds.h"
#include "cube/SoundIds.h"
#include <chrono>
#include <algorithm>
#include <cmath>
#include <list>

namespace cube { namespace impact {

enum Weight { Light=0, Medium=1, Heavy=2 };
inline int abilityWeight(int ability)
{
    switch(ability) {
    case 226: case 228: // GreatBreaker, GreatWheel
    case AbilitySmash: case Ability47: case AbilityCrush: case AbilityCrushStrike: case AbilityGuardianCrushStrike:
    case AbilityTwoHandedSlam: case AbilityOverheadChop: case AbilityRockFist: case AbilityChargedShotRelease:
    case AbilityFireball: case AbilityExplosion: case AbilityFireExplosion: case AbilityAssassinate:
    case AbilityAmbush: case AbilityQuake: case AbilityStomp: case AbilityMonsterChargeStrike:
        return Heavy;
    case 224: case 225: case 227: case 229: case 230: // linking greatsword cuts
    case AbilityPerforate: case AbilityCrossedWeaponSweep: case AbilityLeftSweep: case AbilityRightSweep:
    case AbilitySwirlStrike: case AbilityTwoHandedSweep: case AbilityTwoHandedThrust: case AbilityTwoHandedSpin:
    case AbilityTwoHandedSwing: case AbilitySalvo: case AbilitySalvoRelease: case AbilityShuriken:
    case AbilityFireSwirl: case AbilityFireVortex: case AbilityWaterSwirl: case AbilityWaterVortex:
    case AbilityWaterSplash: case AbilityKick: case AbilityRangerKick: case AbilityShieldAttack:
    case AbilityBlockStrike: case AbilityIntercept: case AbilityThrowBoomerang: case AbilityHeadbutt:
    case AbilityHornCharge: case AbilityTailStrike: case AbilityBite:
        return Medium;
    default:
        return Light;
    }
}
inline bool fireAbility(int a)
{
    return a==AbilityFireSwirl || a==AbilityFireVortex || a==AbilityChargeFireball || a==AbilityFireball ||
           a==AbilityWandFirebolt || a==AbilityFirebolt || a==AbilityBraceletFirebolt || a==AbilityFireSalvo ||
           a==AbilityFireExplosion || a==AbilityFireBeam || a==AbilityFireRay || a==AbilityLava || a==AbilityExplosion;
}
inline bool waterAbility(int a)
{
    return a==AbilityWaterSwirl || a==AbilityWaterVortex || a==AbilityWaterDrop || a==AbilityBraceletWaterDrop ||
           a==AbilityWaterSplash || a==AbilityWandWaterDrop || a==AbilityWaterSalvo || a==AbilityWaterCloud;
}
// The heavy arts that get a wind-up tell (charged shots and fireballs already
// show their charge; their release is the blow).
inline bool tells(int ability)
{
    return abilityWeight(ability)==Heavy && ability!=AbilityChargedShotRelease && ability!=AbilityFireball &&
           ability!=AbilityExplosion && ability!=AbilityFireExplosion;
}

struct Mark {
    long long id=0;
    unsigned long long start=0;
    int holdMs=0, frozen=-1, pushMs=0, flashMs=0;
    float dx=0.f, dy=0.f, push=0.f, lean=0.f;
};
struct State {
    Mark marks[16];
    int next=0;
    int lastPlayerAbility=AbilityNone;
};
inline State &state() { static State s; return s; }
inline Mark *find(long long id,unsigned long long now)
{
    if(!id) return nullptr;
    for(auto &m:state().marks) if(m.id==id && now-m.start<700ull) return &m;
    return nullptr;
}
inline Mark &mark(long long id,unsigned long long now)
{
    auto &s=state();
    Mark *m=find(id,now);
    if(!m) { m=&s.marks[s.next]; s.next=(s.next+1)%16; }
    *m=Mark{};
    m->id=id; m->start=now;
    return *m;
}

// A class palette for sparks: warm steel, green-gold, element, violet.
inline plasma::Vector<4,float> spark(int classType,int ability)
{
    if(fireAbility(ability)) return {1.f,.62f,.22f,1.f};
    if(waterAbility(ability)) return {.42f,.80f,1.f,1.f};
    switch(classType) {
    case ClassWarrior: return {1.f,.90f,.66f,1.f};
    case ClassRanger: return {.80f,1.f,.62f,1.f};
    case ClassMage: return {.70f,.62f,1.f,1.f};
    case ClassRogue: return {.86f,.66f,1.f,1.f};
    default: return {1.f,.96f,.86f,1.f};
    }
}

inline unsigned long long nowMs() {
    return (unsigned long long)std::chrono::duration_cast<std::chrono::milliseconds>(
        std::chrono::steady_clock::now().time_since_epoch()).count();
}
inline float unit(unsigned &seed) { seed=seed*1664525u+1013904223u; return float((seed>>8)&0xffff)/65535.f; }

// One received hit. Sound is a callable (sound, position, volume, pitch).
template<class World,class Sound>
void onHit(World &world,Creature *player,const HitPacket &hit,std::list<Particle> &particles,float &shake,Sound sound)
{
    if(!player || hit.hitType==HitTypeMiss || hit.hitType==HitTypeDodge || hit.hitType==HitTypeTameness ||
       hit.hitType==HitTypeMana) return;
    if(hit.hitType==HitTypeDamage && !(hit.damage>0.f)) return;
    Creature *attacker=world.creatureByID(hit.attackerId), *target=world.creatureByID(hit.targetId);
    if(!attacker || !target || attacker==target) return;
    const bool dealt=attacker==player || (player->m_companionId && attacker->m_id==player->m_companionId);
    const bool taken=target==player;
    if(!dealt && !taken) return;
    const auto &a=attacker->m_entityData;
    const bool great=combo::greatCut(a.currentAbility);
    int weight=abilityWeight(a.currentAbility);
    if(hit.powered) weight=(std::max)(weight,int(Medium));
    if(hit.critical) weight=(std::min)(int(Heavy),weight+1);
    const bool blocked=hit.hitType==HitTypeBlock;
    if(blocked) weight=Light;
    const float maxHp=(std::max)(1.f,target->maxHP());
    const float share=std::clamp(.7f+1.5f*hit.damage/maxHp,.7f,1.4f);
    const unsigned long long now=nowMs();

    // Hit-stop: a few frames on both bodies.
    static constexpr int hold[3]={0,45,80};
    const int stop=hold[weight]+(hit.critical?15:0)+(blocked?40:0);
    if(stop>0) {
        auto &ma=mark(attacker->m_id,now);
        // Let the target sell the impact. The local swing clock keeps running
        // during hit-stop, so a long freeze skips most of the follow-through.
        ma.holdMs=great ? (std::min)(stop,weight==Heavy?28:12) : stop;
    }
    // The target: hold, white flash, shove along the blow and spring back.
    {
        auto &mt=mark(target->m_id,now);
        mt.holdMs=stop; mt.flashMs=blocked?0:(weight==Heavy?110:70);
        plasma::Vector<3,float> dir=hit.direction;
        dir[2]=0.f;
        if(dir.squaredLength()<.0001f) dir=plasma::Vector<3,float>(target->m_entityData.position-a.position);
        dir[2]=0.f;
        const float len=std::sqrt(dir.squaredLength());
        if(len>.0001f && !blocked) {
            static constexpr float shove[3]={.14f,.30f,.55f};
            mt.dx=dir[0]/len; mt.dy=dir[1]/len;
            mt.push=shove[weight]*share;
            mt.lean=(weight==Heavy?13.f:weight==Medium?8.f:4.f)*share;
            mt.pushMs=weight==Heavy?300:220;
        }
    }
    // Screen shake: only blows the local player deals or takes.
    static constexpr float dealShake[3]={.05f,.15f,.32f}, takeShake[3]={.10f,.22f,.42f};
    float amount=(taken?takeShake:dealShake)[weight]*share+(hit.critical?.12f:0.f);
    if(blocked) amount=taken?.12f:.06f;
    shake=(std::max)(shake,amount);

    // The burst at the point of contact.
    unsigned seed=unsigned(hit.attackerId*2654435761ll)^unsigned(hit.targetId)^unsigned(now);
    const int cls=a.classType;
    const auto color=spark(cls,a.currentAbility);
    const int count=blocked?3:weight==Heavy?10:weight==Medium?6:3;
    plasma::Vector<3,float> back(-(hit.direction[0]),-(hit.direction[1]),0.f);
    for(int i=0;i<count;++i) {
        Particle p;
        p.position=hit.position;
        const float yaw=unit(seed)*6.2831853f, up=unit(seed);
        plasma::Vector<3,float> out(std::cos(yaw),std::sin(yaw),.35f+up);
        p.type=ParticleGlow; p.color=blocked?plasma::Vector<4,float>(1.f,1.f,.85f,1.f):color;
        p.size=.10f+.06f*unit(seed); p.lifetime=160+int(140.f*unit(seed));
        p.spin={0.f,0.f,0.f};
        if(blocked) { p.velocity=out*5.f; p.lifetime=140; }
        else if(cls==ClassWarrior && i%2==0) {
            // Grit thrown low and wide; lit by the world like the ground it came from.
            p.type=ParticleLitCube; p.color={.62f,.56f,.48f,1.f}; p.size=.16f+.10f*unit(seed);
            p.velocity=plasma::Vector<3,float>(out[0]*4.f,out[1]*4.f,2.5f+3.f*up); p.lifetime=420; p.collidesWithBlocks=true;
            p.spin={240.f,180.f,0.f};
        } else if(cls==ClassRanger && i%2==0) {
            // Splinters kicked back along the shot.
            p.type=ParticleLitCube; p.color={.56f,.42f,.27f,1.f}; p.size=.09f;
            p.matrix.scale(3.2f,.7f,.7f); p.rotation[2]=std::atan2(back[1],back[0])*57.29578f+(unit(seed)-.5f)*70.f;
            p.velocity=plasma::Vector<3,float>(back[0]*3.5f+out[0],back[1]*3.5f+out[1],2.f+2.f*up); p.lifetime=380;
            p.spin={0.f,0.f,360.f*(unit(seed)-.5f)};
        } else if(cls==ClassRogue) {
            // Two crossing slash streaks that do not fall.
            p.motionDisabled=1; p.size=.12f; p.lifetime=weight==Heavy?170:120;
            p.matrix.scale(7.f,.35f,.35f);
            p.rotation={0.f,(unit(seed)-.5f)*70.f,yaw*57.29578f};
            if(i>=(weight==Heavy?4:2)) p.lifetime=0;
        } else if(cls==ClassMage) {
            // Element motes that burst outward and hang before fading.
            p.velocity=out*(2.5f+3.f*up); p.lifetime=260+int(160.f*unit(seed)); p.size=.13f+.08f*unit(seed);
        } else {
            p.velocity=out*(3.f+3.f*up);
        }
        if(p.lifetime>0) particles.push_front(p);
    }
    // A layered thud on the heavy blows: each class sounds like what it is.
    // World already plays the equipped weapon sound for a greatsword hit.
    if(weight==Heavy && !blocked && !great) {
        const plasma::Vector<3,Fixed> at=hit.position;
        if(fireAbility(a.currentAbility)) sound(SoundFireHit,at,.55f,.85f);
        else if(waterAbility(a.currentAbility)) sound(SoundWatersplashHit,at,.55f,.85f);
        else if(cls==ClassWarrior) sound(SoundSlamGround,at,.42f,.92f);
        else if(cls==ClassRanger) sound(SoundHitArrowCritical,at,.45f,.90f);
        else if(cls==ClassRogue) sound(SoundSwordHit03,at,.45f,1.18f);
        else if(cls==ClassMage) sound(SoundMagic02,at,.42f,.80f);
        else sound(SoundSmashHit2,at,.40f,.95f);
    }
}

// What the render loop applies to one creature this frame.
struct Pose { float flash=0.f, dx=0.f, dy=0.f, dz=0.f, lean=0.f; bool hold=false; };
inline Pose pose(const Creature &creature,int &animationTime,bool localPlayer)
{
    Pose out;
    const auto &d=creature.m_entityData;
    // Anticipation: the first 120 ms of a heavy art read as a gathering white tell.
    if(!localPlayer && tells(d.currentAbility) && d.timeSinceAbility>=0 && d.timeSinceAbility<120)
        out.flash=.30f*(1.f-d.timeSinceAbility/120.f);
    const unsigned long long now=nowMs();
    Mark *m=find(creature.m_id,now);
    if(!m) return out;
    const int age=int(now-m->start);
    if(age<m->holdMs) {
        if(m->frozen<0) m->frozen=animationTime;
        animationTime=m->frozen;
        out.hold=true;
    }
    if(age<m->flashMs) out.flash=(std::max)(out.flash,.55f*(1.f-float(age)/float(m->flashMs)));
    if(m->pushMs>0 && age<m->pushMs) {
        // Out fast (first 22%), back on a damped spring.
        const float t=float(age)/float(m->pushMs);
        const float k=t<.22f?std::sin(t/.22f*1.5707963f):std::cos((t-.22f)/.78f*1.5707963f)*(1.f-t*.15f);
        out.dx=m->dx*m->push*k; out.dy=m->dy*m->push*k;
        out.dz=.06f*m->push*k;
        out.lean=m->lean*k;
    }
    return out;
}
// Shift and tip the creature about its feet along the blow.
inline void apply(plasma::Matrix<float> &view,const Pose &p,float x,float y,float feet)
{
    if(p.dx==0.f && p.dy==0.f) return;
    view.translate(p.dx,p.dy,p.dz);
    if(p.lean!=0.f) {
        view.translate(x,y,feet);
        view.rotate(p.lean,-p.dy,p.dx,0.f);
        view.translate(-x,-y,-feet);
    }
}
// The local player's heavy art gathers sparks of its colour at the chest, once per use.
inline bool gathers(const Creature &player)
{
    auto &s=state();
    const int ability=player.m_entityData.currentAbility;
    const bool start=tells(ability) && player.m_entityData.timeSinceAbility<160 && s.lastPlayerAbility!=ability;
    s.lastPlayerAbility=tells(ability)?ability:AbilityNone;
    return start;
}
inline void gather(const Creature &player,std::list<Particle> &particles)
{
    const auto color=spark(player.m_entityData.classType,player.m_entityData.currentAbility);
    const auto chest=player.m_drawnPosition+plasma::Vector<3,Fixed>(plasma::Vector<3,float>(0.f,0.f,.15f));
    unsigned seed=unsigned(nowMs())^unsigned(player.m_id);
    for(int i=0;i<7;++i) {
        Particle p;
        const float yaw=6.2831853f*(i/7.f)+unit(seed)*.5f;
        const plasma::Vector<3,float> ring(std::cos(yaw)*1.3f,std::sin(yaw)*1.3f,.5f*(unit(seed)-.3f));
        p.type=ParticleGlow; p.color=color; p.size=.09f;
        p.position=chest+plasma::Vector<3,Fixed>(ring);
        // Converge on the chest in ~0.15 s (gravity is a few hundredths of a block here).
        p.velocity=ring*(-6.6f); p.velocity[2]+=1.f;
        p.lifetime=150; p.spin={0.f,0.f,0.f};
        particles.push_front(p);
    }
}

} }
