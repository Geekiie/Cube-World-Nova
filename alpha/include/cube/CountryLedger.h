#pragma once
#include "cube/CountryWalk.h"
#include "cube/TravelerIdentity.h"
#include <set>

namespace cube::country_walk {
struct Visit {
    Trail trail;
    traveler::Seal seal{};
    int seed = 0;
    std::string worldName, key;
    std::set<int> earned, pending;
    bool loaded = false, failed = false;
    unsigned failedAt = 0;
};

inline bool readLedger(Database &db, const std::string &key, std::set<int> &result) {
    BytesIO data;
    bool found = false;
    if (!db.readOptional(key, data, found)) return false;
    std::set<int> entries;
    if (found) {
        if (data.size() == 0 || data.size() % int(sizeof(int)) || data.size() > MaxInteriors * int(sizeof(int))) return false;
        while (!data.atEnd()) {
            int id;
            data.read(&id, sizeof(id));
            if (!eligibleId(id) || !entries.insert(id).second) return false;
        }
    }
    result.swap(entries);
    return true;
}

inline bool commit(Database &db, Visit &visit) {
    std::set<int> merged;
    if (!db.writeAtomically([&] {
        if (!readLedger(db, visit.key, merged)) return false;
        const auto oldSize = merged.size();
        for (int id : visit.pending) {
            if (merged.size() >= MaxInteriors) break;
            merged.insert(id);
        }
        if (oldSize == merged.size()) return true;
        BytesIO data;
        for (int id : merged) data.write(&id, sizeof(id));
        return db.write(visit.key, data);
    })) return false;
    visit.earned.swap(merged);
    return true;
}
}
