#pragma once
#include "cube/BankCatchLog.h"
#include "cube/TravelerIdentity.h"
#include "cube/WollayAngling.h"
#include "cube/ServerUpdates.h"
#include "cube/World.h"
#include <map>
#include <mutex>
#include <random>

namespace cube::angler_book {
constexpr int IndexNotice = 0x31485346;
constexpr int ReleaseIndex=0x524c4901,ReleasePage=0x524c5001;
constexpr short ReadRelease=0x4652;
struct Index { long long realm=0; int latest=0, version=1; };
static_assert(sizeof(Index)==16);
inline bool index(Database &db,const std::string &name,Index &out) {
    BytesIO data;
    bool found=false;
    if (name.empty() || !db.readOptional(name,data,found)) return false;
    if (!found) return true;
    if (data.size()!=sizeof(out)) return false;
    data.read(&out,sizeof(out));
    return out.version==1 && out.realm>0 && out.latest>0;
}
inline std::string ownerKey(const Creature &angler,bool released=false) {
    return traveler::key(released?"nova/angling/released/1/":"nova/angling/book/1/",angler.m_legacySeal.data());
}
// 2.2.14 (freezes): offerOnJoin runs for every traveler every 30 s on the host's frame; its read of the
// world database waited in SQLite's busy handler while a zone save held the file (up to 2 s on a slow
// disk). The index is kept per owner once read; record() is the only writer and refreshes it.
inline std::mutex &knownLock() { static std::mutex m; return m; }
inline std::map<std::string,Index> &known() { static std::map<std::string,Index> m; return m; }
// The caller commits this page with the fish's spawn and the pickup beneath the hand.
inline bool record(Database &db,const Creature &angler,const Zone::ZoneItem &fish,Index &book,bool released=false) {
    const auto name=ownerKey(angler,released);
    if (!index(db,name,book) || book.latest==(std::numeric_limits<int>::max)()) return false;
    if (!book.realm) {
        std::random_device random;
        book.realm=(static_cast<long long>(random()&0x7fffffffu)<<32)|random();
        if (!book.realm) book.realm=1;
    }
    const auto page=bank_catch::at(fish,bank_catch::LandFish);
    {
        // The caller's group may still roll back: forget the owner, the next offer reads the file.
        std::lock_guard<std::mutex> hold(knownLock());
        known().clear();
    }
    return db.write(bank_catch::entry(name,++book.latest),reinterpret_cast<const char*>(&page),sizeof(page))
        && db.write(name,reinterpret_cast<const char*>(&book),sizeof(book));
}
inline void notice(World &world,const Creature &angler,const Index &book,ServerUpdates &updates,bool released=false) {
    if (!book.latest) return;
    ServerUpdates::ScarPassage e{};
    e.player=angler.m_id; e.worldSeed=world.getSeed(); e.reply=released?ReleaseIndex:IndexNotice;
    e.depth=book.realm; e.archiveDone=book.latest; e.discoveries=traveler::stamp(angler.m_legacySeal.data());
    updates.scarPassages.push_back(e);
}
inline bool offerBook(World &world,const Creature &angler,ServerUpdates &updates,bool released) {
    Index book;
    const auto name=ownerKey(angler,released);
    const auto memo=std::to_string(world.getSeed())+"|"+world.getName()+"|"+name;
    bool cached=false;
    {
        std::lock_guard<std::mutex> hold(knownLock());
        auto at=known().find(memo);
        if(at!=known().end()){book=at->second;cached=true;}
    }
    if (!cached) {
        if (!index(world.m_database,name,book)) return false;
        std::lock_guard<std::mutex> hold(knownLock());
        if(known().size()>256)known().clear();
        known()[memo]=book;
    }
    notice(world,angler,book,updates,released);
    return true;
}
inline bool offerOnJoin(World &world,const Creature &angler,ServerUpdates &updates) {
    const bool catches=offerBook(world,angler,updates,false);
    return offerBook(world,angler,updates,true) && catches;
}
inline long long datedGrade(int day,int rarity) {
    return (static_cast<long long>(static_cast<unsigned char>(rarity))<<32)|static_cast<unsigned>(day);
}
inline int catchGrade(long long stamp){return int(static_cast<unsigned long long>(stamp)>>32);}
inline void sendPage(World &world,const Creature &angler,const Interaction &request,ServerUpdates &updates) {
    if (memcmp(request.homeOwner,angler.m_legacySeal.data(),sizeof(request.homeOwner))) return;
    const bool released=request.unused12a==ReadRelease;
    const auto name=ownerKey(angler,released);
    Index book;
    if (!index(world.m_database,name,book)) return;
    const int number=request.homeRevision;
    const auto realm=(static_cast<unsigned long long>(static_cast<unsigned>(request.position[1]))<<32)
                     |static_cast<unsigned>(request.position[0]);
    if (realm!=book.realm || number<=0 || number>book.latest) return;
    BytesIO bytes;
    bank_catch::Change page;
    if (!world.m_database.read(bank_catch::entry(name,number),bytes) || bytes.size()!=sizeof(page)) return;
    bytes.read(&page,sizeof(page));
    if (page.action!=bank_catch::LandFish || !angling::validLength(angling::caughtSpecies(page.type),page.length)) return;
    ServerUpdates::ScarPassage e{};
    e.player=angler.m_id; e.worldSeed=world.getSeed(); e.reply=released?ReleasePage:angling::CatchReceipt;
    e.layer=page.type; e.deepest=page.length; e.anchor=datedGrade(page.day,page.slot); e.depth=book.realm;
    e.archiveDone=book.latest; e.discoveries=unsigned(number); e.move=int(traveler::stamp(angler.m_legacySeal.data()));
    for (int i=0;i<3;++i) e.position[i]=Fixed(page.position[i]);
    updates.scarPassages.push_back(e);
}
inline std::string receiptKey(const Creature &angler,long long realm) {
    const auto prefix=traveler::key("nova/angling/read/1/",angler.m_legacySeal.data());
    return prefix.empty()||realm<=0?std::string():prefix+"/"+std::to_string(realm);
}
inline bool readCursor(Database &db,const std::string &key,int &cursor) {
    BytesIO data;
    bool found=false;
    if (key.empty() || !db.readOptional(key,data,found)) return false;
    if (!found) return true;
    if (data.size()!=sizeof(cursor)) return false;
    data.read(&cursor,sizeof(cursor));
    return cursor>=0;
}
inline void requestNext(Creature &angler,long long realm,int cursor,int latest,bool released=false) {
    if (realm<=0 || cursor<0 || cursor>=latest) return;
    Interaction i;
    i.type=InteractionReadCatch; i.homeRevision=cursor+1;
    if(released)i.unused12a=ReadRelease;
    i.position[0]=int(realm); i.position[1]=int(realm>>32);
    memcpy(i.homeOwner,angler.m_legacySeal.data(),sizeof(i.homeOwner));
    const auto &queue=angler.m_interactions;
    if (std::none_of(queue.begin(),queue.end(),[&](const Interaction &q) {
        return q.type==i.type && q.homeRevision==i.homeRevision && q.position==i.position && q.unused12a==i.unused12a;
    })) angler.m_interactions.push_back(i);
}
}
