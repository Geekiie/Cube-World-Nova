#pragma once
#include "cube/VigilLand.h"
#include "cube/VigilRules.h"
#include "cube/Zone.h"
#include "cube/Spawn.h"
#include <algorithm>
#include <cmath>
#include <vector>

namespace cube::vigil::station {
// Local x/y, heading toward the player route, absolute first air. Slot
// numbers survive a reload even when a different flank is the first seen.
struct Post {int x,y,yaw,z=0;};
constexpr Post sentries[Count][7]={
    {{-21,18,0},{-37,6,-90},{38,14,90},{58,-59,0},{-63,8,-90},{-59,-41,0},{60,-8,90}},
    {{-74,6,-90}},
    {{23,13,0},{8,3,-90},{-40,25,90},{51,16,90},{-67,-19,0},{70,-53,0},{-60,48,180}},
    {{-23,17,0},{-7,5,90},{33,29,0},{-44,5,-90},{61,-11,90},{-70,-44,0},{71,47,90}},
    {{19,20,0},{40,11,90},{-32,16,-90},{63,-3,0},{-64,-24,0},{-63,-58,0},{72,52,90}},
    {{-15,14,0},{-32,1,-90},{22,6,90},{60,11,180},{-60,-23,0},{56,45,180},{-54,-56,0}},
    {{-8,14,0},{-35,18,-90},{38,21,90},{-53,-11,0},{49,-21,180},{58,-48,0},{-51,54,180}},
    {{-22,18,0},{-9,2,90},{23,14,90},{53,24,180},{62,-18,0},{-64,23,-90},{-57,-64,0}},
    {{20,18,0},{39,5,90},{-27,7,-90},{-55,-17,0},{64,10,180},{-62,-51,0},{52,53,90}},
    {{-8,18,0},{-24,7,-90},{26,13,90},{-61,-16,0},{50,25,90},{-60,-46,0},{68,49,180}},
    {{-5,21,0},{13,15,0},{38,17,90},{-50,17,-90},{67,-13,0},{-61,-62,0},{65,56,90}},
    {{-33,18,0},{-17,5,90},{15,13,90},{7,-41,0},{55,-29,0},{-47,-25,90},{61,54,180}},
    {{19,11,0},{-16,13,-90},{43,13,90},{-63,-38,0},{70,-41,0},{54,52,180},{-64,17,-90}},
    {{-4,18,0},{34,18,90},{-31,14,-90},{61,11,180},{-70,-30,0},{50,-55,90},{-58,42,180}},
    {{20,19,0},{25,5,90},{-22,13,-90},{58,16,90},{-61,-11,-90},{-60,-46,0},{61,55,90}},
    {{-23,16,0},{-46,16,-90},{-9,1,0},{60,-9,0},{42,19,0},{-44,-23,-90},{60,-52,0}},
    {{17,16,0},{-28,16,-90},{12,6,90},{57,-24,0},{-58,-39,0},{64,49,180},{-58,40,-90}},
    {{-21,18,0},{-44,7,-90},{34,9,90},{-58,-40,0},{63,-6,90},{56,39,180},{-60,43,-90}},
    {{29,13,0},{11,13,-90},{-26,18,90},{60,-45,180},{-54,9,-90},{67,41,90},{-69,-12,0}},
    {{-22,15,0},{27,16,90},{51,13,90},{62,-61,0},{-61,-24,0},{63,50,90},{-66,41,180}},
    {},
    {{-25,18,0},{-32,2,-90},{32,17,90},{-15,-48,0},{60,15,90},{-61,-13,0},{-56,-30,0}},
    {{24,12,0},{38,19,90},{-36,9,-90},{-61,13,-90},{55,-36,0},{-56,-50,0},{67,55,180}},
    {{-13,18,0},{23,17,90},{-38,14,-90},{-63,-10,0},{58,16,90},{-62,-55,0},{68,55,180}},
    {{26,15,0},{14,1,90},{-36,16,-90},{17,-41,0},{54,-25,0},{-55,-52,0},{62,51,180}},
    {{-14,17,0},{-22,8,-90},{45,11,90},{57,-14,0},{-53,25,-90},{55,-51,0},{-54,48,180}},
    {{-21,14,0},{-38,5,-90},{29,11,90},{10,-43,0},{59,17,90},{-56,-51,0},{-53,43,180}},
    {{20,17,0},{32,11,90},{-51,12,-90},{-63,-8,0},{61,-41,0},{62,44,180},{-33,16,0}},
    {{-24,16,0},{-52,17,-90},{63,12,90},{-58,-20,0},{57,-17,0},{65,-45,0},{-58,48,180}},
    {{12,13,0}}
};
struct Patrol {int site,slot,x,y,yaw;};
// Named guardians, giants with their own court, and quest-bearing fights.
constexpr Patrol special[]={
    {0,9,59,-59,0},{1,1,-74,6,-90},{2,19,-58,16,-90},
    {4,11,63,-5,90},{5,14,61,9,90},{6,11,-56,-10,-90},{6,12,-45,-16,0},{6,14,45,24,90},
    {8,2,65,-8,90},{8,5,10,7,-90},{8,21,32,16,90},{9,1,-9,12,0},{9,21,-60,-37,0},
    {11,9,0,-46,0},{11,10,72,25,90},{12,8,-60,7,-90},{13,16,60,8,90},
    {14,8,-60,-12,-90},{14,16,60,12,90},{15,13,39,13,0},{15,14,46,17,0},{15,15,38,27,0},
    {17,4,-58,-47,0},{17,9,63,-10,0},{18,8,-61,7,-90},{19,9,58,9,90},{19,10,64,-55,0},
    {21,6,-31,2,0},{21,21,-61,-36,0},{22,7,-61,-13,-90},{22,8,60,-17,90},
    {24,8,-56,6,-90},{25,2,-17,14,0},{25,7,61,12,90},
    {26,1,-19,16,0},{26,11,0,-38,0},{26,20,-22,-58,-90},
    {27,7,60,-12,90},{27,19,-32,12,0}
};

class Floor {
    const Zone &zone;
    int site;
    std::vector<short> groundZ;
    std::vector<unsigned char> reached;
    static constexpr int index(int x,int y){return x+128+(y+128)*256;}
    bool free(int n,int base,int height) const {
        const auto &f=zone.m_fields[n];
        int k=base-f.m_baseZ;
        if(k<0)return false;
        for(int u=k;u<k+height && u<f.m_size;++u)if(f.m_blocks[u].isSolid())return false;
        return true;
    }
    bool clear(Post p,int slot,int radius,int height,bool shooting,bool named,int separation) const {
        const int x=p.x,y=p.y;
        if(std::abs(x)>92 || std::abs(y)>92 || !reached[index(x,y)])return false;
        const int h=groundZ[index(x,y)];
        auto close=[&](int u,int v,int r){return (x-u)*(x-u)+(y-v)*(y-v)<r*r;};
        if(close(-12,56,30) || close(12,56,29) || close(-60,32,5) ||
           close(60,-32,6) || close(60,32,5) || close(-60,-32,4))return false;
        if(hasBoss(site)&&close(0,-48,named?35:shooting?46:39))return false;
        // After the slam the exit stair occupies this side of the yard.
        if(site==3&&x>=24&&x<=47&&y>=-70&&y<=-23)return false;
        for(int j=0;j<outposts(site);++j) {
            const auto b=outpost(site,j);
            if(close(b.x,b.y,22))return false;
        }
        if((Shards&bit(site)) && close(shard(site).x,shard(site).y,site==11&&slot==10?2:4))return false;
        for(auto q:special)
            if(q.site==site && q.slot>slot && close(q.x,q.y,9))return false;
        for(const auto *a:zone.m_spawns)if(a && close(int(a->position[0])-sites[site].x(),
            int(a->position[1])-sites[site].y(),separation))return false;
        for(int dx=-radius;dx<=radius;++dx)for(int dy=-radius;dy<=radius;++dy) {
            int n=index(x+dx,y+dy);
            if(!groundZ[n] || groundZ[n]>h || !free(n,h,height))return false;
        }
        if(shooting) {
            const int dx=p.yaw==90?-1:p.yaw==-90?1:0,dy=p.yaw==0?1:p.yaw==180?-1:0;
            for(int j=2;j<=10;++j)if(!free(index(x+j*dx,y+j*dy),h+1,2))return false;
        }
        return true;
    }
public:
    // Flood actual columns from the lit side of the entrance. This includes
    // heights of bridges, terraces and stairs; a blind cell is never chosen.
    Floor(const Zone &z,int s):zone(z),site(s),groundZ(65536,0),reached(65536,0) {
        for(int y=-99;y<=99;++y)for(int x=-99;x<=99;++x) {
            int n=index(x,y);
            const auto &f=zone.m_fields[n];
            int h=f.m_groundZ+1,k=h-f.m_baseZ;
            if(h<3 || k<=0 || k>f.m_size || !f.m_blocks[k-1].isSolid() || !free(n,h,4))continue;
            if(hazard(site,sites[site].x()+x,sites[site].y()+y))continue;
            groundZ[n]=short(h);
        }
        std::vector<int> open;
        open.reserve(32768);
        open.push_back(index(-8,56));
        reached[open[0]]=1;
        for(std::size_t k=0;k<open.size();++k) {
            int n=open[k];
            for(int m:{n-1,n+1,n-256,n+256}) {
                if(reached[m] || !groundZ[m] || std::abs(groundZ[m]-groundZ[n])>1)continue;
                reached[m]=1;
                open.push_back(m);
            }
        }
    }
    Post choose(int slot,const Spawn &actor,bool shooting) const {
        const int base=sites[site].z;
        if(!slot)return {0,-48,0,base};
        if(slot>=22)return slot==22?Post{0,-65,0,base}:Post{slot==23?-13:13,-49,0,base};
        const auto &size=actor.appearance.size;
        const int radius=int(std::ceil(.5f*(std::max)(size[0],size[1])));
        const int h=(std::max)(4,int(std::ceil(size[2]+.25f)));
        Post plan=sentries[site][(slot-1)/3];
        // A front rank with support either side, rotated into the passage.
        int wing=(slot-1)%3;
        if(wing) {
            int offset=wing==1?9:-9;
            if(plan.yaw==90 || plan.yaw==-90)plan.y+=offset;
            else plan.x+=offset;
        }
        bool named=false;
        for(auto q:special)if(q.site==site && q.slot==slot) {
            plan={q.x,q.y,q.yaw,0};named=true;break;
        }
        // Try the local mark with full sightline, then the same room with
        // the actor turned toward an obstruction or the adjacent gallery.
        for(int pass=0;pass<3;++pass) {
            int limit=pass==0?9:pass==1?30:188;
            int r=pass==2?int(std::floor(.5f*(std::max)(size[0],size[1])+.49f)):radius;
            for(int d=0;d<=limit;++d)for(int j=-d;j<=d;++j)for(int side=0;side<4;++side) {
                int dx=side<2?j:side==2?-d:d,dy=side>=2?j:side==0?-d:d;
                Post p{plan.x+dx,plan.y+dy,plan.yaw};
                if(clear(p,slot,r,h,shooting && !pass,named,pass==2?5:8)) {
                    p.z=groundZ[index(p.x,p.y)];
                    return p;
                }
            }
        }
        // A malformed third-party body must never index an absent landing.
        // Survey treats this reserved site as an allocation failure.
        return {-8,56,0,base};
    }
};
}
