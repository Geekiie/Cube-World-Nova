#include "cube/ClaimedDrop.h"
// 2.2.40 travel: river boats, portage, wagon rides and the hidden ways (TravelWays.h, notes2240\travel.md).
#include "cube/TravelWays.h"
#include "cube/World.h"
#include "cube/WorldBlocks.h"
#include "cube/Zone.h"
#include "cube/Field.h"
#include "cube/OpenWaterSurface.h"
#include "cube/Creature.h"
#include "cube/CreatureIds.h"
#include "cube/ItemIds.h"
#include "cube/Item.h"
#include "cube/HiddenWayKeepsakes.h"
#include "cube/TravelerIdentity.h"
#include "cube/ServerUpdates.h"
#include "cube/ParticleIds.h"
#include "cube/SoundIds.h"
#include "cube/SkillIds.h"
#include "cube/WollayLands.h"
#include "cube/WollaySky.h"
#include "cube/Region.h"
#include "cube/WorldDimensions.h"
#include "cube/BytesIO.h"
#include "cube/StreetParcels.h"
#include "cube/TradeShells.h"   // patch 735: the wagon office's carriage bay
#include <algorithm>
#include <chrono>
#include <future>
#include <cstdint>
#include <functional>
#include <queue>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <set>
#include <unordered_map>

