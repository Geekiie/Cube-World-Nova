#pragma once
// Opted-in, pre-listener checks in a disposable server installation.
// Keep the failing place and actor id in the isolated survey report.
#include "cube/VigilRuntime.h"
#include "cube/VigilMail.h"
#include "cube/VigilLand.h"
#include "cube/VigilRoster.h"
#include "cube/Spawn.h"
#include "cube/World.h"
#include "cube/WorldDimensions.h"
#include "cube/CreatureIds.h"
#include "cube/ItemIds.h"
#include "VigilFightSurvey.h"
#include <algorithm>
#include <chrono>
#include <iostream>
#include <string>
#include <vector>

namespace cube::vigil {
namespace survey_detail {
struct Log {
    std::ostream &out;
    int errors=0;
    void check(bool good,int site,const char *what,int detail=-1) {
        out<<(good?"PASS":"FAIL")<<" site="<<site<<" "<<what;
        if(detail>=0)out<<" "<<detail;
        out<<std::endl;
        if(!good)++errors;
    }
};

inline Zone *generate(World &w,int i) {
    int x=sites[i].x()/256,y=sites[i].y()/256;
    if(!w.zone(x,y))w.generateZone(x,y);
    return w.zone(x,y);
}

// Traverse real native solids with and without hazard tiles. A graph edge
// allows a one-block step up or down and the clearance for a human player.
// This checks voxel collision, independently of progression and door states.
struct Walk {
    std::vector<short> z;
    std::vector<unsigned char> reached;
    explicit Walk(Zone &zone,int i,bool dry):z(65536,-1),reached(65536,0) {
        const Site &s=sites[i];
        for(int n=0;n<65536;++n) {
            const int x=(n%256)-128,y=(n/256)-128;
            if(dry && hazard(i,s.x()+x,s.y()+y))continue;
            auto &f=zone.m_fields[n];
            if(!f.m_size || f.m_groundZ<2)continue;
            int at=f.m_groundZ-f.m_baseZ;
            if(at<0 || at>=f.m_size) continue;
            // A small paving lip, doorstep or slight depression is fine.
            for(int d:{0,1,-1}) {
                if(!f.getBlock(at+d).isSolid())continue;
                bool open=true;
                for(int h=1;h<=4;++h)if(f.getBlock(at+d+h).isSolid())open=false;
                if(open) {z[n]=short(f.m_groundZ+d+1); break;}
            }
        }
        std::vector<int> queue;
        queue.reserve(65536);
        constexpr int start=(128-8)+(128+56)*256;
        if(z[start]!=s.z)return;
        reached[start]=1;
        queue.push_back(start);
        for(size_t k=0;k<queue.size();++k) {
            int n=queue[k];
            for(int step:{-256,-1,1,256}) {
                int m=n+step;
                if(m<0 || m>=65536 || reached[m] || z[m]<0)continue;
                if((n%256==255 && step==1) || (n%256==0 && step==-1))continue;
                if(std::abs(z[n]-z[m])>1)continue;
                reached[m]=1;queue.push_back(m);
            }
        }
    }
    bool path(int x,int y,int level) const {
        if(x< -128 || y< -128 || x>127 || y>127)return false;
        int n=x+128+(y+128)*256;
        return reached[n] && z[n]==level;
    }
};

// A second, independent walk uses native body and object collision.
// Start at every arrival seam and follow adjacent ground squares. Model
// already-unlocked gates for this route only and restore them before return.
inline void arrivals(World &w,Zone &zone,int i,const Walk &dry,Log &log,bool broken=false) {
    const auto &site=sites[i];
    const plasma::Vector<3,float> body(.92f,.92f,2.2f);
    std::vector<Zone::Object *> doors;
    for(auto &o:zone.m_objects) {
        const int k=slot(o.unused38);
        if(!fixture(o.unused38)||k<Gate||k>=Gate+Roads||!o.active)continue;
        Point at=o.position;at[2]+=Fixed(1.15f);
        log.check(w.isBlocked(at,body,true),i,"closed object collision",k-Gate);
        o.active=0;doors.push_back(&o);
        log.check(!w.isBlocked(at,body,true),i,"released object collision",k-Gate);
    }
    std::vector<unsigned char> clear(65536,0);
    for(int n=0;n<65536;++n)if(dry.z[n]>0) {
        Point at{Fixed(site.x()-128+n%256)+.5f,Fixed(site.y()-128+n/256)+.5f,Fixed(dry.z[n])+1.15f};
        clear[n]=!w.isBlocked(at,body,true) && w.isOnGround(at,body);
    }
    auto index=[](int x,int y){return x+128+256*(y+128);};
    std::vector<int> starts,goals{index(-9,56),index(12,59),index(3,-48)};
    for(int n=0;n<4;++n) {
        int fire=i+n*Count;
        if(!validFire(fire))continue;
        if(i==3 && n==1 && !broken)continue; // below the intact stone cover
        const Point here=arrival(fire);
        int x=int(here[0])-site.x(),y=int(here[1])-site.y();
        starts.push_back(index(x,y));
        log.check(dry.path(x,y,int(here[2])) && clear[starts.back()],i,"dry native checkpoint arrival",fire);
    }
    // Check the actual objects from a standing point in reach. The
    // collection or interaction block itself may deliberately be solid.
    for(const auto &o:zone.m_objects) {
        if(!fixture(o.unused38))continue;
        int k=slot(o.unused38);
        if(k>=Gate && k<Gate+Roads)continue;
        if(i==3 && k==Trophy && !broken)continue;
        const int x=int(o.position[0])-site.x(),y=int(o.position[1])-site.y();
        int at=-1;
        for(int d:{3,2,4})for(int step:{d,-d,256*d,-256*d}) {
            int m=index(x,y)+step;
            if(m>=0 && m<65536 && clear[m] && dry.reached[m] && std::abs(dry.z[m]-int(o.position[2]))<=1)
                at=m;
        }
        log.check(at>=0,i,"standing point by fixture",k);
        if(at>=0)goals.push_back(at);
    }
    if(i==18)goals.push_back(index(41,-48));
    // Verify the actual return landings as well as decorative sightlines.
    // These sit beyond a blind bend, elevated floor or second staircase.
    switch(i) {
    case 0:case 17:goals.push_back(index(72,-50));goals.push_back(index(60,-59));break;
    case 8:goals.push_back(index(-47,-93));goals.push_back(index(-60,-74));break;
    case 11:goals.push_back(index(36,-69));break;
    case 15:goals.push_back(index(42,1));goals.push_back(index(42,21));break;
    case 16:goals.push_back(index(-78,-17));break;
    case 19:goals.push_back(index(65,-54));break;
    case 21:goals.push_back(index(-29,-36));break;
    case 23:case 24:goals.push_back(index(82,21));break;
    case 25:goals.push_back(index(0,14));break;
    case 26:goals.push_back(index(-22,-58));break;
    case 27:goals.push_back(index(-32,12));break;
    case 28:goals.push_back(index(-80,-17));break;
    }
    for(int j=0;j<Roads;++j) {
        if(warp(j))continue;
        const int to=links[j].a==i?links[j].b:links[j].b==i?links[j].a:-1;
        if(!valid(to))continue;
        const int dx=sites[to].col-site.col,dy=sites[to].row-site.row;
        const int edge=dx+dy>0?127:128;
        starts.push_back(index(edge*dx,edge*dy));
        goals.push_back(index(dx*95,dy*95));
        // Do not accept a flood that can bypass a boulder by running
        // round the outside of the tower or dropping off its handrail.
        // Sweep the intended aisle at full avatar height. On steep roads
        // both returning flights must work, including each turning step.
        bool safe=true;
        const bool turn=elevator(j)||std::abs(sites[to].z-site.z)>48;
        auto checkStep=[&](int f,int side) {
            int u=f*dx-side*dy,v=f*dy+side*dx,n=index(u,v);
            const int expected=ground(site.x()+u,site.y()+v);
            auto &field=zone.m_fields[n];
            bool pass=clear[n] && dry.path(u,v,expected);
            for(int h=0;h<5;++h)pass&=!field.getBlock(expected+h-field.m_baseZ).isSolid();
            if(!pass && safe)log.out<<"AISLE from="<<i<<" to="<<to<<" f="<<f<<" side="<<side
                <<" native="<<int(clear[n])<<" ground="<<expected<<" walk="<<dry.z[n]<<std::endl;
            safe&=pass;
        };
        for(int f=95;f<=edge;++f) {
            if(!turn||f<=107||f>=124)
                for(int t=-2;t<=2;++t)checkStep(f,t);
            if(turn && f>=105 && f<=126)for(int sign:{-1,1})
                for(int t=f<=107||f>=124?3:15;t<=17;++t)checkStep(f,sign*t);
        }
        log.check(safe,i,"full native crossing and return flights",j);
    }
    std::vector<int> distance(65536,-1),queue;
    queue.reserve(65536);
    for(int start:starts) {
        queue.clear();
        std::fill(distance.begin(),distance.end(),-1);
        if(clear[start]) {queue.push_back(start);distance[start]=0;}
        for(size_t k=0;k<queue.size();++k) {
            const int n=queue[k];
            for(int step:{-256,-1,1,256}) {
                int m=n+step;
                if(m<0 || m>=65536 || !clear[m] || distance[m]>=0)continue;
                if((n%256==255 && step==1) || (n%256==0 && step==-1))continue;
                if(std::abs(dry.z[n]-dry.z[m])>1)continue;
                queue.push_back(m);distance[m]=distance[n]+1;
            }
        }
        bool good=true;
        log.out<<"WALK site="<<i<<" from="<<start%256-128<<","<<start/256-128<<" fire_npc_arena_exits=";
        for(int goal:goals) {
            log.out<<distance[goal]<<",";
            good&=distance[goal]>=0;
        }
        log.out<<std::endl;
        log.check(good,i,"unassisted arrival to hearth guide court and all roads",start);
    }
    for(auto *o:doors)o->active=1;
}

// Only run after the district generation measurements, so warming either
// flank of a crossing never skews its cold-start timing. Check the rider's
// body and the entire rail and chain envelope from either platform.
inline void cables(World &w,Log &log) {
    for(int j=0;j<Roads;++j)if(elevator(j)) {
        const Link &link=links[j];
        std::vector<Zone::Object *> closed;
        bool ok=true;
        for(int i:{link.a,link.b}) {
            auto *zone=w.zone(sites[i].x()/256,sites[i].y()/256);
            if(!zone){ok=false;continue;}
            for(auto &o:zone->m_objects)if(o.unused38==tag(i,Gate+j) && o.active) {
                closed.push_back(&o);o.active=0;
            }
        }
        log.check(ok,-1,"cable terminals present",j);
        if(!ok) {
            for(auto *door:closed)door->active=1;
            continue;
        }
        for(int i:{link.a,link.b}) {
            const auto &a=sites[i],&b=sites[i==link.a?link.b:link.a];
            const int dx=b.col-a.col,dy=b.row-a.row;
            const plasma::Vector<3,float> traveler(.92f,.92f,2.2f);
            const plasma::Vector<3,float> cage(dx?3.28f:3.9f,dx?3.9f:3.28f,7.9f);
            int blockedBody=0,blockedCage=0;
            for(int n=0;n<=1024;++n) {
                float t=float(n)/1024;
                t=t*t*(3.f-2.f*t);
                const float span=96.f+64.f*t;
                Point feet{Fixed(a.x())+Fixed(.5f+span*dx),Fixed(a.y())+Fixed(.5f+span*dy),
                           Fixed(a.z)+Fixed((b.z-a.z)*t)+Fixed(carriageRise(j,t))};
                auto wouldBlock=[&](const plasma::Vector<3,float> &size) {
                    Point center=feet;
                    center[2]+=Fixed(.5f*size[2]);
                    return w.isBlocked(center,size,true);
                };
                const bool body=wouldBlock(traveler),rail=wouldBlock(cage);
                if((body&&!blockedBody) || (rail&&!blockedCage))
                    log.out<<"CABLE obstruction road="<<j<<" from="<<i<<" sample="<<n
                           <<" feet="<<int(feet[0])-a.x()<<","<<int(feet[1])-a.y()<<","<<float(feet[2])
                           <<" body="<<body<<" cage="<<rail<<std::endl;
                blockedBody+=body;blockedCage+=rail;
            }
            log.check(!blockedBody,i,"1025 rider clearance samples on road",j);
            log.check(!blockedCage,i,"1025 deck rail and chain samples on road",j);
        }
        for(auto *door:closed)door->active=1;
    }
}

// With the gate down visit each accessible approach. Release it and
// test the complete causeway from both sides. No live save is touched.
inline void shoulders(World &w,Log &log) {
    auto previous=w.m_vigil;
    w.m_vigil=std::make_shared<State>();
    auto &v=*w.m_vigil;
    v.writable=true;
    for(int i=0;i<Count;++i)if(hasBoss(i))v.record.bosses|=bit(i);
    v.record.fires=(1u<<Count)-1;
    v.record.story=Drawn|Kindled|Banner|Basin|Flames|Chalice|Vows|Bell|Return|Bridge;
    std::vector<std::pair<Zone::Object *,int>> gates;
    for(const auto &a:sites)if(auto *z=w.zone(a.x()/256,a.y()/256))
        for(auto &o:z->m_objects)if(fixture(o.unused38) && slot(o.unused38)>=Gate && slot(o.unused38)<Gate+Roads)
            gates.emplace_back(&o,int(o.active));
    long long visitor=319;
    while(w.m_creatures.count(visitor))++visitor;
    auto p=std::make_unique<Creature>(visitor);
    p->m_legacySeal.fill(37);
    auto &body=p->m_entityData;
    body.hostilityType=HostilityPlayer;body.hp=20;body.appearance.size={.92f,.92f,2.2f};
    w.m_creatures.emplace(p->m_id,p.get());
    std::list<Creature *> party{p.get()};
    auto &s=v.party[p->m_id];
    s.loaded=true;s.seal=p->m_legacySeal;s.retry=-1;
    std::set<Zone *> changed;
    ServerUpdates out;
    for(int j=0;j<Roads;++j)if(!warp(j))for(bool lock:{true,false}) {
        v.record.gates=((1u<<Roads)-1) & ~(lock?bit(j):0u);
        for(auto &g:gates)g.first->active=lock && slot(g.first->unused38)==Gate+j;
        const Link &link=links[j];
        for(int i:{link.a,link.b}) {
            const int other=i==link.a?link.b:link.a;
            const auto &a=sites[i],&b=sites[other];
            int dx=b.col-a.col,dy=b.row-a.row;
            if(lock && !accessible(v.record,i))continue;
            bool pass=accessible(v.record,i)&&(lock||accessible(v.record,other));
            s.book.checkpoint=i;
            for(int f:{95,103,104,116,125})for(int side:{-6,0,6}) {
                int x=a.x()+dx*f-dy*side,y=a.y()+dy*f+dx*side;
                Point at{Fixed(x)+.5f,Fixed(y)+.5f,Fixed(ground(x,y))+1.15f};
                bool walk=!w.isBlocked(at,body.appearance.size,true)&&w.isOnGround(at,body.appearance.size);
                body.position=at;
                v.beat=0;out.scarPassages.clear();
                tick(w,party,25,out,changed);
                bool sealed=false;
                for(const auto &e:out.scarPassages)sealed|=e.player==p->m_id&&e.reply==Receipt+Sealed;
                const bool recall=lock&&f>=104;
                const bool position=recall?
                    int(body.position[0])==a.x()+dx*92 && int(body.position[1])==a.y()+dy*92 :
                    int(body.position[0])==x && int(body.position[1])==y;
                bool dry=true;
                if(recall) {
                    Point place=body.position;place[2]+=Fixed(.05f);
                    dry=where(place)==i && !w.isBlocked(place,body.appearance.size,true) &&
                        w.isOnGround(place,body.appearance.size);
                }
                if(!walk || !position || !dry || sealed!=recall) {
                    pass=false;
                    log.out<<"ROAD test="<<j<<" from="<<i<<" f="<<f<<" side="<<side
                           <<" walk="<<walk<<" sealed="<<sealed<<" recalled="<<recall
                           <<" position="<<position<<" return_safe="<<dry<<std::endl;
                }
            }
            log.check(pass,i,lock?"closed approach guard":"open road through shoulders",j);
        }
    }
    for(auto &g:gates)g.first->active=g.second;
    w.m_creatures.erase(p->m_id);
    w.m_vigil=previous;
}

inline void terrain(World &w,Log &log) {
    std::set<long long> identities;
    int ends[Roads]={};
    for(int i=0;i<Count;++i) {
        const Site &s=sites[i];
        auto before=std::chrono::steady_clock::now();
        // Profile the same region neighbourhood that generateZone requests.
        // Do this before zone timing to distinguish cold records from geometry.
        for(int dx=-1;dx<=1;++dx)
            for(int dy=-1;dy<=1;++dy)
                w.generateRegion(s.x()/BlocksPerRegion+dx,s.y()/BlocksPerRegion+dy);
        const auto ready=std::chrono::steady_clock::now();
        log.out<<"REGIONS site="<<i<<" us="
               <<std::chrono::duration_cast<std::chrono::microseconds>(ready-before).count()<<std::endl;
        before=std::chrono::steady_clock::now();
        if(i==3 && !w.zone(s.x()/256,s.y()/256))
            log.check(!setGreatwoodCourt(w,true)&&!w.zone(s.x()/256,s.y()/256),
                      i,"deferred floor change does not load absent zone");
        Zone *zone=generate(w,i);
        auto ms=std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-before).count();
        log.check(zone!=nullptr,i,"generated");
        if(!zone)continue;
        Walk field(*zone,i,false),dry(*zone,i,true);
        arrivals(w,*zone,i,dry,log);
        unsigned hazards=0,obstructions=0,blocks=0;
        for(int y=-128;y<=127;++y)for(int x=-128;x<=127;++x) {
            auto &f=zone->m_fields[x+128+(y+128)*256];
            blocks+=unsigned(f.m_size);
            if(hazard(i,s.x()+x,s.y()+y))++hazards;
            if(x*x+(y+48)*(y+48)>30*30)continue;
            if(!hasBoss(i))continue;
            for(int h=0;h<24;++h) {
                if(i==18 && x>=10 && std::abs(y+48)<=2 && h==7)continue;
                if(f.getBlock(s.z+h-f.m_baseZ).isSolid())++obstructions;
            }
        }
        log.out<<"AREA "<<s.name<<" generation_ms="<<ms<<" blocks="<<blocks
               <<" hazard_cells="<<hazards<<" dry_reachable="<<std::count(dry.reached.begin(),dry.reached.end(),1)
               <<" objects="<<zone->m_objects.size()<<" spawns="<<zone->m_spawns.size()<<std::endl;
        log.check(zone->m_travelCampBase==int(zone->m_objects.size()),i,"network fixture prefix");
        log.check(!obstructions,i,"arena headroom",int(obstructions));
        log.check((hazards>0)==(i==6 || i==8 || i==12 || i==22 || i==25),i,"hazards");
        log.check(dry.path(0,-48,s.z),i,"safe arena approach");
        if(i==3) {
            // Run once with the original slab, then exercise the same live
            // toggle that receives a host receipt or a late zone install.
            const int floor=s.z-GreatwoodDrop;
            const auto *storage=zone->m_fields[128+80*256].m_blocks;
            log.check(setGreatwoodCourt(w,true)&&!setGreatwoodCourt(w,true),i,"pit opens once");
            Walk below(*zone,i,true);
            arrivals(w,*zone,i,below,log,true);
            bool supported=true;
            for(int y=-81;y<=-15;++y)for(int x=-33;x<=33;++x) {
                if(x*x+(y+48)*(y+48)>33*33)continue;
                auto &f=zone->m_fields[x+128+(y+128)*256];
                supported&=below.path(x,y,floor);
                for(int h=floor;h<s.z+18;++h)
                    supported&=!f.getBlock(h-f.m_baseZ).isSolid();
            }
            log.check(supported,i,"whole pit reachable with clear drop columns");
            const auto q=bossFire(i);
            log.check(below.path(q.x,q.y,floor)&&below.path(q.x+4,q.y,floor),
                      i,"lower fire and traveler landing");
            for(const auto &o:zone->m_objects)if(slot(o.unused38)==Trophy)
                log.check(below.path(int(o.position[0])-s.x(),int(o.position[1])-s.y(),int(o.position[2])),
                          i,"fixture dry path",Trophy);
            bool treads=below.path(30,-64,floor)&&below.path(41,-64,floor)&&below.path(60,-23,s.z);
            for(int j=0;j<=GreatwoodDrop;++j)for(int x=40;x<=42;++x)
                treads&=below.path(x,-61+j,floor+j);
            log.check(treads,i,"continuous east return stair");
            log.check(setGreatwoodCourt(w,false)&&!setGreatwoodCourt(w,false)&&
                      zone->m_fields[128+80*256].m_blocks==storage&&Walk(*zone,i,true).path(0,-48,s.z),
                      i,"intact court restored in place");
        }
        if(i==18) {
            bool ok=dry.path(41,-48,s.z+8);
            for(int x=10;x<=41;++x) {
                auto &f=zone->m_fields[x+128+256*(128-48)];
                int k=s.z+8-f.m_baseZ;
                ok&=f.getBlock(k-1).isSolid();
                for(int h=0;h<5;++h)ok&=!f.getBlock(k+h).isSolid();
            }
            log.check(ok,i,"east stair reaches wyvern plunge ledge");
        }
        log.check(int(zone->m_spawns.size())==zone->m_baseSpawnCount,i,"fixed spawn slots");
        for(auto *a:zone->m_spawns) {
            int t=a->questZone[2];
            const int x=int(a->position[0])-s.x(), y=int(a->position[1])-s.y();
            log.check(!(foe(t) && x==-8 && y==56) && marked(t) && area(t)==i && identities.insert(a->creatureId).second &&
                      field.path(x,y,int(a->position[2])),i,"actor approach",slot(t));
        }
        std::set<std::pair<int,int>> subjects;
        for(auto &o:zone->m_objects) {
            log.check(subjects.emplace(int(o.position[0]),int(o.position[1])).second,
                      i,"distinct interaction point",slot(o.unused38));
            const int x=int(o.position[0])-s.x(), y=int(o.position[1])-s.y();
            if(i==3 && slot(o.unused38)==Trophy)continue; // exercised in the lower court above
            log.check(fixture(o.unused38) && dry.path(x,y,int(o.position[2])),i,"fixture dry path",slot(o.unused38));
        }
        for(int j=0;j<Roads;++j) {
            if(warp(j))continue;
            const int q=links[j].a==i?links[j].b:links[j].b==i?links[j].a:-1;
            if(!valid(q))continue;
            const int dx=sites[q].col-s.col,dy=sites[q].row-s.row;
            const int dist=dx+dy>0?127:128;
            bool clear=true;
            for(int t=-2;t<=2;++t)
                clear&=dry.path(dist*dx-t*dy,dist*dy+t*dx,(s.z+sites[q].z)/2);
            log.check(clear,i,"walk to matching seam",j);
            if(clear)++ends[j];
        }
    }
    for(int j=0;j<Roads;++j)if(!warp(j))log.check(ends[j]==2,-1,"both directions",j);
    cables(w,log);
    shoulders(w,log);
    const int zx=Origin/256+3,zy=Origin/256;
    w.generateZone(zx,zy);
    auto *z=w.zone(zx,zy);
    log.check(z && !z->m_travelCampBase && z->m_spawns.empty() && z->m_objects.empty() && !z->cell.kind,-1,"outer sea remains empty");
}
#include "VigilSurveyStory.inl"
} // namespace survey_detail

