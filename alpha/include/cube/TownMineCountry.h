#pragma once
#include "cube/UnderwayCountry.h"
#include <array>
#include <algorithm>
#define NOVA_TOWN_MINE_COUNTRY 1

namespace cube::mine_country {
using Point=underway::Point;
constexpr int width=105,south=217,north=296;
struct Site {Point p;int grade,rx,ry;};
enum Region {None,Gallery,Watercourse,HighWork,Crosscut,Den};
struct Country {
    std::array<Site,13> nodes;
    std::array<Point,2> mouths;
    int theme,turn,fold;
    bool reversed;
    int worldY(int depth)const{return reversed?79+depth:-depth;}
    int depthY(int y)const{return reversed?y-79:-y;}
    Point keeper()const{return {nodes[9].p.x,worldY(nodes[9].p.y)};}
};
inline Country survey(unsigned seed,int theme,bool reverse,int scaleX=100,int scaleY=100) {
    // Two independent approaches, two worked basins, a connecting high
    // traverse, then two successive blind returns to the keeper's territory.
    const int flip=(seed&8u)?-1:1,drift=int((seed>>9)%13)-6,turn=int((seed>>18)%17)-8;
    Country c{};c.reversed=reverse;c.turn=turn;c.theme=theme;c.fold=int((seed>>3)%4);
    const int side=flip;
    c.mouths={Point{reverse?-3:-30,reverse?20:19},Point{reverse?3:26,reverse?22:19}};
    const int east=54+theme*2,west=55+int((seed>>24)%13);
    const int hill=3+(theme+int(seed%3))%5;
    c.nodes={{{c.mouths[0],0,0,0},{c.mouths[1],0,0,0},
        {{-west,55+drift},-2,19+theme,13},{{east,61-drift},hill,19,13+theme},
        {{-39+turn,98-drift},-3,24,16+theme},{{36+drift,112+turn},hill-1,25+theme,17},
        {{side*(71+drift),131+turn},1,12,9},{{side*(26+turn),149+drift},-1,9,9},
        {{side*(40-drift),175+turn},-3,10,7},{{side*(5+drift),188+drift},-3,22+theme,17},
        {{-side*(39+drift),171-turn/2},-4,13,9},{{-28,44},0,0,0},{{28,44},0,0,0}}};
    // Four different watershed cuts. A braided wash opens across the
    // upper country, a fault keeps both ledges pressed against one wall,
    // a sill divides broad terraces, and a hanging cut has a narrow saddle.
    if(c.fold==0){c.nodes[2].rx+=7;c.nodes[4].ry+=5;c.nodes[3].p.y+=12;}
    if(c.fold==1){c.nodes[4].p.x=-62;c.nodes[5].p.x=13;c.nodes[5].p.y-=10;c.nodes[7].p.x+=side*9;}
    if(c.fold==2){c.nodes[3].p.y-=8;c.nodes[5].rx+=8;c.nodes[4].p.y+=9;c.nodes[6].p.x-=side*9;}
    if(c.fold==3){c.nodes[2].p.x+=14;c.nodes[3].p.x-=9;c.nodes[6].rx=8;c.nodes[5].grade+=2;}
    if(seed&1u)for(auto &node:c.nodes)node.p.x=-node.p.x;
    // 2.2.6 underlands: a wider, longer floor spreads the enrolled chambers, the
    // lost-party wicks and the keeper's den across the whole land (depth from the
    // cup edge at 44, across from the axis). The mouths and the cup steps stay.
    if(scaleX!=100 || scaleY!=100) {
        const int grow=std::min(150,std::min(scaleX,scaleY));
        for(int i=2;i<=10;++i) {
            auto &n=c.nodes[std::size_t(i)];
            n.p.x=n.p.x*scaleX/100;
            n.p.y=44+(n.p.y-44)*scaleY/100;
            n.rx=n.rx*grow/100;n.ry=n.ry*grow/100;
        }
    }
    return c;
}
inline const Country &country(unsigned seed,int theme,bool reversed,int scaleX=100,int scaleY=100) {
    struct Cached {unsigned seed=0;int theme=-1;bool reversed=false;int sx=100,sy=100;Country c;};
    thread_local Cached recent[64];
    auto &entry=recent[(seed^(seed>>9)^unsigned(theme)^unsigned(scaleX*7+scaleY))&63];
    if(entry.theme!=theme || entry.seed!=seed || entry.reversed!=reversed || entry.sx!=scaleX || entry.sy!=scaleY){
        entry={seed,theme,reversed,scaleX,scaleY,survey(seed,theme,reversed,scaleX,scaleY)};
    }
    return entry.c;
}
struct Ground {Region region=None;int ground=0,roof=0,water=-99;bool road=false;};
inline Ground column(const Country &c,int x,int y) {
    const int d=c.depthY(y);
    if(d<15 || d>south || std::abs(x)>width)return {};
    auto &n=c.nodes;
    constexpr int edges[][2]={{0,11},{11,2},{1,12},{12,3},{2,4},{3,5},{4,5},{4,6},{5,6},
        {6,7},{7,8},{8,9},{7,10},{10,9},{2,3},{2,5},{3,4}};
    float best=999;int grade=0;
    for(const auto &edge:edges){
        if((edge[0]==2 && edge[1]==3 && c.fold!=0) || (edge[0]==2 && edge[1]==5 && c.fold!=1) ||
           (edge[0]==3 && edge[1]==4 && c.fold!=2) || (edge[0]==4 && edge[1]==6 && c.fold==1) ||
           (edge[0]==5 && edge[1]==6 && c.fold==2))continue;
        const auto &a=n[edge[0]],&b=n[edge[1]];
        // Bounding boxes avoid a projection for distant galleries.
        if(x<std::min(a.p.x,b.p.x)-7 || x>std::max(a.p.x,b.p.x)+7 ||
           d<std::min(a.p.y,b.p.y)-7 || d>std::max(a.p.y,b.p.y)+7)continue;
        const auto p=underway::segment(a.p,b.p,x,d);
        if(p.distance<best){
            best=p.distance;grade=int(std::lround(a.grade+(b.grade-a.grade)*p.along));
        }
    }
    int chamber=-1;
    for(int i=2;i<=10;++i){
        const auto &s=n[i];
        if(std::abs(x-s.p.x)>s.rx || std::abs(d-s.p.y)>s.ry)continue;
        if(underway::oval(x,d,s.p,s.rx,s.ry)){chamber=i;break;}
    }
    if(chamber<0 && best>4.45f)return {};
    const Region region=chamber==9?Den:chamber>=6?Crosscut:
        chamber==2 || chamber==4?Watercourse:chamber==3 || chamber==5?HighWork:Gallery;
    const int descent=std::clamp((d-31)/5,0,30);
    if(chamber<0)return {region,grade-descent,grade+10+int(best/2)-descent,-99,true};
    const auto &room=n[chamber];int dx=x-room.p.x,dy=d-room.p.y;
    if(chamber==9 && std::max(std::abs(dx),std::abs(dy))<=14)
        return {Den,-33,-8,-99,best<=3.5f};
    int ground=room.grade,water=-99;
    const int edge=std::max(0,int(best)-3);
    const int terrace=std::abs(dx/4+dy/5+underway::wave(d+2*dx+c.turn,27)/5);
    if(region==Watercourse){
        const int seam=std::abs(dx+dy/2+underway::wave(2*d+c.turn,31)/3);
        ground+=std::clamp((seam-7)/3,-3,5);
        if(seam<8 && (c.theme==0 || c.theme==2 || c.theme==3) && best>4.5f && ground< -1)water=-1;
    } else if(region==HighWork)ground+=std::min(5,terrace/2);
    else if(region==Den)ground+=std::clamp((std::max(std::abs(dx),std::abs(dy))-13)/3,0,4);
    else ground+=std::min(2,terrace/3);
    if(best<9)ground=std::clamp(ground,grade-edge,grade+edge);
    const int roof=region==Den?21+std::min(3,std::abs(dx)/6):
                   region==Crosscut?12:21+std::min(4,terrace/3);
    return {region,std::clamp(ground,-6,11)-descent,roof-descent,
        water== -99?-99:water-descent,best<=3.5f};
}
// A reliable cue is fitted to the two alternating walls near the turn,
// away from the walking line. It also supplies the air light source.
inline Point wick(const Country &c,int node){
    const auto &s=c.nodes[node];
    return {s.p.x+(node%2?1:-1)*std::max(4,s.rx-5),c.worldY(s.p.y)};
}
inline bool northernTown(int townY){return (townY&2047)<224;}
}
