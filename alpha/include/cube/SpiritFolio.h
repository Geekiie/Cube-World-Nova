#pragma once
#include "cube/WeaponSpirits.h"
#include <climits>
#include "cube/TravelerIdentity.h"
#include "cube/World.h"
#include "cube/ServerUpdates.h"
#include "cube/Creature.h"
namespace cube::spirit_folio {
constexpr int Page=0x564f4943,Voices=spirits::Count,All=(1<<Voices)-1;
struct Moment {int x=0,y=0,z=0,day=-1;};
struct Book {
    unsigned format=0x564f4931;
    int heard[2]{},last[2]{-1,-1};
    Moment moments[2][Voices]{};
};
inline bool valid(const Moment &m){return m.day>=0 && m.x>=0 && m.y>=0 && m.x<BlocksPerWorld && m.y<BlocksPerWorld;}
inline bool read(Database &db,const std::string &key,Book &b) {
    BytesIO data;bool found=false;
    if(key.empty() || !db.readOptional(key,data,found))return false;
    if(!found){b=Book{};return true;}
    Book old;if(data.size()!=sizeof(old))return false;data.read(&old,sizeof(old));
    if(old.format!=Book{}.format || (old.heard[1]&~old.heard[0]))return false;
    for(int v=0;v<2;++v) {
        if(old.heard[v]<0 || old.heard[v]>All || (old.heard[v]?
            old.last[v]<0 || old.last[v]>=Voices || !(old.heard[v]&(1<<old.last[v])):old.last[v]!=-1))return false;
        for(int i=0;i<Voices;++i)if((old.heard[v]&(1<<i)) && !valid(old.moments[v][i]))return false;
    }
    b=old;return true;
}
inline void page(World &w,Creature &p,const Book &b,int choir,int voice,ServerUpdates &out) {
    const auto &at=b.moments[choir][voice];ServerUpdates::ScarPassage e{};
    e.reply=Page;e.player=p.m_id;e.worldSeed=w.getSeed();e.discoveries=traveler::stamp(p.m_legacySeal.data());
    e.depth=at.day;e.position={at.x,at.y,at.z};e.layer=voice;e.deepest=choir;e.archiveDone=b.heard[choir];
    e.move=e.archiveDone==All && b.last[choir]==voice;out.scarPassages.push_back(e);
}
inline std::string key(const Creature &p){return traveler::key("nova/kindred-voices/v1/",p.m_legacySeal.data());}
inline void hear(World &w,Creature &p,int voice,bool unfolded,ServerUpdates &out) {
    if(voice<0 || voice>=Voices)return;
    const auto address=key(p);Book b;if(!read(w.m_database,address,b))return;
    const auto &pos=p.m_entityData.position;const Moment at{int(pos[0]),int(pos[1]),int(pos[2]),w.m_day};
    if(!valid(at))return;
    bool added[2]{};
    for(int v=0;v<=(unfolded?1:0);++v)if(!(b.heard[v]&(1<<voice))) {
        b.heard[v]|=1<<voice;b.last[v]=voice;b.moments[v][voice]=at;added[v]=true;
    }
    if(!(added[0] || added[1]) || !w.m_database.write(address,reinterpret_cast<const char*>(&b),sizeof(b)))return;
    for(int v=0;v<2;++v)if(added[v])page(w,p,b,v,voice,out);
}
inline void restore(World &w,Creature &p,ServerUpdates &out) {
    unsigned realm=traveler::stamp(p.m_legacySeal.data())^unsigned(w.getSeed());
    for(char c:w.getName())realm=(realm^static_cast<unsigned char>(c))*16777619u;
    if(!realm)realm=1;
    if(p.m_spiritFolioRealm==realm || p.m_legacySeal==traveler::Seal{})return;
    Book b;if(!read(w.m_database,key(p),b))return;
    for(int v=0;v<2;++v)for(int i=0;i<Voices;++i)if(b.heard[v]&(1<<i))page(w,p,b,v,i,out);
    p.m_spiritFolioRealm=realm;
}
inline bool addressed(World &w,Creature &p,const ServerUpdates::ScarPassage &e) {
    return e.reply==Page && e.player==p.m_id && e.worldSeed==w.getSeed() && p.m_legacySeal!=traveler::Seal{} &&
        e.discoveries==traveler::stamp(p.m_legacySeal.data()) && e.deepest>=0 && e.deepest<=1 && e.layer>=0 && e.layer<Voices &&
        e.archiveDone>0 && e.archiveDone<=All && (e.archiveDone&(1<<e.layer)) && e.depth>=0 && e.depth<=INT_MAX &&
        valid({int(e.position[0]),int(e.position[1]),int(e.position[2]),int(e.depth)});
}
}
