// check_companions.py includes the real joint-action method. Capture its normal
// hit and buff packets without running world simulation.
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstring>
#include <map>
#include <set>
#include <vector>
#include "cube/LivingCompanions.h"
#include "cube/HitPacket.h"
#include "cube/CreatureIds.h"

namespace cube {
struct Zone {};
struct Creature {
    struct Buff { long long sourceId; int type, timeRemaining; float strength; };
    long long m_id, m_opponentId = 0;
    bool m_bondReturning=false;
    bool recalled=false;
    std::map<long long,float> m_aggro, m_hitCounts;
    struct { int hostilityType = HostilityEnemy; float hp = 50; int currentAbility=0;
             plasma::Vector<3,Fixed> position{0,0,0}; } m_entityData;
    const plasma::Vector<3,Fixed> &sightPosition() const {return m_entityData.position;}
    float maxHP() const { return 100.f; }
    float attackPower() const { return 10.f; }
};
struct ServerUpdates {};
struct World {
    Creature *foe;
    std::vector<HitPacket> hits;
    std::vector<std::pair<long long,Creature::Buff>> buffs;
    Creature *creatureByID(long long id) { return id == foe->m_id ? foe : nullptr; }
    bool inRange(const plasma::Vector<3,Fixed> &a,const plasma::Vector<3,Fixed> &b,bool,float limit) const {
        return plasma::Vector<3,float>(a-b).squaredLength()<=limit*limit;
    }
    bool isHostile(Creature *, Creature *) const { return true; }
    bool interactionLine(const plasma::Vector<3,Fixed> &a,const plasma::Vector<3,Fixed> &b,float distance) const {
        return inRange(a,b,true,distance);
    }
    void applyBuff(Creature *ally, const Creature::Buff &buff, ServerUpdates *) { buffs.emplace_back(ally->m_id, buff); }
    void applyHit(HitPacket hit, ServerUpdates *, std::set<Zone *> *) { hits.push_back(hit); }
};
#ifdef NOVA_SHARED_OPPONENT_BOND
namespace legacy { enum { Active, Wounded };static int phase(const Creature &) {return Active;} }
#endif
namespace wollay {
#ifdef NOVA_SHARED_OPPONENT_BOND
bool calledPet(Creature &pet) {return pet.recalled;}
// No output file is attached to this packet-only test. The real reporter is
// exercised alongside all four effects in the production-linked expedition.
static void observeBond(World &,Creature &,Creature &,Creature *,SlimeForm,float,float,float) {}
#endif
static void showBond(Creature &,Creature &,Creature &,SlimeForm,ServerUpdates &) {}
static void showBond(World &,Creature &,Creature &,Creature &,SlimeForm,ServerUpdates &) {}
#include "companion_action.inc"
}
}

using namespace cube;
using namespace cube::wollay;

