#pragma once
#include "cube/World.h"
#include "cube/CreatureIds.h"
#include "cube/CampTents.h"
#include "cube/FurnitureModels.h"

namespace cube::rest_seat {
using Address=plasma::Vector<3,int>;
inline bool upright(const Zone::ObjectState &o){return o.type==StaticObjectStool || o.type==StaticObjectBench;}
inline bool usable(const Zone::ObjectState &o) {
    return upright(o) || o.type==StaticObjectBed || o.type==StaticObjectBeachTowel || o.type==StaticObjectSleepingMat || camp_tents::sleepable(o);
}
inline bool free(const Zone::ObjectState &o,const Creature &c) {
    const auto &e=c.m_entityData;
    return usable(o) && !o.occupantId && e.hp>0 && e.stunTime<=0 &&
           (e.currentAbility==AbilityNone || e.currentAbility==AbilitySit || e.currentAbility==AbilitySleep);
}
inline auto position(const World &w,const Zone::ObjectState &o,const Creature &c) {
    const float top=upright(o)?(w.m_livingGeography && w.m_marketTerritories>=7?furniture::top(o.type,o.size[0]):o.size[2]):
                               camp_tents::bedHeight(o);
    return o.position+plasma::Vector<3,Fixed>(0,0,Fixed(c.m_entityData.appearance.size[2]*.5f+top));
}
inline void settle(World &w,const Zone::ObjectState &o,const Address &id,Creature &c) {
    auto &e=c.m_entityData;c.m_seatAddress=id;
    e.position=position(w,o,c);e.velocity={0,0,0};
    e.rotation[2]=float((o.rotation+(upright(o)?2:0))*90);
    e.currentAbility=upright(o)?AbilitySit:AbilitySleep;
}
inline bool staying(World &w,const Zone::ObjectState &o,const Address &id,const Creature *c) {
    if(!c || !usable(o) || o.occupantId!=c->m_id)return false;
    const auto &e=c->m_entityData;
    if(e.hp<=0 || e.stunTime>0 || e.acceleration.squaredLength()>0 ||
       e.currentAbility!=(upright(o)?AbilitySit:AbilitySleep) || (!upright(o) && c->m_awakeMs>0))return false;
    if(e.hostilityType==HostilityPlayer && c->m_seatAddress!=id &&
       (!w.m_client || c==w.m_localPlayer || c->m_seatAddress[2]>=0))return false;
    return plasma::Vector<3,float>(e.position-position(w,o,*c)).squaredLength()<=16.f;
}
inline bool confirm(World &w,const Zone::ObjectState &o,const Address &id,Creature &p,unsigned now) {
    if(!usable(o) || p.m_seatRequest!=id || o.occupantId!=p.m_id)return false;
    p.m_seatRequest={-1,-1,-1};
    const auto &e=p.m_entityData;
    if(now-p.m_seatRequestedAt>3000 || e.hp<=0 || e.stunTime>0 || e.acceleration.squaredLength()>0 ||
       (e.currentAbility!=AbilityNone && e.currentAbility!=AbilitySit && e.currentAbility!=AbilitySleep) ||
       plasma::Vector<3,float>(e.position-position(w,o,p)).squaredLength()>16.f)return false;
    settle(w,o,id,p);return true;
}
}
