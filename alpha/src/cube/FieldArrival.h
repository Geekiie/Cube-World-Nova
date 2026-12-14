#pragma once
#include <vector>

namespace cube::arrival {
// A frame can contain both an incremental update and a complete snapshot.
// Count each applied slot once, regardless of arrival order.
struct Receipt {
    int prefix=0,expected=-1;
    std::vector<unsigned char> applied;
    void record(int index,int localCount) {
        if(index<0 || index>=localCount || index<prefix)return;
        if(index>prefix) {
            if(int(applied.size())<=index)applied.resize(index+1);
            applied[index]=1;
            return;
        }
        ++prefix;
        while(prefix<int(applied.size()) && applied[prefix])++prefix;
    }
};

// A host plays through the same network client as a guest. Its local server
// may be retrying optional props after both play chunks are already drawn.
// The wait UI is independent of the receipt flag. Leave retries running.
struct Watch {
    unsigned long long since=0;
    int x=-1,y=-1;
    bool localView(unsigned long long now,int zx,int zy,bool loaded) {
        if(!loaded || zx!=x || zy!=y) {
            since=loaded?now:0;
            x=zx;y=zy;
        } else if(!since)since=now;
        return since && now-since>=3500;
    }
};
}
