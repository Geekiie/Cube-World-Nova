#pragma once
#include "cube/WollayWard.h"
#include "cube/CrownGatehouse.h"
#include "cube/CrownSurvey.h"
#include <list>
#include <map>
#include <memory>
#include <queue>
#include <functional>
#include <set>
#include <vector>

namespace cube {
class Creature; struct ServerUpdates;
namespace wollay {

// The regional starter and its home stay at the original coordinates. Major roads run
// on scenery-record boundaries, outside the reserved regional centers and their gates.
constexpr int CrownOrigin=8396800, CrownRing=2048, CrownTravelerTag=0x43520000;
struct CrownPlan { int cx,cy,ux,uy,span; unsigned key; };
inline CrownPlan crownPlan(int seed,bool living=false)
{
    unsigned key=landHash(unsigned(seed),791,187);
    constexpr int dx[]={1,0,-1,0}, dy[]={0,1,0,-1};
    if (living) return {WorldMidpoint,WorldMidpoint,1,0,CrownApproach,key};
    int dir=key%4, span=CrownRing*(4+int((key>>6)%3));
    return {CrownOrigin+span*dx[dir],CrownOrigin+span*dy[dir],dx[dir],dy[dir],span,key};
}
inline WardPoint crownLocal(const CrownPlan &p,int x,int y)
{
    x-=p.cx; y-=p.cy;
    return {x*p.ux+y*p.uy,y*p.ux-x*p.uy};
}
inline WardPoint crownWorld(const CrownPlan &p,int u,int v)
{
    return {p.cx+u*p.ux-v*p.uy,p.cy+u*p.uy+v*p.ux};
}

constexpr int CrownWallRadius=424;
constexpr int CrownShoulder=160;
namespace crownsurvey {
// The east, north and south radials end just past their ring-3 stop; the west
// radial runs on to the pilgrim courts and the starter lane (revision 7).
constexpr int RadialEnd=3*CrownRing+StopReach;
inline bool endedRadials(const CrownPlan &p) { return p.span==CrownApproach && townRevision()>=7; }
}

// The walls and gate aprons replace the underlying countryside. Only the
// generators of ordinary surface fauna and roaming bands use this footprint.
inline bool crownCivicGround(int x,int y)
{
    return largest(magnitude(surveyCoordinate(x)),magnitude(surveyCoordinate(y)))<=CrownWallRadius+10;
}

struct CrownSite { int tier,u,v; };
inline CrownSite crownSite(int u,int v)
{
    int au=magnitude(u),av=magnitude(v),r=largest(au,av);
    if (r<=83) return {4,0,0};
    int ring=(r+CrownRing/2)/CrownRing;
    if (ring>=1 && ring<=3 && magnitude(r-ring*CrownRing)<=68 && (au<=68 || av<=68))
        return {4-ring,au>=av?(u<0?-1:1)*ring*CrownRing:0,av>au?(v<0?-1:1)*ring*CrownRing:0};
    return {0,0,0};
}
inline int ringRoadWidth(int radius)
{
    return radius<=CrownRing ? 6 : radius<=2*CrownRing ? 5 : radius<=3*CrownRing ? 4 : 3;
}
constexpr int ForgottenFork=-2*CrownRing+256, ForgottenLength=256;
constexpr int ForgottenInnSetback=17;
inline int forgottenV(int step)
{
    int bend=step%64;
    return (step/64)*10+(bend<40 ? bend/3 : 13-(bend-40)/8);
}

enum class RoadSurface { Wild, Shoulder, Track, Moss, Paving, Setts, Court, Soil, Boards };
struct CrownColumn {
    RoadSurface ground=RoadSurface::Wild;
    int edge=0; // blocks beyond the finished road or yard
    int du=0,dv=0,house=0,tier=0;
    bool ruin=false,post=false,fern=false,spireCourt=false;
    int postAlong=0,postAcross=0;
    int borough=-1, longSide=0, shortSide=0, eaves=0, facing=1, outerWall=0;
    bool canal=false, bridge=false, tree=false, awning=false;
    int dockX=0,dockY=0,rearCourt=0;
    bool coveredBerth=false;
};
inline int nearer(int a,int b) { return a<b?a:b; }
inline WardPoint houseAt(int i)
{
    const int x=22+(i/4)*23;
    return {(i&1)?x:-x,(i&2)?26:-26};
}
// 2.2.39 (the player: the extra Crown ring houses "are empty shells"): what each ring-stop house is for.
// House 0 is the stop's inn, house 1 its road smithy (relay stops and up); every later house is a
// household with a trade, seeded per stop. A house's own frame: du across (-6..6 inside), dv from
// the back wall (+6) to the door wall (-7, door |du|<=2); the hearth stack stands at (-5,4).
enum RingPurpose { RingInn, RingSmithy, RingWeaver, RingJoiner, RingCooper, RingHerbs, RingChandler, RingNetMender, RingPurposes };
inline int ringPurpose(unsigned key,int stopU,int stopV,int house,int tier) {
    if(house==0) return RingInn;
    if(house==1 && tier>=2) return RingSmithy;
    return RingWeaver+int(landHash(key^0x52505552u,stopU/64+house*7,stopV/64)%6u);
}
// A point of house i's own frame, in the stop's local coordinates.
inline WardPoint ringHouseLocal(int house,int du,int dv) {
    const WardPoint h{22+(house/4)*23,(house&2)?26:-26};
    const int u=(house&1)?h.u:-h.u,sign=h.v<0?-1:1;
    return {u+du,h.v+dv*sign};
}
// Where the householder works (beside the station at (-4,-3)).
constexpr WardPoint ringWorkSpot{-2,-3};
// Street and yard positions use signed local coordinates, so neighboring zones
// sample the same lot, doorway and bank on either side of the city meridian.
struct RoyalLot {
    int x,y,index,borough,job,front,width,depth,eaves;
    bool garden;
};
inline RoyalLot royalLot(const CrownPlan &p,int gx,int gy)
{
    unsigned roll=landHash(p.key ^ 0x46414952u,gx,gy);
    int x=gx*64+32+int(roll%11)-5, y=gy*64+32+int((roll>>6)%9)-4;
    int sector=(x>=0?1:0)+(y>=0?2:0);
    const int job=int((roll>>9)%5)+sector*5;
    const int width=10+int((roll>>14)%7),depth=8+int((roll>>20)%4);
    const bool garden=roll%9==2;
    const int cx=gx*64+32,cy=gy*64+32;
    const int radius=largest(magnitude(cx),magnitude(cy));
    // Stagger frontages inside their original address. Even the projecting
    // gallery and streetside lamp stay within the same cell and save zone.
    // Preserve all markets, the wharf and the houses under the spire.
    if(p.span==CrownApproach && !garden && gy!=2 && radius>96 && radius<384) {
        const unsigned shift=landHash(p.key^0x41726465u,gx,gy);
        const int sx=23-width,sy=nearer(9,18-depth);
        x=cx+int(shift%(2*sx+1))-sx;
        y=cy+int((shift>>9)%(2*sy+1))-sy;
    }
    return {x,y,(gy+7)*14+gx+7,sector,job,(roll&32)?1:-1,width,depth,8+int((roll>>25)%5),garden};
}
inline int canalBank(int u) {
    int a=magnitude(u);
    return 151+(a<128 ? a/12 : a<280 ? 10+(a-128)/8 : 29);
}
// The street grid is a survey for the shops and their residents. Its
// intersection heights follow two long ridges divided by the canal. A
// separate rock shelf supports each group of connected buildings.
namespace crownland {
inline unsigned household(const CrownPlan &p,const RoyalLot &lot) {
    return landHash(p.key^0x484f4d45u,lot.index,lot.job);
}
struct Wings {
    unsigned side;
    int outer,toward,backSpan,backLine;
    bool wing,returnWing;
    Wings(const RoyalLot &lot,unsigned h,int hand,int cx,int cy) {
        side=h>>(hand>0?11:18);
        const int reach=25-hand*(lot.x-cx),rear=25+(lot.y-cy)*lot.front;
        const int street=25-(lot.y-cy)*lot.front;
        // A detached workshop, an L, a three-sided court, or adjoining
        // dwellings. The open side becomes an orchard or a rocky terrace.
        const int shape=(h>>6)%7,open=(h&4)?1:-1;
        wing=shape!=0 && !(shape<=3 && hand==open) && reach-lot.width>=7 && side%7!=0;
        outer=reach-(wing?nearer(reach-lot.width-7,int((side>>3)%7)):0);
        toward=nearer(street,lot.depth+1+int((side>>2)%14));
        backSpan=(side&16u)?largest(lot.width,outer-3):lot.width;
        backLine=rear-int((side>>4)%6);
        returnWing=shape!=0 && !(shape==1 && hand==open) && side%5!=0 && backLine-lot.depth>=7;
    }
};
// One step at a time on the streets. Every corner is level for seven
// blocks, enough for the crosswalks, the canal bridges and their landings.
inline int span(int a,int b,int t) {
    const int q=std::clamp(t-7,0,50);
    return (a*(50-q)+b*q+25)/50;
}
inline int node(unsigned key,int gx,int gy) {
    const int x=magnitude(gx),y=magnitude(gy);
    if(!x || !y || x>=6 || y>=6 || gy==2 || gy==3)return 0;
    const unsigned phase=key>>(gx<0?3:11);
    const int ridge=3+int(phase&1), bend=2+int((phase>>1)%3);
    int h=50-11*magnitude(x-ridge)-9*magnitude(gy+bend);
    h=largest(h,32-9*magnitude(x-2)-7*magnitude(gy-5));
    h=largest(h,22-6*magnitude(x-5)-5*magnitude(gy-1));
    h=nearer(h,18*nearer(nearer(x,6-x),nearer(y,6-y)));
    if(gy>0)h=nearer(h,18*nearer(magnitude(gy-2),magnitude(gy-3)));
    if(x<=2)h=nearer(h,18*(y-2));
    return largest(0,h);
}
inline int rise(const CrownPlan &p,int u,int v) {
    const int au=magnitude(u),av=magnitude(v),r=largest(au,av);
    if(r<=90 || r>=384 || nearer(au,av)<=5 || (v>=128 && v<=196))return 0;
    const int gx=floorLand(u,64),gy=floorLand(v,64);
    const int i=u-gx*64,j=v-gy*64,dx=nearer(i,64-i),dy=nearer(j,64-j);
    const int nw=node(p.key,gx,gy),ne=node(p.key,gx+1,gy);
    const int sw=node(p.key,gx,gy+1),se=node(p.key,gx+1,gy+1);
    const int north=span(nw,ne,i),south=span(sw,se,i),road=span(north,south,j);
    const int street=nearer(dx,dy);
    if(street<=3)return road;
    const int cx=gx*64+32,cy=gy*64+32;
    if(largest(magnitude(cx),magnitude(cy))<=96)return 0;
    const auto lot=royalLot(p,gx,gy);
    const unsigned h=household(p,lot);
    const bool square=lot.garden && magnitude(lot.y-canalBank(lot.x))>=50;
    const int ax=square?magnitude(i-32):magnitude(u-lot.x);
    const int b=square?j-32:(v-lot.y)*lot.front;
    const int px=square?32:lot.x-gx*64,py=square?32:lot.y-gy*64;
    const int n=span(nw,ne,px),s=span(sw,se,px);
    // Clamp a single sill height to the approaches from BOTH streets.
    // Leave room for the awning, side-by-side walkers and a rear exit.
    const int apron=square?17:lot.depth+4;
    const int front=py-apron-6,back=64-py-apron-6;
    const int low=largest(0,largest(n-front,s-back)),high=nearer(n+front,s+back);
    const int shelf=std::clamp((n+s)/2+int((h>>8)%16)-3,low,high);
    if(ax<=3) {
        const int landing=j<32?north:south;
        // The two broad avenues and the south quay have longer flat
        // landings. Start the first step exactly one cell past each.
        const int streetY=(gy+(j>=32))*64;
        const int run=dy-(streetY==0?5:streetY==192?4:3);
        return std::clamp(shelf,landing-run,landing+run);
    }
    int gap=largest(ax-21,magnitude(b)-17);
    if(!square) {
        const auto w=Wings(lot,h,u<lot.x?-1:1,cx,cy);
        gap=largest(ax-lot.width-1,largest(b-lot.depth-4,-b-lot.depth-1));
        if(w.wing)gap=nearer(gap,largest(ax-w.outer,largest(b-w.toward,-b-lot.depth+1)));
        if(w.returnWing)gap=nearer(gap,largest(ax-w.backSpan,largest(b+lot.depth+1,-b-w.backLine)));
    }
    if(gap<=0)return shelf;
    // Denser, stepped outcrops under the short walls. Where no wing is
    // built, follow the hill contours down to the road instead. Adjacent
    // columns share coarse layers, with irregular seams and turf ledges.
    const int vein=int(landHash(p.key^0x42616e6bu,floorLand(u,5),floorLand(v,5))%5)-2;
    const int weight=std::clamp(2*(street-3)-2*gap+3+vein,0,8);
    const int base=(shelf*weight+road*(8-weight)+4)/8;
    const int knoll=nearer(gap,street-3);
    return base+(knoll>=4 && ax>6?nearer(8,(knoll-2)*2)+vein:0);
}
} // namespace crownland

inline void royalQuarter(CrownColumn &c,const CrownPlan &p,int u,int v)
{
    int au=magnitude(u),av=magnitude(v),r=largest(au,av),minor=nearer(au,av);
    c.tier=0; c.du=u; c.dv=v;
    c.outerWall=r-CrownWallRadius;
    if (r>CrownWallRadius-5) {
        c.ground=minor<=12 ? RoadSurface::Setts : RoadSurface::Soil;
        c.borough=4;
        return;
    }
    const int gx=floorLand(u,64),gy=floorLand(v,64);
    auto lot=royalLot(p,gx,gy);
    int a=u-lot.x, b=(v-lot.y)*lot.front;
    int lx=u-gx*64,ly=v-gy*64;
    int street=nearer(nearer(lx,64-lx),nearer(ly,64-ly));
    int quay=magnitude(v-canalBank(u));
    c.borough=lot.borough;
    c.ground=street<=3 || minor<=6 || r>=CrownWallRadius-16 ? RoadSurface::Setts : RoadSurface::Soil;
    // The shed sits on the working bank, close to the existing crate and barrel.
    // Keep all bridge approaches and the full wetted channel clear.
    int dockX=u-lot.x, dockY=v-canalBank(u);
    if(magnitude(lot.y-(canalBank(lot.x)-11))<30 &&
       (lot.garden || magnitude(lot.y-canalBank(lot.x))<31) &&
       lot.index%2==0 && dockX>=7 && dockX<=15 && dockY>=-16 && dockY<=-10 && street>5) {
        c.coveredBerth=true;c.dockX=dockX-7;c.dockY=dockY+16;
    }
    if (quay<=13) {
        c.canal=quay<=7;
        c.bridge=c.canal && (nearer(lx,64-lx)<=4 || r>=CrownWallRadius-15);
        c.ground=c.canal && c.bridge ? RoadSurface::Boards : RoadSurface::Paving;
        return;
    }
    int lotRank=largest(magnitude(lot.x),magnitude(lot.y));
    // The inner court retains the old hall, spires, courier route and Scar stair.
    if (lotRank<90 || lotRank>CrownWallRadius-25) return;
    c.du=a; c.dv=b; c.longSide=lot.width; c.shortSide=lot.depth;
    c.eaves=lot.eaves; c.facing=lot.front;
    if (lot.garden || magnitude(lot.y-canalBank(lot.x))<31) {
        c.tree=magnitude(a)<=5 && magnitude(b)<=5;
        if (magnitude(a)<=2 || magnitude(b)<=2) c.ground=RoadSurface::Paving;
        return;
    }
    // Behind an occupied shop the middle remains a clear shortcut. Keep the
    // wash bench or planted bed against one wall, away from the public street.
    if(street>5 && b < -lot.depth-2 && b>=-lot.depth-8 && a>=4 && a<=lot.width-2)
        c.rearCourt=1+int(landHash(p.key,lot.index,71)%3);
    if (magnitude(a)<=lot.width+1 && magnitude(b)<=lot.depth+1) {
        c.house=16+lot.job; c.ground=RoadSurface::Boards;
    } else if (b>=lot.depth && magnitude(a)<=lot.width-2 && b<=lot.depth+6) {
        c.awning=(lot.job%5==0 || lot.job%5==3); c.ground=RoadSurface::Paving;
    } else if (magnitude(a)<=3 && b>lot.depth) c.ground=RoadSurface::Paving;
}
// Revision 7: the starter lane between the first village's south gate and the west Crown
// radial is laid out like a cart road (OrdinaryRoads/RoadEngineer): a least-cost path over
// the surveyed seed-only ground on a 32-block lattice up to 256 blocks either side of the
// old straight line, pulled straight wherever that costs no more, corners rounded. Both
// ends keep a short straight stub (into the gate apron, and square onto the radial at the
// same junction as before). Old worlds, and any call before the world published its
// ground, keep the straight lane.
namespace crownsurvey {
constexpr int FeederReach=CrownShoulder+16, FeederRow=32;
struct Feeder {
    std::vector<Local> pts;     // local u,v; pts[0] is the radial junction (feederU,0)
    std::vector<float> arc;
    float length=0.f;
    int u0=0,u1=0;
    std::vector<std::vector<int>> rows; // segments near each 32-block row of v
    // Distance from (u,v) to the lane's centre line, and the arc length there.
    float distance(int u,int v,float *at=nullptr) const {
        if(u<u0 || u>u1 || v< -FeederReach || v>FeederLength+FeederReach) return 1e6f;
        const int row=std::clamp((v+FeederReach)/FeederRow,0,int(rows.size())-1);
        float best=1e6f;
        for(int s:rows[size_t(row)]) {
            const auto &a=pts[size_t(s)],&b=pts[size_t(s)+1];
            const float du=float(b.u-a.u),dv=float(b.v-a.v),len=du*du+dv*dv;
            float t=len>0.f?(float(u-a.u)*du+float(v-a.v)*dv)/len:0.f;
            t=std::clamp(t,0.f,1.f);
            const float eu=float(u)-(float(a.u)+t*du),ev=float(v)-(float(a.v)+t*dv);
            const float d=std::sqrt(eu*eu+ev*ev);
            if(d<best){best=d;if(at)*at=arc[size_t(s)]+t*(arc[size_t(s)+1]-arc[size_t(s)]);}
        }
        return best;
    }
    Local point(float s) const {
        s=std::clamp(s,0.f,length);
        size_t k=size_t(std::upper_bound(arc.begin(),arc.end(),s)-arc.begin());
        if(k==0) k=1;
        if(k>=arc.size()) k=arc.size()-1;
        const float span=arc[k]-arc[k-1],t=span>0.f?(s-arc[k-1])/span:0.f;
        return {int(std::lround(pts[k-1].u+t*(pts[k].u-pts[k-1].u))),int(std::lround(pts[k-1].v+t*(pts[k].v-pts[k-1].v)))};
    }
};
inline std::shared_ptr<const Feeder> buildFeeder(const CrownPlan &p) {
    const int fu=StarterX-p.cx;
    auto sample=[&](int u,int v,float &h){ return raw(p,u,v,h,[&](int a,int b){ return crownWorld(p,a,b); }); };
    constexpr int S=32,J=8,I0=1,I1=30;          // lattice v = 32..960, u = fu +-256
    constexpr int W=2*J+1,H=I1-I0+1,count=W*H;
    auto index=[&](int i,int j){ return (i-I0)*W+(j+J); };
    std::vector<float> h(static_cast<size_t>(count));
    for(int i=I0;i<=I1;++i) for(int j=-J;j<=J;++j)
        if(!sample(fu+j*S,i*S,h[size_t(index(i,j))])) return nullptr;
    auto cost=[](double d,double dz){
        const double g=std::abs(dz)/(std::max)(d,1.),over=(std::max)(0.,g-.09);
        return d*(1.+3.*g+250.*over*over);
    };
    static constexpr int dirs[16][2]={{1,0},{1,1},{0,1},{-1,1},{-1,0},{-1,-1},{0,-1},{1,-1},
                                      {2,1},{1,2},{-1,2},{-2,1},{-2,-1},{-1,-2},{1,-2},{2,-1}};
    std::vector<double> best(size_t(count),1e300);
    std::vector<int> parent(size_t(count),-1);
    std::vector<signed char> heading(size_t(count),-1);
    std::vector<unsigned char> done(size_t(count),0);
    using Entry=std::pair<double,int>;
    std::priority_queue<Entry,std::vector<Entry>,std::greater<Entry>> open;
    const int start=index(I0,0),goal=index(I1,0);
    best[size_t(start)]=0;open.push({double(I1-I0)*S,start});
    bool found=false;
    while(!open.empty()) {
        const int at=open.top().second;open.pop();
        if(done[size_t(at)]) continue;
        done[size_t(at)]=1;
        if(at==goal){found=true;break;}
        const int i=at/W+I0,j=at%W-J,was=heading[size_t(at)];
        for(int d=0;d<16;++d) {
            const int bi=i+dirs[d][0],bj=j+dirs[d][1];
            if(bi<I0 || bi>I1 || bj<-J || bj>J) continue;
            const int to=index(bi,bj);
            if(done[size_t(to)]) continue;
            float hm;
            if(!sample(fu+(2*j+dirs[d][1])*S/2,(2*i+dirs[d][0])*S/2,hm)) return nullptr;
            const double ha=h[size_t(at)],hb=h[size_t(to)],dist=S*std::hypot(double(dirs[d][0]),double(dirs[d][1]));
            double step=cost(dist*.5,hm-ha)+cost(dist*.5,hb-hm)+dist*.04*std::abs(hm-(ha+hb)*.5);
            if(was>=0) {
                const double ax=dirs[was][0],ay=dirs[was][1],bx=dirs[d][0],by=dirs[d][1];
                step+=6.*(1.-(ax*bx+ay*by)/(std::hypot(ax,ay)*std::hypot(bx,by)));
            }
            const double total=best[size_t(at)]+step;
            if(total<best[size_t(to)]) {
                best[size_t(to)]=total;parent[size_t(to)]=at;heading[size_t(to)]=static_cast<signed char>(d);
                open.push({total+S*std::hypot(double(I1-bi),double(bj)),to});
            }
        }
    }
    if(!found) return nullptr;
    std::vector<Local> path;
    for(int at=goal;at>=0;at=parent[size_t(at)]) { path.push_back({fu+(at%W-J)*S,(at/W+I0)*S}); if(at==start) break; }
    std::reverse(path.begin(),path.end());
    // Straight where a straight line costs no more than the lattice path.
    auto lineCost=[&](Local a,Local b)->double {
        const double d=std::hypot(double(b.u-a.u),double(b.v-a.v));
        const int pieces=(std::max)(1,int(std::ceil(d/16.)));
        double total=0;float prev;
        if(!sample(a.u,a.v,prev)) return 1e300;
        for(int s=1;s<=pieces;++s) {
            const double t=double(s)/pieces;
            const int u=int(std::lround((a.u+(b.u-a.u)*t)/16.))*16,v=int(std::lround((a.v+(b.v-a.v)*t)/16.))*16;
            float hh;
            if(!sample(u,v,hh)) return 1e300;
            total+=cost(d/pieces,hh-prev);prev=hh;
        }
        return total;
    };
    std::vector<Local> pulled{path.front()};
    for(size_t k=0;k+1<path.size();) {
        const size_t limit=(std::min)(path.size()-1,k+14);
        std::vector<double> prefix{0};
        for(size_t m=k+1;m<=limit;++m) prefix.push_back(prefix.back()+lineCost(path[m-1],path[m]));
        size_t pick=k+1;
        for(size_t m=limit;m>k+1;--m) if(lineCost(path[k],path[m])<=prefix[m-k]*1.03+1.){pick=m;break;}
        pulled.push_back(path[pick]);k=pick;
    }
    struct P { double u,v; };
    std::vector<P> line{{double(fu),0.}};
    for(const auto &q:pulled) line.push_back({double(q.u),double(q.v)});
    line.push_back({double(fu),double(FeederLength)});
    for(int pass=0;pass<2;++pass) {
        std::vector<P> next{line.front()};
        for(size_t k=1;k<line.size();++k) {
            const auto &a=line[k-1],&b=line[k];
            const bool keepA=k==1,keepB=k+1==line.size();
            if(keepA && keepB){next.push_back(b);continue;}
            if(!keepA) next.push_back({a.u*.75+b.u*.25,a.v*.75+b.v*.25});
            if(!keepB) next.push_back({a.u*.25+b.u*.75,a.v*.25+b.v*.75}); else next.push_back(b);
        }
        line.swap(next);
    }
    auto f=std::make_shared<Feeder>();
    for(size_t k=0;k<line.size();++k) {
        if(k) {
            const auto &a=line[k-1],&b=line[k];
            const int pieces=(std::max)(1,int(std::ceil(std::hypot(b.u-a.u,b.v-a.v)/8.)));
            for(int s=1;s<pieces;++s) {
                const double t=double(s)/pieces;
                f->pts.push_back({int(std::lround(a.u+(b.u-a.u)*t)),int(std::lround(a.v+(b.v-a.v)*t))});
            }
        }
        f->pts.push_back({int(std::lround(line[k].u)),int(std::lround(line[k].v))});
    }
    f->arc.assign(f->pts.size(),0.f);
    f->u0=f->u1=fu;
    for(size_t k=0;k<f->pts.size();++k) {
        if(k) f->arc[k]=f->arc[k-1]+float(std::hypot(double(f->pts[k].u-f->pts[k-1].u),double(f->pts[k].v-f->pts[k-1].v)));
        f->u0=(std::min)(f->u0,f->pts[k].u);f->u1=(std::max)(f->u1,f->pts[k].u);
    }
    f->length=f->arc.back();
    f->u0-=FeederReach;f->u1+=FeederReach;
    f->rows.assign(size_t((FeederLength+2*FeederReach)/FeederRow+1),{});
    for(size_t k=0;k+1<f->pts.size();++k) {
        const int lo=(std::min)(f->pts[k].v,f->pts[k+1].v)-FeederReach,hi=(std::max)(f->pts[k].v,f->pts[k+1].v)+FeederReach;
        for(int r=(std::max)(0,(lo+FeederReach)/FeederRow);r<=(std::min)(int(f->rows.size())-1,(hi+FeederReach)/FeederRow);++r)
            f->rows[size_t(r)].push_back(int(k));
    }
    return f;
}
inline const Feeder *feeder(const CrownPlan &p) {
    if(!endedRadials(p)) return nullptr;
    const unsigned now=epoch().load(std::memory_order_relaxed);
    thread_local unsigned lastKey=0,lastEpoch=0;
    thread_local std::shared_ptr<const Feeder> last;
    if(last && lastKey==p.key && lastEpoch==now) return last.get();
    static std::mutex lock;
    static std::map<std::pair<unsigned,unsigned>,std::shared_ptr<const Feeder>> cache;
    std::shared_ptr<const Feeder> found;
    {
        std::lock_guard<std::mutex> hold(lock);
        auto it=cache.find({p.key,now});
        if(it!=cache.end()) found=it->second;
    }
    if(!found) {
        if(!published(p.key)) return nullptr;
        found=buildFeeder(p);
        if(!found) return nullptr;
        std::lock_guard<std::mutex> hold(lock);
        found=cache.emplace(std::make_pair(p.key,now),found).first->second;
    }
    last=found;lastKey=p.key;lastEpoch=now;
    return last.get();
}
}
inline CrownColumn crownColumn(const CrownPlan &p,int x,int y)
{
    CrownColumn c;
    auto q=crownLocal(p,x,y);
    const int u=q.u,v=q.v,au=magnitude(u),av=magnitude(v),r=largest(au,av);
    if (r>p.span+190) return c;
    if (p.span==CrownApproach && r>68 && r<=CrownWallRadius+2) {
        royalQuarter(c,p,u,v);
        return c;
    }
    const auto site=crownSite(u,v);
    c.tier=site.tier;
    int width=ringRoadWidth(r);
    int edge=nearer(au,av)-width;
    if (r>p.span) edge=largest(edge,r-p.span);
    const bool ended=crownsurvey::endedRadials(p);
    if (ended) {
        // Radials stop at real places: the west one at the pilgrim courts past the
        // starter lane, the other three at the far houses of their ring-3 stop.
        auto beyond=[](int s,int lo,int hi){ return s<lo?lo-s:s>hi?s-hi:0; };
        constexpr int end=crownsurvey::RadialEnd;
        edge=nearer(largest(av-width,beyond(u,-p.span,end)),largest(au-width,beyond(v,-end,end)));
    }
    for (int i=1;i<=3;++i) edge=nearer(edge,magnitude(r-i*CrownRing)-2);
    c.ground=r<=CrownRing ? RoadSurface::Setts : r<=3*CrownRing ? RoadSurface::Paving : RoadSurface::Track;
    // A short lane joins the original spawn to the outer-road junction.
    int sx=x-CrownOrigin, sy=y-CrownOrigin;
    int feeder=largest(magnitude(sx-sy)/2,largest(-nearer(sx,sy),largest(sx,sy)-128))-3;
    if (p.span == CrownApproach) {
        // Starter villages have a 118..129 block perimeter. Bring the seven-wide
        // relay lane through the variable outer verge onto the straight gate apron.
        // It stops outside the gate posts, keeping the lanterns and timber intact.
        constexpr int starterApron=136;
        int south=largest(magnitude(x-StarterX)-3,largest(p.cy-y,y-(StarterY-starterApron)));
        // Revision 7: the lane follows its surveyed route instead of the straight line.
        if(const auto *lane=crownsurvey::feeder(p)) {
            const float d=lane->distance(u,v);
            south=d>1e5f?1000000:int(std::lround(d))-3;
        }
        edge=nearer(edge,south);
    } else edge=nearer(edge,feeder);
    const int step=u-ForgottenFork;
    if (step>=-16 && step<=ForgottenLength+16) {
        const int along=step<0?0:nearer(step,ForgottenLength);
        int trail=largest(magnitude(v-forgottenV(along))-2,magnitude(step-along));
        if (trail<=edge) { edge=trail; c.ground=RoadSurface::Moss; }
        c.fern=av>width && trail==0 && magnitude(v-forgottenV(along))==2 && (step/3)%7==2;
    }
    // A roofless corner, hearth and hanging sign mark the abandoned inn.
    int ix=u-(ForgottenFork+ForgottenLength),iy=v-(forgottenV(ForgottenLength)+ForgottenInnSetback);
    int entrance=largest(magnitude(ix)-2,largest(-iy-ForgottenInnSetback,iy));
    if (entrance<edge) { edge=entrance; c.ground=RoadSurface::Moss; }
    if (magnitude(ix)<=13 && magnitude(iy)<=12) {
        c.ruin=true; c.du=ix; c.dv=iy;
        c.ground=RoadSurface::Boards;
        return c;
    }
    if (site.tier) {
        c.spireCourt=site.tier==4 && p.span==CrownApproach;
        int a=u-site.u,b=v-site.v;
        c.du=a; c.dv=b;
        const int lotWidth=site.tier>=3 ? 56 : 33;
        const int lotDepth=site.tier==1 ? 1 : 37;
        int yard=largest(magnitude(a)-lotWidth,largest(-b-37,b-lotDepth));
        if (site.tier==4) yard=largest(magnitude(a),magnitude(b))-68;
        if (yard<edge) {
            edge=yard;
            c.ground=site.tier>=3 ? RoadSurface::Court : RoadSurface::Soil;
        }
        // Each ring stop is a small settlement, not a single inn: the outer
        // ring keeps six houses, the middle eight and the inner ring ten, set
        // back from both roads (houses 0..tier*2-1 are the original lots).
        const int houses=site.tier==4 ? 8 : site.tier*2+4;
        for (int i=0;i<houses;++i) {
            auto house=houseAt(i);
            int hu=a-house.u,hv=b-house.v;
            if (magnitude(hu)>8 || magnitude(hv)>8) continue;
            c.house=i+1; c.du=hu; c.dv=hv*(house.v<0 ? -1 : 1);
            c.ground=RoadSurface::Boards;
            return c;
        }
    }
    // Bronze-tipped fingers project toward the city on each radial road.
    if (!site.tier && r>72 && r<p.span && magnitude((r+64)%128-64)<=4 &&
        (!ended || r<=crownsurvey::RadialEnd || (av<=au && u<0))) {
        c.postAlong=(r+64)%128-64;
        c.postAcross=nearer(au,av)-width-2;
        c.post=magnitude(c.postAcross)<=1;
        if (c.post) edge=nearer(edge,0);
    }
    int collar=16;
    if (p.span==CrownApproach) {
        collar=CrownShoulder;
        if (r>CrownWallRadius+2) edge=nearer(edge,r-CrownWallRadius-2);
    }
    if (edge>collar) c.ground=RoadSurface::Wild;
    else if (edge>0) { c.ground=RoadSurface::Shoulder; c.edge=edge; }
    return c;
}

enum class CrownStone { Air, Timber, Limestone, Slate, Copper, Brass, Moss, Brick, Cloth, Leaf, Tile, Plaster, Blue };
#include "SpireCourt.inl"
inline CrownStone crownVoxel(const CrownColumn &c,int z)
{
    using M=CrownStone;
    const int a=magnitude(c.du), b=magnitude(c.dv);
    if (c.borough>=0) {
        if (c.borough==4) {
            const int minor=nearer(a,b),depth=magnitude(c.outerWall);
            const int lane=crownentry::lateral(c.du,c.dv,crownentry::edge(c.du,c.dv));
            if (c.outerWall>=crownentry::Rear && c.outerWall<=crownentry::Front && z<=crownentry::Lift) {
                if (lane==crownentry::Divider || magnitude(lane)==9) {
                    if(z==1 || z==10 || z==12)return M::Slate;
                    return z==8?M::Brass:M::Limestone;
                }
                if (crownentry::wicket(lane)>=0 && (c.outerWall==crownentry::Front || c.outerWall==crownentry::Rear)) {
                    switch(crownentry::sheet(lane,z,c.outerWall==crownentry::Front?crownentry::Lift:0)) {
                    case crownentry::Iron:return M::Slate;
                    case crownentry::Brass:return M::Brass;
                    case crownentry::Rail:return M::Timber;
                    default:return M::Air;
                    }
                }
            }
            const int flank=magnitude(minor-11);
            // The repeat of lesser watchtowers starts along the curtain wall.
            // Keep the cardinal avenue open from the apron to the first street.
            const bool gateTower=flank<=2 && depth<=2;
            if (gateTower && z<=20) {
                if (z>=18) return z==19 && flank<2 && depth==2 ? M::Air : M::Slate;
                if (z==3 || z==15) return M::Slate;
                if (z==16) return M::Copper;
                if (depth==2 && flank==0 && z>=7 && z<=12)
                    return z==11 || z==7 ? M::Brass : M::Blue;
                if (depth==2 && flank==1 && (z==11 || z==12)) return M::Blue;
                return M::Limestone;
            }
            if (minor<9 && depth<=1) {
                const int arch=15-largest(0,minor-3)/2;
                if (z==arch && depth==1) return minor<2 ? M::Brass : M::Limestone;
                if (z>arch && z<=17) return z==17 ? M::Copper : M::Slate;
                if (!depth && z==arch-1 && minor%3==1) return M::Timber;
                return M::Air;
            }
            const bool watchtower=minor>=32 && (minor+4)%64<=7 && depth<=2;
            if (watchtower && z<=20) return z>=18?M::Slate:z%7==0?M::Brick:M::Limestone;
            if (depth<=1 && z<=14 && (z<=12 || minor%8<5))
                return z==12 ? M::Copper : M::Limestone;
            return M::Air;
        }
        if(c.coveredBerth) {
            const int x=c.dockX,y=c.dockY;
            if((x==1 || x==7) && (y==1 || y==5) && z<=5)return z==1?M::Limestone:M::Timber;
            if(z==6+(6-y)/3)return y==0?M::Copper:((x/3)&1)?M::Blue:M::Cloth;
            if(z==5 && y==5 && x>0 && x<8)return M::Timber;
            if(y==1 && x>=2 && x<=6 && (z==2 || (z==1 && (x==2 || x==6))))return M::Timber;
            if(y==1 && x>=3 && x<=5 && z==3)return (x==5)?M::Brass:M::Slate;
        }
        if(c.rearCourt) {
            const int x=c.du-4,y=-c.dv-c.shortSide-3;
            if(c.rearCourt==1 && y>=2 && y<=4 && x<=4) {
                if(z==1)return (y==2 || y==4 || x==0 || x==4)?M::Timber:M::Moss;
                if(z==2 && y==3 && (x==1 || x==3))return M::Leaf;
            } else if(c.rearCourt==2 && x<=4 && (y==1 || y==4)) {
                if(z<=4 && (x==0 || x==4))return M::Timber;
                if(z==4 || (y==4 && z==3 && (x==1 || x==2)))return M::Cloth;
            } else if(c.rearCourt==3 && x<=4 && y==3) {
                if(z==2 || (z==1 && (x==0 || x==4)))return z==1?M::Slate:M::Timber;
                if(z==3 && x==4)return M::Copper;
            }
        }
        if (c.tree) {
            if (a<=1 && b<=1 && z<=9) return M::Timber;
            if (a+b<=7 && z>=7 && z<=14-largest(a,b)/2) return z%4 ? M::Leaf : M::Moss;
        }
        if (c.awning) {
            if (a==c.longSide-2 && c.dv==c.shortSide+5 && z<=6) return M::Timber;
            if (z==7-(c.dv-c.shortSide)/4) return (c.du+c.longSide)/3%2 ? M::Cloth : M::Blue;
        }
        if (!c.house) return M::Air;
        int w=c.longSide,d=c.shortSide,h=c.eaves,job=(c.house-16)%5;
        M wall=c.borough==0 ? M::Brick : c.borough==1 ? M::Plaster : M::Limestone;
        M roof=c.borough==1 ? M::Tile : c.borough==2 ? M::Copper : M::Slate;
        // Shape each working roof around the trade already occupying the signed royal lot.
        // Door center, useful ground floor, original chimney and clear lot boundary stay fixed.
        const int tenant=c.house-16;
        const bool drying=tenant==7 || tenant==12 || tenant==19;
        const bool kiln=tenant==0 || tenant==1 || tenant==8 || tenant==10;
        const bool loft=tenant==4 || tenant==9 || tenant==11;
        const int offset=drying ? -d/3 : 0;
        const int frontSlope=largest(0,d+1-magnitude(c.dv-offset));
        const int endSlope=largest(0,w+1-a);
        int rise=(d+1-b)/2;
        if(drying)rise=frontSlope/2;
        if(kiln)rise=nearer(d+1-b,endSlope+1)/2;
        if(loft)rise=(endSlope*2+1)/3;
        int ridge=h+1+rise;
        if(a<=w+1 && b<=d+1 && z==ridge) {
            if(loft ? a==0 : kiln ? b==0 && endSlope>=d : c.dv==offset)
                return c.borough==2?M::Brass:M::Copper;
            if (a==w+1 || b==d+1) return c.borough==1?M::Brick:M::Slate;
            return roof;
        }
        if (c.du==-w+3 && c.dv==-d+4 && z<=h+7) return z==h+7?M::Slate:M::Brick;
        if(z>h && z<ridge && a<=w && b<=d && (loft?b==d:a==w || b==d)) {
            if(loft && c.dv==d && a<=2 && z<=h+3)return z==h+1?M::Timber:M::Air;
            if(z==h+1 || (loft?a==0:c.dv==offset) || z==ridge-1)return M::Timber;
            return wall;
        }
        if(drying && c.dv==d && a>=5 && a<w-2 && z>=3 && z<h) {
            if(z==3 || z==h-1 || a==5)return M::Timber;
            if(c.du<0 && a>=w-5 && z>=h-3)return M::Cloth;
            return M::Air;
        }
        if(kiln && c.dv==d && c.du>=5 && c.du<w-1 && z>=2 && z<=6)
            return z==2?M::Slate:z==6?M::Brick:M::Air;
        if (a<=w && b<=d && (a==w || b==d) && z<=h) {
            if (c.dv==d && a<=2 && z<=5) return M::Air;
            if (c.dv==d && ((a==3 && z<=6) || (a<=3 && z==6))) return M::Timber;
            const bool window=(b==d && a>=5 && a<w-2) || (a==w && b<=d-4);
            if (window && z>=4 && z<=6) {
                if ((a==w && b==0) || (b==d && a==8)) return M::Timber;
                return M::Air;
            }
            if (window && z==3) return c.borough==2?M::Copper:M::Timber;
            if (z==1) return c.borough==0?M::Slate:M::Limestone;
            if (z==2 || z==h || (a==w && b==d) || (b==d && a==w-2) || (a==w && b==d-3)) return M::Timber;
            if (c.borough==0 && z==h-1) return M::Brick;
            return wall;
        }
        if (job==2 && a<=w-3 && c.dv==-d+3 && z==3) return M::Timber;
        return M::Air;
    }
    if (c.ruin) {
        if (c.du==-9 && c.dv==6 && z<=11) return M::Brick;
        if (a<=11 && b<=9 && (a==11 || b==9) && z<=6+(a+b)%3 &&
            !(c.dv==-9 && a<=2) && !(z>=4 && a<=7 && a>=5 && b==9))
            return z<=2?M::Moss:M::Timber;
        if (a<=12 && b<=10 && c.du<2 && c.dv>0 && z==10+(10-b)/3) return M::Slate;
        if (c.du==5 && c.dv==-10 && z>=5 && z<=8) return M::Timber;
        if (c.du>=3 && c.du<=5 && c.dv==-11 && z>=5 && z<=6) return M::Copper;
        if (a>=5 && a<=8 && c.dv==6 && z<=2) return z==2?M::Cloth:M::Timber;
    } else if (c.house) {
        if(c.spireCourt)return courtHouseVoxel(c,z);
        const int eaves=6+c.tier, top=eaves+1+(8-b)/3;
        if (a<=8 && b<=8 && z==top) return c.tier>=3?M::Slate:M::Timber;
        if (a<=7 && b<=7 && (a==7 || b==7) && z<=eaves &&
            !(c.dv==-7 && a<=2 && z<=5) && !(b==7 && a>=4 && a<=5 && z>=3 && z<=5))
            return a==7 && b==7 ? M::Timber : c.tier>=2 ? M::Limestone : M::Brick;
        if (c.du==-5 && c.dv==4 && z<=top+3) return M::Brick;
    } else if (c.tier==4) {
        int radius=largest(a,b), minor=nearer(a,b);
        if(c.spireCourt && b>=a && magnitude(radius-62)<=1 && magnitude(minor-36)<=6)
            return courtWicket(minor,magnitude(radius-62),z);
        if (radius==62 && z<=10 && (minor>=6 || z>=8))
            return z>=9?M::Copper:M::Limestone;
        if (magnitude(radius-62)<=3 && magnitude(minor-9)<=2 && z<=17)
            return z>=15?M::Slate:M::Limestone;
        // The four open spires rise around a courtyard, keeping both road axes clear.
        int span=largest(magnitude(a-14),magnitude(b-14));
        if ((span<=3 && z<=36) || (span<=2 && z<=44) || (span<=1 && z<=51))
            return z>=41 || z%11==0 ? M::Brass : M::Limestone;
        if (z>=32 && z<=34 && ((magnitude(a-14)<=1 && b<=14) || (magnitude(b-14)<=1 && a<=14)))
            return M::Copper;
    }
    if (c.post && ((c.postAlong==0 && c.postAcross==0 && z<=6) ||
        (c.postAlong<=0 && z==6 && (c.postAcross==0 || c.postAlong==-2))))
        return z>=5 ? M::Brass : M::Timber;
    if (c.fern && z==1) return M::Moss;
    return M::Air;
}

inline bool crownZone(const CrownPlan &p,int x,int y)
{
    auto q=crownLocal(p,x+128,y+128);
    int a=magnitude(q.u), b=magnitude(q.v), r=largest(a,b);
    if (r>p.span+320) return false;
    if (p.span==CrownApproach && magnitude(x+128-StarterX)<=144 && y+256>=p.cy && y<=StarterY) return true;
    // Revision 7: the surveyed starter lane may run up to 256 blocks off that line.
    if (const auto *lane=crownsurvey::feeder(p))
        if (q.u>=lane->u0-128 && q.u<=lane->u1+128 && y+256>=p.cy && y<=StarterY) return true;
    if (p.span==CrownApproach && r<=CrownWallRadius+128) return true;
    if (nearer(a,b)<=304) {
        if (!crownsurvey::endedRadials(p)) return true;
        constexpr int end=crownsurvey::RadialEnd+320;
        if ((b<=304 && q.u<=end) || (a<=304 && b<=end)) return true;
    }
    for (int i=1;i<=3;++i) if (magnitude(r-i*CrownRing)<=152) return true;
    return false;
}

// Road survey elevations are shared by adjacent streaming zones. A flat area
// around each survey mark accommodates the town yards; the remaining grade is under 1:2.
inline int legacyCrownGrade(const CrownPlan &p,int x,int y)
{
    int gx=x/256,gy=y/256;
    auto ramp=[](int n) { return n<=68 ? 0 : n>=188 ? 120 : n-68; };
    int fx=ramp(x%256),fy=ramp(y%256);
    auto level=[&](int i,int j) { return 22+int(landHash(p.key,i,j)%55); };
    int a=level(gx,gy)*(120-fx)+level(gx+1,gy)*fx;
    int b=level(gx,gy+1)*(120-fx)+level(gx+1,gy+1)*fx;
    int grade=(a*(120-fy)+b*fy)/14400;
    if (p.span==CrownApproach) {
        auto q=crownLocal(p,x,y);
        int beyond=largest(magnitude(q.u),magnitude(q.v))-CrownWallRadius;
        int court=38+int(p.key%19);
        if (beyond<=0) return court;
        if (beyond<256) return court+(grade-court)*beyond/256;
    }
    return grade;
}

namespace crownsurvey {
inline int feederU(const CrownPlan &p) { return StarterX-p.cx; }
struct Junction { int s; Local at; int hold,ramp; };
inline int junctions(const CrownPlan &p,const Element &e,Junction *out)
{
    int n=0;
    if(e.id==0 || e.id==1) {
        for(int i=1;i<=3;++i) for(int sign=-1;sign<=1;sign+=2) {
            const int s=sign*i*CrownRing;
            out[n++]={s,pointOn(e,s),96,192};
        }
        if(e.id==0) out[n++]={feederU(p),Local{feederU(p),0},24,160};
    } else if(e.id==14) {
        out[n++]={0,Local{e.fixed,0},24,160};
    } else {
        const int r=((e.id-2)/4+1)*CrownRing;
        out[n++]={0,pointOn(e,0),96,192};
        out[n++]={r,pointOn(e,r),16,176};
        out[n++]={-r,pointOn(e,-r),16,176};
    }
    return n;
}
struct MemoEntry { std::uint64_t key=0; float value=0.f; bool used=false; unsigned epoch=0; };
inline MemoEntry &memo(std::uint64_t key) { thread_local MemoEntry m[128]; return m[(key^(key>>29)^(key>>47))&127u]; }
inline bool cached(std::uint64_t key,float &out)
{
    auto &m=memo(key);
    const unsigned now=epoch().load(std::memory_order_relaxed);
    if(m.used && m.key==key && m.epoch==now) { out=m.value; return true; }
    auto &b=book();
    std::lock_guard<std::mutex> hold(b.lock);
    auto it=b.node.find(key);
    if(it==b.node.end()) return false;
    out=it->second; m={key,out,true,now};
    return true;
}
inline void keep(std::uint64_t key,float value)
{
    memo(key)={key,value,true,epoch().load(std::memory_order_relaxed)};
    auto &b=book();
    std::lock_guard<std::mutex> hold(b.lock);
    if(b.node.size()>=100000) b.node.clear();
    b.node.emplace(key,value);
}
inline bool ground(const CrownPlan &p,int u,int v,float &out)
{
    return raw(p,u,v,out,[&](int a,int b){ return crownWorld(p,a,b); });
}
// One shared height for a stop yard, ring corner or lane junction.
inline bool yard(const CrownPlan &p,Local at,float &out)
{
    const auto key=pointKey(p.key^0x59415244u,at.u,at.v);
    if(cached(key,out)) return true;
    float sum=0.f;
    for(int i=-1;i<=1;++i) for(int j=-1;j<=1;++j) {
        float h;
        if(!ground(p,at.u+48*i,at.v+48*j,h)) return false;
        sum+=h;
    }
    out=sum/9.f; keep(key,out);
    return true;
}
// The walled city sits at the mean of its own ground, kept off the shore.
inline bool court(const CrownPlan &p,int &out)
{
    const auto key=pointKey(p.key^0x434f5254u,0,0);
    float value;
    if(!cached(key,value)) {
        float sum=0.f;
        for(int i=-2;i<=2;++i) for(int j=-2;j<=2;++j) {
            float h;
            if(!ground(p,192*i,192*j,h)) return false;
            sum+=h;
        }
        value=std::clamp(std::round(sum/25.f),24.f,96.f);
        keep(key,value);
    }
    out=int(value);
    return true;
}
inline bool node(const CrownPlan &p,const Element &e,int n,float &out)
{
    const auto key=nodeKey(p.key,e.id,n);
    if(cached(key,out)) return true;
    Junction js[8];
    const int count=junctions(p,e,js);
    float pin=0.f; int best=-1;
    for(int i=0;i<count;++i) {
        const int d=magnitude(n*Node-js[i].s);
        const float w=d<=js[i].hold?1.f:smoothstep(1.f-float(d-js[i].hold)/float(js[i].ramp));
        if(w>pin) { pin=w; best=i; }
    }
    float held=0.f, along=0.f;
    if(best>=0 && !yard(p,js[best].at,held)) return false;
    if(pin<1.f) {
        float sum=0.f, weights=0.f;
        for(int k=-Window;k<=Window;++k) {
            const Feeder *lane=e.id==14?feeder(p):nullptr;
            const auto at=lane?lane->point(float((n+k)*Node)):pointOn(e,(n+k)*Node);
            float h;
            if(!ground(p,at.u,at.v,h)) return false;
            const float w=float(Window+1-magnitude(k));
            sum+=w*h; weights+=w;
        }
        along=sum/weights;
    }
    out=held*pin+along*(1.f-pin);
    keep(key,out);
    return true;
}
inline bool along(const CrownPlan &p,int id,int s,float &out)
{
    const auto e=element(id,CrownRing,feederU(p));
    const int n=floorLand(s,Node);
    const float f=float(s-n*Node)/float(Node);
    float a,b;
    if(!node(p,e,n,a) || !node(p,e,n+1,b)) return false;
    out=a+(b-a)*f;
    return true;
}
inline bool grade(const CrownPlan &p,int x,int y,int &out)
{
    const auto q=crownLocal(p,x,y);
    const int u=q.u,v=q.v,au=magnitude(u),av=magnitude(v),r=largest(au,av);
    const int beyond=r-CrownWallRadius;
    // Only the city and its 256-block apron read the court (its samples lie in the city's regions).
    int city=0;
    if(beyond<256 && !court(p,city)) return false;
    if(beyond<=0) { out=city+crownland::rise(p,u,v); return true; }
    auto outside=[](int s,int lo,int hi){ return s<lo?lo-s:s>hi?s-hi:0; };
    struct Candidate { int id,s,d; } c[6];
    int n=0;
    c[n++]={0,std::clamp(u,-p.span,RadialEnd),largest(av,outside(u,-p.span,RadialEnd))};
    c[n++]={1,std::clamp(v,-RadialEnd,RadialEnd),largest(au,outside(v,-RadialEnd,RadialEnd))};
    for(int i=1;i<=3;++i) {
        const int ring=i*CrownRing;
        if(au>=av) c[n++]={2+(i-1)*4+(u>=0?0:1),std::clamp(v,-ring,ring),largest(magnitude(au-ring),av-ring)};
        else c[n++]={2+(i-1)*4+(v>=0?2:3),std::clamp(u,-ring,ring),largest(magnitude(av-ring),au-ring)};
    }
    const int fu=feederU(p);
    if(const auto *lane=feeder(p)) {
        float at=0.f;const float d=lane->distance(u,v,&at);
        c[n++]={14,int(std::lround(at)),d>1e5f?1000000:int(std::lround(d))};
    } else c[n++]={14,std::clamp(v,0,FeederLength),largest(magnitude(u-fu),outside(v,0,FeederLength))};
    std::sort(c,c+n,[](const Candidate &a,const Candidate &b){ return a.d<b.d || (a.d==b.d && a.id<b.id); });
    float g;
    if(!along(p,c[0].id,c[0].s,g)) return false;
    const int gap=c[1].d-c[0].d;
    if(gap<64) {
        float h;
        if(!along(p,c[1].id,c[1].s,h)) return false;
        const float w=.5f+.5f*float(gap)/64.f;
        g=g*w+h*(1.f-w);
    }
    if(beyond<256) g=float(city)+(g-float(city))*float(beyond)/256.f;
    out=int(std::lround(g));
    return true;
}
}

// Road survey elevations are shared by adjacent streaming zones. Revision 7 living
// worlds follow the surveyed wild surface (CrownSurvey.h); older worlds keep the lattice.
inline int crownGrade(const CrownPlan &p,int x,int y)
{
    int surveyed;
    if(crownsurvey::endedRadials(p) && crownsurvey::grade(p,x,y,surveyed)) return surveyed;
    const int grade=legacyCrownGrade(p,x,y);
    if(p.span!=CrownApproach)return grade;
    const auto q=crownLocal(p,x,y);
    return grade+crownland::rise(p,q.u,q.v);
}

enum CrownHouseRole { Provisioner=6, Weaver, Joiner, Armorer, Courier };
struct CrownHousehold { int house; CrownHouseRole role; };
constexpr CrownHousehold crownHouseholds[]={{2,Provisioner},{3,Weaver},{4,Joiner},{5,Armorer},{7,Courier}};

inline int crownRouteLength(CrownHousehold home) { return home.role==Courier ? 12 : 2; }
inline WardPoint crownRouteStop(CrownHousehold home,int stop)
{
    const auto door=houseAt(home.house);
    if (home.role==Courier) {
        const auto market=houseAt(crownHouseholds[0].house);
        // Return by the same doors and the open street along the spires.
        if (stop>6) stop=12-stop;
        if (stop==6) return market;
        if (stop==5) return {market.u,8};
        if (stop==4) return {0,8};
        if (stop==3) return {22,8};
        if (stop==2) return {door.u,8};
    }
    return stop==0 ? door : WardPoint{door.u,door.v<0 ? -14 : 14};
}
inline WardPoint crownFurnishing(CrownHousehold home)
{
    auto at=houseAt(home.house);
    return {at.u+4,at.v};
}
// Old timers count every native spawn, including the temporary patrol after the fixed roster.
inline int crownOldSpawnSlot(int index,int fixedCount,int added)
{
    return index<fixedCount-added ? index : index+added;
}

int crownTravelGrade(World &world,const CrownPlan &plan,int x,int y);
void buildCrownRoads(World &world,Zone &zone);
void saveCrownGatehouse(World &);
bool greetIria(World &,Creature &,Creature &,ServerUpdates &);
void moveCrownGates(World &,const std::list<Creature*> &,const std::set<Zone*> &,ServerUpdates &);
void snapshotCrownGates(World &,Zone &,ServerUpdates &);
void populateCrownHomes(World &world,Zone &zone);
// 2.2.39: the ring-stop houses' furniture, appended after the zone's saved changes (Zone::m_townLifeFirst).
void furnishRingHouses(World &world,Zone &zone);
#define NOVA_CROWN_HOUSE_SHIFTS 1
enum class HouseDuty { Unobserved, AtCounter, DryCounter, Errand, Supper, BankedHearth, Returning };
inline HouseDuty houseDuty(int job,int lot,int day,int minute,bool wet) {
    const int open=job==8?5:job==0 || job==1?6:7;
    const int close=job==10?21:job==5 || job==14?23:18+(lot&1);
    // The two houses offering beds can admit a guest at any hour.
    if(job==5 || job==14)return wet?HouseDuty::DryCounter:HouseDuty::AtCounter;
    if(minute<open*60 || minute>=close*60+100)return HouseDuty::BankedHearth;
    if(minute>=close*60)return HouseDuty::Supper;
    const int errand=60*(10+lot%5)+10*(lot%3);
    if(!wet && (day+lot)%3==1 && minute>=errand && minute<errand+35)return HouseDuty::Errand;
    return wet?HouseDuty::DryCounter:HouseDuty::AtCounter;
}
inline bool crownHouseTag(int tag) {
    const int job=(tag&255)-30;
    return (tag&0xffff0000)==CrownTravelerTag && job>=0 && job<20;
}
inline bool crownCounterClosed(int tag) {
    if(!crownHouseTag(tag))return false;
    const auto duty=HouseDuty((tag>>8)&255);
    return duty==HouseDuty::Errand || duty==HouseDuty::Supper ||
        duty==HouseDuty::BankedHearth || duty==HouseDuty::Returning;
}
const wchar_t *houseDutyLine(int tag);
constexpr int CourtPorter=54,CourtClerk=21;
int courtCharters(World &);
enum PortDuty { WaitAtBerth, FetchCase, CarryCase, WeighCase, CoverSacks, OffWatch };
inline bool crownDockLoad(int tag) {
    if((tag&0xffff00ff)==(CrownTravelerTag|CourtPorter))return ((tag>>8)&7)==1;
    return (tag&0xffff00ff)==(CrownTravelerTag|53) && ((tag>>8)&255)==CarryCase;
}
const wchar_t *portDutyLine(int tag);
const wchar_t *crownTravelLine(int seed,int role,bool living=false);
}
}
