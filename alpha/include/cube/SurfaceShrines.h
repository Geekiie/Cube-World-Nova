#pragma once
#include "cube/World.h"
#include "cube/Zone.h"
#include <algorithm>
#include <cmath>
#include <limits>
#include <vector>

namespace cube { namespace surface_shrines {
using Point=plasma::Vector<3,Fixed>;

inline bool naturalGround(int material) {
    switch(material) {
    case BlockRoad:case BlockGround:case BlockGrass:case BlockRock:
    case BlockSand:case BlockSnow:case BlockSolid:return true;
    default:return false;
    }
}

// Read the finished column, including every block laid down after the terrain
// preview. Snow, sand and paving are good footholds; a drowned bed, a treetop,
// a house roof or masonry inside a mine are different places.
inline int exterior(Field *field) {
    if(!field)return -1;
    for(int z=field->m_baseZ+field->m_size-1;z>=std::max(1,field->m_baseZ);--z) {
        const auto &b=field->getBlock(z-field->m_baseZ);
        if(b.blockType()==BlockAir) {
            if(b.isInterior() || !b.isAboveWater())return -1;
            continue;
        }
        if(!b.isSolid() || b.isInterior() || !b.isAboveWater())return -1;
        return naturalGround(b.blockType())?z:-1;
    }
    return -1;
}
inline int footing(World &w,int x,int y,Zone *scope) {
    int z=exterior(w.getField(x,y,scope));
    if(z<1)return -1;
    constexpr int around[][2]={{0,-1},{1,0},{0,1},{-1,0}};
    int exits=0;
    for(const auto &step:around) {
        const int edge=exterior(w.getField(x+step[0],y+step[1],scope));
        if(edge>=1 && std::abs(edge-z)<=1)++exits;
    }
    return exits>=3?z:-1;
}
// Whether any column of a statue's 3x3 footprint around (x,y) is topped by road (2.2.9).
inline bool onRoad(World &w,int x,int y,Zone *scope) {
    for(int a=-1;a<=1;++a)for(int b=-1;b<=1;++b) {
        Field *f=w.getField(x+a,y+b,scope);
        const int z=exterior(f);
        if(z>=1 && f->getBlock(z-f->m_baseZ).blockType()==BlockRoad)return true;
    }
    return false;
}
// clearOfRoad (2.2.9, revision 7): a statue being seated never stands on a road or street.
inline bool findPatch(World &w,int x,int y,int radius,Zone *scope,Point &result,bool clearOfRoad=false) {
    auto test=[&](int a,int b) {
        const int z=footing(w,a,b,scope);
        if(z<1)return false;
        if(clearOfRoad && onRoad(w,a,b,scope))return false;
        result={Fixed(a)+.5f,Fixed(b)+.5f,Fixed(z+1)};
        return true;
    };
    if(test(x,y))return true;
    // Read exact near cells first. A wider coast search is sampled on a
    // four-block grid and ends after a fixed number of already loaded columns.
    for(int r=1;r<=radius;r+=(r<6?1:4)) {
        const int step=r<6?1:4;
        for(int n=-r;n<=r;n+=step) {
            if(test(x+n,y-r) || test(x+n,y+r))return true;
            if(n>-r && n<r && (test(x-r,y+n) || test(x+r,y+n)))return true;
        }
    }
    return false;
}
inline bool roadStatue(const Zone::ObjectState &s) {
    return s.type==StaticObjectStatue && s.unused38==0 &&
           s.size[0]==2.f && s.size[1]==2.f && s.size[2]==8.f;
}
inline void seat(World &w,Zone &z,Zone::ObjectState &s,bool clearOfRoad=false) {
    if(!roadStatue(s))return;
    Point dry;
    if(findPatch(w,int(s.position[0]),int(s.position[1]),45,&z,dry,clearOfRoad))s.position=dry;
}
inline void settle(World &w,Zone &z,bool clearOfRoad=false) {
    for(auto &s:z.m_objects) seat(w,z,s,clearOfRoad);
}
// 2.2.9 (the player: "When I died, I respawned right where I died"): every angel statue counts, not
// only the 2x2x8 road statues (2.2.8 removed most of those, and the fallback below then stood
// the traveler up a few blocks from the fall). A town's goddess (3x3x12, House.cpp), a road
// statue, and any other untagged goddess of at least 8 blocks (a dungeon mouth's) qualify.
// Tagged statues (unused38: home pieces, Scar devices, grove stations) are props, not shrines.
inline bool angel(const Zone::ObjectState &s) {
    return s.type==StaticObjectStatue && s.unused38==0 && s.size[2]>=7.9f;
}
// Where the traveler stands up beside a statue: solid ground a pace or two out from its plinth,
// near the statue's own height; else the nearest clear patch within 10 blocks of it.
inline bool beside(World &w,const Zone::ObjectState &s,Zone *z,Point &result) {
    const int sx=int(std::floor(float(s.position[0]))),sy=int(std::floor(float(s.position[1])));
    const int reach=int(std::ceil((std::max)(s.size[0],s.size[1])*.5f))+2;
    constexpr int sides[][2]={{0,-1},{1,0},{0,1},{-1,0},{1,1},{1,-1},{-1,1},{-1,-1}};
    for(int out=reach;out<=reach+3;++out)for(const auto &side:sides) {
        const int tx=sx+side[0]*out,ty=sy+side[1]*out;
        const int h=footing(w,tx,ty,z);
        if(h<1 || std::abs(float(h+1)-float(s.position[2]))>4.f)continue;
        result={Fixed(tx)+.5f,Fixed(ty)+.5f,Fixed(h+1)};
        return true;
    }
    return findPatch(w,sx,sy,10,z,result);
}
// The nearest angel statue to a point within `zones` zones each way (loaded zones only).
inline bool nearestAngel(World &w,const Point &origin,Point &statue,int zones=3) {
    const int x=int(origin[0]),y=int(origin[1]);
    float best=std::numeric_limits<float>::max();
    for(int dy=-zones;dy<=zones;++dy)for(int dx=-zones;dx<=zones;++dx) {
        auto *z=w.zone(x/256+dx,y/256+dy);
        if(!z)continue;
        for(const auto &s:z->m_objects) {
            if(!angel(s))continue;
            const float vx=float(s.position[0])-float(x),vy=float(s.position[1])-float(y),d=vx*vx+vy*vy;
            if(d<best){best=d;statue=s.position;}
        }
    }
    return best<std::numeric_limits<float>::max();
}
inline Point revival(World &w,const Point &origin) {
    const int x=int(origin[0]),y=int(origin[1]);
    {
        // The nearest angel within seven by seven zones (1,792 blocks), landing beside it.
        struct Candidate {float d; const Zone::ObjectState *s; Zone *z;};
        std::vector<Candidate> found;
        for(int dy=-3;dy<=3;++dy)for(int dx=-3;dx<=3;++dx) {
            auto *z=w.zone(x/256+dx,y/256+dy);
            if(!z)continue;
            for(const auto &s:z->m_objects) {
                if(!angel(s))continue;
                const float vx=float(s.position[0])-float(x),vy=float(s.position[1])-float(y);
                found.push_back({vx*vx+vy*vy,&s,z});
            }
        }
        std::sort(found.begin(),found.end(),[](const Candidate &a,const Candidate &b){return a.d<b.d;});
        for(const auto &c:found) {
            Point landing;
            if(beside(w,*c.s,c.z,landing))return landing;
        }
    }
    float best=std::numeric_limits<float>::max();
    Point favorite;
    constexpr int sides[][2]={{0,-4},{4,0},{0,4},{-4,0},{3,3},{3,-3},{-3,3},{-3,-3},
                              {0,-2},{2,0},{0,2},{-2,0}};
    for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx) {
        auto *z=w.zone(x/256+dx,y/256+dy);
        if(!z)continue;
        for(const auto &s:z->m_objects) {
            if(!roadStatue(s))continue;
            const int sx=int(s.position[0]),sy=int(s.position[1]);
            const int base=footing(w,sx,sy,z);
            if(base<1 || std::abs(float(s.position[2])-float(base+1))>1.25f)continue;
            for(const auto &step:sides) {
                const int tx=sx+step[0],ty=sy+step[1],h=footing(w,tx,ty,z);
                if(h<1 || std::abs(h-base)>1)continue;
                const float vx=float(tx-x),vy=float(ty-y),d=vx*vx+vy*vy;
                // The nearest dry shrine retains its outer forecourt if it fits.
                const float rank=float((sx-x)*(sx-x)+(sy-y)*(sy-y))+
                    (std::abs(step[0])+std::abs(step[1])<=2?.65f:0.f)+d*.000001f;
                if(rank>=best)continue;
                best=rank;favorite={Fixed(tx)+.5f,Fixed(ty)+.5f,Fixed(h+1)};
            }
        }
    }
    if(best<std::numeric_limits<float>::max())return favorite;
    // 2.2.9: no statue within reach: the public starting street (the start town's square), which
    // both the host and the local world resolved on finalized land. The place of the fall
    // (findPatch round the origin, 2.2.8) is kept only for a world with no arrival street.
    if(w.m_arrivalPosition[0].raw==0 && w.m_arrivalPosition[1].raw==0 && findPatch(w,x,y,124,nullptr,favorite))
        return favorite;
    return w.m_arrivalPosition;
}
} }
