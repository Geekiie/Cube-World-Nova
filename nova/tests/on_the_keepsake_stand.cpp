#include "cube/GameController.h"
#include "cube/NovaDialogMenu.h"
#include "cube/CampActionMenu.h"
#include "cube/CountryCircuits.h"
#include "cube/TownGuild.h"
#include "cube/WorldBlocks.h"
#include "cube/ItemIds.h"
#include <memory>
#include <cstdio>
#include <cstdlib>
using namespace cube;
namespace ca=cube::camp_actions;
static void check(bool ok,const char *why){if(!ok){std::fprintf(stderr,"Failed: %s\n",why);std::exit(1);}}
int main() {
    auto own=std::make_unique<World>(nullptr,false);auto &w=*own;
    w.m_regions[0][0]=new Region;auto *z=new Zone;w.m_regions[0][0]->m_zones[0][0]=z;z->m_position={0,0};
    Creature player(92);player.m_entityData.hp=10;player.m_entityData.position={55,55,6};
    player.m_entityData.appearance.size={1,1,2};
    w.m_creatures[player.m_id]=&player;plasma::Vector<3,int> address{0,0,0};
    Zone::Object o;o.position={55,56,5};o.type=StaticObjectOpenCrate;o.size={1,1,1};o.occupantId=0;
    auto card=[&](int tag,long long display=0){o.unused38=tag;o.occupantId=display;return ca::open(w,player,address,o);};
    auto lamp=card(wollay::CampMark|wollay::Lamp);
    check(lamp.open && !lamp.choices.front().enabled && lamp.choices.back().id==ca::Leave,"unoffered crystal is not spent");
    lamp=card(wollay::CampMark|wollay::Lamp,wollay::ComfortLantern);
    check(lamp.choices.size()==1 && lamp.choices[0].id==ca::Leave,"finished lantern");
    Item crystal;crystal.category=ItemCategoryMaterial;crystal.id=MaterialItemCrystal;crystal.level=1;crystal.modifier=983;
    w.m_speech.m_names[w.itemKey(crystal.category,crystal.id)].forms[L"singular"]=L"Crystal";
    Zone::ZoneItem drop;drop.item=crystal;drop.dropDay=1;drop.position={55,55,5};z->m_items.push_back(drop);
    lamp=card(wollay::CampMark|wollay::Lamp);
    check(lamp.choices[0].enabled && lamp.choices[0].icon==crystal && lamp.choices[0].note==L"Crystal","exact offered crystal");
    auto stand=card(wollay::CampMark|wollay::Keepsake,wollay::campDisplayState(crystal,true));
    check(stand.choices.size()==3 && stand.choices[0].id==ca::Dream && stand.choices[1].id==ca::Use &&
          stand.choices[1].icon.modifier==crystal.modifier,"read dream or take displayed memento");
    check(dialog_menu::key(stand,'E','E')==-1,"opening press consumed");
    stand.openedAt=GetTickCount64()-500;stand.shown=int(stand.choices.size());
    check(dialog_menu::key(stand,VK_DOWN,'E')==-1 && dialog_menu::key(stand,'E','E')==ca::Use,"remapped key selects focused choice");
    check(dialog_menu::key(stand,VK_ESCAPE,'E')==-2,"escape without choosing");
    auto atlas=card(guild::ArchiveDesk);
    check(atlas.choices.size()==3 && atlas.choices[0].id==ca::Use && atlas.choices[1].id==ca::OtherPage &&
          ca::readingRevision(ca::Use)==1 && ca::readingRevision(ca::OtherPage)==-1 && !ca::readingRevision(ca::Leave),"archive actions and leave");
    auto marks=card(country::HaulStone);check(marks.choices[1].label==L"Take a rubbing","legacy field marks");
    check(z->m_items.size()==1 && z->m_items[0].item==crystal && player.m_interactions.empty(),"opening every card leaves the world alone");
    ca::close();check(!ca::isOpen(),"close");w.m_creatures.clear();
    std::puts("PASS: live stand, actual offered crystal, dream and take, legacy rubbing, archive choices, opening guard, remapped key and harmless departure.");
}
