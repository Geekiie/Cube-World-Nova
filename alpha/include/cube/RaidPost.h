#pragma once
#include "cube/World.h"
#include "cube/WorldBlocks.h"
#include "cube/ServerUpdates.h"
#include "cube/TravelerIdentity.h"
#include "cube/TownRaids.h"
#include "cube/Interaction.h"
#include <array>
#include <map>
#include <memory>

namespace cube::raids {
struct Threat { int magic=0x31525448,until=-1,started=-1000,relieved=-1; };
constexpr int ReadWord=0x54570102;
struct Visit {
    int x=0,y=0,seed=0,start=-1,yardX=0,yardY=0,relieved=-1,finished=0;
    bool valid() const {
        return start>=0 && x>=0 && y>=0 && x<0x1000000 && y<0x1000000 &&
               yardX>=0 && yardY>=0 && yardX<0x1000000 && yardY<0x1000000 && (finished==0 || finished==1);
    }
};
struct Post {
    unsigned version=1,count=0;std::array<Visit,8> pages{};
    bool valid() const {
        if(version!=1 || count>pages.size())return false;
        for(unsigned i=0;i<count;++i)if(!pages[i].valid())return false;
        return true;
    }
};
struct CampRoll {
    int start=-1,x=0,y=0,z=0,level=1,fallen=0,helped=0;
    bool valid() const {return start>=0 && x>=0 && y>=0 && x<0x1000000 && y<0x1000000 &&
        z>0 && level>=1 && level<=32765 && fallen>=0 && fallen<=7 && (helped==0 || helped==1);}
};
struct FenceWork {int start=-1;unsigned posts=0;};
struct Records {
    std::map<std::string,FenceWork> fences;
    std::map<std::string,CampRoll> camps;
    std::map<std::string,std::pair<int,Threat>> threats;
    std::map<std::string,Post> post;
};
inline Records &records(World &w) {
    if(!w.m_raidRecords)w.m_raidRecords=std::make_shared<Records>();
    return *w.m_raidRecords;
}
inline std::string fenceKey(int x,int y) {return "nova/towns/v1/fence/"+std::to_string(x)+"/"+std::to_string(y);}
inline FenceWork *fence(World &w,int x,int y) {
    auto &cache=records(w).fences;const auto key=fenceKey(x,y);
    auto i=cache.find(key);if(i!=cache.end())return &i->second;
    BytesIO b;bool found=false;FenceWork record;
    if(!w.m_database.readOptional(key,b,found) || (found && (b.size()!=sizeof(record) || !b.take(record) ||
       record.start<0 || record.posts>=8192u)))return nullptr;
    if(cache.size()>=64)cache.clear();
    return &cache.emplace(key,record).first->second;
}
inline bool brace(World &w,int x,int y,int start,int slot) {
    if(slot<0 || slot>=13 || start<0)return false;
    auto *old=fence(w,x,y);if(!old || old->start>start)return false;
    FenceWork next=old->start==start?*old:FenceWork{start,0};
    if(next.posts&(1u<<slot))return false;
    next.posts|=1u<<slot;
    if(!w.m_database.write(fenceKey(x,y),reinterpret_cast<const char*>(&next),sizeof(next)))return false;
    *old=next;return true;
}
inline std::string address(const Creature &p){return traveler::key("nova/towns/v2/raid-post/",p.m_legacySeal.data());}
inline Post *read(World &w,const std::string &key) {
    if(key.empty() || !w.m_database.isOpen())return nullptr;
    auto &cache=records(w).post;auto hit=cache.find(key);if(hit!=cache.end())return &hit->second;
    BytesIO b;bool found=false;Post p;
    if(!w.m_database.readOptional(key,b,found) || (found && (b.size()!=sizeof(p) || !b.take(p) || !p.valid())))return nullptr;
    if(cache.size()>=64)cache.clear();
    return &cache.emplace(key,p).first->second;
}
inline bool keep(World &w,const std::string &key,Post &old,const Post &next) {
    if(!w.m_database.write(key,reinterpret_cast<const char*>(&next),sizeof(next)))return false;
    old=next;return true;
}
inline bool surface(World &w,const Creature &p) {
    const auto &at=p.m_entityData.position;const int x=int(at[0]),y=int(at[1]);
    if(x<0 || y<0)return false;
    const Zone *z=w.zone(x/256,y/256);if(!z)return false;
    const auto &f=z->m_fields[(y%256)*256+x%256];
    for(int i=f.m_size-1;i>=0;--i)if(f.m_blocks[i].isSolid())
        return std::abs(static_cast<long long>(int(at[2]))-f.m_baseZ-i)<=25;
    return false;
}
inline float distance2(const Creature &p,int x,int y) {
    const float dx=float(p.m_entityData.position[0]-Fixed(x)),dy=float(p.m_entityData.position[1]-Fixed(y));
    return dx*dx+dy*dy;
}
inline void witness(World &w,const Creature &p,Visit v,float radius) {
    if(!v.valid() || p.m_entityData.hostilityType!=HostilityPlayer || p.m_entityData.hp<=0 ||
       w.m_day<v.start || static_cast<long long>(w.m_day)-v.start>=WordDays ||
       distance2(p,v.x,v.y)>(radius+145.f)*(radius+145.f) || !surface(w,p))return;
    const auto key=address(p);auto *book=read(w,key);if(!book)return;
    Post next=*book;
    for(unsigned i=0;i<next.count;++i) {
        auto &old=next.pages[i];
        if(old.x!=v.x || old.y!=v.y || old.start!=v.start)continue;
        if(old.relieved!=v.relieved){old.relieved=v.relieved;keep(w,key,*book,next);}
        return;
    }
    unsigned place=next.count;
    if(place<next.pages.size())++next.count;
    else {
        place=0;
        for(unsigned i=1;i<next.count;++i) {
            const auto &a=next.pages[i],&b=next.pages[place];
            if(a.finished>b.finished || (a.finished==b.finished && a.start<b.start))place=i;
        }
    }
    next.pages[place]=v;keep(w,key,*book,next);
}
inline bool sameVisit(const Visit &v,int x,int y,int start,int seed) {
    return v.x==x && v.y==y && v.start==start && v.seed==seed;
}
template<class Relief>
void deliver(World &w,const Creature &p,ServerUpdates &out,Relief relief) {
    if(p.m_entityData.hostilityType!=HostilityPlayer || p.m_entityData.hp<=0)return;
    const auto key=address(p);auto *book=read(w,key);if(!book)return;
    for(unsigned i=0;i<book->count;++i) {
        const auto v=book->pages[i];const auto days=static_cast<long long>(w.m_day)-v.start;
        if(v.finished || days<WordDays)continue;
        const bool nearby=distance2(p,v.x,v.y)<700.f*700.f;
        if(nearby && (distance2(p,v.yardX,v.yardY)>24.f*24.f || !surface(w,p)))continue;
        if(nearby) {
            Post next=*book;next.pages[i].finished=1;keep(w,key,*book,next);continue;
        }
        const auto threat=relief(v.x,v.y);
        ServerUpdates::ScarPassage e{};e.player=p.m_id;e.worldSeed=w.getSeed();e.reply=TownWord;
        e.position={Fixed(v.x),Fixed(v.y),Fixed(0)};e.anchor=static_cast<long long>(unsigned(v.seed));
        e.depth=v.start;e.layer=ReadWord;e.move=(threat.started==v.start?threat.relieved:v.relieved)>=v.start?1:0;
        out.scarPassages.push_back(e);return;
    }
}
inline Interaction receipt(const ServerUpdates::ScarPassage &word) {
    Interaction a;a.type=InteractionTalk;a.homeRevision=ReadWord;
    a.position={int(word.position[0]),int(word.position[1]),int(word.depth)};a.item.modifier=unsigned(word.anchor);return a;
}
inline void receive(World &w,const Creature &p,const Interaction &a) {
    if(w.m_client || p.m_entityData.hostilityType!=HostilityPlayer || std::memcmp(a.homeOwner,p.m_legacySeal.data(),16))return;
    const auto key=address(p);auto *book=read(w,key);if(!book)return;
    Post next=*book;
    for(unsigned i=0;i<next.count;++i) {
        auto &v=next.pages[i];
        if(!v.finished && static_cast<long long>(w.m_day)-v.start>=WordDays &&
           sameVisit(v,a.position[0],a.position[1],a.position[2],int(a.item.modifier))) {
            v.finished=1;keep(w,key,*book,next);return;
        }
    }
}
}
