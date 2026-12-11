#pragma once
#include "cube/Database.h"
#include "cube/BytesIO.h"
#include <string>

namespace cube { namespace quest_checkpoint {
inline bool validJournal(const std::string &profile, const std::string &journal)
{
    return profile.size() == 40 && profile.compare(0, 8, "by-seal/") == 0 &&
        profile.find_first_not_of("0123456789abcdef", 8) == std::string::npos && journal.size() <= 4194304 &&
        (journal == "WQ1" || journal.compare(0, 4, "WQ1\n") == 0);
}

inline bool personal(Database &db, const std::string &profile, const std::string &journal)
{
    return validJournal(profile, journal) &&
        db.write("nova/wollay-quests/traveler/" + profile, journal.data(), int(journal.size()));
}

inline bool record(Database &db, const std::string &profile, const std::string &journal,
                   const std::string &site, int expected, int next)
{
    if (!validJournal(profile, journal) ||
        site.empty() || site.size() > 80 || site.find_first_not_of("-:0123456789") != std::string::npos ||
        expected < 0 || next < 0 || (next & expected) != expected) return false;
    const std::string shared = "nova/wollay-quests/site/" + site;
    return db.writeAtomically([&] {
        BytesIO stored;
        bool found = false;
        if (!db.readOptional(shared, stored, found)) return false;
        if (found) {
            const std::string previous(stored.m_data.begin(), stored.m_data.end());
            if (previous != "1:" + std::to_string(expected)) return false;
        } else if (expected) return false;
        if (next != expected) {
            const std::string value = "1:" + std::to_string(next);
            if (!db.write(shared, value.data(), int(value.size()))) return false;
        }
        return db.write("nova/wollay-quests/traveler/" + profile, journal.data(), int(journal.size()));
    });
}
}}