namespace cube { namespace travelways {
namespace {
using Tone=plasma::Vector<3,unsigned char>;
using Point=plasma::Vector<3,Fixed>;
constexpr int NoTop=-100000;
constexpr unsigned WaySalt=0x74726177u, BankSalt=0x7472626bu;   // "traw", "trbk"

double dbl(const Fixed &f) { return double(f.raw)/65536.0; }
int floorOf(double v) { return int(std::floor(v)); }
bool flag(const Creature &c,int bit) { return (c.m_entityData.flags&(1u<<bit))!=0; }
bool natural(int t) { return t==BlockGrass || t==BlockGround || t==BlockRock || t==BlockSand || t==BlockSnow; }

// The top water block of a loaded column (water with air over it), else NoTop. Foliage over the water is
// looked through; anything else solid on top means no open water here.
int waterTop(World &w,int x,int y) {
    return open_water::surface(w.getField(x,y));
}
// The top of a loaded column that is not air, foliage or a trunk (its z), else NoTop.
int groundTop(World &w,int x,int y,int *type=nullptr) {
    Field *f=w.getField(x,y);
    if(!f || !f->m_blocks) return NoTop;
    for(int i=f->m_size-1;i>=0;--i) {
        const int t=f->m_blocks[i].blockType();
        if(t==BlockAir || t==BlockLeaves || t==BlockTree) continue;
        if(type) *type=t;
        return f->m_baseZ+i;
    }
    return NoTop;
}
bool riverAt(World &w,int x,int y) {
    if(x<0 || y<0) return false;
    const Zone *z=w.zone(x/256,y/256);
    return z && z->riverWater(x,y);
}
bool riverNear(World &w,int x,int y,int reach) {
    for(int dy=-reach;dy<=reach;++dy) for(int dx=-reach;dx<=reach;++dx) if(riverAt(w,x+dx,y+dy)) return true;
    return false;
}
}

bool active(const World &w) { return w.m_livingGeography && w.m_marketTerritories>=7 && w.m_hasMarketWard; }

// ===== Patch 725: the wagon office ====================================================================
// (the player, 2026-12-09: "I found the wagon/town fast travel building, and it doesn't even have a sign outside
// to say what it is ... put the wagon travel person closest to the town exit and have the big wagon next to
// the building so it's easier to spot. That would be the wagon you ride in")
namespace {
// The town record at or about a world column, as a plan with its public floor.
bool townAbout(World &w,int x,int y,float margin,wollay::TownPlan &plan,int &grade) {
    if(x<0 || y<0) return false;
    const int rx=x/BlocksPerSceneryRecord,ry=y/BlocksPerSceneryRecord;
    for(int dx=-1;dx<=1;++dx) for(int dy=-1;dy<=1;++dy) {
        auto *r=w.getRecord(rx+dx,ry+dy);
        if(!r || r->kind!=Region::Record::SceneryCity) continue;
        const float ex=float(x-int(r->center[0])),ey=float(y-int(r->center[1])),reach=r->radius+margin;
        if(ex*ex+ey*ey>=reach*reach) continue;
        plan=wollay::townPlan(r->seed,int(r->center[0]),int(r->center[1]),r->radius);
        if(!plan.compact || !wollay::organic::active(plan)) continue;
        grade=wollay::townPublicFloor(plan,int(r->height));
        return true;
    }
    return false;
}
// The office's kerb in the town's own plan: f where the door path meets the middle of the wagon's lane,
// t the street's direction there (toward the gate on a gate street, else back toward the square).
// Patch 735 (the player, 2026-12-10: "the cow is in the middle of the road. You gotta have like a stable to put the
// cow and wagon in at the side of the building"): (bu, bv) is the wagon's stand in the office's own carriage
// bay (TradeShells.h carriageBay), backed in with the ox (hu, hv) facing out through the carriage door; it
// drives straight out to (ju, jv) on the street's near side abreast of the bay (au, av the same point) and
// turns along the street there. bz is the office floor's terrace (the office stands level with its street).
// (Patch 728 looked for open ground beside the office, which a close-built town rarely had.)
struct Kerb { int way=-1,at=0; double fu=0,fv=0,tu=1,tv=0; int doorU=0,doorV=0;
              double bu=0,bv=0,hu=1,hv=0,ju=0,jv=0,au=0,av=0; int bz=0; bool berth=false; };
double worldX(const wollay::TownPlan &p,double u,double v);
double worldY(const wollay::TownPlan &p,double u,double v);
bool kerbOf(const wollay::TownPlan &plan,Kerb &k) {
    using namespace wollay;
    const auto &all=organic::lots(plan);
    if(!all.known) return false;
    const auto &n=organic::net(plan);
    for(const auto &lot:all.lots) {
        if(lot.house.kind!=WardBuilding::Stable || !homeTradeLot(plan,lot.house.u,lot.house.v)) continue;
        if(lot.way<0 || lot.way>=int(n.ways.size())) return false;
        const auto &way=n.ways[size_t(lot.way)];
        if(way.pts.size()<2u) return false;
        const int at=std::clamp(lot.at,0,int(way.pts.size())-1);
        const int next=at+1<int(way.pts.size())?at+1:at,prev=next==at?at-1:at;
        double tu=way.pts[size_t(next)].u-way.pts[size_t(prev)].u,tv=way.pts[size_t(next)].v-way.pts[size_t(prev)].v;
        const double tl=std::sqrt(tu*tu+tv*tv);
        if(tl<.5) return false;
        tu/=tl;tv/=tl;
        if(way.gate<0){tu=-tu;tv=-tv;}
        const double cu=way.pts[size_t(at)].u+.5,cv=way.pts[size_t(at)].v+.5;
        const double su=lot.street.u+.5,sv=lot.street.v+.5;
        const double along=(su-cu)*tu+(sv-cv)*tv;
        const double mu=cu+tu*along,mv=cv+tv*along;       // the street's middle abreast of the door path
        double nu=su-mu,nv=sv-mv;
        const double nl=std::sqrt(nu*nu+nv*nv);
        if(nl>.5){nu/=nl;nv/=nl;} else {nu=-lot.dirU;nv=-lot.dirV;}
        const double half=double(way.pts[size_t(at)].half);
        const double off=(std::max)(0.,half-1.7);
        k.way=lot.way;k.at=at;k.fu=mu+nu*off;k.fv=mv+nv*off;k.tu=tu;k.tv=tv;
        k.doorU=lot.door.u;k.doorV=lot.door.v;
        // The stand in the carriage bay, in the house frame (+y toward the street; TradeShells.h), turned
        // into the plan as houseSpot turns a column (column a spans a..a+1 across the frame).
        const auto &h=lot.house;
        const double ca=shells::bayMiddle(h.halfU),cb=shells::bayStand(h.halfV);
        const double fu0=h.u+ca,fv0=h.v+h.front*(cb-.5)+.5;
        k.bu=h.across?h.u+(fv0-h.v):fu0;k.bv=h.across?h.v+(fu0-h.u):fv0;
        k.hu=h.across?double(h.front):0.;k.hv=h.across?0.:double(h.front);
        // Out through the carriage door onto the near side of the street, abreast of the bay.
        const double abreast=(k.bu-mu)*tu+(k.bv-mv)*tv;
        k.au=mu+tu*abreast+nu*off;k.av=mv+tv*abreast+nv*off;
        k.ju=k.au;k.jv=k.av;
        k.bz=terraceAt(plan,lot.street.u,lot.street.v);
        k.berth=true;
        return true;
    }
    return false;
}
double worldX(const wollay::TownPlan &p,double u,double v) { return p.cx+(p.turn?v:u); }
double worldY(const wollay::TownPlan &p,double u,double v) { return p.cy+(p.turn?u:v); }
}
float streetTop(World &w,double x,double y,float nearZ) {
    const int bx=floorOf(x),by=floorOf(y);
    if(!w.getField(bx,by)) return nearZ;
    const int mid=int(std::lround(nearZ));
    int best=NoTop;
    for(int k=mid+4;k>=mid-5;--k) {
        const Block &b=w.getBlock(bx,by,k-1,nullptr);
        const int t=b.blockType();
        if(!b.isSolid() || t==BlockLeaves || t==BlockTree) continue;
        if(w.getBlock(bx,by,k,nullptr).isSolid() || w.getBlock(bx,by,k+1,nullptr).isSolid()) continue;
        if(best==NoTop || std::abs(k-mid)<std::abs(best-mid)) best=k;
    }
    return best==NoTop?nearZ:float(best);
}
Stand &stand() { static Stand s; return s; }
bool wagonYard(World &w,int x,int y,Yard &out,bool wait) {
    // Patch 765: kerbOf lays out the town's lots (organic::lots) when no thread has yet; for a grand city
    // that took 0.1 to 0.5 s, and it ran in the frame's drawing (the parked wagon, the map's wheel sign), so
    // arriving at the capital froze the picture. The kerb is now found on a worker; the frame keeps going
    // and draws the wagon and its sign once it is known. A worker still running when the town changes is
    // waited out before the next one starts (its future would otherwise wait in its destructor).
    struct Found { bool ok=false; Kerb k; };
    struct Entry { std::uintptr_t world=0; int seed=0,cx=0,cy=0,grade=0,retry=0; Yard yard; };
    static Entry last;
    static std::future<Found> job;
    out=Yard();
    if(!active(w)) return false;
    wollay::TownPlan plan; int grade=0;
    if(!townAbout(w,x,y,140.f,plan,grade)) return false;
    const auto owner=std::uintptr_t(static_cast<const void *>(&w));
    if(last.world!=owner || last.seed!=w.m_generationSeed || last.cx!=plan.cx || last.cy!=plan.cy) {
        if(job.valid() && !wait && job.wait_for(std::chrono::seconds(0))!=std::future_status::ready) return false;
        if(job.valid()) job.get();
        last=Entry();last.world=owner;last.seed=w.m_generationSeed;last.cx=plan.cx;last.cy=plan.cy;last.grade=grade;
    }
    if(!last.yard.found) {
        // Until the town's roads are resolved (its first zone generated) there is no kerb to find.
        if(!job.valid()) {
            if(last.retry>0 && !wait){--last.retry;return false;}
            last.retry=90;
            try {
                job=std::async(std::launch::async,[plan]{
                    // A pool thread: its priority is put back for whatever runs on it next.
                    const int before=GetThreadPriority(GetCurrentThread());
                    SetThreadPriority(GetCurrentThread(),THREAD_PRIORITY_BELOW_NORMAL);
                    Found f; f.ok=kerbOf(plan,f.k);
                    SetThreadPriority(GetCurrentThread(),before);
                    return f;
                });
            } catch(...) {
                std::promise<Found> now; Found f; f.ok=kerbOf(plan,f.k); now.set_value(f); job=now.get_future();
            }
        }
        if(!wait && job.wait_for(std::chrono::seconds(0))!=std::future_status::ready) return false;
        const Found found=job.get();
        if(!found.ok) return false;
        const Kerb &k=found.k;
        Yard yard;
        yard.found=true;yard.townX=plan.cx;yard.townY=plan.cy;
        const double pu=k.bu,pv=k.bv;
        yard.x=worldX(plan,pu,pv);yard.y=worldY(plan,pu,pv);
        yard.hx=float(plan.turn?k.hv:k.hu);yard.hy=float(plan.turn?k.hu:k.hv);
        yard.doorX=worldX(plan,k.doorU+.5,k.doorV+.5);yard.doorY=worldY(plan,k.doorU+.5,k.doorV+.5);
        yard.z=float(grade+k.bz+1);
        last.yard=yard;
    }
    if(!last.yard.zKnown && w.getField(floorOf(last.yard.x),floorOf(last.yard.y))) {
        last.yard.z=streetTop(w,last.yard.x,last.yard.y,last.yard.z);
        last.yard.zKnown=true;
    }
    out=last.yard;
    return true;
}
bool townLeg(World &w,int townX,int townY,int otherX,int otherY,Leg &leg) {
    using namespace wollay;
    leg=Leg();
    if(!active(w)) return false;
    TownPlan plan; int grade=0;
    if(!townAbout(w,townX,townY,0.f,plan,grade)) return false;
    Kerb k;
    if(!kerbOf(plan,k)) return false;
    const auto &n=organic::net(plan);
    const int g=organic::gateToward(plan,otherX,otherY);
    if(g<0 || g>=int(n.gates.size())) return false;
    const int out=n.gates[size_t(g)].way;
    if(out<0 || out>=int(n.ways.size()) || n.ways[size_t(out)].pts.empty()) return false;
    // Every point of every street is a node; neighbours along a street are joined, and so are points of
    // different streets that lie within nine blocks of each other (a lane's mouth, a crossing). The four
    // inner streets meet round the square.
    struct Node { int u,v; };
    std::vector<Node> nodes;
    std::vector<int> first(n.ways.size()+1u,0);
    for(size_t wi=0;wi<n.ways.size();++wi) {
        first[wi]=int(nodes.size());
        for(const auto &p:n.ways[wi].pts) nodes.push_back({p.u,p.v});
    }
    first[n.ways.size()]=int(nodes.size());
    if(nodes.empty()) return false;
    std::vector<std::vector<int>> links(nodes.size());
    for(size_t wi=0;wi<n.ways.size();++wi)
        for(int i=first[wi];i+1<first[wi+1];++i){links[size_t(i)].push_back(i+1);links[size_t(i+1)].push_back(i);}
    {
        std::map<std::pair<int,int>,std::vector<int>> cells;
        auto cellOf=[](int a){return a>=0?a/12:-((-a+11)/12);};
        std::vector<int> wayOf(nodes.size(),0);
        for(size_t wi=0;wi<n.ways.size();++wi) for(int i=first[wi];i<first[wi+1];++i) wayOf[size_t(i)]=int(wi);
        for(size_t i=0;i<nodes.size();++i) cells[{cellOf(nodes[i].u),cellOf(nodes[i].v)}].push_back(int(i));
        for(size_t i=0;i<nodes.size();++i) {
            const bool hub=nodes[i].u*nodes[i].u+nodes[i].v*nodes[i].v<=18*18;
            const int reach=hub?22:9,span=hub?2:1;
            const int cu=cellOf(nodes[i].u),cv=cellOf(nodes[i].v);
            for(int a=cu-span;a<=cu+span;++a) for(int b=cv-span;b<=cv+span;++b) {
                auto it=cells.find({a,b});
                if(it==cells.end()) continue;
                for(int j:it->second) {
                    if(j<=int(i) || wayOf[size_t(j)]==wayOf[i]) continue;
                    const int du=nodes[size_t(j)].u-nodes[i].u,dv=nodes[size_t(j)].v-nodes[i].v;
                    const bool both=hub && nodes[size_t(j)].u*nodes[size_t(j)].u+nodes[size_t(j)].v*nodes[size_t(j)].v<=18*18;
                    const int r=both?reach:9;
                    if(du*du+dv*dv>r*r) continue;
                    links[i].push_back(j);links[size_t(j)].push_back(int(i));
                }
            }
        }
    }
    const int from=first[size_t(k.way)]+k.at,goal=first[size_t(out)+1u]-1;
    std::vector<float> cost(nodes.size(),1e30f);
    std::vector<int> back(nodes.size(),-1);
    std::priority_queue<std::pair<float,int>,std::vector<std::pair<float,int>>,std::greater<std::pair<float,int>>> open;
    cost[size_t(from)]=0.f;open.push({0.f,from});
    while(!open.empty()) {
        const auto top=open.top();open.pop();
        if(top.first>cost[size_t(top.second)]) continue;
        if(top.second==goal) break;
        for(int j:links[size_t(top.second)]) {
            const float du=float(nodes[size_t(j)].u-nodes[size_t(top.second)].u),dv=float(nodes[size_t(j)].v-nodes[size_t(top.second)].v);
            const float c=top.first+std::sqrt(du*du+dv*dv);
            if(c<cost[size_t(j)]){cost[size_t(j)]=c;back[size_t(j)]=top.second;open.push({c,j});}
        }
    }
    if(from!=goal && back[size_t(goal)]<0) return false;
    std::vector<int> path;
    for(int at=goal;at>=0;at=back[size_t(at)]){path.push_back(at);if(at==from)break;}
    std::reverse(path.begin(),path.end());
    // Patch 728: the wagon stands in its berth (kerbOf: patch 735, the office's carriage bay); it pulls
    // out at the join point and follows the streets from there, turning on the street when its way out
    // lies behind it.
    const double tu=k.hu,tv=k.hv;
    // A way out that lies behind the ox: the wagon turns straight out onto the street beside its berth.
    bool behind=false;
    for(size_t i=1;i<path.size();++i) {
        const double du=nodes[size_t(path[i])].u+.5-k.bu,dv=nodes[size_t(path[i])].v+.5-k.bv;
        if(du*du+dv*dv<24.*24.) continue;
        behind=du*tu+dv*tv<0.;
        break;
    }
    const double pu=behind?k.au:k.ju,pv=behind?k.av:k.jv;
    auto knot=[&](double u,double v,bool bay=false) {
        Knot q;q.x=worldX(plan,u,v);q.y=worldY(plan,u,v);
        q.z=float(grade+(bay?k.bz:terraceAt(plan,int(std::floor(u)),int(std::floor(v)))));
        leg.knots.push_back(q);
    };
    if(k.berth) knot(k.bu,k.bv,true);
    knot(pu,pv);
    bool clear=false;
    for(size_t i=1;i<path.size();++i) {
        const double u=nodes[size_t(path[i])].u+.5,v=nodes[size_t(path[i])].v+.5;
        // No doubling back onto a point beside or just behind where the wagon joins the street.
        if(!clear && i+1<path.size() && (u-pu)*(u-pu)+(v-pv)*(v-pv)<12.*12.) continue;
        clear=true;
        knot(u,v);
    }
    if(leg.knots.size()<2u) return false;
    leg.kerbX=worldX(plan,k.fu,k.fv);leg.kerbY=worldY(plan,k.fu,k.fv);
    leg.hx=float(plan.turn?tv:tu);leg.hy=float(plan.turn?tu:tv);
    return true;
}

// ===== Rivers =========================================================================================
namespace {
RiverRun &runState() { static RiverRun r; return r; }
void readReach(World &w,RiverRun &r,double x,double y,int here) {
    r.rapid=0.f;r.falls=false;r.eddy=false;
    int lastX=floorOf(x),lastY=floorOf(y),lastTop=here;
    for(int d=1;d<=12;++d) {
        const int px=floorOf(x+r.cx*d),py=floorOf(y+r.cy*d);
        if(px==lastX && py==lastY)continue;
        const int water=waterTop(w,px,py);
        const int next=water==NoTop?groundTop(w,px,py):water;
        if(next==NoTop)break;
        const int drop=lastTop-next;
        if(drop>=3) {
            r.falls=true;r.lipTop=lastTop+1;
            r.lipX=(double(lastX)+px+1.)*.5;r.lipY=(double(lastY)+py+1.)*.5;
        }
        if(d<=5 && (water!=NoTop || r.falls))
            r.rapid=(std::max)(r.rapid,std::clamp(float(here-next)*.5f,0.f,1.f));
        if(r.falls || water==NoTop || water>lastTop+1)break;
        lastX=px;lastY=py;lastTop=water;
    }
    // A protruding dry shoulder shields the water beyond it, with a wet channel on at least one side.
    for(int d=1;d<=4;++d) {
        const double ax=x-r.cx*d,ay=y-r.cy*d;
        const int px=floorOf(ax),py=floorOf(ay);
        if(waterTop(w,px,py)!=NoTop)continue;
        if(!w.getField(px,py) || !w.getBlock(px,py,here+1,nullptr).isSolid())break;
        for(int side:{-1,1}){
            const int sx=floorOf(ax-r.cy*2.*side),sy=floorOf(ay+r.cx*2.*side);
            const int bypass=waterTop(w,sx,sy);
            if(bypass!=NoTop && std::abs(bypass-here)<=1 && riverAt(w,sx,sy))r.eddy=true;
        }
        break;
    }
}
float drift(const RiverRun &r){return (2.1f+5.2f*r.rapid)*(r.eddy?.22f:1.f);}
float ferryAngle(const Creature &c,const RiverRun &r) {
    const auto &e=c.m_entityData;
    const float force=std::hypot(e.acceleration[0],e.acceleration[1]);
    if(force<.1f)return 0.f;
    const float upstream=-(e.acceleration[0]*r.cx+e.acceleration[1]*r.cy)/force;
    const float across=(-e.acceleration[0]*r.cy+e.acceleration[1]*r.cx)/force;
    const int skill=(std::max)(0,int(e.skillLevels[SkillBoatDriving]));
    const float trim=skill/(skill+6.f);
    return std::clamp(upstream*std::abs(across)*2.f,0.f,1.f)*(.32f+.5f*trim);
}
}
const RiverRun &riverRun() { return runState(); }
float riverCap(const Creature &c,float speed) {
    const auto &r=runState();
    const auto &e=c.m_entityData;
    if(!r.river || e.currentAbility!=AbilitySailBoat || e.binaryToggles.moored) return speed;
    const float v=drift(r);
    return (std::max)(speed,v)+(speed>.01f?.35f*v:0.f);
}

void riverBoat(World &w,Creature &c,Vec3 &motion,int ms) {
    auto &r=runState();
    if(&c!=w.m_localPlayer || !active(w)) return;
    auto &e=c.m_entityData;
    if(e.currentAbility!=AbilitySailBoat || !flag(c,CreatureFlagInWater) || e.hp<=0.f || e.binaryToggles.moored) {
        r.river=false; r.rapid=0.f; r.falls=false; r.eddy=false; r.crestMs=0; r.sampleMs=0; r.kickMs=(std::max)(0,r.kickMs-ms); return;
    }
    const float seconds=ms*.001f;
    const double px=dbl(e.position[0]),py=dbl(e.position[1]);
    const int x=floorOf(px),y=floorOf(py);
    r.crestMs=(std::max)(0,r.crestMs-ms);
    r.sampleMs-=ms;
    if(r.sampleMs<=0) {
        r.sampleMs=120;
        r.river=riverAt(w,x,y) || riverAt(w,x+1,y) || riverAt(w,x-1,y) || riverAt(w,x,y+1) || riverAt(w,x,y-1);
        r.rapid=0.f; r.falls=false;
        if(r.river) {
            const auto cur=w.riverCurrent(e.position);
            const float len=std::sqrt(cur[0]*cur[0]+cur[1]*cur[1]);
            const int here=waterTop(w,x,y);
            if(len<.2f || here==NoTop) r.river=false;
            else {
                r.cx=cur[0]/len; r.cy=cur[1]/len; r.top=here+1;
                readReach(w,r,px,py,here);
            }
        }
    }
    if(!r.river) return;
    // The current carries the hull downstream; a rapid runs faster and holds it harder. Paddling upstream
    // still works, slower; across the stream is free.
    const float angle=ferryAngle(c,r);
    const float v=drift(r)*(1.f-angle);
    const float along=motion[0]*r.cx+motion[1]*r.cy;
    if(along<v || ((r.eddy || angle>.10f) && along>v)) {
        const float k=1.f-std::exp(-seconds*(1.1f+2.4f*r.rapid));
        motion[0]+=r.cx*(v-along)*k; motion[1]+=r.cy*(v-along)*k;
    }
    if(angle>0.f && !r.eddy) {
        const float side=e.acceleration[1]*r.cx-e.acceleration[0]*r.cy<0.f?-1.f:1.f;
        const float lateral=side*(motion[1]*r.cx-motion[0]*r.cy);
        const float want=angle*(.9f+1.6f*r.rapid);
        const float steer=(std::max)(0.f,want-lateral)*(1.f-std::exp(-2.f*seconds))*side;
        motion[0]-=r.cy*steer;motion[1]+=r.cx*steer;
    }
    if(r.kickMs>0) r.kickMs-=ms;
    const float flat=std::sqrt(motion[0]*motion[0]+motion[1]*motion[1]);
    auto capsize=[&](float push) {
        e.currentAbility=AbilityNone; e.timeSinceAbility=0;
        const float hurt=c.maxHP()*.06f;
        if(e.hp>1.f) e.hp=(std::max)(1.f,e.hp-hurt);
        motion[0]*=push; motion[1]*=push; motion[2]=(std::max)(motion[2],4.2f);
        c.m_fallStartHeight=float(e.position[2]);
        ++r.capsized; r.kickMs=1500; r.river=false;
    };
    // Over the lip of a fall of three blocks or more: the boat goes over and you go in.
    const double toLip=(r.lipX-px)*r.cx+(r.lipY-py)*r.cy;
    const double offLip=(r.lipY-py)*r.cx-(r.lipX-px)*r.cy;
    if(r.falls && r.kickMs<=0 && toLip>=-.3 && toLip<=.9 && std::abs(offLip)<=1.4 && along>.8f) { capsize(.9f); return; }
    if(r.rapid>.2f && r.kickMs<=0) {
        // A rock or a bank struck fast in a rapid rolls the boat; struck slower it only knocks.
        if(flat>3.f) {
            const double ax=px+motion[0]/flat*1.3,ay=py+motion[1]/flat*1.3;
            const int bx=floorOf(ax),by=floorOf(ay);
            const bool low=w.getBlock(bx,by,r.top-1,nullptr).isSolid();
            const bool high=w.getBlock(bx,by,r.top,nullptr).isSolid();
            if(low && high && flat>5.2f) { capsize(.35f); return; }
            if(low || high) { motion[0]*=.5f; motion[1]*=.5f; ++r.bumps; r.kickMs=500; return; }
        }
        if(r.eddy || r.crestMs>0)return;
        // An ordinary crest has its own interval. It cannot suppress an impact.
        const unsigned k=wollay::landHash(unsigned(w.m_clock),x,y);
        r.crestMs=360+int(k%560u);
        motion[2]=(std::max)(motion[2],1.4f+3.0f*r.rapid);
        ++r.splashes;
    }
}

// ===== Portage ========================================================================================
namespace {
struct Carry { bool afloat=false, carrying=false; int ms=0, wetMs=0, seen=0; double sx=0, sy=0; };
std::unordered_map<long long,Carry> &carries() { static std::unordered_map<long long,Carry> c; return c; }
bool boatInHand(const Creature &c) {
    const auto &s=c.m_entityData.equipment.special;
    return s.category==ItemCategorySpecial && s.id==SpecialItemBoat;
}
}
void notePortage(World &w,const Creature &c,int ms) {
    auto &all=carries();
    const int now=w.getClock();
    static int pruneAt=0;
    if(now-pruneAt>5000) {
        pruneAt=now;
        for(auto it=all.begin();it!=all.end();) { if(now-it->second.seen>10000) it=all.erase(it); else ++it; }
    }
    if(!active(w)) return;
    const auto &e=c.m_entityData;
    auto &k=all[c.m_id];
    k.seen=now;
    const double px=dbl(e.position[0]),py=dbl(e.position[1]);
    if(e.currentAbility==AbilitySailBoat) { k.afloat=true; k.carrying=false; return; }
    if(k.afloat) {
        // Just out of the boat: on a river, the boat goes up on the shoulders.
        k.afloat=false;
        k.carrying=boatInHand(c) && e.hp>0.f && riverNear(w,floorOf(px),floorOf(py),3);
        k.ms=0; k.wetMs=0; k.sx=px; k.sy=py;
    }
    if(!k.carrying) return;
    k.ms+=ms;
    if(flag(c,CreatureFlagInWater)) k.wetMs+=ms; else k.wetMs=0;
    const double dx=px-k.sx,dy=py-k.sy;
    const bool busy=e.currentAbility!=AbilityNone && e.currentAbility!=AbilitySit;
    if(!boatInHand(c) || e.hp<=0.f || e.binaryToggles.gliding || busy || k.wetMs>2500 || k.ms>90000 ||
       dx*dx+dy*dy>160.0*160.0)
        k.carrying=false;
}
bool portaging(const Creature &c) {
    const auto &all=carries();
    const auto it=all.find(c.m_id);
    return it!=all.end() && it->second.carrying && !flag(c,CreatureFlagInWater);
}

// ===== Wagon rides ====================================================================================
Ride &ride() { static Ride r; return r; }
void clearLocalTravel() {
    ride()=Ride();
    stand()=Stand();
    carries().clear();
    runState()=RiverRun();
}

Knot laneAt(const std::vector<Knot> &lane,float mile,float &hx,float &hy) {
    hx=0.f; hy=1.f;
    if(lane.empty()) return Knot{};
    if(lane.size()<2u) return lane.front();
    auto end=std::lower_bound(lane.begin()+1,lane.end(),mile,[](const Knot &a,float b){return a.mile<b;});
    if(end==lane.end()) end=lane.end()-1;
    const Knot &a=*(end-1),&b=*end;
    const float run=(std::max)(.01f,b.mile-a.mile),f=std::clamp((mile-a.mile)/run,0.f,1.f);
    const double dx=b.x-a.x,dy=b.y-a.y,len=(std::max)(1e-6,std::sqrt(dx*dx+dy*dy));
    hx=float(dx/len); hy=float(dy/len);
    Knot k;
    k.x=a.x+dx*f; k.y=a.y+dy*f; k.z=a.z+(b.z-a.z)*f; k.mile=mile;
    return k;
}
float roadTop(World &w,double x,double y,float z) {
    // The surveyed grade is the road block's own height (WorldGeneration lays the cartway, a bridge's deck
    // too, at lround(z)); look a little above and below it, and never down through a river to its bed.
    const int bx=floorOf(x),by=floorOf(y);
    if(!w.getField(bx,by)) return z+1.f;
    for(int k=int(std::lround(z))+5;k>=int(std::lround(z))-2;--k) {
        const Block &b=w.getBlock(bx,by,k,nullptr);
        const int t=b.blockType();
        if(!b.isSolid() || t==BlockLeaves || t==BlockTree) continue;
        if(w.getBlock(bx,by,k+1,nullptr).isSolid() && w.getBlock(bx,by,k+1,nullptr).blockType()!=BlockLeaves) continue;
        return float(k+1);
    }
    // Patch 725: a survey that missed the ground altogether (TravelWaysClient.inl laneBetween) never puts
    // the wagon inside a hill or in the air over a valley: it stands on the open ground of the column.
    if(Field *f=w.getField(bx,by)) for(int k=f->m_baseZ+f->m_size-1;k>=f->m_baseZ;--k) {
        const Block &b=w.getBlock(bx,by,k,nullptr);
        const int t=b.blockType();
        if(!b.isSolid() || t==BlockLeaves || t==BlockTree) continue;
        return float(k+1);
    }
    return float(std::lround(z))+1.f;
}
void seat(const Ride &r,const Creature &c,double &x,double &y,float &z) {
    // On the bench across the bed, a little behind the middle, facing the road ahead; seated the way
    // World::update seats a traveler on a stool (the body's centre half its height over the seat).
    x=r.x-r.hx*.45; y=r.y-r.hy*.45;
    z=r.z+BenchTop+c.m_entityData.appearance.size[2]*.5f;
}
void stepDown(const Ride &r,const Creature &c,double &x,double &y,float &z) {
    // To the wagon's right-hand side, off the bed.
    x=r.x+r.hy*2.2; y=r.y-r.hx*2.2;
    z=r.z+c.m_entityData.appearance.size[2]*.5f+.1f;
}

bool dismount(World &w,const Ride &r,const Creature &c,double &x,double &y,float &z) {
    // Try both verges, then the road behind the bed, then the deck under it.
    // A guessed grade can be thin air at the edge of a bridge or a streaming zone.
    static const float stops[][2]={{2.2f,0.f},{-2.2f,0.f},{0.f,-3.f},{0.f,-1.f},{0.f,0.f}};
    const auto &size=c.m_entityData.appearance.size;
    for(const auto &stop:stops) {
        const double cx=r.x+r.hy*stop[0]+r.hx*stop[1],cy=r.y-r.hx*stop[0]+r.hy*stop[1];
        const int lower=int(std::floor(r.z))-2,upper=int(std::floor(r.z))+1;
        for(int feet=upper;feet>=lower;--feet) {
            bool safe=true;
            for(int bx=floorOf(cx-size[0]*.48);safe && bx<=floorOf(cx+size[0]*.48);++bx)
                for(int by=floorOf(cy-size[1]*.48);safe && by<=floorOf(cy+size[1]*.48);++by) {
                    const Field *field=w.getField(bx,by);
                    if(!field || !field->m_blocks) {safe=false;break;}
                    const Block &base=w.getBlock(bx,by,feet-1,nullptr);
                    safe=base.isSolid() && base.blockType()!=BlockLeaves && base.blockType()!=BlockTree;
                    for(int h=0;safe && h<int(std::ceil(size[2]+.05f));++h)
                        safe=w.getBlock(bx,by,feet+h,nullptr).blockType()==BlockAir;
                }
            if(safe) {x=cx;y=cy;z=feet+size[2]*.5f+.05f;return true;}
        }
    }
    return false;
}

void carry(World &w,Creature &c,Vec3 &motion,int ms) {
    auto &r=ride();
    if(&c!=w.m_localPlayer || r.state!=Riding || r.lane.size()<2u) return;
    const float s=ms*.001f;
    r.rideMs+=ms;
    if(r.stopMs>0) r.stopMs-=ms;
    const float remaining=r.length-r.mile;
    float want=r.stopMs>0?0.f:WagonCruise;
    // Patch 725: at a walk on a town's own streets, between its wagon office and its gate.
    const bool town=r.mile<r.townMile || r.mile>r.farMile;
    if(town) want=(std::min)(want,6.5f);
    // Never outrun the country: the ground 40 blocks on must be there.
    {
        float hx,hy;
        const Knot ahead=laneAt(r.lane,(std::min)(r.length,r.mile+40.f),hx,hy);
        if(!w.getField(floorOf(ahead.x),floorOf(ahead.y))) want=0.f;
    }
    // Ease in to the far gate, and take a steep pitch at a walk.
    want=(std::min)(want,std::sqrt((std::max)(0.f,8.f*(remaining-5.f)))+.6f);
    {
        float hx,hy;
        const Knot a=laneAt(r.lane,r.mile,hx,hy),b=laneAt(r.lane,(std::min)(r.length,r.mile+6.f),hx,hy);
        if(std::abs(b.z-a.z)>2.2f) want=(std::min)(want,8.f);
    }
    r.target=want;
    r.speed+=std::clamp(want-r.speed,-6.f*s,3.f*s);
    r.speed=(std::max)(0.f,r.speed);
    r.mile=(std::min)(r.length,r.mile+r.speed*s);
    float hx,hy;
    const Knot k=laneAt(r.lane,r.mile,hx,hy);
    const float turn=(std::min)(1.f,s*3.f);
    r.hx+=(hx-r.hx)*turn; r.hy+=(hy-r.hy)*turn;
    const float hl=std::sqrt(r.hx*r.hx+r.hy*r.hy);
    if(hl>1e-4f) { r.hx/=hl; r.hy/=hl; }
    r.x=k.x; r.y=k.y;
    const float ground=town?streetTop(w,k.x,k.y,r.zKnown?r.z:k.z+1.f):roadTop(w,k.x,k.y,k.z);
    if(!r.zKnown) { r.z=ground; r.zKnown=true; }
    else r.z+=(ground-r.z)*(std::min)(1.f,s*7.f);
    r.wheel=std::fmod(r.wheel+r.speed*s/(6.2832f*.7f)*360.f,360.f);
    if(r.mile>=r.length-6.f && r.speed<1.f) r.state=Arrived;
    motion=Vec3(0.f,0.f,0.f);
    c.m_entityData.acceleration=Vec3(0.f,0.f,0.f);
}
void settle(World &w,Creature &c) {
    auto &r=ride();
    if(&c!=w.m_localPlayer || r.state!=Riding) return;
    auto &e=c.m_entityData;
    double x,y; float z;
    seat(r,c,x,y,z);
    e.position[0]=Fixed(x); e.position[1]=Fixed(y); e.position[2]=Fixed(double(z));
    e.velocity=Vec3(r.hx*r.speed,r.hy*r.speed,0.f);
    e.rotation[2]=std::atan2(-r.hx,r.hy)*57.29578f;
    e.currentAbility=AbilitySit;
    e.flags|=WagonPassenger|(1u<<CreatureFlagOnGround);
    e.flags&=~(1u<<CreatureFlagInWater);
    c.m_fallStartHeight=float(e.position[2]);
}
bool wagonSeated(const Creature &c) {
    const auto &e=c.m_entityData;
    if(e.hostilityType!=HostilityPlayer || e.hp<=0.f || e.currentAbility!=AbilitySit) return false;
    return (e.flags&WagonPassenger)!=0;
}
bool hastenClock(World &w) {
    if(!active(w)) return false;
    // Only while every traveler in the world rides: one friend's wagon must not hurry another's fight
    // or night watch. Almost every frame ends at the first test.
    if(w.m_localPlayer && !wagonSeated(*w.m_localPlayer)) return false;
    bool riding=false;
    for(const auto &entry:w.m_creatures) {
        const Creature *c=entry.second;
        if(!c || c->m_entityData.hostilityType!=HostilityPlayer || c->m_entityData.hp<=0) continue;
        const auto &v=c->m_entityData.velocity;
        if(!wagonSeated(*c) || v[0]*v[0]+v[1]*v[1]<=SeatedPace*SeatedPace) return false;
        riding=true;
    }
    return riding;
}

// ===== Host: the hidden ways and the old boats ========================================================
namespace {
struct Piece { int x=0,y=0,z=0; Block want, orig; };
enum Kind { NoWay=0, Dawn, Mist, LowWater, Moon };
struct WayRoute { Point bank,finish; };
struct Footprint {double x=0,y=0,z=0;};
struct Walk {
    decltype(Creature::m_legacySeal) seal{};
    unsigned sample=0;size_t route=0;Footprint last;bool delivered=false;
};
struct Site {
    bool planned=false;
    int kind=NoWay, zx=0, zy=0;
    std::vector<Piece> hint, way;
    size_t laid=0;
    bool hintLaid=false, claimed=false;
    std::vector<WayRoute> routes;
    std::map<long long,Walk> walkers;
    unsigned sample=0;
    int cx=0, cy=0, cz=0;          // the middle of the way
    int rx=0, ry=0, rz=0;          // where its keepsake waits (the standing block's top)
    int resendMs=0, glowMs=0, dryHour=-1;
    long long audience=0;          // the travelers within reach at the last resend
    bool dry=false, announced=false;
};
struct Bank {
    bool planned=false, valid=false, given=false;
    int x=0, y=0, z=0;
    std::vector<Piece> post;
    bool postLaid=false;
    int resendMs=0;
    long long audience=0;
};
} // namespace
struct HostBook {
    std::map<long long,Site> sites;
    std::map<long long,Bank> banks;
};
namespace {
HostBook &book(World &w) {
    if(!w.m_hiddenWays)w.m_hiddenWays=std::make_shared<HostBook>();
    return *w.m_hiddenWays;
}
long long zoneKey(int zx,int zy) { return (static_cast<long long>(zx)<<32)|unsigned(zy); }
bool hosted(World &w) { return !w.m_client && active(w) && w.m_database.isOpen(); }
bool same(const Block &a,const Block &b) {
    return a.type==b.type && a.color==b.color;
}
void sendBlock(World &w,int x,int y,int z,const Block &b,ServerUpdates &out) {
    Zone::CubeChange change; change.position={x,y,z}; change.block=b; change.day=w.m_day; out.blocks.push_back(change);
}
Zone *untouched(World &w,int x,int y,int z) {
    auto *zone=x>=0 && y>=0?w.zone(x/BlocksPerZone,y/BlocksPerZone):nullptr;
    if(!zone)return nullptr;
    const auto *edit=zone->m_blockIndex.last(zone->m_blockChanges,{x,y,z});
    return edit && edit->day<0?nullptr:zone;
}
// Lays a piece over what it found there (never over anything else); true when it stands.
bool lay(World &w,const Piece &p,bool resend,ServerUpdates &out) {
    auto *zone=untouched(w,p.x,p.y,p.z);if(!zone)return false;
    const Block now=w.getBlock(p.x,p.y,p.z,zone);
    if(same(now,p.want)) { if(resend) sendBlock(w,p.x,p.y,p.z,p.want,out); return true; }
    if(!same(now,p.orig)) return false;
    w.setBlock(p.x,p.y,p.z,p.want,zone);
    sendBlock(w,p.x,p.y,p.z,p.want,out);
    return true;
}
void unlay(World &w,const Piece &p,ServerUpdates &out) {
    auto *zone=untouched(w,p.x,p.y,p.z);
    if(!zone || !same(w.getBlock(p.x,p.y,p.z,zone),p.want))return;
    w.setBlock(p.x,p.y,p.z,p.orig,zone);
    sendBlock(w,p.x,p.y,p.z,p.orig,out);
}
// A piece over the block now at x, y, z (air for a laid block, water for a stone, rock for a carving).
bool piece(World &w,std::vector<Piece> &into,int x,int y,int z,const Tone &tone,int type=BlockBuilding) {
    if(z<=1) return false;
    auto *zone=untouched(w,x,y,z);if(!zone)return false;
    const Block now=w.getBlock(x,y,z,zone);
    if(!now.isAboveWater() || now.isInterior()) return false;
    for(const auto &p:into) if(p.x==x && p.y==y && p.z==z) return false;
    Piece p; p.x=x; p.y=y; p.z=z; p.want=Block(tone,(unsigned char)type); p.orig=now;
    into.push_back(p);
    return true;
}
std::string claimKey(int kind,int zx,int zy) {
    char t[80]; std::snprintf(t,sizeof(t),"nova/travelways/v1/claim/%d/%d_%d",kind,zx,zy); return t;
}
std::string bankKey(int zx,int zy) {
    char t[80]; std::snprintf(t,sizeof(t),"nova/travelways/v1/boat/%d_%d",zx,zy); return t;
}
bool readFlag(World &w,const std::string &key) {
    BytesIO data; bool found=false;
    return w.m_database.isOpen() && w.m_database.readOptional(key,data,found) && found;
}
// The way and mooring each leave a single physical item in the world. Save that zone
// and the claim together so an interrupted first visit can safely be retried.
bool leaveGift(World &w,const std::string &key,const Item &item,const Point &at,float rotation,
               const Creature *owner,bool &claimed,ServerUpdates &out) {
    std::set<Zone*> changed;
    if(!leaveClaimedDrop(w,key,item,at,rotation,owner,true,claimed,changed)) return false;
    out.items.emplace_back(**changed.begin());
    return true;
}
// A town (or its fields) within reach of x, y.
bool townWithin(World &w,int x,int y,float reach) {
    const int rx=x/BlocksPerSceneryRecord,ry=y/BlocksPerSceneryRecord;
    for(int dx=-1;dx<=1;++dx) for(int dy=-1;dy<=1;++dy) {
        auto *r=w.getRecord(rx+dx,ry+dy);
        if(!r || r->kind!=Region::Record::SceneryCity) continue;
        const float ex=float(x-int(r->center[0])),ey=float(y-int(r->center[1])),limit=r->radius+reach;
        if(ex*ex+ey*ey<limit*limit) return true;
    }
    return false;
}

// --- The zone's columns, read once when a site is planned --------------------------------------------
struct Columns {
    std::vector<int> top, type, bed;
    int bx=0, by=0;
    bool read(World &w,int zx,int zy) {
        Zone *z=w.zone(zx,zy);
        if(!z || !z->m_fields || z->m_cavernLandscape) return false;
        bx=zx*256; by=zy*256;
        top.assign(65536,NoTop); type.assign(65536,BlockAir); bed.assign(65536,NoTop);
        for(int v=0;v<256;++v) for(int u=0;u<256;++u) {
            const Field &f=z->m_fields[u+v*256];
            if(!f.m_blocks) continue;
            for(int i=f.m_size-1;i>=0;--i) {
                const int t=f.m_blocks[i].blockType();
                if(t==BlockAir || t==BlockLeaves || t==BlockTree) continue;
                const int at=u+v*256;
                top[at]=f.m_baseZ+i; type[at]=t;
                if(t==BlockWater) {
                    int j=i;
                    while(j>=0 && f.m_blocks[j].blockType()==BlockWater) --j;
                    bed[at]=f.m_baseZ+j;
                }
                break;
            }
        }
        return true;
    }
    bool in(int u,int v) const { return u>=0 && v>=0 && u<256 && v<256; }
    int t(int u,int v) const { return in(u,v)?top[u+v*256]:NoTop; }
    int k(int u,int v) const { return in(u,v)?type[u+v*256]:BlockAir; }
    int b(int u,int v) const { return in(u,v)?bed[u+v*256]:NoTop; }
    bool dry(int u,int v) const { return natural(k(u,v)); }
};
const int Axis[4][2]={{1,0},{0,1},{-1,0},{0,-1}};

bool openOver(World &w,int x,int y,int z,int height) {
    for(int h=0;h<height;++h) if(w.getBlock(x,y,z+h,nullptr).blockType()!=BlockAir) return false;
    return true;
}

// A bridge of light across a gap between two high points.
bool planDawn(World &w,const Columns &c,unsigned h,Site &s) {
    for(int i=0;i<72;++i) {
        const unsigned k=wollay::landHash(h,i,0x64776e);
        const int u=24+int(k%208u),v=24+int((k>>8)%208u);
        if(!c.dry(u,v) || c.k(u,v)==BlockSnow) continue;
        const int za=c.t(u,v);
        if(za<6) continue;
        for(int j=0;j<4;++j) {
            const int dx=Axis[(j+int(k>>16))&3][0],dy=Axis[(j+int(k>>16))&3][1],px=-dy,py=dx;
            // The lip: the very next columns are already well below.
            if(c.t(u+dx,v+dy)>za-6 || c.t(u+dx+px,v+dy+py)>za-6 || !c.dry(u+px,v+py) || std::abs(c.t(u+px,v+py)-za)>1) continue;
            for(int L=12;L<=34;++L) {
                const int ub=u+dx*L,vb=v+dy*L;
                if(ub<6 || vb<6 || ub>249 || vb>249) break;
                if(!c.dry(ub,vb) || !c.dry(ub+px,vb+py)) continue;
                const int zb=c.t(ub,vb);
                if(std::abs(zb-za)>3 || std::abs(c.t(ub+px,vb+py)-zb)>1) continue;
                const int low=(std::min)(za,zb);
                bool gap=true; int deepest=low;
                for(int t=1;t<L && gap;++t) for(int q=0;q<2;++q) {
                    const int g=c.t(u+dx*t+px*q,v+dy*t+py*q);
                    if(g>low-6) { gap=false; break; }
                    deepest=(std::min)(deepest,g==NoTop?low-20:g);
                }
                if(!gap || deepest>low-9) continue;
                // The deck: clear of leaves and anything else, with headroom.
                std::vector<Piece> deck;
                bool clear=true;
                for(int t=1;t<L && clear;++t) for(int q=0;q<2;++q) {
                    const int x=c.bx+u+dx*t+px*q,y=c.by+v+dy*t+py*q;
                    const int z=za+int(std::lround(float(zb-za)*float(t)/float(L)));
                    if(!openOver(w,x,y,z,4)) { clear=false; break; }
                    const bool warm=((t+q)&1)!=0;
                    piece(w,deck,x,y,z,warm?Tone(255,236,178):Tone(246,222,148));
                }
                if(!clear || deck.size()<size_t(2*(L-1))) continue;
                // Grow out from both ends together.
                std::stable_sort(deck.begin(),deck.end(),[&](const Piece &a,const Piece &b) {
                    auto reach=[&](const Piece &p){const int t=std::abs((p.x-c.bx-u)*dx+(p.y-c.by-v)*dy);return (std::min)(t,L-t);};
                    return reach(a)<reach(b);
                });
                s.way=deck;
                // The worn sun stone beside the near end.
                const int hx=c.bx+u-px,hy=c.by+v-py,hz=c.t(u-px,v-py);
                if(c.dry(u-px,v-py) && std::abs(hz-za)<=1 && openOver(w,hx,hy,hz+1,2)) {
                    piece(w,s.hint,hx,hy,hz+1,Tone(168,162,146));
                    piece(w,s.hint,hx,hy,hz+2,Tone(206,186,118));
                }
                s.cx=c.bx+u+dx*L/2; s.cy=c.by+v+dy*L/2; s.cz=za;
                s.rx=c.bx+ub; s.ry=c.by+vb; s.rz=zb+1;
                const Point bank(c.bx+u,c.by+v,za+1),farBank(s.rx,s.ry,s.rz);
                s.routes={{bank,farBank},{farBank,bank}};
                return true;
            }
        }
    }
    return false;
}

// A path of pale stones over a still lake to an islet that is there only in the mist.
bool planMist(World &w,const Columns &c,unsigned h,Site &s) {
    for(int i=0;i<64;++i) {
        const unsigned k=wollay::landHash(h,i,0x6d7374);
        const int u=30+int(k%196u),v=30+int((k>>8)%196u);
        if(c.k(u,v)!=BlockWater) continue;
        const int wt=c.t(u,v);
        if(wt<=2 || wt-c.b(u,v)<2 || riverAt(w,c.bx+u,c.by+v)) continue;
        bool open=true;
        for(int dy=-3;dy<=3 && open;++dy) for(int dx=-3;dx<=3;++dx)
            if(c.k(u+dx,v+dy)!=BlockWater || c.t(u+dx,v+dy)!=wt || riverAt(w,c.bx+u+dx,c.by+v+dy)) { open=false; break; }
        if(!open) continue;
        int best=-1,bestD=1000;
        for(int j=0;j<4;++j) {
            const int dx=Axis[j][0],dy=Axis[j][1];
            for(int t=4;t<=44;++t) {
                const int a=u+dx*t,b=v+dy*t;
                if(!c.in(a,b)) break;
                if(c.k(a,b)==BlockWater && c.t(a,b)==wt) continue;
                if(c.dry(a,b) && c.t(a,b)>=wt && c.t(a,b)<=wt+3 && t>=10 && t<bestD) { best=j; bestD=t; }
                break;
            }
        }
        if(best<0) continue;
        const int dx=Axis[best][0],dy=Axis[best][1],px=-dy,py=dx;
        const int sx=c.bx+u+dx*bestD,sy=c.by+v+dy*bestD;
        // From the shore out to the islet, then the islet and its standing stone.
        for(int t=bestD-1;t>=3;--t) {
            const int x=c.bx+u+dx*t,y=c.by+v+dy*t;
            if(!openOver(w,x,y,wt+1,3)) { s.way.clear(); break; }
            piece(w,s.way,x,y,wt,(t&1)?Tone(178,184,188):Tone(160,168,174));
        }
        if(s.way.empty()) continue;
        for(int dy2=-2;dy2<=2;++dy2) for(int dx2=-2;dx2<=2;++dx2) {
            if(dx2*dx2+dy2*dy2>5) continue;
            const int x=c.bx+u+dx2,y=c.by+v+dy2;
            piece(w,s.way,x,y,wt,((dx2+dy2)&1)?Tone(104,128,92):Tone(118,138,100));
        }
        piece(w,s.way,c.bx+u,c.by+v,wt+1,Tone(146,152,148));
        piece(w,s.way,c.bx+u,c.by+v,wt+2,Tone(210,216,220));
        // The tall grey stone on the shore, beside where the path will start.
        const int hx=sx+px,hy=sy+py,ht=groundTop(w,hx,hy);
        if(ht!=NoTop && std::abs(ht-c.t(u+dx*bestD,v+dy*bestD))<=1 && openOver(w,hx,hy,ht+1,3)) {
            piece(w,s.hint,hx,hy,ht+1,Tone(128,134,136));
            piece(w,s.hint,hx,hy,ht+2,Tone(140,146,150));
            piece(w,s.hint,hx,hy,ht+3,Tone(188,194,198));
        }
        s.cx=c.bx+u+dx*bestD/2; s.cy=c.by+v+dy*bestD/2; s.cz=wt;
        s.rx=c.bx+u+px; s.ry=c.by+v+py; s.rz=wt+1;
        s.routes={{{sx,sy,c.t(u+dx*bestD,v+dy*bestD)+1},{s.rx,s.ry,s.rz}}};
        return true;
    }
    return false;
}

// An old ford's stepping stones and a sand bar, breaking the surface of a low river.
bool planLowWater(World &w,const Columns &c,unsigned h,Site &s) {
    for(int i=0;i<64;++i) {
        const unsigned k=wollay::landHash(h,i,0x666f72);
        const int u=24+int(k%208u),v=24+int((k>>8)%208u);
        if(c.k(u,v)!=BlockWater || !riverAt(w,c.bx+u,c.by+v)) continue;
        const int wt=c.t(u,v);
        if(wt<=2 || wt-c.b(u,v)>3) continue;
        const auto cur=w.riverCurrent(Point(Fixed(c.bx+u)+.5f,Fixed(c.by+v)+.5f,Fixed(wt+1)));
        if(std::abs(cur[0])+std::abs(cur[1])<.2f) continue;
        // Across the stream on the nearer axis.
        const bool alongX=std::abs(cur[0])>=std::abs(cur[1]);
        const int px=alongX?0:1,py=alongX?1:0;
        int ends[2]={-1,-1};
        for(int side=0;side<2;++side) {
            const int sg=side?1:-1;
            for(int t=1;t<=20;++t) {
                const int a=u+px*t*sg,b=v+py*t*sg;
                if(!c.in(a,b)) break;
                if(c.k(a,b)==BlockWater && c.t(a,b)==wt) continue;
                if(c.dry(a,b) && c.t(a,b)>=wt && c.t(a,b)<=wt+3) ends[side]=t;
                break;
            }
        }
        if(ends[0]<0 || ends[1]<0) continue;
        const int width=ends[0]+ends[1]-1;
        if(width<6 || width>28) continue;
        // Stones every other block, standing a block out of the water; the bar in the middle.
        const int from=-ends[0]+1,to=ends[1]-1,mid=(from+to)/2;
        bool ok=true;
        for(int t=from;t<=to && ok;++t) {
            const int x=c.bx+u+px*t,y=c.by+v+py*t;
            if(std::abs(t-mid)<=1) {
                for(int q=-1;q<=1;++q) {
                    const int sx=x+py*q,sy=y+px*q;
                    if(w.getBlock(sx,sy,wt,nullptr).blockType()!=BlockWater) continue;
                    piece(w,s.way,sx,sy,wt,((t+q)&1)?Tone(214,196,142):Tone(202,186,134));
                }
                continue;
            }
            if(((t-from)&1)!=0) continue;
            if(!openOver(w,x,y,wt+1,3)) { ok=false; break; }
            const bool dark=((t*7+u)&1)!=0;
            piece(w,s.way,x,y,wt,dark?Tone(108,106,98):Tone(124,120,110));
            piece(w,s.way,x,y,wt+1,dark?Tone(118,114,104):Tone(134,130,118));
        }
        if(!ok || s.way.size()<6u) { s.way.clear(); continue; }
        // The two weathered ford posts.
        for(int side=0;side<2;++side) {
            const int sg=side?1:-1,a=u+px*ends[side]*sg,b=v+py*ends[side]*sg;
            const int x=c.bx+a+py,y=c.by+b+px,gt=groundTop(w,x,y);
            if(gt==NoTop || std::abs(gt-c.t(a,b))>1 || !openOver(w,x,y,gt+1,2)) continue;
            piece(w,s.hint,x,y,gt+1,Tone(92,70,48));
            piece(w,s.hint,x,y,gt+2,Tone(104,80,54));
        }
        s.cx=c.bx+u+px*mid; s.cy=c.by+v+py*mid; s.cz=wt;
        s.rx=s.cx; s.ry=s.cy; s.rz=wt+1;
        s.routes.clear();
        for(int side=0;side<2;++side) {
            const int offset=(side?1:-1)*ends[side],a=u+px*offset,b=v+py*offset;
            s.routes.push_back({{c.bx+a,c.by+b,c.t(a,b)+1},{s.rx,s.ry,s.rz}});
        }
        return true;
    }
    return false;
}

// A door of pale stone in a cliff, a short passage and a small chamber behind it.
bool planMoon(World &w,const Columns &c,unsigned h,Site &s) {
    for(int i=0;i<72;++i) {
        const unsigned k=wollay::landHash(h,i,0x6d6f6e);
        const int u=20+int(k%216u),v=20+int((k>>8)%216u);
        if(!c.dry(u,v)) continue;
        const int za=c.t(u,v);
        if(za<4) continue;
        for(int j=0;j<4;++j) {
            const int dx=Axis[(j+int(k>>16))&3][0],dy=Axis[(j+int(k>>16))&3][1],px=-dy,py=dx;
            // Level standing ground before the door, a real face behind it, and rock over the whole length.
            if(!c.dry(u+px,v+py) || std::abs(c.t(u+px,v+py)-za)>0) continue;
            if(c.t(u+dx,v+dy)<za+7 || c.t(u+dx+px,v+dy+py)<za+7) continue;
            bool mass=true;
            for(int t=1;t<=10 && mass;++t) for(int q=-1;q<=3;++q) {
                if(!c.in(u+dx*t+px*q,v+dy*t+py*q) || c.t(u+dx*t+px*q,v+dy*t+py*q)<za+6) { mass=false; break; }
            }
            if(!mass) continue;
            auto natural3=[&](int x,int y,int z){const Block &b=w.getBlock(x,y,z,nullptr);return natural(b.blockType()) && !b.isInterior();};
            bool rock=true;
            auto cut=[&](int t,int q,int z) {
                const int x=c.bx+u+dx*t+px*q,y=c.by+v+dy*t+py*q;
                if(!natural3(x,y,z)) { rock=false; return; }
                piece(w,s.way,x,y,z,Tone(0,0,0),BlockAir);
            };
            s.way.clear(); s.hint.clear();
            // The frame first (pale stone in the face), then the passage from the door inwards, then the room.
            for(int q=-1;q<=2 && rock;++q) for(int hz=1;hz<=4 && rock;++hz) {
                if(q>=0 && q<=1 && hz<=3) continue;
                const int x=c.bx+u+dx+px*q,y=c.by+v+dy+py*q,z=za+hz;
                if(!natural3(x,y,z)) { rock=false; break; }
                piece(w,s.way,x,y,z,(q+hz)&1?Tone(204,212,234):Tone(188,198,226));
            }
            for(int t=1;t<=6 && rock;++t) for(int q=0;q<=1 && rock;++q) for(int hz=1;hz<=3 && rock;++hz) cut(t,q,za+hz);
            for(int t=7;t<=9 && rock;++t) for(int q=-1;q<=2 && rock;++q) for(int hz=1;hz<=3 && rock;++hz) cut(t,q,za+hz);
            if(!rock) { s.way.clear(); continue; }
            // Rock over every cut (no hole to the sky), a pale floor in the room and two glints in its back wall.
            bool roofed=true;
            for(const auto &p:s.way) if(p.want.blockType()==BlockAir && !natural3(p.x,p.y,za+4)) { roofed=false; break; }
            if(!roofed) { s.way.clear(); continue; }
            for(int t=7;t<=9;++t) for(int q=-1;q<=2;++q) {
                const int x=c.bx+u+dx*t+px*q,y=c.by+v+dy*t+py*q;
                if(natural3(x,y,za)) piece(w,s.way,x,y,za,(t+q)&1?Tone(176,186,214):Tone(160,172,204));
            }
            for(int q=0;q<=1;++q) {
                const int x=c.bx+u+dx*10+px*q,y=c.by+v+dy*10+py*q;
                if(natural3(x,y,za+2)) piece(w,s.way,x,y,za+2,Tone(150,172,232));
            }
            // The carving that is always there: a pale mark in the face to the right of where the door will be.
            {
                const int x=c.bx+u+dx+px*3,y=c.by+v+dy+py*3;
                if(natural3(x,y,za+2)) piece(w,s.hint,x,y,za+2,Tone(166,172,188));
            }
            s.cx=c.bx+u+dx*8; s.cy=c.by+v+dy*8; s.cz=za+1;
            s.rx=s.cx; s.ry=s.cy; s.rz=za+1;
            s.routes={{{c.bx+u,c.by+v,za+1},{s.rx,s.ry,s.rz}}};
            return true;
        }
    }
    return false;
}

void plan(World &w,int zx,int zy,Site &s) {
    Zone *z=w.zone(zx,zy);
    if(!z || !z->m_fields) return;
    // 2.2.40: hidden ways stay clear of landmarks and ancient sites.
    if(z->m_landmark>=0 || z->m_ancientSite>=0) { s.planned=true; s.zx=zx; s.zy=zy; return; }
    s.planned=true; s.zx=zx; s.zy=zy;
    const unsigned h=wollay::landHash(unsigned(w.m_generationSeed)^WaySalt,zx,zy);
    const int pick=int(h%60u);
    if(pick>=4) return;
    if(townWithin(w,zx*256+128,zy*256+128,240.f)) return;
    Columns c;
    if(!c.read(w,zx,zy)) return;
    const int kind=pick+1;
    bool ok=false;
    switch(kind) {
    case Dawn: ok=planDawn(w,c,h,s); break;
    case Mist: ok=planMist(w,c,h,s); break;
    case LowWater: ok=planLowWater(w,c,h,s); break;
    case Moon: ok=planMoon(w,c,h,s); break;
    default: break;
    }
    if(!ok || s.way.empty()) { s.way.clear(); s.hint.clear(); return; }
    s.kind=kind;
    s.claimed=readFlag(w,claimKey(kind,zx,zy));
}

// Two dry days at the ford: no rain there in the last 48 game hours (sampled every three).
bool dryFord(World &w,Site &s) {
    const int hour=w.m_day*24+w.m_time/sky::Hour;
    if(hour==s.dryHour) return s.dry;
    s.dryHour=hour;
    const unsigned seed=unsigned(w.m_generationSeed);
    s.dry=true;
    for(int back=0;back<=48 && s.dry;back+=3) {
        int day=w.m_day,minute=w.m_time/60000-back*60;
        while(minute<0) { minute+=1440; --day; }
        const auto sk=sky::at(seed,day,minute*60000);
        if(sk.season==sky::Season::Winter || sky::rainfall(sk,seed,s.cx,s.cy)>.05f) s.dry=false;
    }
    return s.dry;
}
bool showing(World &w,Site &s) {
    const unsigned seed=unsigned(w.m_generationSeed);
    const auto now=sky::at(seed,w.m_day,w.m_time);
    const int minute=now.minute;
    switch(s.kind) {
    case Dawn:
        return minute>=5*60+10 && minute<=6*60+50 && now.weather!=sky::Weather::Thunder && now.weather!=sky::Weather::Mist &&
               sky::rainfall(now,seed,s.cx,s.cy)<.12f;
    case Mist:
        return now.weather==sky::Weather::Mist && now.intensity>=.25f;
    case LowWater:
        return dryFord(w,s);
    case Moon: {
        if(!(minute>=21*60 || minute<4*60)) return false;
        const int night=minute<12*60?w.m_day-1:w.m_day;
        return sky::phaseDay(seed,night)==4;
    }
    default: return false;
    }
}
float flat2(const Creature &p,int x,int y) {
    const double dx=dbl(p.m_entityData.position[0])-(x+.5),dy=dbl(p.m_entityData.position[1])-(y+.5);
    return float(dx*dx+dy*dy);
}
bool standingOn(World &w,const Site &s,const std::list<Creature *> &players) {
    for(auto *p:players) {
        if(s.kind==Moon) {
            const auto &body=p->m_entityData;
            const float halfX=std::clamp(body.appearance.size[0]*.5f,.35f,2.f);
            const float halfY=std::clamp(body.appearance.size[1]*.5f,.35f,2.f);
            const float halfZ=std::clamp(body.appearance.size[2]*.5f,.65f,4.f);
            if(flat2(*p,s.cx,s.cy)>15.f*15.f || std::abs(float(body.position[2])-s.cz)>10.f)continue;
            for(size_t i=0;i<s.laid && i<s.way.size();++i) {
                const auto &q=s.way[i];
                if(q.want.blockType()!=BlockAir || !q.orig.isSolid())continue;
                const double dx=dbl(body.position[0])-(q.x+.5),dy=dbl(body.position[1])-(q.y+.5);
                if(std::abs(dx)<halfX+.55f && std::abs(dy)<halfY+.55f && std::abs(float(body.position[2])-(q.z+.5f))<halfZ+.55f)return true;
            }
            continue;
        }
        const float feet=float(p->m_entityData.position[2])-p->m_entityData.appearance.size[2]*.5f;
        for(size_t i=0;i<s.laid && i<s.way.size();++i) {
            const auto &q=s.way[i];
            if(flat2(*p,q.x,q.y)<3.f*3.f && std::abs(feet-float(q.z+1))<4.f &&
               same(w.getBlock(q.x,q.y,q.z,nullptr),q.want))return true;
        }
    }
    return false;
}
void glow(const Site &s,World &w,ServerUpdates &out) {
    if(s.laid==0) return;
    const unsigned k=wollay::landHash(unsigned(w.m_clock/2000),s.cx,s.cy);
    const auto &q=s.way[k%unsigned((std::min)(s.laid,s.way.size()))];
    ServerUpdates::ParticlePacket g;
    g.type=ParticleGlow; g.count=s.kind==Dawn?4:2; g.size=.09f; g.spread=.7f;
    g.position=Point(Fixed(q.x)+.5f,Fixed(q.y)+.5f,Fixed(q.z+(s.kind==Moon?2:1)));
    g.acceleration={0.f,0.f,.35f};
    switch(s.kind) {
    case Dawn: g.color={1.f,.86f,.52f,.85f}; break;
    case Mist: g.color={.86f,.90f,.94f,.55f}; break;
    case Moon: g.color={.66f,.74f,1.f,.8f}; break;
    default: g.color={.8f,.8f,.7f,.5f}; break;
    }
    out.particles.push_back(g);
}
bool atEnd(const Footprint &f,const Point &mark,double reach) {
    const double x=f.x-(dbl(mark[0])+.5),y=f.y-(dbl(mark[1])+.5);
    return x*x+y*y<=reach*reach && std::abs(f.z-dbl(mark[2]))<=2.05;
}
bool footing(World &w,const Site &s,const WayRoute &r,const Footprint &f) {
    const int x=floorOf(f.x),y=floorOf(f.y);
    auto *z=x>=0 && y>=0?w.zone(x/BlocksPerZone,y/BlocksPerZone):nullptr;
    if(!z)return false;
    if(s.kind==Moon && w.getBlock(x,y,int(std::floor(f.z+.65)),z).isSolid())return false;
    if(atEnd(f,r.bank,1.55) || atEnd(f,r.finish,1.45)) {
        for(int h=int(std::floor(f.z-.2));h>=int(std::floor(f.z-2.1));--h)
            if(w.getBlock(x,y,h,z).isSolid() && !w.getBlock(x,y,h+1,z).isSolid())return true;
    }
    for(size_t i=0;i<s.laid && i<s.way.size();++i) {
        const auto &q=s.way[i];const double dx=f.x-(q.x+.5),dy=f.y-(q.y+.5);
        if(dx*dx+dy*dy>(s.kind==LowWater?1.3*1.3:1.15*1.15))continue;
        if(s.kind==Moon) {
            if(q.want.blockType()!=BlockAir || std::abs(f.z+.65-(q.z+.5))>1.05 ||
               w.getBlock(q.x,q.y,q.z,nullptr).blockType()!=BlockAir)continue;
            const int bottom=int(r.bank[2])-1;
            if(w.getBlock(q.x,q.y,bottom,nullptr).isSolid() && !w.getBlock(q.x,q.y,bottom+1,nullptr).isSolid())return true;
        } else if(q.want.isSolid() && std::abs(f.z-q.z-1.)<=1.8 && same(w.getBlock(q.x,q.y,q.z,nullptr),q.want) &&
                  !w.getBlock(q.x,q.y,q.z+1,nullptr).isSolid())return true;
    }
    return false;
}
bool follow(World &w,Site &s,Creature &p,Point &arrival) {
    const auto &e=p.m_entityData;
    auto it=s.walkers.find(p.m_id);
    if(e.hp<=0 || e.hostilityType!=HostilityPlayer || p.m_legacySeal==traveler::Seal{} || e.binaryToggles.gliding || e.currentAbility==AbilitySailBoat ||
       (e.flags&(travelways::WagonPassenger|(1u<<CreatureFlagInWater)))){s.walkers.erase(p.m_id);return false;}
    const Footprint feet{dbl(e.position[0]),dbl(e.position[1]),dbl(e.position[2])-e.appearance.size[2]*.5};
    if(it!=s.walkers.end() && (it->second.seal!=p.m_legacySeal || s.sample-it->second.sample>1u || it->second.route>=s.routes.size())) {
        s.walkers.erase(it);it=s.walkers.end();
    }
    if(it==s.walkers.end()) {
        for(size_t i=0;i<s.routes.size();++i) {
            if(atEnd(feet,s.routes[i].bank,1.55) && footing(w,s,s.routes[i],feet)) {
                s.walkers.emplace(p.m_id,Walk{p.m_legacySeal,s.sample,i,feet});break;
            }
        }
        return false;
    }
    auto &walk=it->second;const auto &route=s.routes[walk.route];
    const double dx=feet.x-walk.last.x,dy=feet.y-walk.last.y,dz=feet.z-walk.last.z;
    const double distance=std::sqrt(dx*dx+dy*dy+dz*dz);
    if(distance>16.){s.walkers.erase(it);return false;}
    const int steps=(std::max)(1,int(std::ceil(distance*1.5)));
    for(int j=1;j<=steps;++j) {
        const double k=double(j)/steps;
        if(!footing(w,s,route,{walk.last.x+k*dx,walk.last.y+k*dy,walk.last.z+k*dz})){s.walkers.erase(it);return false;}
    }
    walk.sample=s.sample;walk.last=feet;
    if(!atEnd(feet,route.finish,1.05) || atEnd(feet,route.bank,1.55) || walk.delivered)return false;
    arrival=route.finish;return true;
}
void reward(World &w,Site &s,Creature &p,const Point &arrival,ServerUpdates &out) {
    const int level=(std::max)(1,int(p.m_entityData.level));
    const Item thing=way_keepsakes::make(s.kind,level);
    const Point where=arrival+Point(.5f,.5f,.3f);
    if(!leaveGift(w,claimKey(s.kind,s.zx,s.zy),thing,where,0.f,&p,s.claimed,out)) return;
    ServerUpdates::SoundPacket chime; chime.sound=SoundMagic02;
    chime.position=arrival+Point(.5f,.5f,1);
    chime.pitch=s.kind==Moon?.62f:.8f; chime.volume=.35f;
    out.sounds.push_back(chime);
}
bool rememberWalk(World &w,const Site &s,const Creature &p,ServerUpdates &out) {
    const auto root=traveler::key("nova/travelways/witness/v1/",p.m_legacySeal.data());
    if(root.empty() || w.m_day<0)return false;
    const auto key=root+"/"+std::to_string(s.kind)+"/"+std::to_string(s.zx)+"_"+std::to_string(s.zy);
    int day=w.m_day;
    const bool saved=w.m_database.writeAtomically([&] {
        BytesIO prior;bool found=false;
        if(!w.m_database.readOptional(key,prior,found))return false;
        if(!found)return w.m_database.write(key,reinterpret_cast<const char*>(&day),sizeof(day));
        if(prior.size()!=sizeof(day))return false;
        prior.read(&day,sizeof(day));return day>=0;
    });
    if(!saved)return false;
    ServerUpdates::ScarPassage e{};e.reply=way_keepsakes::Passage;e.player=p.m_id;e.worldSeed=w.getSeed();
    e.layer=s.kind;e.position={s.rx,s.ry,s.rz};e.depth=day;e.discoveries=traveler::stamp(p.m_legacySeal.data());
    out.scarPassages.push_back(e);return true;
}
// Who is within reach: a resend of laid pieces goes out when someone new arrives, else only every
// twenty seconds (each resent block costs every client a remesh of its patch).
long long audience(const std::list<Creature *> &players,int x,int y,float reach) {
    long long sig=0;
    for(auto *p:players) if(flat2(*p,x,y)<reach*reach) sig+=p->m_id*0x9e3779b1ll+1;
    return sig;
}
void tendSite(World &w,Site &s,const std::list<Creature *> &players,ServerUpdates &out) {
    s.resendMs-=1000;
    const long long here=audience(players,s.cx,s.cy,360.f);
    const bool resend=s.resendMs<=0 || here!=s.audience;
    if(resend) { s.resendMs=20000; s.audience=here; }
    for(const auto &p:s.hint) lay(w,p,resend,out);
    s.hintLaid=true;
    const bool want=showing(w,s);
    if(want) {
        const size_t grow=s.kind==LowWater?s.way.size():s.kind==Moon?7u:s.kind==Mist?5u:4u;
        if(s.laid==0 && !s.announced) {
            s.announced=true;
            ServerUpdates::SoundPacket cue; cue.position=Point(Fixed(s.cx)+.5f,Fixed(s.cy)+.5f,Fixed(s.cz+1));
            cue.sound=s.kind==Moon?SoundGate:SoundMagic0256; cue.pitch=s.kind==Moon?.5f:.55f;
            cue.volume=s.kind==LowWater?0.f:.28f;
            if(cue.volume>0.f) out.sounds.push_back(cue);
        }
        for(size_t i=0;i<s.laid;++i) lay(w,s.way[i],resend,out);
        const size_t next=(std::min)(s.way.size(),s.laid+grow);
        for(size_t i=s.laid;i<next;++i) lay(w,s.way[i],false,out);
        s.laid=next;
    } else if(s.laid>0) {
        if(standingOn(w,s,players)) {
            for(size_t i=0;i<s.laid;++i) lay(w,s.way[i],resend,out);
        } else {
            const size_t shrink=s.kind==LowWater?s.laid:(std::min)(s.laid,size_t(6));
            for(size_t i=0;i<shrink;++i) { --s.laid; unlay(w,s.way[s.laid],out); }
        }
    }
    ++s.sample;
    if(!want || s.laid==0)s.walkers.clear();
    if(!s.laid && !want)s.announced=false;
    const bool whole=want && s.laid==s.way.size();
    if(whole || s.laid>0) {
        s.glowMs-=1000;
        if(s.glowMs<=0 && s.kind!=LowWater) { s.glowMs=2000; glow(s,w,out); }
    }
    if(!want || !s.laid)return;
    for(auto it=s.walkers.begin();it!=s.walkers.end();) {
        if(s.sample-it->second.sample>1u)it=s.walkers.erase(it);else ++it;
    }
    for(auto *p:players) {
        Point arrived;
        if(flat2(*p,s.cx,s.cy)>=58.f*58.f || !follow(w,s,*p,arrived) || !whole)continue;
        if(!s.claimed)reward(w,s,*p,arrived,out);
        if(s.claimed && rememberWalk(w,s,*p,out))s.walkers[p->m_id].delivered=true;
    }
}
void clearSite(World &w,Site &s,ServerUpdates &out) {
    while(s.laid>0) { --s.laid; unlay(w,s.way[s.laid],out); }
    if(s.hintLaid) for(const auto &p:s.hint) unlay(w,p,out);
    s.hintLaid=false;s.walkers.clear();s.announced=false;s.audience=0;
}

// --- The old boats on the banks near a town --------------------------------------------------------
void planBank(World &w,int zx,int zy,Bank &b) {
    Zone *z=w.zone(zx,zy);
    if(!z || !z->m_fields || z->m_cavernLandscape) return;
    b.planned=true;
    const unsigned h=wollay::landHash(unsigned(w.m_generationSeed)^BankSalt,zx,zy);
    if(h%4u) return;
    const int mx=zx*256+128,my=zy*256+128;
    if(!townWithin(w,mx,my,700.f) || townWithin(w,mx,my,40.f)) return;
    for(int i=0;i<64;++i) {
        const unsigned k=wollay::landHash(h,i,0x626b);
        const int x=zx*256+8+int(k%240u),y=zy*256+8+int((k>>8)%240u);
        int type=BlockAir;
        const int top=groundTop(w,x,y,&type);
        if(top==NoTop || top<=2 || !natural(type) || type==BlockSnow) continue;
        int wx=0,wy=0; bool water=false;
        for(const auto &d:Axis) {
            const int wtop=waterTop(w,x+d[0],y+d[1]);
            if(wtop!=NoTop && riverAt(w,x+d[0],y+d[1]) && wtop>=top-2 && wtop<=top) { water=true; wx=d[0]; wy=d[1]; break; }
        }
        if(!water || !openOver(w,x,y,top+1,3)) continue;
        b.valid=true; b.x=x; b.y=y; b.z=top+1;
        // A mooring post a block back from the water.
        const int px=x-wx,py=y-wy;
        int ptype=BlockAir;
        const int pt=groundTop(w,px,py,&ptype);
        if(pt!=NoTop && natural(ptype) && std::abs(pt-top)<=1 && openOver(w,px,py,pt+1,2)) {
            piece(w,b.post,px,py,pt+1,Tone(84,62,42));
            piece(w,b.post,px,py,pt+2,Tone(96,72,48));
        }
        b.given=readFlag(w,bankKey(zx,zy));
        return;
    }
}
void tendBank(World &w,int zx,int zy,Bank &b,const std::list<Creature *> &players,ServerUpdates &out) {
    b.resendMs-=1000;
    const long long here=audience(players,b.x,b.y,300.f);
    const bool resend=b.resendMs<=0 || here!=b.audience;
    if(resend) { b.resendMs=20000; b.audience=here; }
    for(const auto &p:b.post) lay(w,p,resend,out);
    b.postLaid=true;
    if(b.given) return;
    for(auto *p:players) if(flat2(*p,b.x,b.y)<80.f*80.f) {
        Item boat; boat.category=ItemCategorySpecial; boat.id=SpecialItemBoat; boat.material=ItemMaterialWood;
        boat.level=1; boat.rarity=ItemRarityWhite;
        const Point where(Fixed(b.x)+.5f,Fixed(b.y)+.5f,Fixed(b.z)+.2f);
        leaveGift(w,bankKey(zx,zy),boat,where,float(wollay::landHash(unsigned(b.x),b.y,7)%360u),
                  nullptr,b.given,out);
        break;
    }
}
}

void host(World &w,const std::list<Creature *> &players,ServerUpdates &out) {
    if(!hosted(w)) return;
    auto &hb=book(w);
    std::list<Creature *> live;
    for(auto *p:players) if(p && p->m_entityData.hp>0.f && p->m_entityData.hostilityType==HostilityPlayer) live.push_back(p);
    for(auto *p:live) {
        const int px=int(p->m_entityData.position[0]),py=int(p->m_entityData.position[1]);
        if(px<0 || py<0) continue;
        const int zx=px/256,zy=py/256;
        for(int dy=-1;dy<=1;++dy) for(int dx=-1;dx<=1;++dx) {
            if(zx+dx<0 || zy+dy<0) continue;
            const long long key=zoneKey(zx+dx,zy+dy);
            auto &s=hb.sites[key];
            if(!s.planned) plan(w,zx+dx,zy+dy,s);
            auto &b=hb.banks[key];
            if(!b.planned) planBank(w,zx+dx,zy+dy,b);
        }
    }
    for(auto it=hb.sites.begin();it!=hb.sites.end();) {
        Site &s=it->second;
        float nearest=1e12f;
        const int ax=s.kind?s.cx:s.zx*256+128,ay=s.kind?s.cy:s.zy*256+128;
        for(auto *p:live) nearest=(std::min)(nearest,flat2(*p,ax,ay));
        if(!s.kind || !s.planned) {
            if(nearest>900.f*900.f) it=hb.sites.erase(it); else ++it;
            continue;
        }
        if(nearest>360.f*360.f) {
            if(s.laid>0 || s.hintLaid) clearSite(w,s,out);
            if(nearest>900.f*900.f) { it=hb.sites.erase(it); continue; }
            ++it; continue;
        }
        tendSite(w,s,live,out);
        ++it;
    }
    for(auto it=hb.banks.begin();it!=hb.banks.end();) {
        Bank &b=it->second;
        const int zx=int(it->first>>32),zy=int(it->first&0xffffffff);
        float nearest=1e12f;
        const int ax=b.valid?b.x:zx*256+128,ay=b.valid?b.y:zy*256+128;
        for(auto *p:live) nearest=(std::min)(nearest,flat2(*p,ax,ay));
        if(!b.valid) {
            if(nearest>900.f*900.f) it=hb.banks.erase(it); else ++it;
            continue;
        }
        if(nearest>300.f*300.f) {
            if(b.postLaid) { for(const auto &p:b.post) unlay(w,p,out); b.postLaid=false; b.audience=0; }
            if(nearest>900.f*900.f) { it=hb.banks.erase(it); continue; }
            ++it; continue;
        }
        tendBank(w,zx,zy,b,live,out);
        ++it;
    }
}
} }
