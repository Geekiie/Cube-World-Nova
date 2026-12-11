#include "cube/WollayScar.h"
#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <queue>
#include <vector>
using namespace cube;
using namespace wollay;
namespace {
void check(bool ok,const char *what,int seed,int room,int phase) {
    if(!ok) {std::fprintf(stderr,"%s: seed %d, room %d, shutter %d\n",what,seed,room,phase);std::exit(1);}
}
constexpr int R=107,W=2*R+1;
int index(int x,int y) {return x+R+(y+R)*W;}
long long survey(int seed) {
    auto crown=crownPlan(seed,true);
    long long total=0;
    for(int n=1;n<=ash::Rooms;++n) {
        auto p=ash::plan(crown.key,n);
        const auto z=scarZoneAt(crown,-n);
        check(scarZoneSlot(crown,z.u,z.v,true)==-n,"Archive site decode",seed,n,0);
        check(n<=ArchiveRooms || !scarZoneSlot(crown,z.u,z.v),"Legacy site reservation",seed,n,0);
        for(int phase:{0,1}) {
            std::vector<int> floor(W*W,-100);
            for(int y=-82;y<=82;++y) for(int x=-104;x<=104;++x) {
                auto c=ash::column(p,x,y);
                if(!c.open || c.wet) continue;
                bool clear=true;
                for(int h=1;h<=4;++h) clear&=ash::fill(p,c,x,y,c.floor+h,phase)==ash::Air;
                if(clear) floor[index(x,y)]=c.floor;
            }
            auto start=index(-89,0);std::queue<int> queue;queue.push(start);
            std::vector<bool> visited(W*W);visited[start]=true;int cells=0;
            while(!queue.empty()) {
                auto k=queue.front();queue.pop();++cells;
                for(int d:{1,-1,W,-W}) if(!visited[k+d] && floor[k+d]>-100 && std::abs(floor[k+d]-floor[k])<=1) {
                    visited[k+d]=true;queue.push(k+d);
                }
            }
            for(auto q:{WardPoint{-92,0},WardPoint{-83,4},WardPoint{-74,1},WardPoint{92,0},
                        WardPoint{71,0},ash::press(p),ash::cache(p)})
                if(!visited[index(q.u,q.v)]) {
                    std::fprintf(stderr,"Objective at (%d,%d), floor %d, flood area %d.\n",q.u,q.v,floor[index(q.u,q.v)],cells);
                    check(false,"Disconnected objective",seed,n,phase);
                }
            for(int i=1;i<5;++i) {
                check(visited[index(ash::nodes[i],p.upper[i]*p.flip)]&&visited[index(ash::nodes[i],p.lower[i]*p.flip)],
                      "Disconnected balcony",seed,n,phase);
            }
            check(visited[index(0,0)]!=bool(phase),"Shutter phase",seed,n,phase);
            check(cells>5500,"Walkable area",seed,n,phase);
            if(phase==1) total+=cells;
        }
    }
    return total;
}
void progression() {
    using S=ScarStation;using A=ScarReply;
    ScarLedger s;
    auto use=[&](S k,int room,bool down) {return useScarStation(s,k,-room,down,true);};
    check(!use(S::Seal,0,true).move,"Ritual gate",0,0,0);
    use(S::Leaf,0,true);use(S::Bell,0,true);use(S::Seal,0,true);
    for(int room=1;room<=ash::Rooms;++room) {
        if(room%6==0) {
            check(!use(S::Deeper,room,false).move,"Chapter guardian gate",0,room,0);
            unsigned marks=s.reserved;s.reserved&=~(1u<<((room/6-1)*3+2));
            check(use(S::Deeper,room,true).reply==A::Incomplete,"Chapter impression gate",0,room,0);s.reserved=marks;
        }
        auto station=static_cast<S>(int(S::Watermark)+((room-1)%6)/2);
        check(use(station,room,true).reply==A::Impression,"Recover impression",0,room,0);
        auto action=use(S::Deeper,room,true);
        check(action.move && validScarLedger(s),"Advance with recovered impressions",0,room,0);
        if(room%6==0 && room<ash::Rooms) {
            check(s.archiveAnchor==room+1,"Checkpoint",0,room,0);
            use(S::Exit,room+1,true);ScarLedger persisted=s;s=persisted;
            check(use(S::Seal,0,true).move && s.active==-room-1,"Return to checkpoint",0,room,0);
        }
    }
    check(s.archiveDone && !s.active && use(S::ReadingRoom,0,true).move && s.active==-ash::Rooms,"Returned register",0,54,0);
}
}
int main() {
    for(int seed:{2015,43117,90173}){
        unsigned gen=(214013u*unsigned(seed)+2531011u)>>16&32767u;
        std::printf("Seed %d, 54 closed-shutter sectors: %lld accessible dry blocks\n",seed,survey(gen));
    }
    progression();
    std::puts("Reached both galleries, all presses, cases, guardian spawns and lifts in both phases. All nine archive checkpoints passed.");
}
