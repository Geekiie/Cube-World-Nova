#include "cube/PartyDowned.h"
#include "cube/World.h"
#include "cube/Creature.h"
#include "cube/Interaction.h"
#include "cube/ServerUpdates.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;
static void check(bool v,const char *m){if(!v){std::fprintf(stderr,"%s\n",m);std::exit(1);}}
int main(){
    auto w=std::make_unique<World>(nullptr,false);Creature a(52);auto &e=a.m_entityData;e.hp=0;e.hostilityType=HostilityPlayer;
    a.m_downState=downed::Down;a.m_downSerial=31;a.m_downBleedMs=19000;ServerUpdates out;
    Interaction choice;choice.type=static_cast<InteractionType>(downed::GiveIn);choice.position={52,0,0};choice.homeRevision=31;
    downed::command(*w,a,choice,out);check(a.m_downState==downed::Down,"earlier fall");choice.homeRevision=32;choice.position[0]=16;
    downed::command(*w,a,choice,out);check(a.m_downState==downed::Down,"other ally");choice.position[0]=52;a.m_downReviver=72;
    downed::command(*w,a,choice,out);check(a.m_downState==downed::Down && a.m_downReviver==72,"help in progress");a.m_downReviver=0;
    downed::command(*w,a,choice,out);check(a.m_downState==downed::Out && !a.m_downBleedMs,"confirmed current fall");
    std::puts("PASS: prior fall, different traveler and active help refuse giving in; the matching unanswered fall ends on confirmation.");
}
