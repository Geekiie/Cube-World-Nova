#pragma once
#include <cmath>
#include <cstdint>

namespace cube { namespace crownentry {
constexpr int Rank=80, Lift=12, Front=2, Rear=-4, Divider=4;
enum Curtain { Street, City };
struct Lane {
    int raise[2]{Lift,0};
    bool occupied=false, outward=false;
    bool nextCity=false; // Transient queue preference while both approaches are occupied.
    int openTicks=0;
};
struct Traffic {
    bool chamber=false, novice=false, insideRequest=false, roadRequest=false;
    bool standing[2]{};
};
struct Cell {
    int x,y,z;
    int8_t lane,curtain,lateral,height;
};
inline int wicket(int lateral) {
    if(lateral>=-8 && lateral<Divider) return 0;
    if(lateral>Divider && lateral<=8) return 1;
    return -1;
}
inline int edge(int u,int v) {
    if(std::abs(u)>=std::abs(v))return u>=0?0:1;
    return v>=0?2:3;
}
inline int lateral(int u,int v,int face) { return face<2?v:u; }
inline int distance(int u,int v,int face,int radius) {
    return (face<2?u:v)*((face&1)?-1:1)-radius;
}
inline void observe(Traffic &view,float radial,float feet,float height,int rank) {
    if(feet>Lift+1 || feet+height<0)return;
    if(radial>Rear+.30f && radial<Front-.30f) {
        view.chamber=true;
        if(rank<Rank)view.novice=true;
    }
    if(radial<Rear && radial>Rear-6)view.insideRequest=true;
    if(radial>Front && radial<Front+7)view.roadRequest=true;
    if(std::abs(radial-Front)<1.25f)view.standing[Street]=true;
    if(std::abs(radial-Rear)<1.25f)view.standing[City]=true;
}
inline void advance(Lane &g,const Traffic &traffic) {
    if(traffic.chamber && !g.occupied)g.outward=g.raise[City]>g.raise[Street];
    if(!traffic.chamber && g.occupied)g.nextCity=!g.outward;
    g.occupied=traffic.chamber;
    const bool waitingBoth=traffic.insideRequest && traffic.roadRequest;
    if(!waitingBoth || traffic.chamber)g.openTicks=0;
    else {
        const int boarding=g.nextCity?City:Street;
        if(g.raise[boarding]==Lift && !traffic.standing[boarding] && ++g.openTicks>=32) {
            g.nextCity=!g.nextCity;g.openTicks=0;
        }
    }
    const bool wantCity=traffic.chamber ? !traffic.novice && !g.outward :
        waitingBoth?g.nextCity:traffic.insideRequest;
    int open=wantCity?City:Street, close=1-open;
    if(g.raise[close]>0) {
        if(!traffic.standing[close])--g.raise[close];
    } else if(g.raise[open]<Lift)++g.raise[open];
}
// Two nibbles for the chain heights and two ordinary direction bits. Never
// decode a half-open interlock with both grilles raised into an occupied city.
inline bool unpackLane(uint8_t heights,uint8_t flags,Lane &lane) {
    const int street=heights&15,city=heights>>4;
    if(street>Lift || city>Lift || (street && city) || (flags&~3))return false;
    lane.raise[Street]=street;lane.raise[City]=city;
    lane.occupied=(flags&1)!=0;lane.outward=(flags&2)!=0;return true;
}
inline uint8_t heightsOf(const Lane &g) {return uint8_t(g.raise[Street]|(g.raise[City]<<4));}
inline uint8_t directionOf(const Lane &g) {return uint8_t((g.occupied?1:0)|(g.outward?2:0));}
enum Material { Clear, Iron, Brass, Rail };
inline Material sheet(int lateral,int height,int lifted) {
    const int y=height-lifted;
    if(y<=0 || y>Lift)return Clear;
    const bool bar=(lateral+8)%2==0;
    if(y==2 || y==7 || y==Lift)return bar && y==7?Brass:Rail;
    return bar?Iron:Clear;
}
} }
