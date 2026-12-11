#pragma once
// Whether a world carries the archival Wollay reconstruction's encounters
// (wollay-quests sites.lua) beside Nova's own content. The choice is made once,
// when a world is created: options.cfg "archivalStories 0" creates Nova-only
// worlds, and the default (1, or no line) keeps the archival encounters at
// their rare spacing. The world remembers its choice; guests receive it with
// the host's revision-7 seed packet, so both sides generate the same zones.
#include "cube/Database.h"
#include "cube/BytesIO.h"
#include <fstream>
#include <string>

namespace cube { namespace archival {
constexpr const char *Key="nova/world/archival-stories";
inline bool preferred() {
    std::ifstream file("options.cfg");
    std::string key;
    while (file >> key) {
        if (key == "archivalStories") {
            int value = 1;
            return !(file >> value) || value != 0;
        }
        std::string rest;
        std::getline(file, rest);
    }
    return true;
}
// Revision-7 worlds that have never saved a clock are new: they take the
// current preference and keep it. Every older world keeps the archive.
inline bool load(Database &db, int revision) {
    BytesIO saved;
    bool found = false;
    if (db.readOptional(Key, saved, found) && found && saved.size() == 1) return saved.data()[0] != 0;
    BytesIO clock;
    bool clocked = false;
    if (revision < 7 || !db.readOptional("time", clock, clocked) || clocked) return true;
    const bool keep = preferred();
    const char value = keep ? 1 : 0;
    db.write(Key, &value, 1);
    return keep;
}
} }
