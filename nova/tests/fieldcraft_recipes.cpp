#include "src/cube/Fieldcraft.cpp"
#include <cstdio>
#include <set>
#include <string>

#if __has_include("cube/TravelRemedies.h")
#include "cube/TravelRemedies.h"
#ifdef NOVA_LIVE_TRAVELER_MEDICINES
#include "cube/BytesIO.h"
#include "cube/TravelerIdentity.h"
#include <memory>
static bool anUnsavedMeasure() {
    using namespace cube;
    auto world=std::make_unique<World>(nullptr,false);
    world->m_database.close();
    Creature walker(2301),visitor(2302);
    auto &e=walker.m_entityData;
    e.hostilityType=HostilityPlayer;e.hp=100;e.currentAbility=AbilityDrink;
    e.actionItem=fieldcraft::goods(224);
    const int kind=remedies::index(e.actionItem);
    if(kind!=17)return false;
    ServerUpdates updates;
    auto tick=[&](Creature &person,int milliseconds) {
        world->m_clock+=milliseconds;person.m_entityData.timeSinceAbility+=milliseconds;
        remedies::advance(*world,person,milliseconds,updates);
    };
    e.timeSinceAbility=0;
    tick(walker,1200);
    e.currentAbility=AbilityNone;tick(walker,1);
    if(walker.m_doseMs || !updates.sounds.empty())return false;
    e.currentAbility=AbilityDrink;e.timeSinceAbility=0;
    tick(walker,1200);tick(walker,1200);
    if(walker.m_doseIndex!=kind || walker.m_doseMs!=24000 || updates.sounds.size()!=1)return false;
    if(remedies::currentBenefits(kind,18400)!=L"Stamina, Swim, Thaw (19s)" ||
       !remedies::currentBenefits(kind,0).empty())return false;
    const auto expiry=walker.m_pendingDoseExpiry;
    if(!expiry || !world->m_database.open(":memory:"))return false;
    e.currentAbility=AbilityNone;tick(walker,600);
    if(walker.m_pendingDoseExpiry!=expiry)return false;
    walker.m_legacySeal[2]=71;tick(walker,600);
    if(walker.m_pendingDoseExpiry || updates.sounds.size()!=1)return false;
    BytesIO bytes;bool found=false;
    if(!world->m_database.readOptional(traveler::key("nova/remedies/v1/",walker.m_legacySeal.data()),bytes,found) ||
       !found || bytes.size()<sizeof(expiry))return false;
    long long saved=0;bytes.read(&saved,sizeof(saved));
    if(saved!=expiry)return false;
    visitor.m_entityData.hp=100;visitor.m_entityData.hostilityType=HostilityPlayer;
    visitor.m_legacySeal[2]=72;tick(visitor,600);
    if(visitor.m_doseMs)return false;
    Creature returned(2303);
    returned.m_entityData.hp=100;returned.m_entityData.hostilityType=HostilityPlayer;
    returned.m_legacySeal=walker.m_legacySeal;tick(returned,600);
    return returned.m_doseIndex==kind && returned.m_doseMs>0 && returned.m_doseMs<=24000 &&
           updates.sounds.size()==1;
}
#endif
static bool allMedicines() {
    using namespace cube;
    static_assert(remedies::Count==34);
    Item reference;
    reference.category=ItemCategoryConsumable;
    reference.id=ConsumableLifePotion;
    std::set<int> identified;
    std::set<unsigned> specialist;
    const int baseIDs[]={ConsumableLifePotion,ConsumableCactusPotion,ConsumableManaPotion,ConsumableVigorTonic,ConsumableFocusDraught};
    const int guildPattern[]={3,4,12,21};
    for(int k=0;k<remedies::Count;++k) {
        Item item=reference;
        item.level=1;
        if(k<5)item.id=baseIDs[k];
        else if(k<15)item=fieldcraft::goods(117+10*(k-5));
        else if(k<25)item=fieldcraft::goods(214+5*(k-15));
        else if(k<29)item.modifier=0x17610000+guildPattern[k-25];
        else {
            item.id=static_cast<unsigned char>(wollay::FirstTea+(k==33?0:k-29));
            if(k==33)item.modifier=wollay::OrchardCupMark;
        }
        if(remedies::index(item)!=k || !identified.insert(k).second)return false;
        const auto &d=remedies::doses[k];
        if(item.cooldown()!=d.drinkMs || item.effectValue()<=0 || d.seconds>28)return false;
        if(k>=3 && k<29) {
            for(int rank : {1,42,100,180}) {
                reference.level=static_cast<short>(rank);
                if(remedies::healing(item,rank)<=remedies::healing(reference,rank))return false;
            }
        }
        if(k>=5 && k<25 && !specialist.insert(d.effects).second)return false;
    }
    Creature porter(377);
    Creature::Buff message{};
    message.type=remedies::Status;
    message.sourceId=porter.m_id;
    message.strength=17;
    message.timeRemaining=remedies::doses[17].seconds*1000;
    porter.setBuff(message);
    if(porter.m_doseIndex!=17 || porter.m_doseMs!=24000)return false;
    ++message.timeRemaining;porter.setBuff(message);
    if(porter.m_doseMs!=24000)return false;
    message.timeRemaining=8000;message.sourceId+=1;porter.setBuff(message);
    if(porter.m_doseMs!=24000)return false;
    message.sourceId=porter.m_id;message.strength=25.5f;porter.setBuff(message);
    if(porter.m_doseIndex!=17)return false;
    message.strength=25;porter.setBuff(message);
    return porter.m_doseIndex==25 && porter.m_doseMs==8000;
}
#endif

