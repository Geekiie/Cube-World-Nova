#pragma once
#include "cube/VigilLand.h"
#include "cube/VigilLandWatch.h"
#include "cube/VigilRules.h"
#include "cube/Zone.h"
#include "cube/Spawn.h"
#include <algorithm>
#include <cmath>

namespace cube::vigil::station {
constexpr int sector(int p){return (p+384)/256-1;}
inline bool belongs(const Zone &z,int site,int slot) {
    const Post p=planned(site,slot);
    return z.m_position[0]==sites[site].x()/256+sector(p.x) &&
           z.m_position[1]==sites[site].y()/256+sector(p.y);
}
// Activity is independent of sector installation order. Every accepted
// station stands on an actual route, with tested body and shot clearance.
// A reload addresses the same mark even when the party approaches on foot
// from the far side or has left enemies behind in another loaded sector.
class Floor {
    const Zone &zone;
    int site,west,north;
    const Field &cell(int x,int y) const {return zone.m_fields[x-west+256*(y-north)];}
    bool free(int x,int y,int z,int height) const {
        const auto &f=cell(x,y);
        int k=z-f.m_baseZ;
        if(k<0)return false;
        for(int u=k;u<k+height&&u<f.m_size;++u)if(f.m_blocks[u].isSolid())return false;
        return true;
    }
    bool clear(Post &p,int slot,int radius,int height,bool ranged,int pass) const {
        const int x=p.x,y=p.y;
        const bool shooting=ranged && pass==0;
        const int separation=pass==2?5:8;
        const int margin=shooting?(std::max)(10,radius):radius;
        if(x-west<margin || y-north<margin || x-west>=256-margin || y-north>=256-margin ||
            !onFootpath(site,x,y))return false;
        auto close=[&](Pad q,int r){return (x-q.x)*(x-q.x)+(y-q.y)*(y-q.y)<r*r;};
        if(close(campPad(site),33)||close(coffer(site),4)||close(relic(site),4))return false;
        if(hasBoss(site)&&close({0,-48},shooting?42:36))return false;
        if(site==3&&x>=24&&x<=47&&y>=-70&&y<=-23)return false;
        for(int j=0;j<outposts(site);++j)if(close(outpost(site,j),22))return false;
        // Enemy stations precede visitor creation. Reserve even the posts
        // which open later, and keep a ranged actor's notice radius intact
        // if we have to relax its line of fire on the second search.
        for(int n=0;n<7;++n) {
            const Pad q=npc(site,n);
            // Preserve the original six-block gap on the empty route pad.
            const int gap=q.x==10 && q.y==48?6:ranged?35:24;
            if(close(q,gap))return false;
        }
        if((Shards&bit(site))&&close(shard(site),site==11&&slot==10?2:4))return false;
        if(site==6)for(int j=0;j<3;++j)if(close(brazier(j),4))return false;
        for(const auto *a:zone.m_spawns)if(a&&close({
            int(a->position[0])-sites[site].x(),int(a->position[1])-sites[site].y()},separation))return false;
        const auto &f=cell(x,y);
        const int h=f.m_groundZ+1,base=f.m_groundZ-f.m_baseZ;
        if(h<3||base<0||base>=f.m_size||!f.m_blocks[base].isSolid())return false;
        // The bridge and the flooded road cross on different floors.
        // The pursuing beast belongs above, even on a clearance reroute.
        if(site==9 && slot==1 && h<sites[site].z)return false;
        for(int dx=-radius;dx<=radius;++dx)for(int dy=-radius;dy<=radius;++dy) {
            if(!free(x+dx,y+dy,h,height))return false;
        }
        if(shooting) {
            const int dx=p.yaw==90?-1:p.yaw==-90?1:0,dy=p.yaw==0?1:p.yaw==180?-1:0;
            for(int n=2;n<=10;++n)if(!free(x+n*dx,y+n*dy,h+1,2))return false;
        }
        p.z=h;
        return true;
    }
public:
    Floor(const Zone &z,int s):zone(z),site(s),
        west(z.m_position[0]*256-sites[s].x()),north(z.m_position[1]*256-sites[s].y()){}
    Post choose(int slot,const Spawn &actor,bool shooting) const {
        Post plan=planned(site,slot);
        if(!slot||slot>=22){plan.z=sites[site].z;return plan;}
        const auto &size=actor.appearance.size;
        int radius=int(std::ceil(.5f*(std::max)(size[0],size[1])));
        const int h=(std::max)(4,int(std::ceil(size[2]+.25f)));
        for(int pass=0;pass<3;++pass) {
            const int limit=pass==0?7:pass==1?31:255;
            int r=pass==2?int(std::floor(.5f*(std::max)(size[0],size[1])+.49f)):radius;
            for(int d=0;d<=limit;++d)for(int j=-d;j<=d;++j)for(int side=0;side<4;++side) {
                int dx=side<2?j:side==2?-d:d,dy=side>=2?j:side==0?-d:d;
                Post p{plan.x+dx,plan.y+dy,plan.yaw};
                if(clear(p,slot,r,h,shooting,pass))return p;
            }
        }
        plan.z=ground(sites[site].x()+plan.x,sites[site].y()+plan.y);
        return plan;
    }
};
}
