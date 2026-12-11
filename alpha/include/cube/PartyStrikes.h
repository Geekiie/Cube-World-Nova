#pragma once
#include "cube/WollayJourneyRules.h"
#include <vector>

namespace cube { namespace journey {

// Different parts of one eruption, sweep, dive or projectile are one cast.
// Keep the real contact time for each body and consume both casts on a match.
struct PartyStrikes {
    struct Contact {
        long long target;
        unsigned cast, time;
        Art art;
        bool paired;
    };
    unsigned serial=0, wave=0;
    std::vector<Contact> recent;

    void expire(unsigned now) {
        recent.erase(std::remove_if(recent.begin(),recent.end(),[now](const Contact &hit) {
            return now-hit.time>1300u;
        }),recent.end());
    }
    bool record(unsigned cast,Art art,long long target,unsigned now) {
        expire(now);
        for(const auto &hit:recent)
            if(hit.cast==cast && (hit.paired || hit.target==target))return false;
        recent.push_back({target,cast,now,art,false});
        return true;
    }
    void pair(unsigned cast) {
        for(auto &hit:recent)if(hit.cast==cast)hit.paired=true;
    }
    Art match(PartyStrikes &ally,unsigned cast,Art art,long long target,unsigned now,bool low,bool airborne) {
        ally.expire(now);
        for(auto it=ally.recent.rbegin();it!=ally.recent.rend();++it) {
            if(it->paired || it->target!=target)continue;
            auto result=together(it->art,art,int(now-it->time),true,low,airborne);
            if(result==None)continue;
            pair(cast);
            ally.pair(it->cast);
            return result;
        }
        return None;
    }
};
} }
