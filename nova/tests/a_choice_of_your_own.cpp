// Reuse the signed native village fixture. Only this console entry point runs.
#define main historicalRetiredTravelerFixture
#include "retired_travelers.cpp"
#undef main
#include "cube/LegacyChoice.h"
#include "cube/LivingCompanions.h"
int main() {
    Village v("decisions.db");
    auto &hero=v.person(1,HostilityPlayer);auto &keeper=v.person(2,HostilityFriendlyNpc,wollay::Keeper);
    const auto pool=choices(v.w,hero,keeper,true);
    require(pool.count==3 && pool.has({Oath,Mentor,L""}) && pool.has({Retire,Innkeeper,L""}) &&
            v.w.m_legacy.lives.empty(),"presenting a token only offers eligible choices");
    Selection navigation;navigation.row=2;navigation.confirm();require(navigation.row==0 && navigation.review,"safe first choice");
    navigation.move(-1,2);require(navigation.row==1,"explicit keyboard choice");navigation.move(1,2);
    require(navigation.row==0 && hero.m_legacyConfirm==0,"backing out leaves host unarmed");
    auto act=[&](Creature &target,Command cmd,Occupation job,const Item &item) {
        Interaction a;a.type=static_cast<InteractionType>(cmd);a.homeRevision=ExplicitDecision;a.item=item;
        auto id=static_cast<unsigned long long>(target.m_id);a.position={int(id),int(id>>32),int(job)};
        std::memcpy(a.homeOwner,hero.m_legacySeal.data(),16);legacy::command(v.w,hero,a,v.events);
    };
    Item empty;
    act(keeper,Oath,Mentor,empty);
    require(v.w.m_legacy.lives.size()==1 && v.w.m_legacy.lives[0].phase==Vowed,"one explicit signed oath");
    require(!choices(v.w,hero,keeper,true).has({Oath,Mentor,L""}),"cannot swear again");
    // A casualty and their celestial companion may decide to part. A stale card cannot select a replacement pet.
    auto &pet=v.person(3,HostilityPet);
    hero.m_companionId=pet.m_id;pet.m_entityData.ownerId=hero.m_id;
    auto &bond=hero.m_entityData.equipment.pet;
    bond.category=ItemCategoryPet;bond.id=RaceGreenSlime;bond.modifier=25;
    bond.formulaCategory=wollay::SlimeMark|(int(wollay::SlimeForm::Celestial)<<13);
    auto &life=v.w.m_legacy.lives[0];life.phase=Wounded;life.expiryDay=v.w.m_day+1;hero.m_legacyPhase=Wounded;
    require(choices(v.w,hero,pet,false).has({Farewell,Mentor,L""}),"own companion offered");
    Item earlier=bond;earlier.modifier=24;act(pet,Farewell,Mentor,earlier);
    require(v.w.m_legacy.lives[0].phase==Wounded && pet.m_entityData.hp>0,"stale companion signature refused");
    act(keeper,Farewell,Mentor,bond);
    require(v.w.m_legacy.lives[0].phase==Wounded && pet.m_entityData.hp>0,"wrong companion identity refused");
    act(pet,Farewell,Mentor,bond);
    require(v.w.m_legacy.lives[0].phase==Vowed && v.w.m_legacy.lives[0].partingSignature &&
            pet.m_entityData.hp==0,"deliberate farewell recorded");
    std::puts("PASS: native sponsor choices, safe focus, signed oath, and a farewell bound to the selected companion.");
    return 0;
}
