#include "cube/World.h"
#include "cube/ItemIds.h"
#include "cube/RaceIds.h"
#include <memory>
#include <cstdio>
#include <cstdlib>
using namespace cube;
static void check(bool ok,const char *message){if(!ok){std::fprintf(stderr,"Failed: %s\n",message);std::exit(1);}}
static Item object(int type,int id){Item i;i.category=type;i.id=id;i.level=1;return i;}
int main(){
    auto w=std::make_unique<World>(nullptr,false);
    auto potion=object(ItemCategoryConsumable,ConsumableLifePotion);
    const auto official=w->m_speech.getForm(L"LifePotion",L"singular");
    check(!official.empty() && w->createItemName(potion)==official,"original Alpha noun");
    auto sword=object(ItemCategoryWeapon,WeaponSword);sword.material=ItemMaterialIron;
    const auto original=w->createItemName(sword);
    check(!original.empty(),"original iron weapon");
    sword.spiritCount=Item::SpiritCapacity;sword.spirits[0].material=255;
    check(w->createItemName(sword)==original,"nonstandard spirit material does not affect the noun");
    auto pet=object(ItemCategoryPet,RaceSnowRunner);
    auto species=w->m_speech.getForm(L"SnowRunner",L"singular");
    check(!species.empty() && w->speciesName(pet.id)==species && w->createItemName(pet)==L"Pet: "+species,"localized species");
    w->m_speech.m_names.clear();
    check(w->createItemName(potion)==L"Life Potion" && w->speciesName(pet.id)==L"Snow Runner","readable stock keys");
    check(w->speciesName(RaceMammothCalf)==L"Mammoth Calf" && w->speciesName(909)==L"Creature","named and unregistered races");
    auto quest=object(ItemCategoryQuestItem,QuestItemAmulet1);
    const auto owned=w->createItemName(quest);
    check(owned.size()>=6 && owned.substr(owned.size()-6)==L"Amulet","owner and readable unnamed amulet variant");
    auto odd=object(ItemCategoryWeapon,252);odd.material=ItemMaterialIron;
    w->m_speech.m_names[L"MaterialIron"].forms[L"item"]=L"Iron @";
    check(w->createItemName(odd)==L"Iron Weapon","stock material with missing registered noun");
    w->m_speech.m_names[L"Sword"].forms[L"singular"]=L"Blade";
    w->m_speech.m_names[L"item:plain"].forms[L"base"]=L"Plain @";
    sword.modifier=1;
    check(w->createItemName(sword)==L"Plain Iron Blade","quality and material template ordering");
    auto paper=object(ItemCategoryFormula,ConsumableLifePotion);paper.formulaCategory=ItemCategoryConsumable;
    check(w->createItemName(paper)==L"Formula: Life Potion","named product");
    paper.formulaCategory=ItemCategoryFormula;check(w->createItemName(paper)==L"Formula","damaged nested formula");
    check(w->createItemName(Item{}).empty(),"empty slot");
    std::puts("PASS: stock dictionary, missing forms, unknown stock, missing pet species, unusual spirit grades, owner names, custom material and quality templates, formula and empty slot");
}
