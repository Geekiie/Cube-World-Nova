#pragma once
#include <vector>

namespace cube {
// Zone saves store one byte per generated fixture, with no identity or coordinates. Keep the
// original slot for fixtures moved within a zone. Crossing a boundary introduces a slot on
// one side and retires it on the other. Ordinary furniture in a new slot has no saved state.
class TownFixtureSlots {
    struct Change { int index; bool added; };
    std::vector<Change> m_changes;
public:
    void moved(int index,bool hadSlot,bool hasSlot) {
        if(hadSlot!=hasSlot)m_changes.push_back({index,hasSlot});
    }
    int storedCount(int current) const {
        int result=current;
        for(const auto &c:m_changes) {
            if(c.index>current)break;
            if(!c.added)++result;
            else if(c.index<current)--result;
        }
        return result;
    }
    int currentCount(int stored) const {
        int result=stored;
        for(const auto &c:m_changes) {
            if(c.index>result)break;
            if(c.added)++result;
            else if(c.index<result)--result;
        }
        return result;
    }
    // Visit saved flags in disk order. A retired fixture uses a harmless placeholder flag.
    template<class Fn> void visit(int count,Fn flag) const {
        auto change=m_changes.begin();
        for(int i=0;i<=count;++i) {
            bool added=false;
            while(change!=m_changes.end() && change->index==i) {
                if(change->added)added=true;else flag(-1);
                ++change;
            }
            if(i<count && !added)flag(i);
        }
    }
};
}
