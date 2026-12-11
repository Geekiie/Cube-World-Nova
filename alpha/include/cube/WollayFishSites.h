#pragma once
#define WOLLAY_FISH_SIGHTED_CAST 1
#include "cube/WollayAngling.h"
#include "cube/Fixed.h"
#include "cube/WollayWard.h"
#include "cube/WollayHeights.h"

namespace cube { namespace angling {
enum CastCell { ClearRay, CastSurface, SolidRay };
template<class Sample>
plasma::Vector<3,float> sightedCast(const plasma::Vector<3,Fixed> &camera,const plasma::Vector<3,Fixed> &hand,
                                     const plasma::Vector<3,float> &ray,float reach,Sample sample) {
    using Vec=plasma::Vector<3,float>;
    using Point=plasma::Vector<3,Fixed>;
    const float limit=(std::min)(192.f,Vec(camera-hand).length()+reach);
    for(float t=.25f;t<=limit;t+=.25f) {
        Point spot=camera+Point(ray*t);
        auto cell=sample(spot);
        if (cell==ClearRay) continue;
        if (cell==SolidRay) break;
        Vec direction(spot-hand);
        if (direction.dot(ray)<=0.f) continue;
        if (direction.squaredLength()>reach*reach || direction.squaredLength()<.01f) break;
        direction.normalize();
        return direction;
    }
    return ray;
}
// Count connected, two-block-deep columns around a submerged fish. Bounding
// the search keeps a deep sea check as cheap as a village millpond check.
template<class Wet> bool connectedWater(int x,int y,int z,Wet wet) {
    if (!wet(x,y,z) || !wet(x,y,z+1)) return false;
    struct Cell { int dx,dy; };
    Cell queue[49] = {{0,0}};
    bool seen[7][7] = {};
    seen[3][3] = true;
    int count=1;
    const Cell steps[] = {{-1,0},{1,0},{0,-1},{0,1}};
    for (int i=0;i<count;++i) {
        for (const auto &step : steps) {
            const int dx=queue[i].dx+step.dx,dy=queue[i].dy+step.dy;
            if (std::abs(dx)>3 || std::abs(dy)>3 || seen[dx+3][dy+3]) continue;
            seen[dx+3][dy+3]=true;
            if (!wet(x+dx,y+dy,z) || !wet(x+dx,y+dy,z+1)) continue;
            queue[count++]={dx,dy};
            if (count>=18) return true;
        }
    }
    return false;
}
#define WOLLAY_CONNECTED_SHOALS 1
// A fish can nose into a shallow lip or an ice hole while the real lake lies
// below or beside it. Flood only face-connected wet cells, allowing the bed
// to step. Count 18 distinct columns with two reachable wet cells in a row.
template<class Wet> bool reachesShoalWater(int x,int y,int z,Wet wet) {
    if(!wet(x,y,z)) return false;
    struct Cell { signed char x,y,z; };
    constexpr int width=9,height=7,mid=width/2,level=height/2;
    Cell queue[width*width*height]={{mid,mid,level}};
    unsigned char visited[width][width]{},water[width][width]{};
    visited[mid][mid]=water[mid][mid]=1u<<level;
    constexpr Cell steps[]={{-1,0,0},{1,0,0},{0,-1,0},{0,1,0},{0,0,-1},{0,0,1}};
    int tail=1,deepColumns=0;
    for(int head=0;head<tail;++head) for(const auto &step:steps) {
        const Cell &from=queue[head];
        const int a=from.x+step.x,b=from.y+step.y,c=from.z+step.z;
        if(a<0 || a>=width || b<0 || b>=width || c<0 || c>=height) continue;
        const unsigned char bit=static_cast<unsigned char>(1u<<c);
        if(visited[a][b]&bit) continue;
        visited[a][b]|=bit;
        if(!wet(x+a-mid,y+b-mid,z+c-level)) continue;
        unsigned char &column=water[a][b];
        const bool alreadyDeep=(column&(column>>1))!=0;
        column|=bit;
        if(!alreadyDeep && (column&(column>>1)) && ++deepColumns>=18) return true;
        queue[tail++]={static_cast<signed char>(a),static_cast<signed char>(b),static_cast<signed char>(c)};
    }
    return false;
}
enum SiteCell { Other, Lamp, OpenWater };
template<class Plants> bool hasCanalLamp(const Plants &plants,int model,int lit,int x,int y,int h) {
    for(const auto &lamp:plants)
        if(lamp.type==model && (lamp.flags&lit) && int(lamp.position[0])==x &&
           int(lamp.position[1])==y && int(lamp.position[2])==h) return true;
    return false;
}
enum BasinCell { Bed, Water, Air };
struct Found { int x,y,h; bool valid; };
template<class Read>
Found fountain(const wollay::TownPlan &town,int recordFloor,int zx,int zy,Read read) {
    if(town.compact) {
        if(wollay::openMarketTown(town.size)) return {0,0,0,false};
        // Koi shelter beside the lit central bridge, well below its waterline.
        const wollay::WardPoint pool{10,wollay::watersidePoolV(town)}, lantern{8,wollay::watersideLanternV(town)};
        const int x=wollay::wardX(town,pool), y=wollay::wardY(town,pool);
        int lx=wollay::wardX(town,lantern),ly=wollay::wardY(town,lantern);
        const int h=wollay::townPublicFloor(town,recordFloor);
        bool here=x/256==zx && y/256==zy && lx/256==zx && ly/256==zy;
        return {x,y,h-4,here && read(lx,ly,h+5)==Lamp && read(x,y,h-4)==OpenWater};
    }
    const wollay::WardPoint at{12,11},lamp{12,8};
    int x=wollay::wardX(town,at),y=wollay::wardY(town,at),lx=wollay::wardX(town,lamp),ly=wollay::wardY(town,lamp);
    int level=(std::max)(10,recordFloor)+wollay::terrace(town,at.v)-1;
    int light=(std::max)(10,recordFloor)+wollay::terrace(town,lamp.v)+6;
    bool here=!wollay::openMarketTown(town.size) && x/256==zx && y/256==zy && lx/256==zx && ly/256==zy;
    return {x,y,level,here && read(lx,ly,light)==Lamp && read(x,y,level)==OpenWater};
}
template<class Read>
Found caveLake(int ox,int blastY,int floor,Read read) {
    int u=heights::rooms[heights::Lake],v=blastY+66,level=heights::tunnelFloor(floor,u)-4;
    return {ox+u,v,level,read(ox+u,v,level)==OpenWater};
}
// Sample every natural supporting column before touching a single voxel.
template<class Ground,class Set>
Found mountainTarn(unsigned key,int ox,int oy,bool wild,Ground ground,Set set) {
    int x=ox+64+int(key%128),y=oy+64+int((key>>8)%128);
    const int top=ground(x,y),surface=top-2;
    if(!tarnEligible(top,wild,key)) return {x,y,0,false};
    int tops[17][15];
    for(int dx=-8;dx<=8;++dx) for(int dy=-7;dy<=7;++dy) {
        int h=ground(x+dx,y+dy);
        const int ellipse=dx*dx*49+dy*dy*64;
        if(std::abs(h-top)>3 || (ellipse>=2350 && h<=surface)) return {x,y,0,false};
        tops[dx+8][dy+7]=h;
    }
    for(int dx=-8;dx<=8;++dx) for(int dy=-7;dy<=7;++dy) {
        const int r=dx*dx*49+dy*dy*64;
        if(r>3136) continue;
        int bed=surface-(r>2350?1:r>1150?3:5);
        for(int h=bed;h<=(std::max)(tops[dx+8][dy+7],surface);++h)
            set(x+dx,y+dy,h,h==bed?Bed:h<=surface?Water:Air);
    }
    return {x,y,surface-2,true};
}
} }

