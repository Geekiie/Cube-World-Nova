#pragma once
#include "cube/BytesIO.h"
#include "cube/Database.h"
#include "cube/Zone.h"
#include "cube/Spawn.h"
#include <algorithm>
#include <limits>

namespace cube::bank_catch {
enum Action { RestSchool = 1, LandFish, TakeFish };
constexpr unsigned char CatchFlag = 1u << ZoneItemFlagAngledCatch;
constexpr int Footer = 0x31474e41; // ANG1

struct Change {
    long long position[3]{};
    int action = 0, day = 0, slot = 0, type = 0, length = 0, delay = 0;
    float rotation = 0.f;
    unsigned key = 0;
};
static_assert(sizeof(Change) == 56);

struct Head {
    int saved = 0, latest = 0;
};

inline std::string key(const Zone &z) {
    return "nova/angling/bank/1/" + std::to_string(z.m_position[0]) + "_" + std::to_string(z.m_position[1]);
}
inline bool readHead(Database &db, const std::string &name, Head &head) {
    BytesIO data;
    bool found = false;
    if (!db.readOptional(name, data, found)) return false;
    if (!found) return true;
    if (data.size() != sizeof(head)) return false;
    data.read(&head, sizeof(head));
    return head.saved >= 0 && head.latest >= head.saved;
}
inline std::string entry(const std::string &name, int rev) { return name + "/" + std::to_string(rev); }

// Caller holds the database transaction across the home water and the bank.
inline bool append(Database &db, const Zone &z, const Change &change, int expected, int &revision) {
    const auto name = key(z);
    Head head;
    if (!readHead(db, name, head) || expected != head.latest || head.latest == (std::numeric_limits<int>::max)()) return false;
    revision = ++head.latest;
    return db.insertIfMissing(entry(name, revision), reinterpret_cast<const char*>(&change), sizeof(change))
        && db.write(name, reinterpret_cast<const char*>(&head), sizeof(head));
}
inline Change at(const Zone::ZoneItem &drop, Action action) {
    Change c;
    c.action=action; c.day=drop.dropDay; c.type=drop.item.id; c.length=drop.item.modifier;
    c.slot=drop.item.rarity; // LandFish and TakeFish formerly left the school-slot word zero.
    c.delay=drop.dropTime; c.rotation=drop.rotation; c.key=drop.spawnKey;
    for (int i=0; i<3; ++i) c.position[i]=drop.position[i].raw;
    return c;
}
template<class SavePage>
inline bool commit(Database &db, Zone &home, Zone &bank, const Spawn &s, int slot, const Zone::ZoneItem &drop, SavePage savePage) {
    if (!home.m_bankHistoryReady || !bank.m_bankHistoryReady) return false;
    Change rest;
    rest.action=RestSchool; rest.day=s.deathDay; rest.slot=slot; rest.type=s.questZone[2]; rest.delay=s.respawnTimeRemaining;
    for (int i=0; i<3; ++i) rest.position[i]=s.position[i].raw;
    int homeRev=0, bankRev=0;
    if (!db.writeAtomically([&] {
        return append(db, home, rest, home.m_bankRevision, homeRev)
            && append(db, bank, at(drop,LandFish), &home==&bank?homeRev:bank.m_bankRevision, bankRev)
            && savePage();
    })) return false;
    home.m_bankRevision=homeRev;
    bank.m_bankRevision=bankRev;
    return true;
}
inline bool collect(Database &db, Zone &z, const Zone::ZoneItem &drop) {
    if (!(drop.flags & CatchFlag)) return true;
    int next=0;
    if (!z.m_bankHistoryReady || !db.writeAtomically([&] {
        return append(db, z, at(drop,TakeFish), z.m_bankRevision, next);
    })) return false;
    z.m_bankRevision=next;
    z.m_modified=true;
    return true;
}
inline bool apply(Zone &z, const Change &c, int today) {
    if (c.action<RestSchool || c.action>TakeFish) return false;
    const plasma::Vector<3,Fixed> pos{Fixed(c.position[0]),Fixed(c.position[1]),Fixed(c.position[2])};
    if (c.action==RestSchool) {
        auto matches=[&](const Spawn *s) { return s && s->questZone[2]==c.type && s->position==pos; };
        Spawn *fish=c.slot>=0 && size_t(c.slot)<z.m_spawns.size()?z.m_spawns[c.slot]:nullptr;
        if (!matches(fish)) {
            const auto it=std::find_if(z.m_spawns.begin(),z.m_spawns.end(),matches);
            fish=it==z.m_spawns.end()?nullptr:*it;
        }
        if (fish) { fish->respawnTimeRemaining=c.delay; fish->deathDay=c.day; }
    } else if (c.action==LandFish) {
        if (c.day<today-3) return true;
        Zone::ZoneItem drop;
        drop.item.category=ItemCategoryMaterial; drop.item.id=static_cast<unsigned char>(c.type);
        if(c.slot<0 || c.slot>255)return false;
        drop.item.rarity=static_cast<unsigned char>(c.slot);
        drop.item.modifier=c.length; drop.position=pos; drop.rotation=c.rotation; drop.dropDay=c.day;
        drop.flags=CatchFlag; drop.spawnKey=c.key;
        // The short pickup reservation uses a live connection and ends on cold return.
        z.m_items.push_back(drop);
    } else {
        const auto it=std::find_if(z.m_items.begin(),z.m_items.end(),[&](const auto &d) {
            return (d.flags & CatchFlag) && (!c.key || !d.spawnKey || c.key==d.spawnKey) && d.item.id==c.type && d.item.modifier==c.length
                && d.dropDay==c.day && d.rotation==c.rotation && d.position==pos;
        });
        if (it!=z.m_items.end()) z.m_items.erase(it);
    }
    return true;
}
inline bool restore(Database &db, Zone &z, int today) {
    const auto name=key(z);
    Head head;
    z.m_bankHistoryReady=false;
    if (!readHead(db,name,head) || z.m_bankRevision<head.saved || z.m_bankRevision>head.latest) return false;
    while (z.m_bankRevision<head.latest) {
        BytesIO data;
        Change c;
        if (!db.read(entry(name,z.m_bankRevision+1),data) || data.size()!=sizeof(c)) return false;
        data.read(&c,sizeof(c));
        if (!apply(z,c,today)) return false;
        ++z.m_bankRevision;
        z.m_modified=true;
    }
    z.m_bankHistoryReady=true;
    return true;
}
// Called in the same transaction as a complete ordinary zone snapshot.
inline bool checkpoint(Database &db, const Zone &z) {
    const auto name=key(z);
    Head head;
    if (!readHead(db,name,head) || head.latest!=z.m_bankRevision || !z.m_bankHistoryReady) return false;
    while (head.saved<head.latest) if (!db.erase(entry(name,++head.saved))) return false;
    return db.write(name,reinterpret_cast<const char*>(&head),sizeof(head));
}
inline void writeFooter(BytesIO &data, const Zone &z) {
    if (!z.m_bankRevision) return;
    const int pair[]={Footer,z.m_bankRevision,~Footer};
    data.write(pair,sizeof(pair));
}
inline void readFooter(const BytesIO &data, Zone &z) {
    int pair[3]{};
    if (data.size()<sizeof(pair)) return;
    memcpy(pair,data.m_data.data()+data.m_data.size()-sizeof(pair),sizeof(pair));
    if (pair[0]==Footer && pair[2]==~Footer && pair[1]>0) z.m_bankRevision=pair[1];
}
}
