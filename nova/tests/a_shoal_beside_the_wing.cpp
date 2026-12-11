#include "cube/TackleMenu.h"
#include "cube/World.h"
#include "cube/WorldBlocks.h"
#include "cube/Creature.h"
#include "cube/Interaction.h"
#include "cube/ServerUpdates.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;
static void check(bool v,const char *m){if(!v){std::fprintf(stderr,"%s\n",m);std::exit(1);}}
int main(){
    auto w=std::make_unique<World>(nullptr,false);w->m_hasMarketWard=true;auto *r=new Region;w->m_regions[0][0]=r;
    auto *z=new Zone;r->m_zones[0][0]=z;Creature p(47);auto &e=p.m_entityData;e.hp=20;e.appearance.size={.8f,.8f,1.5f};
    e.hostilityType=HostilityPlayer;e.position={40,50,25};e.flags=0;e.binaryToggles.gliding=true;
    e.equipment.special.category=ItemCategorySpecial;e.equipment.special.id=SpecialItemHangGlider;
    auto *f=new Creature(8907);w->m_creatures[f->m_id]=f;f->m_entityData.questZone[2]=angling::FishTag|angling::Sky;f->m_entityData.hp=6;
    f->m_entityData.position={46,50,25};check(tackle_menu::skyTarget(*w,p)==f->m_id && tackle_menu::place(*w,p,false,true)==tackle_menu::Wing,"visible cloudfin");
    f->m_fishingOwner=123;check(!tackle_menu::skyTarget(*w,p),"other net");f->m_fishingOwner=0;
    for(int h=22;h<=28;++h)w->setBlock(43,50,h,solidCube,z);check(!tackle_menu::skyTarget(*w,p),"stone arch");
    Interaction a;a.type=InteractionFish;a.homeRevision=tackle_menu::OnWing;a.position={0,1000,0};a.item.modifier=unsigned(f->m_id);a.pickupKey=angling::Pull;
    std::set<Zone*> changed;ServerUpdates out;angling::input(*w,p,a,out,changed);check(!p.m_line.active,"old card behind wall");
    f->m_entityData.position={40,56,25};p.m_line.cooldown=0;angling::input(*w,p,a,out,changed);check(p.m_line.active && p.m_line.net,"trail mesh");
    e.binaryToggles.gliding=false;check(!tackle_menu::skyTarget(*w,p),"landed");std::puts("PASS: visible free cloudfin, reserved and obscured school, stale flight card and true net cast.");
}
