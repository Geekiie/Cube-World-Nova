#pragma once
#include "cube/InnRooms.h"
#include "cube/WollayResidents.h"
#include "cube/World.h"
#include "cube/WorldBlocks.h"
#include "cube/Interaction.h"
#include "cube/ServerUpdates.h"
#include "cube/BytesIO.h"
#include "cube/TravelerIdentity.h"
#include "cube/CampTents.h"
#include "cube/HouseDoors.h"
#include <cmath>

namespace cube::wollay::inns {
constexpr int RequestRoom=0x494e5208,RoomReply=0x494e5209;
enum Answer { Booked=1, Full, ReturnedFare, PreviousRoom };
struct Night {
    unsigned book=0,number=0;
    int x=0,y=0,day=-1,checkout=-1,fee=0,preferred=0;
    bool sane() const {
        return book && number && x>=0 && x<0x1000000 && y>=0 && y<0x1000000 && day>=0 && checkout>=day &&
               static_cast<long long>(checkout)-day<=1 && fee>=0 && fee<=250 && preferred>=0 && preferred<=Rooms;
    }
};
struct Booking { Night night;int room=0,answer=0; };
struct GuestRoom { traveler::Seal guest{}; Booking entry;int z=0; };
inline bool current(const World &w,const Night &n) {
    return n.day>=0 && w.m_day>=n.day && (w.m_day<n.checkout || (w.m_day==n.checkout && w.m_time<10*3600000));
}
inline std::string doorKey(int x,int y){return "nova/inn/v2/door/"+std::to_string(x)+"/"+std::to_string(y);}
template<class T> bool readEntry(World &w,const std::string &key,T &value,bool &found) {
    BytesIO b;return w.m_database.readOptional(key,b,found) && (!found || (b.size()==sizeof(T) && b.take(value)));
}
template<class T> bool writeEntry(World &w,const std::string &key,const T &value) {
    return w.m_database.write(key,reinterpret_cast<const char*>(&value),sizeof(value));
}
inline bool sameRequest(const Night &a,const Night &b) {
    return a.book==b.book && a.number==b.number && a.x==b.x && a.y==b.y && a.day==b.day &&
           a.checkout==b.checkout && a.fee==b.fee && a.preferred==b.preferred;
}
inline Interaction bookingAction(const Night &n) {
    Interaction a;a.type=InteractionTalk;a.homeRevision=RequestRoom;a.position={n.x,n.y,n.day};
    a.pickupKey=n.number;a.item.modifier=n.book;a.item.formulaCategory=n.checkout;a.item.level=short(n.fee);
    a.unused12a=short(n.preferred);return a;
}
inline bool atDesk(World &w,Creature &p,const Night &n,TownPlan &town,long long &keeper) {
    auto *s=w.getRecord(n.x/2048,n.y/2048);
    if(!s || s->kind!=Region::Record::SceneryCity || int(s->center[0])!=n.x || int(s->center[1])!=n.y)return false;
    town=townPlan(s->seed,n.x,n.y,s->radius);
    if(!applies(town))return false;
    for(const auto &entry:w.m_creatures) {
        auto *c=entry.second;
        if(!c || c->m_entityData.hp<=0 || wardRole(*c)!=Keeper || c->m_entityData.questZone[0]!=n.x ||
           c->m_entityData.questZone[1]!=n.y || !w.interactionLine(p.sightPosition(),c->sightPosition(),6.f))continue;
        keeper=c->m_id;return true;
    }
    return false;
}
inline bool validBooking(const Booking &b) {
    return b.night.sane() && ((b.answer==Booked || b.answer==PreviousRoom)?
        b.room>=1 && b.room<=Rooms:(b.room==0 && (b.answer==Full || b.answer==ReturnedFare)));
}
inline bool reserve(World &w,Creature &p,const Night &n,const TownPlan *town,Booking &result) {
    const auto seal=traveler::hex(p.m_legacySeal.data());
    if(seal.empty() || !n.sane() || !w.m_database.isOpen())return false;
    const std::string key="nova/inn/v2/entry/"+seal+"/"+std::to_string(n.book)+"/"+std::to_string(n.number);
    bool found=false;Booking previous;
    if(!readEntry(w,key,previous,found))return false;
    if(found) {
        if(!validBooking(previous) || !sameRequest(n,previous.night))return false;
        result=previous;return true;
    }
    result={n,0,ReturnedFare};
    if(!town || town->cx!=n.x || town->cy!=n.y || !current(w,n) ||
       (!n.preferred && (n.day!=w.m_day || n.checkout!=static_cast<long long>(n.day)+(w.m_time>=7*3600000) || n.fee!=fee(*town))) || (n.preferred && n.fee))
        return writeEntry(w,key,result);
    const std::string oldKey="nova/inn/v2/old-slip/"+seal;
    if(n.preferred) {
        int used=0;if(!readEntry(w,oldKey,used,found))return false;
        if(found)return writeEntry(w,key,result);
    }
    result.answer=Full;
    std::string freeDoor;GuestRoom allocation;
    for(int i=0;i<Rooms;++i) {
        const int index=n.preferred?(n.preferred-1+i)%Rooms:i;
        const auto tile=at(rooms[index].bedX,8);
        const int x=wardX(*town,tile),y=wardY(*town,tile);
        Zone *z=w.zone(x/256,y/256);if(!z)continue;
        const Zone::Object *bed=nullptr;
        for(const auto &o:z->m_objects)if(o.type==StaticObjectBed && room(o.unused38)==index+1 &&
            int(o.position[0])==x && int(o.position[1])==y){bed=&o;break;}
        if(!bed)continue;
        const auto door=doorKey(x,y);GuestRoom held;
        if(!readEntry(w,door,held,found) || (found && (!validBooking(held.entry) || held.entry.room!=index+1)))return false;
        if(found && current(w,held.entry.night)) {
            if(held.guest==p.m_legacySeal) {
                result.room=held.entry.room;result.answer=PreviousRoom;
                // Report the original checkout as part of the existing booking only when it matches this night.
                if(held.entry.night.checkout!=n.checkout){result.room=0;result.answer=ReturnedFare;}
                return writeEntry(w,key,result);
            }
            continue;
        }
        if(freeDoor.empty() && !bed->occupantId) {
            freeDoor=door;allocation.guest=p.m_legacySeal;allocation.z=int(bed->position[2]);
            allocation.entry={n,index+1,Booked};
        }
    }
    if(freeDoor.empty())return writeEntry(w,key,result);
    result=allocation.entry;
    return w.m_database.writeAtomically([&](){
        return writeEntry(w,freeDoor,allocation) && writeEntry(w,key,result) &&
               (!n.preferred || writeEntry(w,oldKey,n.day));
    });
}
inline void request(World &w,Creature &p,const Interaction &a,ServerUpdates &out) {
    if(w.m_client || p.m_entityData.hostilityType!=HostilityPlayer || std::memcmp(a.homeOwner,p.m_legacySeal.data(),16))return;
    Night n{a.item.modifier,a.pickupKey,a.position[0],a.position[1],a.position[2],a.item.formulaCategory,a.item.level,a.unused12a};
    if(!n.sane())return;
    TownPlan town{};long long keeper=0;Booking b;
    const bool present=p.m_entityData.hp>0 && atDesk(w,p,n,town,keeper);
    if(!reserve(w,p,n,present?&town:nullptr,b))return;
    ServerUpdates::ScarPassage e{};e.reply=RoomReply;e.player=p.m_id;e.worldSeed=w.getSeed();e.anchor=keeper;
    e.depth=n.number;e.discoveries=n.book;e.layer=b.room;e.move=b.answer;out.scarPassages.push_back(e);
}
inline bool admitted(World &w,const Creature &p,const Zone::Object &bed) {
    GuestRoom held;bool found=false;
    return bed.type==StaticObjectBed && guestBed(bed.unused38) &&
           readEntry(w,doorKey(int(bed.position[0]),int(bed.position[1])),held,found) && found && validBooking(held.entry) &&
           current(w,held.entry.night) && held.guest==p.m_legacySeal && held.z==int(bed.position[2]) && held.entry.room==room(bed.unused38);
}
// Patch 737 (the player, 2026-12-10: "make it so you can't go into the rooms unless you buy one. Currently all the
// doors stay unlocked"): a guest room's door (HouseDoors.h GuestRoom) and the traveller at it: the room's bed (the
// guest bed straight behind the door, on its floor; null for any other door) and whether they stand on the bed's
// side of the door, inside the room, where anyone may let themselves out.
struct RoomDoor { const Zone::Object *bed=nullptr; bool inside=false; };
inline RoomDoor roomDoor(World &w,const Zone::ObjectState &door,const plasma::Vector<3,Fixed> &who) {
    RoomDoor r;
    if(!house_doors::is(door) || !(door.unused38&house_doors::GuestRoom)) return r;
    const int x=int(door.position[0]),y=int(door.position[1]);
    const bool alongX=(door.rotation&1)==0;       // the leaf lies along x: its room is before or behind it in y
    float best=1e9f;
    for(int zx=(x-12)/256;zx<=(x+12)/256;++zx) for(int zy=(y-12)/256;zy<=(y+12)/256;++zy) {
        Zone *z=w.zone(zx,zy);if(!z)continue;
        for(const auto &o:z->m_objects) {
            if(o.type!=StaticObjectBed || !guestBed(o.unused38))continue;
            const float dx=float(o.position[0]-door.position[0]),dy=float(o.position[1]-door.position[1]);
            const float across=alongX?dy:dx,along=alongX?dx:dy;
            if(std::fabs(float(o.position[2]-door.position[2]))>2.f || std::fabs(along)>3.5f ||
               std::fabs(across)<2.f || std::fabs(across)>11.f || dx*dx+dy*dy>=best)continue;
            best=dx*dx+dy*dy;r.bed=&o;
            r.inside=(alongX?float(who[1]-door.position[1]):float(who[0]-door.position[0]))*across>0.f;
        }
    }
    return r;
}
// The host's word on a traveller opening a door: a shut guest room door stays shut to anyone in the hall who does
// not hold that room tonight (the same book the bed asks, admitted above).
inline bool lockedTo(World &w,const Creature &p,const Zone::ObjectState &door) {
    if(!house_doors::is(door) || !(door.unused38&house_doors::GuestRoom))return false;
    if(door.active==StaticObjectInactive)return false;       // standing open: anyone may shut it
    const auto r=roomDoor(w,door,p.m_entityData.position);
    return !r.inside && (!r.bed || !admitted(w,p,*r.bed));
}
inline bool allSettled(World &w) {
    for(auto id:w.m_fieldTravelers) {
        auto *p=w.creatureByID(id);if(!p || p->m_entityData.hp<=0)continue;
        if(p->m_entityData.currentAbility!=AbilitySleep)return false;
        const auto &at=p->m_entityData.position;
        bool settled=false;
        // Near a zone boundary a wide bed can hold its guest in the adjoining zone.
        for(int x=(int(at[0])-4)/256;x<=(int(at[0])+4)/256 && !settled;++x)
            for(int y=(int(at[1])-4)/256;y<=(int(at[1])+4)/256 && !settled;++y) {
                auto *z=w.zone(x,y);if(!z)continue;
                for(const auto &o:z->m_objects)if(o.occupantId==id && (o.type==StaticObjectBed || o.type==StaticObjectSleepingMat ||
                    o.type==StaticObjectBeachTowel || camp_tents::sleepable(o)) &&
                    plasma::Vector<3,float>(o.position-at).squaredLength()<=16.f){settled=true;break;}
            }
        if(!settled)return false;
    }
    return true;
}
}
