#pragma once
#include "cube/WickLand.h"
#include "cube/Zone.h"
#include "cube/Spawn.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace cube::wick::station {
struct Post {int x,y,yaw;}; // yaw 0 faces +y, 90 faces -x
// Slots are stable save addresses. A pair in a transept and a sentry in a
// quiet corner may fill the same slot on two entirely different islands.
constexpr Post wanted[Count][12]={
    // Hedges around the arch, reflection pools and a lone drowned intruder.
    {{},{-4,20,0},{11,25,90},{-48,44,180},{48,65,180},{},
     {54,-16,0},{-58,-51,0},{},{},{},{-75,49,0}},
    {},
    // Brass counters face each other across the central approach. The line
    // by the ruined dies can be peeled away from its supporting marksman.
    {{55,2,-90},{-51,7,-90},{-64,-3,-90},{21,7,90},{8,10,0},{-47,51,-90},
     {61,-11,0},{-60,-44,0},{61,-56,0},{},{79,8,-90},{-84,6,-90}},
    // Lookouts under the curtain, two pikes screen the keep breaker.
    {{-7,9,-90},{-22,0,-90},{-9,-8,-90},{46,48,-90},{67,35,0},{-51,32,0},
     {42,-13,90},{-62,-46,0},{54,-67,0},{-3,-92,0},{68,0,90},{-41,1,-90}},
    // Counter-fire between the torn stalls. The veiled intruder keeps
    // watch by the broken house, well off the street.
    {{-61,2,90},{-33,6,90},{39,6,90},{-37,-10,0},{23,7,90},{-72,-12,0},
     {69,-2,90},{-57,-37,180},{58,-53,0},{},{52,45,-90},{77,3,90}},
    // The boardwalk is the only dry firing lane through the reed beds.
    {{-59,-4,0},{-60,14,180},{3,17,0},{-48,1,90},{45,-1,90},{-79,2,-90},
     {60,-19,0},{-60,-54,0},{59,-44,0},{},{65,2,90},{-60,43,180}},
    // Blades on the far side of both prow reliefs. Another hides within
    // the blind chamber itself, behind the second wall.
    {{0,88,0},{-12,27,-90},{15,28,90},{-29,5,0},{63,-24,90},{-62,7,-90},
     {47,3,90},{-57,-32,0},{61,-59,0},{7,-92,0},{52,19,180},{-54,1,90}},
    // Offset the longbows so the scribe's cooling mark crosses the lane.
    {{0,89,0},{-48,65,180},{55,63,180},{-53,3,-90},{60,10,180},{-66,-7,0},
     {82,4,90},{-60,-63,0},{61,-49,0},{-21,12,-90},{13,6,0},{-80,3,-90}},
    // The executioners wait in the gaps between cells. A large warder
    // stands at each approach to the hanging cages.
    {{1,86,0},{-59,54,90},{53,53,-90},{-28,10,0},{25,8,90},{-52,-14,0},
     {52,-28,90},{-55,-60,0},{61,-72,180},{-5,-92,0},{60,1,90},{72,1,90}},
    // Flank the support piers and pair smiths with moving shields.
    {{-31,-3,90},{-52,31,180},{49,23,0},{-69,7,90},{10,10,0},{-56,-8,90},
     {73,-12,90},{-52,-37,0},{51,-54,0},{-2,-93,0},{56,0,90},{-78,2,90}},
    // A guarded aisle, a west transept crossing, interrupted sight lines
    // between the columns of two opposing choirs.
    {{-6,8,0},{-30,16,-90},{29,18,90},{-51,3,90},{34,-10,90},{-61,-9,0},
     {58,-10,90},{-55,-49,0},{58,-45,0},{6,-92,0},{72,2,90},{-76,4,-90}},
    // Nestlings circle the rib cage. Quills can shoot along its centre
    // while an exposed pike waits on the road to the ice frontier.
    {{0,87,0},{-43,47,-90},{43,48,90},{-16,6,-90},{19,8,0},{-66,2,-90},
     {62,-5,90},{-56,-53,0},{57,-41,0},{-7,-91,0},{77,3,90},{-80,-6,-90}},
    // Alternate sides of the ascending terraces and the hanging anchors.
    {{0,88,0},{-46,49,-90},{45,54,90},{-5,20,0},{9,14,0},{-63,-5,-90},
     {64,1,90},{-58,-40,180},{60,-49,0},{-3,-93,0},{41,-4,90},{-39,6,-90}},
    // Divided banks. Guards occupy the empty court in the absence of
    // a boss, and the last diviner stands behind the hidden ratchet.
    {{0,89,0},{-49,41,180},{61,11,180},{-54,-2,90},{63,26,90},{-71,2,-90},
     {50,2,90},{-15,-40,-90},{16,-47,90},{-1,-64,0},{78,-5,90},{-35,0,90}}
};
// Permanent level landing pads retained in the terrain plan. They are
// fallback sites if a restored architectural detail obstructs the new post.
constexpr Post landing[]={{0,90,180},{-44,74,-90},{46,78,90},{-52,16,-90},
    {55,12,90},{-85,-13,-90},{79,-23,90},{-60,-58,-90},{60,-77,90},
    {0,-92,0},{94,6,90},{-94,6,-90}};

