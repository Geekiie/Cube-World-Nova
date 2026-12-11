struct SupperStop { WardPoint stand,look; bool stool; };
constexpr SupperStop supperStops[]={
    {{46,48},{48,48},true},{{54,48},{52,48},true},
    {{37,43},{35,44},false},{{40,51},{37,52},false},
    {{53,41},{51,41},false},{{47,41},{53,41},false},
    {{40,41},{40,40},false},{{46,52},{43,54},false}
};
// Patch 732 (the player, 2026-12-10, of a guest in the inn: "I found an npc that's stuck and he keeps doing this turn
// jittering and bugging out"): in a revision-7 inn (InnRooms.h) two of the old places no longer fit the room.
// Place 3 stood at the old counter, which is the second table's corner since 2.2.11, so its guest pushed into
// the table for good; place 6 faced the bare wall where the 2.2.221 desk stood, and place 7 the shelf that is
// now the key cabinet. There a guest takes a stool at the second table (3 and 6) or stands at the front desk (7).
constexpr SupperStop innSupperStops[]={
    {{46,48},{48,48},true},{{54,48},{52,48},true},
    {{37,43},{35,44},false},{{37,50},{39,50},true},
    {{53,41},{51,41},false},{{47,41},{53,41},false},
    {{45,50},{43,50},true},{{46,53},{45,56},false}
};
static const SupperStop &supperStop(const TownPlan &p,int i) {
    return inns::applies(p)?innSupperStops[i]:supperStops[i];
}
static Zone::Object *supperStool(Zone &zone,const TownPlan &p,WardPoint stool) {
    const int x=wardX(p,stool),y=wardY(p,stool);
    for(auto &o:zone.m_objects)
        if(o.type==StaticObjectStool && int(o.position[0])==x && int(o.position[1])==y)return &o;
    return nullptr;
}
static Zone *supperZone(World &w,const TownPlan &p,int i) {
    return w.zone(wardX(p,supperStop(p,i).look)/256,wardY(p,supperStop(p,i).look)/256);
}
static void markStool(ServerUpdates &out,Zone &zone,Zone::Object &o,long long id) {
    o.occupantId=id;
    const int index=int(&o-zone.m_objects.data());
    out.objects.emplace_back(plasma::Vector<3,int>{zone.m_position[0],zone.m_position[1],index},o);
}
static void leaveSupper(World &w,Creature &c,const TownPlan &p,ServerUpdates &out) {
    const int i=c.m_supperPlace;
    if(i<0)return;
    c.m_supperPlace=-1;
    if(auto *zone=supperZone(w,p,i)) {
        if(zone->m_supperClaims[i]==c.m_id)zone->m_supperClaims[i]=0;
        if(supperStop(p,i).stool) {
            auto *o=supperStool(*zone,p,supperStop(p,i).look);
            if(o && o->occupantId==c.m_id) {
                markStool(out,*zone,*o,0);
                if(c.m_entityData.currentAbility==AbilitySit)c.m_entityData.currentAbility=AbilityNone;
            }
        }
    }
}
static bool supperPlaceFree(World &w,Creature &c,const TownPlan &p,int i) {
    auto *zone=supperZone(w,p,i);
    if(!zone)return false;
    long long &id=zone->m_supperClaims[i];
    if(id && id!=c.m_id) {
        auto *other=w.creatureByID(id);
        if(other && other->m_entityData.hp>0 && other->m_supperPlace==i &&
           other->m_entityData.questZone[0]==p.cx && other->m_entityData.questZone[1]==p.cy)return false;
        id=0;
    }
    if(supperStop(p,i).stool) {
        auto *o=supperStool(*zone,p,supperStop(p,i).look);
        if(!o || (o->occupantId && o->occupantId!=c.m_id))return false;
    }
    return true;
}
static int claimSupper(World &w,Creature &c,const TownPlan &p,WardRole role,ServerUpdates &out) {
    if(c.m_supperPlace>=0 && supperPlaceFree(w,c,p,c.m_supperPlace)) {
        supperZone(w,p,c.m_supperPlace)->m_supperClaims[c.m_supperPlace]=c.m_id;
        return c.m_supperPlace;
    }
    leaveSupper(w,c,p,out);
    int first=role==Baker?0:role==Smith?1:role==Scout?2:role==Merchant?3:role==Wayfarer?4:
              role==PitPorter?5:role==Apprentice?6:7;
    for(int n=0;n<8;++n) {
        const int i=(first+n)%8;
        if(!supperPlaceFree(w,c,p,i))continue;
        supperZone(w,p,i)->m_supperClaims[i]=c.m_id;
        c.m_supperPlace=i;
        return i;
    }
    return -1;
}
static bool alreadySeated(World &w,Creature &c,const TownPlan &p,int i) {
    if(i<0 || !supperStop(p,i).stool)return false;
    auto *zone=supperZone(w,p,i);
    auto *o=zone?supperStool(*zone,p,supperStop(p,i).look):nullptr;
    return o && o->occupantId==c.m_id;
}
static void settleForSupper(World &w,Creature &c,const TownPlan &p,int base,int i,ServerUpdates &out) {
    auto *zone=supperZone(w,p,i);
    if(!zone)return;
    if(supperStop(p,i).stool) {
        auto *o=supperStool(*zone,p,supperStop(p,i).look);
        if(o && !o->occupantId && beside(c.m_entityData.position,o->position,3.8f))
            markStool(out,*zone,*o,c.m_id);
    } else {
        const auto to=place(p,base,supperStop(p,i).look)-c.m_entityData.position;
        c.m_entityData.rotation[2]=std::atan2(-float(to[0]),float(to[1]))*57.29578f;
    }
}
