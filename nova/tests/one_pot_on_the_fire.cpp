#include "TravelCamp.cpp"
#include "cube/World.h"
#include "cube/WorldBlocks.h"
#include "cube/ServerUpdates.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;
using P=plasma::Vector<3,Fixed>;
static void check(bool ok,const char *why){if(!ok){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    auto w=std::make_unique<World>(nullptr,false);w->m_name="Moonwake";w->m_livingGeography=true;
    check(w->m_database.open("range.db"),"world");
    auto *r=new Region;w->m_regions[0][0]=r;auto *z=new Zone;r->m_zones[0][0]=z;z->m_position={0,0};
    using namespace wollay;Creature cook(11);cook.m_entityData.hp=20;cook.m_entityData.position={58,60,23};
    Zone::Object o;o.type=StaticObjectVase1;o.position={60,60,22};o.size={1,1,1};o.unused38=CampMark|Kettle;
    auto add=[&](int id,float dx){Zone::ZoneItem d;d.item.category=ItemCategoryMaterial;d.item.id=id;d.position=o.position+P(Fixed(dx),0,.3f);d.dropDay=2;z->m_items.push_back(d);};
    add(MaterialItemHeartflower,.2f);add(MaterialItemOnionSlice,1.4f);
    o.occupantId=stew::Pumpkin;auto *choice=campMenuOffering(*w,*z,o,cook);check(choice && choice->id==MaterialItemOnionSlice,"closer herb cannot mask seasoning");
    stew::Pot pot;pot.started=200;pot.portions=2;pot.recipe=stew::Onion;o.occupantId=pot.display();check(!campMenuOffering(*w,*z,o,cook),"simultaneous brewing refused");
    Zone::ZoneItem dinner;dinner.item.category=ItemCategoryConsumable;dinner.item.id=ConsumableGinsengSoup;dinner.position=o.position;dinner.dropDay=2;z->m_items.push_back(dinner);
    check(campMenuOffering(*w,*z,o,cook)==&z->m_items.back().item,"share the meal beside a busy pot");
    o.occupantId=-1;check(!campMenuOffering(*w,*z,o,cook),"unread state cannot consume food");
    std::puts("PASS: loose ingredients, the occupied pot, sharing supper and a protected unread kettle.");
}