#if __has_include("cube/FieldAnatomy.h")
#include "cube/FieldAnatomy.h"
#include "cube/ScarWorks.h"

static bool mounted(int rig,bool head,bool court,const char *name,int &changed,int index=-1) {
    namespace anatomy=cube::field_anatomy;
    cube::Creature::Appearance body;
    cube::fillAppearance(rig,body,nullptr);
#ifdef NOVA_FITTED_FIELD_SHELLS
    const auto mount=anatomy::native(head,body.headModel,body.chestModel,court,index);
#else
    const auto mount=anatomy::native(head,body.headModel,body.chestModel,court);
#endif
    if(mount.joint==anatomy::Joint::None)return false;
    const bool usesHead=mount.joint==anatomy::Joint::Head;
    if((usesHead?body.headModel:body.chestModel)<0)return false;
    const bool fallback=usesHead!=head;
    if(fallback!=(head?body.headModel<0:body.chestModel<0))return false;
    if(fallback) {
        // The observer sees a face at the front and a shell toward the rear.
        // A single-volume Alpha animal keeps both by limiting the footprint.
        if(mount.breadth>=1 || mount.length>=.75f || mount.height>=.6f ||
           (head?mount.fore<=.1f:mount.fore>=-.1f))return false;
#ifdef NOVA_FITTED_FIELD_SHELLS
        if(index>=0 && (mount.lift!=anatomy::singleBodyLift(index) || mount.lift<.4f || mount.lift>.70f))return false;
#endif
        ++changed;
        std::printf("%s (race %d): head %d, chest %d, drawn on %s.\n",
                    name,rig,body.headModel,body.chestModel,usesHead?"head":"chest");
    }
    return true;
}
static bool allLivingRigs() {
    namespace art=cube::field_anatomy;
    int changed=0,keepers=0;
    for(int n=0;n<cube::fieldcraft::Count;++n) {
        const auto &s=cube::fieldcraft::species[n];
        if(!mounted(s.rig,art::headStudy(n),false,s.name,changed,n))return false;
    }
    for(int n=0;n<10;++n) {
        const auto &s=cube::scarworks::works[n];
        if(!mounted(s.race,art::headKeepsake(n),true,s.name,keepers))return false;
    }
    if(art::native(false,-1,-1).joint!=art::Joint::None || art::native(true,-1,-1).joint!=art::Joint::None)return false;
    std::printf("All 100 living field animals and 10 district keepers have a real animated native socket; %d field animals and %d keepers use their combined body.\n",changed,keepers);
    return changed>=17;
}
#endif

int main()
{
#if __has_include("cube/TravelRemedies.h")
    if(!allMedicines())return 13;
#ifdef NOVA_LIVE_TRAVELER_MEDICINES
    if(!anUnsavedMeasure())return 15;
#endif
#endif
#if __has_include("cube/FieldAnatomy.h")
    if(!allLivingRigs())return 12;
#endif
    namespace field=cube::fieldcraft;
    std::set<std::wstring> identities;
    int cuts=0,paired=0;
    for(int i=0;i<field::ItemCount;++i) {
        cube::Item product=field::goods(i);
        if(field::itemIndex(product)!=i || !field::name(product) || !identities.insert(field::name(product)).second) return 1;
        cube::Formula formula;
        if(i<field::FirstPattern) {
            if(field::formula(product,formula)) return 2;
            continue;
        }
        if(!field::formula(product,formula) || formula.workstationRequired==cube::WorkstationNone) return 3;
        bool pair=i>=field::Pairs;
        int first=pair?2*(i-field::Pairs):i-field::FirstPattern;
        if(formula.ingredients.size()!=(pair?3:2)) return 4;
        if(field::itemIndex(formula.ingredients[0].item)!=first || formula.ingredients[0].quantity!=1) return 5;
        if(pair && (field::itemIndex(formula.ingredients[1].item)!=first+1 || formula.ingredients[1].quantity!=1)) return 6;
        if(field::itemIndex(formula.ingredients.back().item)!=field::Herb+first/10 ||
           formula.ingredients.back().quantity!=(pair?2:1)) return 7;
        if(pair) ++paired; else ++cuts;
        cube::Item worn=product; worn.flags|=1<<cube::ItemFlagAdapted;
        if(field::itemIndex(worn)!=i || field::name(worn)!=field::name(product)) return 8;
    }
    for(int n=0;n<field::Count;++n) {
        if(field::kind({0,0,field::Wild|n})!=n) return 9;
        if(n<60) {
            int tag=cube::town_depths::ActorMark|(4<<8)|(32+n);
            if(field::kind({0,0,tag})!=n || cube::town_depths::roleOf(tag)!=cube::town_depths::Wanderer) return 10;
            if(field::kind({1,((n+1)<<8)|(n/10),cube::wollay::ScarDenizen})!=n) return 11;
        }
    }
    std::printf("Production rules resolved %zu distinct item names, %d single-specimen recipes, %d paired recipes and %d native species tags.\n",
                identities.size(),cuts,paired,field::Count);
    return 0;
}
