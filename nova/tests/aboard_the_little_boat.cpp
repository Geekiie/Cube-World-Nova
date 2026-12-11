#include "cube/WorldBlocks.h"
#include "cube/TackleMenu.h"
#include "cube/CreatureIds.h"
#include "cube/ServerUpdates.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;
namespace deck=cube::tackle_menu;
static void need(bool yes,const char *what){if(!yes){std::fprintf(stderr,"Failed: %s\n",what);std::exit(1);}}
int main() {
    auto heap=std::make_unique<World>(nullptr,false);auto &w=*heap;w.m_hasMarketWard=true;
    w.m_regions[0][0]=new Region;auto *z=new Zone;w.m_regions[0][0]->m_zones[0][0]=z;z->m_position={0,0};
    auto &field=z->m_fields[35*256+32];field.m_baseZ=18;field.m_groundZ=18;field.resize(5,0);
    field.m_blocks[0]=Block({86,82,75},BlockRock);
    for(int i=1;i<5;++i)field.m_blocks[i]=Block({61,105,162},BlockWater);
    Creature p(10);auto &e=p.m_entityData;e.hp=40;e.hostilityType=HostilityPlayer;e.equipment.special.category=ItemCategorySpecial;
    e.equipment.special.id=SpecialItemBoat;e.currentAbility=AbilitySailBoat;e.position={Fixed(32.5f),Fixed(35.5f),Fixed(23)};
    e.velocity={3,0,0};need(!deck::canLower(w,p) && !deck::anchor(w,p,true),"moving hull");
    e.velocity={0,0,0};need(deck::canLower(w,p) && deck::anchor(w,p,true) && e.binaryToggles.moored,"rope reaches the real bed");
    need(!deck::anchor(w,p,true) && deck::anchor(w,p,false) && !deck::anchor(w,p,false),"one change per answer");
    e.position[2]+=12;need(!deck::canLower(w,p),"open air breaks the drop");e.position[2]-=12;
    angling::RodCue cue;cue.actor=10;cue.flags=angling::ShowingRod;angling::receiveRod(p,cue);
    need(deck::place(w,p)==deck::Line && !deck::anchor(w,p,true),"line already out");
    e.equipment.special.id=SpecialItemHangGlider;e.binaryToggles.gliding=true;cue.flags=angling::ShowingNet;angling::receiveRod(p,cue);
    need(deck::place(w,p)==deck::Net,"deployed net");
    e.equipment.special.id=angling::ReedRod;need(deck::place(w,p)==deck::Away,"stale net after changing kit");
    need(deck::accepts(0,false,false) && deck::accepts(deck::OnWater,false,false) &&
         !deck::accepts(deck::OnWater,true,false) && !deck::accepts(deck::InNet,true,false) &&
         !deck::accepts(deck::OnLine,false,false),"fresh cast and line command boundaries");
    p.m_line.active=true;p.m_line.net=false;ServerUpdates out;std::set<Zone*> changed;
    Interaction a;a.type=InteractionFish;a.homeRevision=deck::OnLine;a.position={1000,0,0};a.pickupKey=angling::Feed;
    angling::input(w,p,a,out,changed);need(p.m_line.command==angling::Feed && p.m_line.commandMs>0,"real payout command");
    a.homeRevision=deck::InNet;a.pickupKey=angling::Cut;angling::input(w,p,a,out,changed);need(p.m_line.active,"stale net cannot release line");
    a.homeRevision=deck::OnLine;angling::input(w,p,a,out,changed);need(!p.m_line.active,"release this line");
    a.pickupKey=angling::Pull;angling::input(w,p,a,out,changed);need(!p.m_line.active,"late wind cannot cast again");
    std::puts("PASS: shallow anchorage, speed, open air, repeated anchor choices, rod and net identity, changed gear, real payout and release, late line messages.");
}
