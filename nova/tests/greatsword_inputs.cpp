// Standalone input replay. No engine, window, world, server, assets or saves.
// Use the normal combo driver and move data, with a fixed-tempo test creature.
#include "cube/CombatCombos.h"
#include <cstdlib>
#include <cstdio>
using namespace cube;
using namespace cube::combo;

CombatBehavior::CombatBehavior(float) {}
bool CombatBehavior::Update(Creature*,World*,int,ServerUpdates*) { std::abort(); }
Behavior *CombatBehavior::clone() { std::abort(); }
Creature::EntityData::EntityData() {}
Creature::AnimationState::AnimationState(Creature *c) : m_creature(c) {}
Creature::Creature(const long long &id) : m_id(id), m_animationState(this) {}
Creature::~Creature() {}
bool Creature::isCaster() { return false; }
float Creature::tempo() { return 1.f; }
int Creature::anticipationTime(int) { return combo::scaled(*this,combo::find(m_entityData.currentAbility)->a); }
int Creature::strikeTime(int) { return combo::scaled(*this,combo::find(m_entityData.currentAbility)->s); }
int Creature::holdTime(int) { return combo::scaled(*this,combo::find(m_entityData.currentAbility)->h); }
int Creature::attackDuration() { return anticipationTime()+strikeTime()+holdTime(); }

static Creature actor(1);
static int checks=0;
#define check(expr) do { if(!(expr)){std::fprintf(stderr,"Failed replay %d at line %d: %s\n",checks,__LINE__,#expr);std::exit(1);} } while(false)
static void replay(int dt, bool held, float speed, bool connected, bool starterClub)
{
    Creature &c=actor;
    auto &e=c.m_entityData;
    e.equipment.weaponRight=starter::piece(starterClub ? starter::KnottedClub : starter::RibGreatblade);
    e.classType=ClassWarrior;
    e.hostilityType=HostilityPlayer;
    e.hp=10;
    e.currentAbility=AbilityNone;
    e.timeSinceAbility=0;
    e.flags=1<<CreatureFlagOnGround;
    e.multipliers.attackSpeed=speed;
    c.m_combo=State{};
    c.m_strikeLanded=connected;
    check(style(c)==StyleGreatsword);
    const int sequence[]={GreatReturn,GreatBreaker,GreatReap,GreatWheel,GreatBackhand,GreatCascade};
    int clock=100000, hits=0, at=0;
    const int target=held?13:11;
    for(int tick=0; tick<5000 && hits<target; ++tick) {
        const int t=e.timeSinceAbility;
        const int link=hits?c.anticipationTime()+c.strikeTime():0;
        const bool button=!hits || held || t==2*dt;
        const bool started=drive(c,clock,dt,button,false,true);
        // No extra frame after a whiff and no jumping ahead of a hit.
        check(started==(t>=link));
        if(started) {
            if(!held && at==3)++at;
            check(e.currentAbility==(hits?sequence[at]:GreatCross));
            if(hits)at=(at+1)%6;
            ++hits;
        }
        clock+=dt;
        e.timeSinceAbility+=dt;
    }
    check(hits==target);
    for(int t=0;t<1300;t+=dt) {
        check(!drive(c,clock,dt,false,false,true));
        clock+=dt;
        e.timeSinceAbility+=dt;
    }
    check(drive(c,clock,dt,true,false,true) && e.currentAbility==GreatCross);
    // A fresh tap early in the opener queues one cut. Stun must discard it.
    for(int frame=1;frame<1200/dt;frame++){
        clock+=dt;
        e.timeSinceAbility+=dt;
        e.stunTime=frame==3?100:0;
        check(!drive(c,clock,dt,frame==2,false,true));
    }
    ++checks;
}
int main() {
    for(int dt:{8,16,33,50}) for(bool held:{false,true}) for(float speed:{.75f,1.f,1.5f})
        for(bool connected:{false,true}) for(bool club:{false,true})
            replay(dt,held,speed,connected,club);
    std::printf("%d greatsword input replays passed (held, tapped, release, interrupted queue)\n",checks);
}
