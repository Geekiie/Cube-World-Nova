#pragma once
// Opted-in, pre-listener checks in a disposable server installation.
// Keep the failing place and actor id in the isolated survey report.
#include "cube/VigilRuntime.h"
#include "cube/VigilForge.h"
#include "cube/VigilPresence.h"
#include "cube/PartyDowned.h"
#include "cube/VigilInventory.h"
#include "cube/TravelerIdentity.h"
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

namespace cube { bool verifyVigilLight(World &,Zone *); }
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

// Exercise the same local perch transform and projectile geometry for each
// distinct drake and both elevations of the linked encounters. Test at the
// real world coordinates so fixed-point precision is part of the probe.
inline void contactVolumes(World &w,int site,const Spawn &post,Log &log) {
    const int k=kind(post.questZone[2]);
    if(post.race!=RaceDragon && k!=169)return;
    Creature sample(post.creatureId);
    auto &e=sample.m_entityData;
    e.race=post.race;e.questZone=post.questZone;e.appearance=post.appearance;
    e.position=post.position;e.xp=0;e.interactionState=0;e.buildingModel=int(Pose::Idle);
    bool good=true;
    for(int step=0;step<4;++step)for(int stage:{1,2}) {
        const float yaw=step*1.57079632679f;
        const head::V front(-std::sin(yaw),std::cos(yaw),0.f);
        e.rotation[2]=step*90.f;e.speechExpression=static_cast<unsigned char>(stage);
        sample.m_drawnRotation=e.rotation;
        const bool elevated=(k==19 && stage==1)||(k==169 && stage==2);
        good&=head::specialRig(w,sample)==(post.race==RaceDragon || elevated);
        const Point center=head::center(sample);
        good&=head::torso(sample,center,.12f) && head::torso(sample,center,.12f,true);
        good&=head::torso(sample,e.position,.12f)!=elevated;
        if(post.race==RaceDragon) {
            const head::Reach jaw(sample);
            const float along=head::V(jaw.cheek-center).dot(front)/jaw.unit;
            good&=std::abs(along-e.appearance.headPosition[1])<.01f;
            const Point past=center+Point(front*(18.f*jaw.unit));
            good&=!head::torso(sample,past,.15f) && !head::contact(w,sample,past,.15f);
        }
    }
    log.check(good,site,"projectile volume follows creature rig",k);
}

constexpr int Side=Reach*2,Cells=Side*Side;
inline Zone* sector(World &w,int i,int x,int y) {
    const auto &a=sites[i];
    int zx=(a.x()+x)/256,zy=(a.y()+y)/256;
    if(!w.zone(zx,zy))w.generateZone(zx,zy);
    return w.zone(zx,zy);
}
inline std::vector<Zone *> loadSite(World &w,int i) {
    std::vector<Zone *> all;
    for(int y:{-256,0,256})for(int x:{-256,0,256})all.push_back(sector(w,i,x,y));
    return all;
}
inline void releaseSite(World &w,int i) {
    const auto &s=sites[i];
    for(int y=-1;y<=1;++y)for(int x=-1;x<=1;++x)w.removeZone(s.x()/256+x,s.y()/256+y);
}
inline Pad axis(int i,int road,int distance) {
    auto edge=links[road];
    int j=edge.a==i?edge.b:edge.a;
    const auto &s=sites[i],&d=sites[j];
    int dx=d.col-s.col,dy=d.row-s.row;
    return {dx?distance*dx:seam(road),dy?distance*dy:seam(road)};
}

