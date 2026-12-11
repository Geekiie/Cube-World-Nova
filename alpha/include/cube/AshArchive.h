#pragma once
#include "cube/WollayCrown.h"
#include <algorithm>
#include <cstdlib>

namespace cube { namespace ash {
using wollay::WardPoint;
constexpr int Lamp=0x41534c50;
constexpr int Wings=9, Sectors=6, Rooms=Wings*Sectors;
constexpr int nodes[]={-90,-58,-23,18,55,90};
struct Plan { int wing,sector,flip; unsigned key; int upper[6],lower[6]; };
inline Plan plan(unsigned seed,int room) {
    const int wing=(room-1)/Sectors,sector=(room-1)%Sectors;
    static constexpr int tracks[Sectors][4]={
        {35,49,47,37},{22,34,59,41},{48,27,36,55},
        {48,54,28,22},{23,47,25,51},{35,55,54,32}
    };
    unsigned key=wollay::landHash(seed,room,0x4153);
    Plan p{wing,sector,(key&1)?1:-1,key};
    for(int i=1;i<5;++i) {
        p.upper[i]=-(tracks[sector][i-1]+int((key>>(i*3))&7));
        p.lower[i]=tracks[(sector+wing+1)%Sectors][4-i]+int((key>>(i*4))&7);
    }
    return p;
}
inline int balcony(const Plan &p,int x,bool lower) {
    x=std::clamp(x,nodes[0],nodes[5]);
    int i=0; while(i<4 && x>nodes[i+1]) ++i;
    auto ys=lower?p.lower:p.upper;
    return ys[i]+(ys[i+1]-ys[i])*(x-nodes[i])/(nodes[i+1]-nodes[i]);
}
inline int band(const Plan &p,int x,int y) {
    return std::min(std::abs(y-balcony(p,x,false)),std::abs(y-balcony(p,x,true)));
}
inline WardPoint press(const Plan &p) {
    int node=1+(p.sector%4);
    bool lower=(p.sector+p.wing)%2==0;
    return {nodes[node],p.flip*((lower?p.lower[node]:p.upper[node])+(lower?9:-9))};
}
inline WardPoint cache(const Plan &p) {
    int x=p.sector%2?-23:18, y=balcony(p,x,p.sector%2==0);
    return {x,p.flip*(y+(y<0?-11:11))};
}
inline WardPoint orient(const Plan &p,int x,int y) { return {x,p.flip*y}; }
// The chapter keepers include double-sized trolls and rune giants. A flat
// counterweight court fits their full bodies between the two gallery approaches.
constexpr int CounterweightX=71;
inline WardPoint nameStand(int page) {
    constexpr WardPoint stands[]={{57,-5},{67,9},{77,-8}};
    return stands[std::clamp(page,0,2)];
}
inline float nameThreshold(int page) {
    constexpr float thresholds[]={1.f,.77f,.47f};
    return thresholds[std::clamp(page,0,2)];
}
inline bool keeperCourt(const Plan &p,int x,int y) {
    const int dx=std::abs(x-CounterweightX),dy=std::abs(y);
    return p.sector==Sectors-1 && dx<=22 && dy<=17 && dx+dy<=32;
}
inline int courtFloor(const Plan &p) { return 4+(p.wing%2?0:3); }
struct Column { bool open=false,wet=false,shutter=false; int floor=0,roof=0,masonry=0; };
inline Column column(const Plan &p,int x,int worldY) {
    int y=worldY*p.flip,ax=std::abs(x),ay=std::abs(y);
    if(ax>104 || ay>82) return {};
    int nearest=band(p,x,y);
    bool track=ax<=91 && nearest<=6+(p.wing%3);
    bool nave=ax<91 && ay<=5;
    bool chamber=false;
    for(int i=0;i<6;++i) {
        int dx=std::abs(x-nodes[i]);
        if(dx>19) continue;
        int dy=std::min(std::abs(y-p.upper[i]),std::abs(y-p.lower[i]));
        // Each chapter was cut by different hands. Kiln workers used round
        // vaults, scribes counted square bays and the sealwrights cut chamfers.
        if(p.wing%3==0) chamber|=dx*dx*196+dy*dy*324<=324*196;
        if(p.wing%3==1) chamber|=dx<=15 && dy<=13 && dx+dy<=24;
        if(p.wing%3==2) chamber|=dx<=15 && dy<=13;
    }
    bool cross=ax<13 && ay<=63 && std::abs(x-(p.sector-2)*2)<=4;
    const bool court=keeperCourt(p,x,y);
    if(!(track || nave || chamber || cross || court)) return {};
    int n=x+104;
    int floor=std::abs(n-96)/17+(p.wing%2?ay/24:(74-ay)/24);
    if (court) {
        int rim=std::max(0,std::max(std::abs(x-CounterweightX),std::abs(y))-12);
        floor=courtFloor(p)+std::clamp(floor-courtFloor(p),-rim,rim);
    }
    bool wet=!court && (p.wing==1 || p.wing==3 || p.wing==6) && chamber && !nave && !track && !cross && nearest>9;
    auto safe=[&](WardPoint pt){return std::abs(x-pt.u)+std::abs(worldY-pt.v)<7;};
    if(safe(press(p)) || safe(cache(p))) wet=false;
    int roof=floor+(chamber?18+p.wing%4:track?12:9);
    if (court) {
        int arch=std::max(0,std::abs(y)-7)+std::max(0,std::abs(x-CounterweightX)-12);
        roof=std::max(roof,floor+28-arch/2);
    }
    bool shutter=x==0 && ay<=5;
    int masonry=0;
    if(!court && chamber && !nave && !cross && nearest>=7 && !wet && !safe(press(p)) && !safe(cache(p)) && ax<78) {
        int i=1;while(i<4 && x>(nodes[i]+nodes[i+1])/2)++i;
        int dx=x-nodes[i],dy=std::abs(y-(y<0?p.upper[i]:p.lower[i]));
        switch(p.wing) {
        case 0: masonry=(std::abs(dx)==8 && dy<12)?1:0;break;  // pigeonholes
        case 1: masonry=(dx%8==0 && dy==8)?2:0;break;          // sluice piles
        case 2: masonry=(std::abs(dx)==9 && dy<12)?3:0;break;  // sealed folios
        case 3: masonry=(dx%9==0 && dy==9)?4:0;break;          // copper jackets
        case 4: masonry=(dx%7==0 && dy==9)?5:0;break;          // root buttresses
        case 5: masonry=(std::abs(dx)<=5 && dy==10)?6:0;break; // printing presses
        case 6: masonry=(dx%10==0 && dy==9)?7:0;break;         // resonator tubes
        case 7: masonry=(std::abs(dx)==8 && dy>=8)?8:0;break;  // bell casting moulds
        case 8: masonry=(std::abs(dx)==9 && dy==9)?9:0;break;  // name columns
        }
    }
    return {true,wet,shutter,floor-(wet?3:0),roof,masonry};
}
enum Material { Air,Stone,Trim,Light,Wood,Paper,Metal,Water,Door,Paving,Inlay };
inline Material fill(const Plan &p,const Column &c,int x,int y,int h,int phase) {
    if(h==c.floor) {
        if(c.wet)return Stone;
        // The surveyors marked the nave, a fork at each desk and the lift court.
        // The inlay is flush with the paving so the wheel tracks stay passable.
        const int ay=std::abs(y),ax=std::abs(x);
        if (keeperCourt(p,x,y)) {
            const int ring=std::max(std::abs(x-CounterweightX),ay);
            if (ring==10 && std::abs(x-CounterweightX)+ay<=16) return Inlay;
        }
        if (ax<89 && (ay==4 || (ay<=1 && (x+94)%30==0))) return Inlay;
        auto desk=press(p);
        if(std::abs(x-desk.u)<=4 && std::abs(y-desk.v)==4) return Inlay;
        return Paving;
    }
    if(h==c.roof) return (x+104)%13<2 || (y+84)%13<2 ?Trim:Stone;
    int above=h-c.floor;
    if(c.wet && above<=3) return Water;
    if(c.shutter && phase && above<=8) return above==5?Light:Door;
    if(above<1 || h>=c.roof) return Stone;
    switch(c.masonry) {
    case 1: if(above<=6) return above%3?Paper:Wood;break;
    case 2: if(above<=12) return above==10?Trim:Wood;break;
    case 3: if(above<=8) return above%3==0?Metal:Paper;break;
    case 4: if(above<=13) return above%5==0?Light:Metal;break;
    case 5: if(above<=12) return above>10?Light:Wood;break;
    case 6: if(above<=3 || above==7 || (above<7 && x%3==0)) return Metal;break;
    case 7: if(above<=15) return above==13?Light:Metal;break;
    case 8: if(above<=7) return above%4==0?Trim:Metal;break;
    case 9: if(above<c.roof-c.floor) return above==8?Light:Stone;break;
    }
    if(h==c.roof-1 && c.roof-c.floor>14 && (x+106)%15==0) return p.wing%2?Wood:Trim;
    return Air;
}
inline const wchar_t *wingName(int index) {
    constexpr const wchar_t *names[]={L"Petition Hall",L"Rain Cisterns",L"The Cinder Stacks",L"Steam Registries",
        L"The Root Nursery",L"Pattern Foundry",L"Hall of Echoes",L"The Bell Moulds",L"Chamber of Names"};
    return names[std::clamp(index,0,Wings-1)];
}
inline const wchar_t *history(int i) {
    constexpr const wchar_t *lines[]={
        L"A scrap under the pigeonholes bears a child's muddy thumbprint. Every family once kept a name here.",
        L"The keepers caught rain from the roofs and washed the soot from the rescued pages.",
        L"A blackened spine opens to clean paper. The old paste held when the timber burned.",
        L"The pipes carried warm air through the stacks. Someone tapped messages on the empty ones.",
        L"Silver roots have grown through the old nursery pots. Every shoot wears a folded paper name.",
        L"A line of reversed letters remains in the type. The evacuation order never left the press.",
        L"The shortest pipe gives a clear note. The long one answers a moment later from another hall.",
        L"Wax faces fill the bell moulds. A letter tucked under one asks its maker to come home.",
        L"The last page is still tied to its loom. There is space for the names the porters brought back."};
    return lines[std::clamp(i,0,Wings-1)];
}
}}
