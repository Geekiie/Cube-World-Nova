#pragma once
#include "cube/BytesIO.h"
#include "cube/World.h"
#include "cube/Zone.h"

namespace cube {
// Publish a one-time pickup only after its final position and the claim are durable.
// On a previous claim, claimed is true and no new item or packet is needed.
inline bool leaveClaimedDrop(World &w,const std::string &key,const Item &item,
                            const plasma::Vector<3,Fixed> &at,float rotation,const Creature *owner,
                            bool restOnGround,bool &claimed,std::set<Zone*> &changed,int intervalDays=0) {
    std::set<Zone*> staged;
    bool already=false,wasDirty=false;
    const bool saved=w.m_database.writeAtomically([&] {
        BytesIO flag;
        if(!w.m_database.readOptional(key,flag,already)) return false;
        if(already && intervalDays>0) {
            int previous=-1;
            if(flag.size()!=sizeof(previous))return false;
            flag.read(&previous,sizeof(previous));
            if(previous<0)return false;
            already=static_cast<long long>(w.m_day)-previous<intervalDays;
        }
        if(already)return true;
        w.dropReservedItem(item,at,rotation,1.f,&staged,owner,restOnGround);
        if(staged.empty()) return false;
        Zone *zone=*staged.begin();
        wasDirty=zone->m_modified;
        zone->m_modified=true;
        const int value=intervalDays>0?w.m_day:1;
        return w.saveZone(zone) && w.m_database.write(key,reinterpret_cast<const char*>(&value),sizeof(value));
    });
    if(!saved) {
        if(!staged.empty()) {
            Zone *zone=*staged.begin();
            zone->m_items.pop_back();
            zone->m_modified=wasDirty;
        }
        return false;
    }
    claimed=true;
    if(already) return false;
    changed.insert(*staged.begin());
    return true;
}
}
