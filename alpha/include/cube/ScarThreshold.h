#pragma once
#include "cube/World.h"
#include "cube/WorldBlocks.h"
#include <array>
#include <cmath>

namespace cube::wollay::scar_threshold {
using Point=plasma::Vector<3,Fixed>;
using Size=plasma::Vector<3,float>;

inline bool occupied(World &w,const Creature &traveler,const Point &where,const Size &size)
{
    for(const auto &entry:w.m_creatures) {
        const Creature *other=entry.second;
        if(!other || other==&traveler || other->m_entityData.hp<=0)continue;
        const auto &entity=other->m_entityData;
        const auto delta=Size(entity.position-where);
        if(std::abs(delta[2])>(size[2]+entity.appearance.size[2])*.5f+1.f)continue;
        const float clearance=entity.hostilityType==HostilityPlayer?1.15f:.3f;
        const float dx=(size[0]+entity.appearance.size[0])*.5f+clearance;
        const float dy=(size[1]+entity.appearance.size[1])*.5f+clearance;
        if(std::abs(delta[0])<dx && std::abs(delta[1])<dy)return true;
    }
    return false;
}

// 2.2.17 (freezes): with pending, a missing zone round the station is asked of the zone generation thread
// (World::wantZone) and the landing waits (false, *pending set) instead of generating it on this thread.
inline bool landing(World &w,const Zone::Object &station,Creature &traveler,int toward,Point &result,bool *pending=nullptr)
{
    const auto &body=traveler.m_entityData;
    const Size size{(std::max)(.6f,body.appearance.size[0]),(std::max)(.6f,body.appearance.size[1]),
                    (std::max)(1.f,body.appearance.size[2])};
    const int x0=int(station.position[0])+toward,y0=int(station.position[1]);
    const int stationBed=int(station.position[2])-1;
    constexpr int radius=4, width=2*radius+1;
    // The Crown paving crosses the four world-center zones. A cold lift must
    // finish those strips before an empty field can be mistaken for headroom.
    for(int zy=(y0-radius-1)/256;zy<=(y0+radius+1)/256;++zy)
        for(int zx=(x0-radius-1)/256;zx<=(x0+radius+1)/256;++zx)
            if(!w.zone(zx,zy)) {
                if(pending){w.wantZone(zx,zy);*pending=true;}
                else w.generateZone(zx,zy);
            }
    if(pending && *pending)return false;

    auto stand=[&](int x,int y,int bed,Point &point) {
        if(std::abs(x-int(station.position[0]))<2 && std::abs(y-int(station.position[1]))<2)return false;
        point={Fixed(x)+.5f,Fixed(y)+.5f,Fixed(bed+1)+size[2]*.5f+.008f};
        const auto lo=point-plasma::Vector<3,Fixed>(size*.5f);
        const auto hi=point+plasma::Vector<3,Fixed>(size*.5f);
        for(int yy=int(lo[1]);yy<=int(hi[1]);++yy)for(int xx=int(lo[0]);xx<=int(hi[0]);++xx) {
            const auto &support=w.getBlock(xx,yy,bed,nullptr);
            if(!support.isSolid() || support.blockType()==BlockLeaves || support.blockType()==BlockTree)return false;
            for(int z=bed+1;z<=int(hi[2]);++z)
                if(w.getBlock(xx,yy,z,nullptr).blockType()!=BlockAir)return false;
        }
        const auto sight=point+(traveler.sightPosition()-body.position);
        return !w.isBlocked(point,size,true) && w.canTouch(sight,station,5.f);
    };
    struct Step{int x,y,bed;Point point;};
    std::array<Step,width*width> queue{};
    bool seen[width][width]{};
    int head=0,tail=0;
    auto put=[&](int x,int y,int bed) {
        const int u=x-x0+radius,v=y-y0+radius;
        if(u<0 || u>=width || v<0 || v>=width || seen[u][v])return false;
        Point point;
        if(!stand(x,y,bed,point))return false;
        seen[u][v]=true;
        queue[tail++]={x,y,bed,point};
        return true;
    };
    // Preserve the familiar first tile, then try the exposed paved lip at the
    // lever if an old terrain edit has taken that tile out of the walkway.
    for(int r=0;r<=radius && !tail;++r)
        for(int u=-r;u<=r && !tail;++u)for(int v=-r;v<=r && !tail;++v)
            if((std::max)(std::abs(u),std::abs(v))==r)
                for(int dz:{0,1,-1,2,-2})
                    if(put(x0+u,y0+v,stationBed+dz))break;
    constexpr int step[4][2]={{1,0},{0,1},{-1,0},{0,-1}};
    while(head<tail) {
        const auto current=queue[head++];
        if(!occupied(w,traveler,current.point,size)){result=current.point;return true;}
        for(const auto &s:step)
            for(int dz:{0,1,-1})
                if(put(current.x+s[0],current.y+s[1],current.bed+dz))break;
    }
    return false;
}
}
