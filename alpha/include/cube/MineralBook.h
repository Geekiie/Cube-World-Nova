#pragma once
#include "cube/OreBlocks.h"
#include <climits>
#include "cube/TravelerIdentity.h"
#include "cube/Creature.h"
#include "cube/World.h"
#include "cube/ServerUpdates.h"

namespace cube::mineral_book {
constexpr int Page=0x4d494e50;
struct Sample {int x=0,y=0,z=0,day=0;};
struct Book {
    unsigned format=0x4d494e31,mask=0;
    int last=-1;
    Sample samples[ore_blocks::KindCount]{};
};
inline bool valid(const Sample &s) {
    return s.day>=0 && s.x>=0 && s.y>=0 && s.x<16777216 && s.y<16777216;
}
inline std::string key(const Creature &p){return traveler::key("nova/field-minerals/v1/",p.m_legacySeal.data());}
inline bool read(Database &db,const std::string &key,Book &book) {
    BytesIO bytes;bool found=false;
    if(key.empty() || !db.readOptional(key,bytes,found))return false;
    if(!found){book=Book{};return true;}
    Book file;if(bytes.size()!=sizeof(file))return false;
    bytes.read(&file,sizeof(file));
    if(file.format!=Book{}.format || file.mask>=(1u<<ore_blocks::KindCount))return false;
    if(file.last<0 || file.last>=ore_blocks::KindCount || !(file.mask&(1u<<file.last)))return false;
    for(int i=0;i<ore_blocks::KindCount;++i)if((file.mask&(1u<<i)) && !valid(file.samples[i]))return false;
    book=file;return true;
}
// The caller writes the opening in the rock in this same transaction.
inline bool record(Database &db,const Creature &p,int kind,const Sample &at,Book &book,bool &fresh) {
    fresh=false;if(p.m_legacySeal==traveler::Seal{})return true;
    if(kind<0 || kind>=ore_blocks::KindCount || !valid(at))return false;
    const std::string address=key(p);if(!read(db,address,book))return false;
    if(book.mask&(1u<<kind))return true;
    book.mask|=1u<<kind;book.samples[kind]=at;book.last=kind;
    fresh=db.write(address,reinterpret_cast<const char*>(&book),sizeof(book));return fresh;
}
inline ServerUpdates::ScarPassage page(World &w,const Creature &p,const Book &b,int kind) {
    const auto &s=b.samples[kind];ServerUpdates::ScarPassage e{};
    e.reply=Page;e.worldSeed=w.getSeed();e.player=p.m_id;e.discoveries=traveler::stamp(p.m_legacySeal.data());
    e.layer=kind;e.position={s.x,s.y,s.z};e.depth=s.day;e.archiveDone=int(b.mask);e.move=(b.mask==(1u<<ore_blocks::KindCount)-1 && b.last==kind)?1:0;return e;
}
inline void restore(World &w,Creature &p,ServerUpdates &out) {
    unsigned realm=traveler::stamp(p.m_legacySeal.data())^unsigned(w.getSeed());
    for(char c:w.getName())realm=(realm^static_cast<unsigned char>(c))*16777619u;
    if(!realm)realm=1;
    if(p.m_mineralBookRealm==realm || p.m_legacySeal==traveler::Seal{})return;
    Book b;if(!read(w.m_database,key(p),b))return;
    for(int i=0;i<ore_blocks::KindCount;++i)if(b.mask&(1u<<i))out.scarPassages.push_back(page(w,p,b,i));
    p.m_mineralBookRealm=realm;
}
inline bool addressed(const ServerUpdates::ScarPassage &e,World &w,const Creature &p) {
    return e.reply==Page && e.player==p.m_id && e.worldSeed==w.getSeed() && p.m_legacySeal!=traveler::Seal{} &&
        e.discoveries==traveler::stamp(p.m_legacySeal.data()) && e.depth>=0 && e.depth<=INT_MAX &&
        e.layer>=0 && e.layer<ore_blocks::KindCount && e.archiveDone>0 && e.archiveDone<(1<<ore_blocks::KindCount) &&
        (e.archiveDone&(1<<e.layer)) && valid({int(e.position[0]),int(e.position[1]),int(e.position[2]),int(e.depth)});
}
}
