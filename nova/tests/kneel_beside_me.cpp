#include "cube/PartyDowned.h"
#include "cube/World.h"
#include "cube/Creature.h"
#include "cube/Interaction.h"
#include "cube/ServerUpdates.h"
#include "cube/WorldBlocks.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;
static void check(bool v,const char *m){if(!v){std::fprintf(stderr,"%s\n",m);std::exit(1);}}
int main(){
    auto w=std::make_unique<World>(nullptr,false);auto *r=new Region;w->m_regions[0][0]=r;auto *z=new Zone;r->m_zones[0][0]=z;
    auto make=[&](int id,int x){auto *c=new Creature(id);w->m_creatures[id]=c;auto &e=c->m_entityData;
        e.hp=25;e.hostilityType=HostilityPlayer;e.position={x,60,21};e.appearance.size={1,1,2};e.currentAbility=AbilityNone;return c;};
    auto *helper=make(11,60),*ally=make(12,63);ally->m_entityData.hp=0;ally->m_downState=downed::Down;ally->m_downSerial=6;ally->m_downBleedMs=20000;
    Interaction hold;hold.type=static_cast<InteractionType>(downed::ReviveHold);hold.position={12,0,0};hold.homeRevision=6;ServerUpdates out;
    downed::command(*w,*helper,hold,out);check(!ally->m_downReviver,"old fall ignored");
    hold.homeRevision=7;downed::command(*w,*helper,hold,out);check(ally->m_downReviver==11,"selected current fall");
    hold.position[2]=1;hold.homeRevision=6;downed::command(*w,*helper,hold,out);check(ally->m_downReviver==11,"stale release leaves current helper");
    hold.homeRevision=7;downed::command(*w,*helper,hold,out);check(!ally->m_downReviver,"standing ends current rescue");
    hold.position[2]=0;for(int h=18;h<26;++h)w->setBlock(61,60,h,solidCube,z);downed::command(*w,*helper,hold,out);
    check(!ally->m_downReviver,"intervening wall");std::puts("PASS: aid on the selected fall, stale and current release, and loss of sight.");
}
