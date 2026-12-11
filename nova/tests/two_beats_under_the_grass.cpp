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
    Creature friendBody(8);friendBody.m_entityData=p.m_entityData;friendBody.m_legacySeal[0]=19;
    w->m_creatures[7]=&p;w->m_creatures[8]=&friendBody;
    i.homeRevision=hill::ListenAtHeart;i.pickupKey=hill::keystoneStamp(w->getSeed(),0,0,0);
    auto listen=[&](Creature &who){std::memcpy(i.homeOwner,who.m_legacySeal.data(),16);hill::use(*w,*z,who,i,out);};
    const unsigned base=hill::PulsePeriod-hill::heartClock(0,hillSite.x,hillSite.y);
    std::set<Zone*> changed;auto tick=[&](unsigned time,int ms){w->m_clock=int(base+time);hill::tick(*w,*z,ms,out,changed);};
    listen(p);listen(friendBody);tick(10,20);check(out.sounds.size()==1 && out.scarPassages.empty(),"one shared first pulse");
    p.m_entityData.position={63,45,22};tick(180,100);tick(660,20);
    check(out.sounds.size()==2 && out.scarPassages.size()==1 && out.scarPassages.back().player==8 && hillSite.phase==hill::Sleeping,"only the listener who stayed");
    p.m_entityData.position={48,45,22};listen(p);tick(2*hill::PulsePeriod+660,20);check(out.scarPassages.size()==1,"late second pulse alone");
    tick(3*hill::PulsePeriod+10,20);tick(3*hill::PulsePeriod+800,700);tick(4*hill::PulsePeriod+660,20);
    check(out.scarPassages.size()==1,"missed observation");tick(5*hill::PulsePeriod+10,20);tick(5*hill::PulsePeriod+660,20);
    check(out.scarPassages.size()==2 && out.scarPassages.back().player==7,"fresh pair");
    listen(p);i.homeRevision=hill::LoosenKeystone;hill::use(*w,*z,p,i,out);check(hillSite.listeners.empty() && hillSite.phase==hill::Stirring,"awakening ends listening");
    w->m_creatures.clear();std::puts("PASS: two physical beats, shared audio, walking away, a missed beat, individual receipts and awakening.");
}