void followPath(SlimeForm form, int food, int weapon)
{
    Equipment gear;
    Item &pet = gear.pet;
    pet.category = ItemCategoryPet;
    pet.id = RaceBlueSlime;
    pet.level = 9;
    pet.modifier = 214;
    pet.spiritCount = 1;
    pet.spirits[0].material = 'J'; // Alpha character save convention for pet names.
    gear.weaponRight.category = ItemCategoryWeapon;
    gear.weaponRight.id = weapon;
    auto dish = slimeMeal(food);
    auto style = slimeBattle(gear);
    assert(dish == form && style == form);
#ifdef FIXTURE_HAS_ORIGINS
    unsigned realm[4],traveler[4],other[4];
    assert(originWords("abcdef010000000000000000ffffffff",realm));
    assert(originWords("fedcba98000000010000000200000003",traveler));
    assert(originWords("fedcba98000000010000000200000004",other));
    assert(!rememberOrigin(pet,realm,traveler,12345,3,-17,42));
#endif
    rememberSlime(pet, form, SlimeMemory::Journey);
    rememberSlime(pet, dish, SlimeMemory::Meal);
    assert(slimeForm(pet) == SlimeForm::Young);
    rememberSlime(pet, style, SlimeMemory::Battle);
    if (form == SlimeForm::Celestial) {
        rememberSlime(pet, dish, SlimeMemory::Meal);
        assert(slimeForm(pet) == SlimeForm::Young);
        rememberSlime(pet, style, SlimeMemory::Battle, true);
    }
    rememberSlime(pet, dish, SlimeMemory::Meal);
    assert(slimeForm(pet) == form);
#ifdef FIXTURE_HAS_ORIGINS
    assert(!carriesOrigin(pet,realm,traveler)); // older evolved saves have no fabricated birthplace
    assert(rememberOrigin(pet,realm,traveler,12345,3,-17,42));
    assert(!rememberOrigin(pet,realm,traveler,1,2,3,7));
    Item restoredOrigin;
    std::memcpy(&restoredOrigin,&pet,sizeof(pet)); // native save and equipment packets copy the complete item
    assert(carriesOrigin(restoredOrigin,realm,traveler));
    assert(!carriesOrigin(restoredOrigin,other,traveler) && !carriesOrigin(restoredOrigin,realm,other));
    const auto *origin=restoredOrigin.spirits+OriginSlot;
    assert(origin[1].level==12345 && origin[2].level==3 && origin[3].level==-17 && origin[4].level==42);
#endif
    Item reopened;
    std::memcpy(&reopened, &pet, sizeof(Item)); // Serializer copies the full equipped item.
    assert(slimeForm(reopened) == form && reopened.id == RaceBlueSlime);
    assert(reopened.modifier == 214 && reopened.level == 9 && reopened.spirits[0].material == 'J');
    assert(slimeStory(reopened, form).find(L"We shared") != std::wstring::npos);
    rememberSlime(reopened, SlimeForm::Storm, SlimeMemory::Journey);
    rememberSlime(reopened, SlimeForm::Storm, SlimeMemory::Battle);
    rememberSlime(reopened, SlimeForm::Storm, SlimeMemory::Meal);
    assert(slimeForm(reopened) == form);

    Creature owner{1}, slime{2}, foe{3};
    World world{&foe};
    std::set<Zone *> changed;
#ifdef NOVA_SHARED_OPPONENT_BOND
    owner.m_opponentId=foe.m_id;
#else
    slime.m_opponentId=foe.m_id;
#endif
    bondedAction(world, owner, slime, form, nullptr, changed);
    assert(world.hits.empty() && world.buffs.empty());
    foe.m_aggro[owner.m_id] = 1.f;
#ifdef NOVA_BONDED_RETREAT
    slime.recalled=true;
    bondedAction(world,owner,slime,form,nullptr,changed);
    assert(world.hits.empty() && world.buffs.empty());
    slime.recalled=false;
    slime.m_bondReturning=true;
    bondedAction(world,owner,slime,form,nullptr,changed);
    assert(world.hits.empty() && world.buffs.empty());
    slime.m_bondReturning=false;
#endif
    bondedAction(world, owner, slime, form, nullptr, changed);
    if (form == SlimeForm::Crystal || form == SlimeForm::Storm) {
        assert(world.buffs.size() == 2 && world.buffs[0].first == owner.m_id && world.buffs[1].first == slime.m_id);
        assert(world.buffs[0].second.type == (form == SlimeForm::Crystal ? BuffBulwark : BuffTempoBoost));
    } else if (form == SlimeForm::Volcanic) {
        assert(world.hits.size() == 1 && world.hits[0].targetId == foe.m_id && world.hits[0].damage > 0);
    } else {
        assert(world.hits.size() == 2 && world.hits[0].targetId == slime.m_id && world.hits[1].targetId == owner.m_id);
        assert(world.hits[0].damage < 0 && world.hits[1].damage < 0);
    }
}

int main()
{
#ifdef FIXTURE_HAS_TRAILS
    Equipment trailGear;
    auto &hound=trailGear.pet;
    hound.category=ItemCategoryPet;hound.id=RaceTerrier;
    assert(trailPet(hound) && !learnedGuard(hound));
    hound.spirits[0].material='F'; hound.spiritCount=1;
    followTracks(hound,8300200,8350000);
    followTracks(hound,8300210,8350069);
    assert(!(hound.formulaCategory&LongWalk));
    followTracks(hound,8300272,8350000);
    assert(hound.formulaCategory&LongWalk);
    hound.formulaCategory|=SharedMeal;
    assert(!learnedGuard(hound));
    hound.formulaCategory|=SharedBattle;
    Item reopened;std::memcpy(&reopened,&hound,sizeof reopened);
    assert(learnedGuard(reopened) && reopened.spirits[0].material=='F' && reopened.spirits[30].level==8350000);
    reopened.formulaCategory|=GreatBeast;
    assert(std::wstring(trailStory(reopened)).find(L"great beast")!=std::wstring::npos);
    reopened.formulaCategory=0x39128000; assert(!trailPet(reopened));
#endif
    followPath(SlimeForm::Crystal, ConsumableSnowBerryMash, WeaponShield);
    followPath(SlimeForm::Volcanic, ConsumableMushroomSpit, WeaponSword);
    followPath(SlimeForm::Storm, ConsumableGinsengSoup, WeaponBow);
    followPath(SlimeForm::Celestial, ConsumablePumpkinMuffin, WeaponStaff);
    Item foreign;
    foreign.category = ItemCategoryPet;
    foreign.id = RacePinkSlime;
    foreign.formulaCategory = 73;
    rememberSlime(foreign, SlimeForm::Crystal, SlimeMemory::Journey);
    assert(foreign.formulaCategory == 73);
    std::puts("PASS four slime histories, settled forms, item round trips, legacy metadata and four party actions");
}
