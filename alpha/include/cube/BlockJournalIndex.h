#pragma once
#include <array>
#include <cstddef>
#include <unordered_map>
#include <vector>

namespace cube {
// Keep every change that can produce a different terrain state after a timed
// edit expires. Identical edits at other coordinates do not affect this one.
class BlockJournalIndex {
    using Coordinate=std::array<int,3>;
    struct Hash {
        std::size_t operator()(const Coordinate &p) const {
            unsigned h=unsigned(p[0])*0x9e3779b9u ^ unsigned(p[1])*0x85ebca6bu ^ unsigned(p[2])*0xc2b2ae35u;
            return h^(h>>16);
        }
    };
    std::unordered_map<Coordinate,std::size_t,Hash> latest;
    std::size_t indexed=0;
    template <typename Change>
    void sync(const std::vector<Change> &records) {
        // Older writers may populate the public zone vector directly. Build
        // their index lazily, and recover if its backing history was cleared.
        if(indexed>records.size()) { latest.clear();indexed=0; }
        for(;indexed<records.size();++indexed) {
            const auto &p=records[indexed].position;
            latest[{p[0],p[1],p[2]}]=indexed;
        }
    }
public:
    template <typename Change>
    const Change *last(const std::vector<Change> &records,const Coordinate &key) {
        sync(records);const auto at=latest.find(key);
        return at==latest.end()?nullptr:&records[at->second];
    }
    template <typename Change>
    bool append(std::vector<Change> &records,const Change &change) {
        sync(records);
        const auto &p=change.position;
        const Coordinate key{p[0],p[1],p[2]};
        auto at=latest.find(key);
        if(at!=latest.end()) {
            const auto &previous=records[at->second];
            if(previous.day==change.day && previous.block.type==change.block.type && previous.block.color==change.block.color)
                return false;
        }
        records.push_back(change);
        latest[key]=indexed++;
        return true;
    }
};
}