// Traverse real native solids with and without hazard tiles. A graph edge
// allows a one-block step up or down and the clearance for a human player.
// This checks voxel collision, independently of progression and door states.
struct Walk {
    std::vector<short> z;
    std::vector<unsigned char> reached;
    explicit Walk(const std::vector<Zone *> &all,int i,bool dry):z(Cells,-1),reached(Cells,0) {
        const Site &s=sites[i];
        for(int n=0;n<Cells;++n) {
            const int x=(n%Side)-Reach,y=(n/Side)-Reach;
            if(dry && hazard(i,s.x()+x,s.y()+y))continue;
            const int u=x+Reach,v=y+Reach;
            auto &f=all[u/256+3*(v/256)]->m_fields[u%256+256*(v%256)];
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
        queue.reserve(Cells);
        const auto p=campPad(i);
        const int start=(Reach+p.x+4)+(Reach+p.y)*Side;
        if(z[start]!=ground(s.x()+p.x+4,s.y()+p.y))return;
        reached[start]=1;
        queue.push_back(start);
        for(size_t k=0;k<queue.size();++k) {
            int n=queue[k];
            for(int step:{-Side,-1,1,Side}) {
                int m=n+step;
                if(m<0 || m>=Cells || reached[m] || z[m]<0)continue;
                if((n%Side==Side-1 && step==1) || (n%Side==0 && step==-1))continue;
                if(std::abs(z[n]-z[m])>1)continue;
                reached[m]=1;queue.push_back(m);
            }
        }
    }
    bool path(int x,int y,int level) const {
        if(x< -Reach || y< -Reach || x>Reach-1 || y>Reach-1)return false;
        int n=x+Reach+(y+Reach)*Side;
        return reached[n] && z[n]==level;
    }
};

// A second, independent walk uses native body and object collision.
// Start at every arrival seam and follow adjacent ground squares. Model
// already-unlocked gates for this route only and restore them before return.
inline void arrivals(World &w,const std::vector<Zone *> &all,int i,const Walk &dry,Log &log,bool broken=false) {
    const auto &site=sites[i];
    const plasma::Vector<3,float> body(.92f,.92f,2.2f);
    std::vector<Zone::Object *> doors;
    // The shared world may arrive before the visitor's first receipt.
    // Keep roads and personal loot eligible so a locked route or an old
    // claim cannot mask a brief pickup glint or an action-only prompt.
    State loading;
    loading.personalReady=false;
    loading.record.gates=bit(Roads)-1;
    loading.record.bosses=bit(Count)-1;
    for(auto *z:all)for(auto &o:z->m_objects) {
        const int k=slot(o.unused38);
        if(!fixture(o.unused38))continue;
        const bool gate=o.type==StaticObjectGate;
        const bool fixed=k==Ritual&&(i==7||i==19||i==27);
        const bool kindled=k==Flame||k==Trail||k==Trail2||k==Trophy;
        const bool item=k==Shard||k==Find||k==Coffer||(k>=Cache&&k<=CacheEnd);
        // Every action-only volume must be absent from both rendering
        // passes, even when the player owns all keys and can activate it.
        log.check(represented(i,k)==(gate||fixed||kindled||item)&&
                  scenery(i,k)==(gate||fixed)&&
                  pickupModel(i,k)==(item&&!(k==Find&&(i==16||i==25)))&&
                  (represented(i,k)||groundItem(i,k)==Relic::Total),
                  i,"scene agrees with interaction",k);
        if(pickup(k)||!represented(i,k)) {
            loading.record.story=Mimic|Basin|Contraption;
            if(k==Wheel)loading.record.story|=Path;
            if(k>=Passage&&k<Passage+Roads)
                loading.record.story|=Kindled|Banner|Doll|ArchiveKey|Meditation|Crown|Scrap|Stairs|Envoy|Bridge|Egg|Return;
            log.check(absent(loading,o.unused38),i,"silent before personal inventory",k);
        }
        if(!gate||!o.active)continue;
        Point at=o.position;at[2]+=Fixed(1.15f);
        const int road=k==BasinDoor?BasinDoor:k-Gate;
        log.check(w.isBlocked(at,body,true),i,"closed object collision",road);
        o.active=0;doors.push_back(&o);
        log.check(!w.isBlocked(at,body,true),i,"released object collision",road);
    }
    if(i==1) {
        // The throne and the corridor share a column. A walk on the
        // topmost layer cannot detect a closed rear stair beneath it.
        for(int y=37;y>=-5;--y) {
            const auto floor=site.z+std::clamp((19-y)/3,0,4);
            Point at{Fixed(site.x()-4)+.5f,Fixed(site.y()+y)+.5f,Fixed(floor)+1.15f};
            const bool ok=!w.isBlocked(at,body,true)&&w.isOnGround(at,body);
            if(!ok)log.out<<"STAIR y="<<y<<" expected="<<floor<<std::endl;
            log.check(ok,i,"lower shrine stair",37-y);
        }
    }
    std::vector<unsigned char> clear(Cells,0);
    for(int n=0;n<Cells;++n)if(dry.z[n]>0) {
        Point at{Fixed(site.x()-Reach+n%Side)+.5f,Fixed(site.y()-Reach+n/Side)+.5f,Fixed(dry.z[n])+1.15f};
        clear[n]=!w.isBlocked(at,body,true) && w.isOnGround(at,body);
    }
    auto index=[](int x,int y){return x+Reach+Side*(y+Reach);};
    std::vector<int> starts,goals;
    if(hasBoss(i))goals.push_back(index(3,-48));
    if(i==0)starts.push_back(index(-238,320));
    for(auto *z:all)for(auto *a:z->m_spawns) {
        if(!speaker(a->questZone[2]))continue;
        goals.push_back(index(int(a->position[0])-site.x(),int(a->position[1])-site.y()));
    }
    for(int n=0;n<routeCount(i);++n) {
        auto at=routePoint(i,n);
        if(!broken)log.out<<"WAY "<<i<<" "<<n<<" "<<at.x<<" "<<at.y<<" "<<ground(site.x()+at.x,site.y()+at.y)<<"\n";
        const bool in=std::abs(at.x)<Reach&&std::abs(at.y)<Reach;
        bool ok=false;
        for(int dx=-2;dx<=2&&in&&!ok;++dx)for(int dy=-2;dy<=2;++dy) {
            if(at.x+dx< -Reach||at.x+dx>=Reach||at.y+dy< -Reach||at.y+dy>=Reach)continue;
            int m=index(at.x+dx,at.y+dy);
            if(clear[m]&&dry.reached[m]){ok=true;goals.push_back(m);break;}
        }
        if(!ok)log.out<<"UNREACHED at "<<at.x<<","<<at.y<<" n="<<n<<"\n";
        log.check(ok,i,"planned path",n);
    }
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
    for(auto *z:all)for(const auto &o:z->m_objects) {
        if(!fixture(o.unused38))continue;
        int k=slot(o.unused38);
        if(o.type==StaticObjectGate)continue;
        if(i==3 && k==Trophy && !broken)continue;
        const int x=int(o.position[0])-site.x(),y=int(o.position[1])-site.y();
        int at=-1;
        for(int d:{3,2,4})for(int step:{d,-d,Side*d,-Side*d}) {
            int m=index(x,y)+step;
            if(m>=0 && m<Cells && clear[m] && dry.reached[m] && std::abs(dry.z[m]-int(o.position[2]))<=1)
                at=m;
        }
        log.check(at>=0,i,"standing point by fixture",k);
        if(at>=0)goals.push_back(at);
    }
    if(i==18)goals.push_back(index(41,-48));
    for(int j=0;j<Roads;++j) {
        if(warp(j)||!joined(j))continue;
        const int to=links[j].a==i?links[j].b:links[j].b==i?links[j].a:-1;
        if(!valid(to))continue;
        const int dx=sites[to].col-site.col,dy=sites[to].row-site.row;
        const int edge=dx+dy>0?Reach-1:Reach;
        auto at=axis(i,j,edge);
        starts.push_back(index(at.x,at.y));
        auto landing=axis(i,j,354);
        goals.push_back(index(landing.x,landing.y));
        bool safe=true;
        const bool bent=elevator(j)||std::abs(sites[to].z-site.z)>48;
        for(int f=354;f<=edge;++f) {
            auto p=axis(i,j,f);
            for(int t=-17;t<=17;++t) {
                const int delta=std::abs(t);
                const bool center=delta<=2&&(!bent||f<=363||f>=380);
                const bool turn=bent&&f>=361&&f<=382&&delta>=(f<=363||f>=380?3:15);
                if(!center&&!turn)continue;
                int u=p.x-t*dy,v=p.y+t*dx;
                if(!clear[index(u,v)]||!dry.path(u,v,ground(site.x()+u,site.y()+v))) {
                    if(safe)log.out<<"AISLE site="<<i<<" road="<<j<<" f="<<f<<" t="<<t<<"\n";
                    safe=false;
                }
            }
        }
        log.check(safe,i,"native crossing",j);
    }
    std::vector<int> distance(Cells,-1),queue;
    queue.reserve(Cells);
    for(int start:starts) {
        queue.clear();
        std::fill(distance.begin(),distance.end(),-1);
        if(clear[start]) {queue.push_back(start);distance[start]=0;}
        for(size_t k=0;k<queue.size();++k) {
            const int n=queue[k];
            for(int step:{-Side,-1,1,Side}) {
                int m=n+step;
                if(m<0 || m>=Cells || !clear[m] || distance[m]>=0)continue;
                if((n%Side==Side-1 && step==1) || (n%Side==0 && step==-1))continue;
                if(std::abs(dry.z[n]-dry.z[m])>1)continue;
                queue.push_back(m);distance[m]=distance[n]+1;
            }
        }
        bool good=true;
        log.out<<"WALK site="<<i<<" from="<<start%Side-Reach<<","<<start/Side-Reach<<" fire_npc_arena_exits=";
        for(int goal:goals) {
            log.out<<distance[goal]<<",";
            if(distance[goal]<0)log.out<<"miss@"<<goal%Side-Reach<<"/"<<goal/Side-Reach<<";";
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
            auto pt=axis(i,j,354);auto *zone=sector(w,i,pt.x,pt.y);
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
                const float span=354.f+60.f*t;
                Point feet{Fixed(a.x()+(dx?0:seam(j)))+Fixed(.5f+span*dx),Fixed(a.y()+(dy?0:seam(j)))+Fixed(.5f+span*dy),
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

// The path flood reaches the edge from the camp. The landing must
// still be walkable on the opposite side. Check the native survey at
// every landmark and load one full neighbour for each approach type.
inline void mainland(World &w,int i,const Walk &dry,Log &log) {
    const auto &s=sites[i];
    struct Crossing {int x,y,dx,dy,z;};
    std::map<std::pair<int,int>,std::vector<Crossing>> edges;
    int high=0;
    for(int side=0;side<4;++side)for(int u=1;u<Side-1;++u) {
        const int dir=(side&1)?1:-1,last=dir<0?0:Side-1;
        const int a=side<2?last:u,b=side<2?u:last,n=a+b*Side;
        if(dry.z[n]>=3)++high;
        if(!dry.reached[n])continue;
        const int x=s.x()+a-Reach,y=s.y()+b-Reach;
        const int dx=side<2?dir:0,dy=side<2?0:dir;
        const int zx=(x+dx)/256,zy=(y+dy)/256;
        if(district(zx,zy)>=0)continue;
        edges[{zx,zy}].push_back({x,y,dx,dy,dry.z[n]});
    }
    const bool cableOnly=i==15 || i==28;
    int exits=0,matched=0;
    auto best=edges.end();
    for(auto it=edges.begin();it!=edges.end();++it) {
        const auto &lane=it->second;
        exits+=int(lane.size());
        if(best==edges.end() || best->second.size()<lane.size())best=it;
        for(size_t k=0;k<lane.size();k+=1+lane.size()/8) {
            const auto p=lane[k];
            const int grade=1+int(w.wildSurfaceAt(p.x+p.dx,p.y+p.dy));
            if(grade>=3 && std::abs(grade-p.z)<=1)++matched;
        }
    }
    log.out<<"SHORE site="<<i<<" dry="<<high<<" reached="<<exits<<" matching="<<matched<<std::endl;
    log.check(exits>0||cableOnly,i,"walking approach from open land or paired lift",exits);
    log.check(matched>0||cableOnly,i,"reachable edge meets native relief",matched);
    if(best==edges.end() || (i!=0 && i!=3 && i!=20))return;
    const int zx=best->first.first,zy=best->first.second;
    const bool loaded=w.zone(zx,zy)!=nullptr;
    if(!loaded)w.generateZone(zx,zy);
    const plasma::Vector<3,float> body(.92f,.92f,2.2f);
    int joined=0;
    if(w.zone(zx,zy))for(const auto p:best->second) {
        Point at{Fixed(p.x)+.5f,Fixed(p.y)+.5f,Fixed(p.z)+1.15f};
        if(w.isBlocked(at,body,true)||!w.isOnGround(at,body))continue;
        at[0]=Fixed(p.x+p.dx)+.5f;at[1]=Fixed(p.y+p.dy)+.5f;
        for(int rise:{0,1,-1}) {
            at[2]=Fixed(p.z+rise)+1.15f;
            if(!w.isBlocked(at,body,true) && w.isOnGround(at,body)){++joined;break;}
        }
    }
    log.check(joined>0,i,"walk into neighbouring native zone",joined);
    if(!loaded)w.removeZone(zx,zy);
}

inline void terrain(World &w,Log &log) {
    {
        State shadow;
        for(int j=0;j<Roads;++j)if(elevator(j)) {
            for(int i:{links[j].a,links[j].b}) {
                shadow.record.gates&=~bit(j);
                const auto t=tag(i,Lift+j);
                log.check(absent(shadow,t),i,"locked lift silent",j);
                shadow.record.gates|=bit(j);
                log.check(!absent(shadow,t)&&!represented(i,Lift+j),i,"operational lift prompt",j);
            }
        }
        log.check(w.m_livingGeography && w.m_marketTerritories>=7 && w.m_vigil->record.gates==bit(Roads)-1,
                  -1,"standard overworld with independent landmarks");
        log.check(district(wollay::StarterX/256,wollay::StarterY/256)<0 &&
                  district(wollay::WorldMidpoint/256,wollay::WorldMidpoint/256)<0,-1,"home and capital preserved");
    }
    std::set<long long> identities;
    int ends[Roads]={};
    for(int i=0;i<Count;++i) {
        const Site &s=sites[i];
        auto before=std::chrono::steady_clock::now();
        log.out<<"LANDMARK site="<<i<<" x="<<s.x()<<" y="<<s.y()<<" level="<<siteLevel(i)<<std::endl;
        const bool assigned=district(s.x()/256,s.y()/256)==i;
        log.check(assigned,i,"owned central zone");
        if(!assigned)continue;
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
            log.check(!setOrchardCourt(w,true)&&!w.zone(s.x()/256,s.y()/256),
                      i,"deferred floor change does not load absent zone");
        const auto all=loadSite(w,i);
        Zone *zone=all[4];
        int tufts=0,largest=0;
        for(auto *plot:all)if(plot) {
            int count=0;
            for(const auto &plant:plot->m_plants)if(plant.type>=PlantCaveGrowth ||
                plant.type==PlantStone || plant.type==PlantStone2)++count;
            tufts+=count;largest=(std::max)(largest,count);
        }
        log.out<<"VERGE site="<<i<<" sprigs="<<tufts<<" peak="<<largest<<"\n";
        log.check(tufts>0&&largest<4096,i,"bounded path cover");
        auto ms=std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now()-before).count();
        log.check(zone!=nullptr,i,"generated");
        if(!zone)continue;
        if(i==5||i==15)for(auto *z:all)
            log.check(z&&verifyVigilLight(w,z),i,"light propagation matches all native voxels");
        Walk field(all,i,false),dry(all,i,true);
        arrivals(w,all,i,dry,log);
        {
            log.check(frontier::available(s.x(),s.y()),i,"clear of reserved regions");
            mainland(w,i,dry,log);
            for(auto *plot:all)if(plot) {
                bool tuned=plot->cell.level==siteLevel(i);
                for(auto *post:plot->m_spawns)if(foe(post->questZone[2]))
                    tuned&=post->level==siteLevel(i)+int(slot(post->questZone[2])==Boss);
                log.check(tuned,i,"regional encounter band");
            }
        }
        if(i==9) {
            // Two paths occupy the same columns. The flood sees one of
            // them. Sweep real bodies along each of the two independent levels.
            const plasma::Vector<3,float> body(.92f,.92f,2.2f);
            auto fits=[&](int x,int y,int floor) {
                Point at{Fixed(s.x()+x)+.5f,Fixed(s.y()+y)+.5f,Fixed(floor)+1.15f};
                if(w.isBlocked(at,body,true)||!w.isOnGround(at,body)) {
                    log.out<<"CROSSING "<<x<<' '<<y<<' '<<floor<<std::endl;
                    return false;
                }
                return true;
            };
            bool top=true,below=true;
            for(int y=166;y<=277;++y)top&=fits(-51,y,y>=222?80:y>=195?81:82);
            for(int x=-68;x<=-34;++x)below&=fits(x,239+(x+53)/5,50);
            log.check(top,i,"Shivergate continuous upper bridge");
            log.check(below,i,"Shivergate dry crossing beneath the arches");
        }
        unsigned hazards=0,obstructions=0,blocks=0;
        for(int y=-128;y<=127;++y)for(int x=-128;x<=127;++x) {
            auto &f=zone->m_fields[x+128+(y+128)*256];

            if(x*x+(y+48)*(y+48)>30*30)continue;
            if(!hasBoss(i))continue;
            for(int h=0;h<24;++h) {
                if(i==18 && x>=10 && std::abs(y+48)<=2 && h==7)continue;
                if(f.getBlock(s.z+h-f.m_baseZ).isSolid())++obstructions;
            }
        }
        blocks=0;
        for(auto *z:all)for(int n=0;n<65536;++n) {
            blocks+=unsigned(z->m_fields[n].m_size);
            if(hazard(i,z->m_position[0]*256+n%256,z->m_position[1]*256+n/256))++hazards;
        }
        log.out<<"AREA "<<s.name<<" generation_ms="<<ms<<" blocks="<<blocks
               <<" hazard_cells="<<hazards<<" dry_reachable="<<std::count(dry.reached.begin(),dry.reached.end(),1)
               <<" objects="<<zone->m_objects.size()<<" spawns="<<zone->m_spawns.size()<<std::endl;
        log.check(zone->m_travelCampBase==int(zone->m_objects.size()),i,"network fixture prefix");
        log.check(!obstructions,i,"arena headroom",int(obstructions));
        log.check((hazards>0)==(i==6 || i==8 || i==12 || i==22 || i==25),i,"hazards");
        if(hasBoss(i))log.check(dry.path(0,-48,s.z),i,"safe arena approach");
        if(i==3) {
            // Run once with the original slab, then exercise the same live
            // toggle that receives a host receipt or a late zone install.
            const int floor=s.z-OrchardDrop;
            const auto *storage=zone->m_fields[128+80*256].m_blocks;
            log.check(setOrchardCourt(w,true)&&!setOrchardCourt(w,true),i,"pit opens once");
            Walk below(all,i,true);
            arrivals(w,all,i,below,log,true);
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
            for(int j=0;j<=OrchardDrop;++j)for(int x=40;x<=42;++x)
                treads&=below.path(x,-61+j,floor+j);
            log.check(treads,i,"continuous east return stair");
            log.check(setOrchardCourt(w,false)&&!setOrchardCourt(w,false)&&
                      zone->m_fields[128+80*256].m_blocks==storage&&Walk(all,i,true).path(0,-48,s.z),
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
        for(auto *z:all) {
            log.check(int(z->m_spawns.size())==z->m_baseSpawnCount,i,"fixed spawn slots");
            int seq=0;
            for(auto *a:z->m_spawns) {
            int t=a->questZone[2];
            const int x=int(a->position[0])-s.x(), y=int(a->position[1])-s.y();
            if(foe(t))contactVolumes(w,i,*a,log);
            if(foe(t))log.out<<"ROLE "<<i<<" "<<slot(t)<<" "<<kind(t)<<"\n";
            log.out<<"ACTOR "<<i<<" "<<slot(t)<<" "<<x<<" "<<y<<" "<<int(a->position[2])<<" "<<seq++<<"\n";
            log.check(!(foe(t) && x==campPad(i).x+4 && y==campPad(i).y) && marked(t) && area(t)==i && identities.insert(a->creatureId).second &&
                      field.path(x,y,int(a->position[2])),i,"actor approach",slot(t));
        }
        }
        std::set<std::pair<int,int>> subjects;
        for(auto *z:all) {
            int seq=0;
            for(auto &o:z->m_objects) {
            log.check(subjects.emplace(int(o.position[0]),int(o.position[1])).second,
                      i,"distinct interaction point",slot(o.unused38));
            const int x=int(o.position[0])-s.x(), y=int(o.position[1])-s.y();
            log.out<<"PLACE "<<i<<" "<<slot(o.unused38)<<" "<<x<<" "<<y<<" "<<int(o.position[2])<<" "<<seq++<<"\n";
            const int k=slot(o.unused38);
            if(o.type==StaticObjectLever)log.check(scenery(i,k)==(k==Ritual&&(i==7||i==19||i==27))&&
                (scenery(i,k)||groundItem(i,k)==Relic::Total),i,"no surrogate interaction mesh",k);
            if(pickup(k))log.check(pickId(*w.m_vigil,i,k)<goods::Total,i,"native pickup preview",k);
            log.check(slot(o.unused38)!=Stone && slot(o.unused38)!=Passage+1 && slot(o.unused38)!=Passage+19,i,"no guide tablets");
            if(i==3 && slot(o.unused38)==Trophy)continue; // exercised in the lower court above
            log.check(fixture(o.unused38) && dry.path(x,y,int(o.position[2])),i,"fixture dry path",slot(o.unused38));
        }
        }
        for(int j=0;j<Roads;++j) {
            if(warp(j)||!joined(j))continue;
            const int q=links[j].a==i?links[j].b:links[j].b==i?links[j].a:-1;
            if(!valid(q))continue;
            const int dx=sites[q].col-s.col,dy=sites[q].row-s.row;
            const int dist=dx+dy>0?Reach-1:Reach;
            const auto edge=axis(i,j,dist);
            bool clear=true;
            for(int t=-2;t<=2;++t)
                clear&=dry.path(edge.x-t*dy,edge.y+t*dx,(s.z+sites[q].z)/2);
            log.check(clear,i,"walk to matching seam",j);
            if(clear)++ends[j];
        }
        releaseSite(w,i);
    }
    for(int j=0;j<Roads;++j)if(!warp(j)&&joined(j))log.check(ends[j]==2,-1,"both directions",j);
    cables(w,log);
}
#include "VigilSupplySurvey.inl"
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
    if(mode=="retired") {
        log.check(!w.m_vigil && !w.m_database.isOpen(),-1,"retired atlas held closed");
        return log.errors!=0;
    }
    log.check(w.spawnPoint()[0]==float(wollay::StarterX) && w.spawnPoint()[1]==float(wollay::StarterY),
              -1,"living world start matches host and local geography");
    if(mode=="ordinary") {
        log.check(w.m_database.isOpen() && w.m_livingGeography && district(wollay::StarterX/256,wollay::StarterY/256)<0,
                  -1,"ordinary generator");
        return log.errors!=0;
    }
    if(!active(w) || !w.m_vigil->writable)return 6;
    w.prepareArrival();
    if(mode=="wild"||mode=="resume") {
        auto &r=w.m_vigil->record;
        log.check(!w.m_client,-1,"normal save authority");
        if(mode=="wild") {
            log.check(!r.bosses && !r.fires,-1,"no initial marks");
            log.check(awakened(r,0),0,"first creature needs no weapon interaction");
            localRoutes(log);
            supplies(log);
            terrain(w,log);
            if(!log.errors) {
                r.bosses|=bit(12);light(r,12);r.dead[2]|=bit(3);
                log.check(w.m_database.write("nova/ranges/1",reinterpret_cast<const char *>(&r),sizeof(r)),-1,"store field progress");
            }
        } else {
            log.check(r.bosses==bit(12) && lit(r,12) && (r.dead[2]&bit(3)) && !lit(r,1),12,"reopened progress");
            log.check(slain(w,tag(12,Boss)) && !slain(w,tag(2,Boss)),12,"permanent local victory");
            for(int i=0;i<Count;++i)out<<"LANDMARK site="<<i<<" x="<<sites[i].x()<<" y="<<sites[i].y()<<" level="<<siteLevel(i)<<std::endl;
        }
    }
    else if(mode=="terrain") terrain(w,log);
    else if(mode=="fight")return fightSurvey(w,out);
    else return 7;
    out<<"RESULT "<<mode<<" failures="<<log.errors<<std::endl;
    return log.errors!=0;
}
}
