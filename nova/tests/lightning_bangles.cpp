// Standalone lightning bangle input replay. No world, server, window or save.
// The test actor uses Alpha's hand and wand cast times from CreatureStats.cpp.
#include "cube/CombatCombos.h"
#include <cmath>
#include <cstdio>
#include <cstdlib>
using namespace cube;
using namespace cube::combo;

CombatBehavior::CombatBehavior(float) {}
bool CombatBehavior::Update(Creature*,World*,int,ServerUpdates*) { std::abort(); }
Behavior *CombatBehavior::clone() { std::abort(); }
Creature::EntityData::EntityData() {}
Creature::AnimationState::AnimationState(Creature *c) : m_creature(c) {}
Creature::Creature(const long long &id) : m_id(id), m_animationState(this) {}
Creature::~Creature() {}
bool Creature::isCaster() { return true; }
float Creature::tempo() { return 1.f; }
int Creature::anticipationTime(int) {
    const int id=m_entityData.currentAbility;
    return combo::scaled(*this,id==AbilityWandFirebolt?500:200)
           + (m_combo.chargeAbility==id?combo::scaled(*this,m_combo.chargeMs):0);
}
int Creature::strikeTime(int) { return combo::scaled(*this,300); }
int Creature::holdTime(int) { return combo::scaled(*this,100); }
int Creature::attackDuration() { return anticipationTime()+strikeTime()+holdTime(); }

static Creature mage(1);
static int checks;
#define check(expr) do { if(!(expr)) { std::fprintf(stderr,"Replay %d line %d failed: %s\n",checks,__LINE__,#expr);std::exit(1); } } while(false)

static void replay(int frame,float speed,bool close,bool landed,int direction)
{
    auto &e=mage.m_entityData;
    mage.m_combo=combo::State{};
    mage.m_moves=combat_moves::State{};
    e.equipment.weaponRight=e.equipment.weaponLeft=starter::piece(starter::TinBangle);
    e.classType=ClassMage;
    e.specialization=SpecializationElectric;
    e.hostilityType=HostilityPlayer;
    e.hp=10;
    e.flags=1<<CreatureFlagOnGround;
    e.attackRotation[0]=0.f; e.attackRotation[1]=1.f;
    e.multipliers.attackSpeed=speed;
    e.hitCombo=landed?3:0;
    e.currentAbility=AbilityNone;
    e.timeSinceAbility=0;
    const bool plain=direction==DirForward || direction==DirBack;
    int casts=0, releases=0, next=0, previous=-10000;
    for(int elapsed=0;elapsed<40000 && releases<24;elapsed+=frame) {
        // Include fast direction changes and the airborne part of a sidestep.
        const int dir=direction<0?((elapsed/110)%2?DirLeft:DirRight):direction;
        e.flags=(direction<0 && elapsed%620<120)?0:1<<CreatureFlagOnGround;
        const bool start=drive(mage,100000+elapsed,frame,true,false,close,dir);
        check(start==(elapsed>=next));
        if(start) {
            check(releases==casts);
            const int beat=casts%6;
            const bool finish=!plain && beat==5;
            const int kind=plain?SpellNone:finish?(close?SpellRing:SpellChain):SpellBolt;
            check(mage.m_combo.spellKind==kind);
            check(e.currentAbility==(finish?(close?AbilityBraceletFirebolt:AbilityWandFirebolt)
                                            :(beat%2?AbilityFirebolt:AbilityBraceletFirebolt)));
            if(!finish)check(e.timeSinceAbility==0);
            if(!plain && !finish)check(std::abs(shotFactor(mage)-.72f)<.0001f);
            const int gaps[]={175,225,175,225,200};
            const int gap=plain?mage.strikeTime()+(landed?0:mage.holdTime()):
                combo::scaled(mage,finish?(close?200:380):gaps[beat]);
            next=elapsed+mage.anticipationTime()-e.timeSinceAbility+gap;
            ++casts;
        }
        const int t=e.timeSinceAbility;
        if(t<=mage.anticipationTime() && t+frame>mage.anticipationTime()) {
            check(elapsed-previous>=combo::scaled(mage,325)-frame);
            previous=elapsed;
            ++releases;
        }
        e.timeSinceAbility+=frame;
    }
    check(releases==24 && casts==24);
    ++checks;
}
int main() {
    check(beatCount(Bracelet,ElementElectric)==6);
    for(int dt:{8,16,33,50})for(float speed:{.75f,1.f,1.5f})
        for(bool close:{false,true})for(bool hit:{false,true})
            for(int dir=-1;dir<=DirRight;++dir)replay(dt,speed,close,hit,dir);
    std::printf("%d lightning bangle replays, %d releases passed\n",checks,checks*24);
}