inline int survey(World &w,const std::string &mode,std::ostream &out) {
    using namespace survey_detail;
    Log log{out};
    out<<"SURVEY "<<mode<<" seed="<<w.getSeed()<<" active="<<active(w)<<std::endl;
    out<<"ABI "<<sizeof(Creature::EntityData)<<' '<<sizeof(Creature::Appearance)<<' '<<sizeof(Item)
       <<' '<<sizeof(Interaction)<<' '<<sizeof(HitPacket)<<' '<<sizeof(ServerUpdates::ZoneObjectPacket)
       <<' '<<sizeof(ServerUpdates::BlockPacket)<<' '<<sizeof(BulletPacket)<<' '<<sizeof(ServerUpdates::ParticlePacket)
       <<' '<<sizeof(Zone::ZoneItem)<<' '<<sizeof(ServerUpdates::ItemPickupPacket)<<' '<<sizeof(Zone::Building)<<std::endl;
    if(mode=="ordinary") {
        log.check(!active(w),-1,"ordinary generator");
        return log.errors!=0;
    }
    if(!active(w) || !w.m_vigil->writable || w.getSeed()!=CatalogSeed)return 6;
    w.prepareArrival();
    if(mode=="terrain") terrain(w,log);
    else if(mode=="fight")return fightSurvey(w,out);
    else if(mode=="left" || mode=="right" || mode=="reload-left" || mode=="reload-right")
        story(w,log,mode.find("right")!=std::string::npos,mode.find("reload")!=std::string::npos);
    else return 7;
    out<<"RESULT "<<mode<<" failures="<<log.errors<<std::endl;
    return log.errors!=0;
}
}
