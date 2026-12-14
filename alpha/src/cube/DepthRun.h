#pragma once
#include <list>
#include <set>
#include <map>
#include <array>
#include <string>
#include <vector>

namespace cube {
class World;
class Creature;
class Zone;
struct ServerUpdates;
namespace town_depths {
void updateRuns(World &,const std::list<Creature*> &,ServerUpdates &,std::set<Zone*> &);
void supplyOrder(World &,int x,int y,int floor,int subject,int amount,ServerUpdates &,bool fresh);

namespace run {
using Town=std::array<int,2>;
struct Visit {
    unsigned last=0;
    std::set<Town> sections;
};
struct Visits {
    std::map<Town,Visit> active;
    // A brief gap during a zone handoff must not start a new run.
    void observe(unsigned now,const std::set<Town> &present) {
        for(auto i=active.begin();i!=active.end();)
            if(!present.count(i->first) && now-i->second.last>=650u)i=active.erase(i);
            else ++i;
        for(auto t:present)active[t].last=now;
    }
};
struct Door {
    int x,y,f,site;
    unsigned started;
    std::vector<std::array<int,3>> blocks;
    int axis=2,low=0,high=0,phase=0;
    void prepare() {
        // Lower a cage or a wall. A single flat lid slides to one side.
        for(int a:{2,0,1}) {
            int l=blocks.front()[a],h=l;
            for(auto &b:blocks){if(b[a]<l)l=b[a];if(b[a]>h)h=b[a];}
            if(a==2 || h-l>high-low){axis=a;low=l;high=h;}
            if(a==2 && h>l)break;
        }
    }
    int steps()const{return high-low+1;}
    int position(unsigned now)const {
        unsigned elapsed=now-started;
        if(elapsed<100u)return 0;
        unsigned duration=unsigned(steps())*145u;
        if(duration<630u)duration=630u;
        if(duration>1800u)duration=1800u;
        if(elapsed>=duration+100u)return steps();
        return int((elapsed-100u)*unsigned(steps())/duration);
    }
};
struct State {
    const World *owner=nullptr;
    std::string name;
    int seed=0;
    unsigned clock=0,checked=0;
    Visits visits;
    std::vector<Door> doors;
};
inline State &state(const World &w,const std::string &name,int seed,unsigned now) {
    static thread_local State s;
    if(s.owner!=&w || s.name!=name || s.seed!=seed || now<s.clock) {
        s=State{};
        s.owner=&w;s.name=name;s.seed=seed;
    }
    s.clock=now;
    return s;
}
}
}
}