class Floor {
    const Zone &zone;
    int site,level;
    std::vector<unsigned char> reachable;
    static constexpr int index(int x,int y){return x+128+(y+128)*256;}
    bool free(int n,int height) const {
        const Field &f=zone.m_fields[n];
        const int z=level-f.m_baseZ;
        if(z<=0 || z>f.m_size || !f.m_blocks[z-1].isSolid())return false;
        for(int k=z;k<z+height && k<f.m_size;++k)if(f.m_blocks[k].isSolid())return false;
        return true;
    }
    bool clear(Post p,int slot,int radius,int height,bool shooting) const {
        const int x=p.x,y=p.y;
        if(std::abs(x)>94 || std::abs(y)>94 || reachable[index(x,y)]!=1)return false;
        const auto close=[&](int u,int v,int r) {return (x-u)*(x-u)+(y-v)*(y-v)<r*r;};
        if(close(-12,56,33) || close(12,56,32) || close(-60,32,7) ||
           close(60,-32,7) || close(60,32,6))return false;
        if(site!=13 && close(0,-48,shooting?53:42))return false;
        // A later post keeps its guaranteed landing until placed.
        for(int j=slot;j<12;++j)if(close(landing[j].x,landing[j].y,8))return false;
        for(const auto *a:zone.m_spawns)if(a && close(int(a->position[0])-sites[site].x(),
            int(a->position[1])-sites[site].y(),8))return false;
        for(int dx=-radius;dx<=radius;++dx)for(int dy=-radius;dy<=radius;++dy) {
            if(!free(index(x+dx,y+dy),height) ||
               hazard(site,sites[site].x()+x+dx,sites[site].y()+y+dy))return false;
        }
        if(shooting) {
            const int dx=p.yaw==90?-1:p.yaw==-90?1:0,dy=p.yaw==0?1:p.yaw==180?-1:0;
            for(int j=2;j<=10;++j) {
                const Field &f=zone.m_fields[index(x+j*dx,y+j*dy)];
                const int h=level+1-f.m_baseZ;
                if(h<0 || (h<f.m_size && f.m_blocks[h].isSolid()))return false;
            }
        }
        return true;
    }
public:
    // Plan against this generation's actual voxel columns. The room check is
    // evaluated once per site and stays local to generation. An alcove must
    // connect to the street, even in the dry cistern and the roofed crypt.
    Floor(const Zone &z,int s):zone(z),site(s),level(sites[s].z),reachable(65536,0) {
        std::vector<unsigned short> open;
        open.reserve(32768);
        const auto offer=[&](int n) {
            if(reachable[n])return;
            reachable[n]=2;
            if(!free(n,4))return;
            reachable[n]=1;open.push_back(static_cast<unsigned short>(n));
        };
        offer(index(0,0));
        for(std::size_t i=0;i<open.size();++i) {
            const int n=open[i],x=n%256-128,y=n/256-128;
            if(x> -96)offer(n-1);
            if(x<96)offer(n+1);
            if(y> -96)offer(n-256);
            if(y<96)offer(n+256);
        }
    }
    Post choose(int slot,const Spawn &actor,bool shooting) const {
        if(!slot)return {0,-48,0};
        const auto &size=actor.appearance.size;
        const int r=int(std::ceil(.5f*(std::max)(size[0],size[1])));
        const int h=(std::max)(4,int(std::ceil(size[2]+.25f)));
        Post plan=wanted[site][slot-1];
        for(int d=0;d<=6;++d)for(int y=-d;y<=d;++y)for(int x=-d;x<=d;++x) {
            if((std::max)(std::abs(x),std::abs(y))!=d)continue;
            Post p{plan.x+x,plan.y+y,plan.yaw};
            if(clear(p,slot,r,h,shooting))return p;
        }
        return landing[slot-1];
    }
};
}
