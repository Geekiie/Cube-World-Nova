#include "cube/TackleMenu.h"
#include "cube/World.h"
#include "cube/WorldBlocks.h"
#include "cube/Creature.h"
#include "cube/Interaction.h"
#include "cube/ServerUpdates.h"
#include <memory>
#include <cstdio>
#include <cstdlib>
using namespace cube;
static void check(bool v,const char *m){if(!v){std::fprintf(stderr,"%s\n",m);std::exit(1);}}
int main(){
    auto w=std::make_unique<World>(nullptr,false);w->m_hasMarketWard=true;w->m_name="By the water";w->m_day=4;check(w->m_database.open("cast.db"),"save");
    auto *r=new Region;w->m_regions[0][0]=r;auto *z=new Zone;z->m_position={0,0};r->m_zones[0][0]=z;
    Creature p(44);auto &e=p.m_entityData;e.hp=20;e.hostilityType=HostilityPlayer;e.appearance.size={.8f,.8f,1.6f};
    e.position={50.5f,50.5f,20.5f};e.equipment.special.category=ItemCategorySpecial;e.equipment.special.id=angling::ReedRod;
    for(int y=48;y<=52;++y)for(int x=54;x<=58;++x)w->setBlock(x,y,20,waterCube,z);
    auto add=[&](int id){Zone::ZoneItem d;d.item.category=ItemCategoryMaterial;d.item.id=id;d.item.level=1;d.position={51,51,20};d.dropDay=4;z->m_items.push_back(d);};
    add(angling::GlowPaste);add(MaterialItemFiber);
    check(tackle_menu::place(*w,p,true)==tackle_menu::Shore && tackle_menu::stock(*w,p)==3,"reachable loose rig");
    auto cast=[&](int rev,int rig){p.m_line=angling::Line{};Interaction a;a.type=InteractionFish;a.position={1000,0,0};
        a.pickupKey=angling::Pull;a.homeRevision=rev;a.unused12a=short(rig+1);ServerUpdates out;std::set<Zone*> changed;angling::input(*w,p,a,out,changed);};
    cast(0,3);check(p.m_line.active && !p.m_line.luminous && !p.m_line.braided && z->m_items.size()==2,"quick cast leaves both pieces");
    cast(tackle_menu::OnWater,3);check(!p.m_line.active && z->m_items.size()==2,"boat request on bank");
    z->m_items[1].hiddenTimeRemaining=500;cast(tackle_menu::OnShore,3);check(!p.m_line.active && z->m_items.size()==2,"one missing piece spends neither");
    z->m_items[1].hiddenTimeRemaining=0;cast(tackle_menu::OnShore,3);check(p.m_line.active && p.m_line.luminous && p.m_line.braided && z->m_items.empty(),"prepared cast");
    std::puts("PASS: bare quick cast, true shore or boat card, missing supply and deliberately prepared two-piece tackle.");
}
