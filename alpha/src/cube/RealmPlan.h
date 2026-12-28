#pragma once
#include "cube/Frontier.h"
#include <algorithm>
#include <cstdint>
#include <cmath>
#include <string>

namespace cube { class World; class Zone; }
namespace cube::wollay::realms {
// Wider than the maximum country-view horizon between the two ends.
// The live chart's protected-region mask is identical on host and guests.
// Select a fresh district, never overwrite a recorded region. No storage
// is allocated until a player streams the corresponding physical zone.
constexpr int Count=100, Reach=12, Side=256, Centre=32;
constexpr int Gate=72, Passage=73, Home=74, Ferry=75, Guide=76, Stone=77, Crossing=78;
constexpr int WayfinderPage=0x52575031, WayfinderTravel=0x52575032;
constexpr int PortalX=113, Portcullis=83, PortHeight=13;
constexpr int Landed=2048;
struct XY {int x,y;};
inline unsigned dice(unsigned h,int x,int y) {
    h^=unsigned(x)*0x9e3779b9u ^ unsigned(y)*0x85ebca6bu;
    h^=h>>16;h*=0x7feb352du;h^=h>>15;h*=0x846ca68bu;
    return h^(h>>16);
}
inline XY centre(int floor) {
    if(floor<1 || floor>Count)return {-1,-1};
    // Three alternate charts if a pre-expansion traveler visited this far
    // corner of the overworld. Stay clear of archive and atlas slots.
    for(int n=0;n<4;++n) {
        int zx=(4+(floor-1)%10+20*n)*64+Centre,zy=(3+(floor-1)/10)*64+Centre;
        if(frontier::available(zx*Side,zy*Side,4096))return {zx,zy};
    }
    return {-1,-1};
}
inline int index(int zx,int zy) {
    if(zy<3*64 || zy>=13*64 || zx<4*64 || zx>=74*64)return 0;
    int col=(zx/64-4)%20;
    if(col>=10 || std::abs(zx%64-Centre)>Reach || std::abs(zy%64-Centre)>Reach)return 0;
    const int f=1+(zy/64-3)*10+col;
    return centre(f).x==zx/64*64+Centre?f:0;
}
template<class W> inline bool enabled(const W &w) {
    // Revision seven also enables open-country sites. Their presence on
    // both host and guest must not switch off the separate floor districts.
    return w.m_livingGeography && w.m_marketTerritories>=7 && w.m_hasMarketWard;
}
template<class W> inline int atZone(const W &w,int x,int y) {
    return enabled(w)?index(x,y):0;
}
struct Plan {
    int floor,look,style,level;
    unsigned key;
    XY origin;
    int dx,dy;
    int rows[5],cols[5];
    Plan(int seed,int f,int start=21):floor(f),look(f-1),level(start+f),origin(centre(f)) {
        key=dice(unsigned(seed)^0xF1E1D5u,f,111);
        style=(f*7+int(dice(seed,14,36)%10u))%10;
        dx=(key&1)?0:((key&2)?1:-1);dy=(key&1)?((key&2)?1:-1):0;
        for(int k=0;k<5;++k) {
            rows[k]=(k-2)*4+((k%2)?int(dice(key,k,0)%3)-1:0);
            cols[k]=(k-2)*4+((k%2)?int(dice(key,k,1)%3)-1:0);
        }
    }
    XY local(int x,int y) const {return {dx*x+dy*y,dx*y-dy*x};}
    XY zone(int a,int b) const {return {origin.x+dx*a-dy*b,origin.y+dy*a+dx*b};}
    XY site(int a,int b) const {return zone(rows[a],cols[b]);}
    XY refuge(int x,int y) const {
        const auto q=local(x-origin.x,y-origin.y);
        if(q.y<=-3 && q.x>=-5)return site(2,1);
        if(q.y>=3 && q.x>=-5)return site(2,3);
        return q.x>=4?site(4,2):site(0,2);
    }
    int kind(int i,int j) const {
        if(i==0 && j==2)return 0;
        if(i==4 && j==2)return 3;
        if(i==2 && j==1)return 1;
        if(i==2 && j==3)return 2;
        // All six expedition sites occur on every floor. Edge sites are
        // sparser so there's wild country between the trade roads.
        if(i==1 || i==3)return 4+((i==1?j:5+j)+int(key%6))%6;
        if(i==2 && j==2)return 4+int((key>>4)%6);
        if((dice(key,i,j)&3)!=0)return 10;
        return 4+int(dice(key,j,i)%6);
    }
    int parcel(int x,int y) const {
        auto q=local(x-origin.x,y-origin.y);
        for(int i=0;i<5;++i)if(rows[i]==q.x)
            for(int j=0;j<5;++j)if(cols[j]==q.y)return kind(i,j);
        return 10;
    }
    const wchar_t *bearing() const {return dx>0?L"east":dx<0?L"west":dy>0?L"north":L"south";}
};
inline const wchar_t *siteName(int n) {
    constexpr const wchar_t *names[]={L"Market",L"Wayfarers' Rest",L"Outpost",L"Bell Gate",
        L"Hive",L"Lost Arcade",L"Fossil Beds",L"Watch Hill",L"Quarry",L"Orchard"};
    return n>=0 && n<10?names[n]:L"";
}
void generate(World &,Zone &,int);
std::wstring name(int);
}
