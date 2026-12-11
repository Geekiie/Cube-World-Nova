#include "cube/SleepingHill.h"
#include "cube/NovaDialogMenu.h"
#include "cube/CampActionMenu.h"
#include "cube/Interaction.h"
#include "cube/ServerUpdates.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;
static void check(bool b,const char*s){if(!b){std::fprintf(stderr,"%s\n",s);std::exit(1);}}
int main(){
    auto w=std::make_unique<World>(nullptr,false);w->m_name="Hill";w->m_livingGeography=true;check(w->m_database.open("hill.db"),"world");
    auto *r=new Region;w->m_regions[0][0]=r;auto *z=new Zone;r->m_zones[0][0]=z;z->m_position={0,0};
    auto &hillSite=z->m_sleepingHill;hillSite.heart=0;hillSite.x=50;hillSite.y=45;
    Zone::Object o;o.type=StaticObjectRuneStone;o.position={50,45,22};o.size={2,2,3};o.unused38=hill::HeartTag;z->m_objects.push_back(o);
    Creature p(7);p.m_entityData.hp=25;p.m_entityData.hostilityType=HostilityPlayer;p.m_entityData.position={48,45,22};
    p.m_legacySeal[0]=17;Interaction i;i.position={0,0,0};ServerUpdates out;
    const auto &card=camp_actions::open(*w,p,i.position,o);
    check(card.open && card.choices.size()>=3 && card.choices[0].id==camp_actions::Use && card.choices[1].id==camp_actions::OtherPage,"listen comes before awakening");
    hill::use(*w,*z,p,i,out);check(hillSite.phase==hill::Sleeping && out.sounds.empty(),"ordinary interaction is quiet");
    i.homeRevision=hill::LoosenKeystone;i.pickupKey=hill::keystoneStamp(w->getSeed(),0,0,0);
    hill::use(*w,*z,p,i,out);check(hillSite.phase==hill::Sleeping,"wrong traveler");
    std::memcpy(i.homeOwner,p.m_legacySeal.data(),16);++i.pickupKey;hill::use(*w,*z,p,i,out);check(hillSite.phase==hill::Sleeping,"wrong stone");
    --i.pickupKey;p.m_entityData.position={65,45,22};hill::use(*w,*z,p,i,out);check(hillSite.phase==hill::Sleeping,"walked away");
    p.m_entityData.position={48,45,22};hill::use(*w,*z,p,i,out);check(hillSite.phase==hill::Stirring && !out.sounds.empty(),"chosen awakening");
    const auto count=out.sounds.size();hill::use(*w,*z,p,i,out);check(out.sounds.size()==count,"stale after waking");
    camp_actions::close();std::puts("PASS: quiet first touch, listening default, exact stone and traveler, walked away and deliberate awakening.");
}
