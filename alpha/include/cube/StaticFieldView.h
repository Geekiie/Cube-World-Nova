#pragma once
#include <unordered_map>

// Display state lives only on the receiving client. A fresh age once per
// second lets a traveler joining a fight catch its remaining pulses.
namespace cube::static_field_view {
struct Clock {
    int lastSlice=-1;
    std::unordered_map<long long,unsigned> start;
    bool refresh(int elapsed) {
        if(elapsed<0 || elapsed>=4000){lastSlice=-1;return false;}
        const int slice=elapsed/1000;
        if(slice==lastSlice)return false;
        lastSlice=slice;
        return true;
    }
    int age(long long actor,unsigned now) {
        const auto it=start.find(actor);
        if(it==start.end())return -1;
        const unsigned value=now-it->second;
        if(value<4000u)return int(value);
        start.erase(it);
        return -1;
    }
    void receive(long long actor,unsigned now,int elapsed) {
        if(elapsed<0 || elapsed>=4000 || age(actor,now)>=elapsed)return;
        if(start.size()>=64) {
            for(auto it=start.begin();it!=start.end();) {
                if(now-it->second>=4000u)it=start.erase(it);else ++it;
            }
            if(start.size()>=64 && !start.count(actor))return;
        }
        start[actor]=now-unsigned(elapsed);
    }
};
inline Clock &clockState(){static Clock active;return active;}
void resetDraws();
}
