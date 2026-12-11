#pragma once
// A townsperson the traveler talks to stops, turns to face them and stays put for the
// conversation (2.2.8). Host-authoritative: World::update receives InteractionTalk and the
// creature loop skips the behaviour and path step while the hold lasts, so every peer sees
// the same still figure. The route resumes from where the walker stood: behaviours keep
// their own state, the path is kept, and the held milliseconds are simply not simulated.
#include "cube/Creature.h"
#include "cube/World.h"
#include <algorithm>
#include <cmath>

namespace cube { namespace talkhold {
// Each Talk press keeps them for this long (covers the two or three bubbles of that turn and
// a few seconds after); talking on never holds anyone past MaxMs. A topic chosen in the
// conversation menu (InteractionTalkHold) starts the count again, so a person answering
// questions stays put while asked and walks on a few seconds after the last one.
constexpr int TurnMs=10000, MaxMs=20000;
constexpr float LeaveDistance=6.f;

inline void begin(Creature &npc,const Creature &traveler,bool chosen=false) {
    const auto &e=npc.m_entityData;
    if(e.hostilityType!=HostilityFriendlyNpc || npc.m_opponentId || !npc.m_aggro.empty() || e.hp<=0)return;
    if(chosen || npc.m_talkHoldMs<=0 || npc.m_talkHoldWith!=traveler.m_id)npc.m_talkHoldAge=0;
    npc.m_talkWithNeighbour=false;
    npc.m_talkHoldWith=traveler.m_id;
    npc.m_talkHoldMs=(std::max)(0,(std::min)(TurnMs,MaxMs-npc.m_talkHoldAge));
}
inline void release(Creature &npc) {npc.m_talkHoldMs=0;npc.m_talkHoldAge=0;npc.m_talkHoldWith=0;npc.m_talkWithNeighbour=false;}
inline void pair(Creature &a,Creature &b,int ms) {
    for(Creature *c:{&a,&b}) {
        c->m_talkHoldWith=c==&a ? b.m_id : a.m_id;
        c->m_talkHoldMs=ms;
        c->m_talkHoldAge=0;
        c->m_talkWithNeighbour=true;
    }
}
// Host, every update: true while the creature is held (behaviour and path step skipped).
inline bool tick(World &w,Creature &npc,int ms) {
    if(npc.m_talkHoldMs<=0)return false;
    npc.m_talkHoldMs-=ms;npc.m_talkHoldAge+=ms;
    const Creature *traveler=w.creatureByID(npc.m_talkHoldWith);
    auto &e=npc.m_entityData;
    const bool interrupted=npc.m_talkWithNeighbour && (!traveler || !traveler->m_talkWithNeighbour ||
        traveler->m_talkHoldWith!=npc.m_id || npc.m_streetActive || e.stunTime>0 ||
        (e.currentAbility!=AbilityNone && e.currentAbility!=AbilitySit));
    if(npc.m_talkHoldMs<=0 || (!npc.m_talkWithNeighbour && npc.m_talkHoldAge>=MaxMs) ||
       interrupted || !traveler || traveler->m_entityData.hp<=0 ||
       npc.m_opponentId || !npc.m_aggro.empty() || e.hp<=0) {release(npc);return false;}
    const plasma::Vector<3,float> toward(traveler->m_entityData.position-e.position);
    if(toward[0]*toward[0]+toward[1]*toward[1]>LeaveDistance*LeaveDistance ||
       std::abs(toward[2])>LeaveDistance) {release(npc);return false;}
    e.velocity[0]=e.velocity[1]=0.f;
    e.acceleration[0]=e.acceleration[1]=0.f;
    e.setToggles((1<<CreatureToggleFaceAim),false);
    if(e.currentAbility!=AbilitySit && toward[0]*toward[0]+toward[1]*toward[1]>.04f)
        e.rotation[2]=std::atan2(-toward[0],toward[1])*57.29578f;
    return true;
}
} }
