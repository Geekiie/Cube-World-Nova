// Revision 7 ("organic") town streets and town ground. Included by WollayLands.h inside
// namespace cube::wollay, after TownPlan and the civic plot tests and before streetAt.
//
// A revision-7 compact town keeps its frame (centre, turn, extent) but no longer lays rows
// and avenues on a grid, and its gates are where its roads actually leave: one gate for each
// direction a cart road (to a linked town), a Crown lane or the ward bell trail goes out in,
// so a town has as many gates as roads leave it (see links() and planGates()). Four inner
// streets leave the square past the fixed civic lots; a main street runs from one of them out
// to each gate over the town's own ground. Lanes branch off the main streets at an angle and
// wander, ending in a turning space or joining another road; larger places branch side lanes
// off the lanes. Everything is a pure function of the plan and its links (integer hashes,
// rounded nodes, seed-only ground), cached once per town, so the client, the dedicated server
// and every zone of the town agree.
//
// The town ground follows the real hillside: the bare terrain (without the town's own pad) is
// sampled on a coarse lattice, smoothed, softly capped by size, held level on the square and
// civic lots (and a city's canal), and limited to a walkable slope. Streets, lots, the ward
// quarter, approaches and cart-road ends all read the same lift through terraceAt().
// (Its standard headers are included at the top of WollayLands.h.)

namespace organic {
constexpr int Revision=7;
inline bool active(const TownPlan &p) { return p.compact && p.revision>=Revision; }
// 2.2.17: a grand walled city's back alley (OrganicTown.h fillAlleys); defined in WollayWard.cpp.
bool alleyAt(const TownPlan &p,int u,int v);

struct Pt { int u,v,half; };
struct Way {
    std::vector<Pt> pts;  // plan coordinates
    int kind=0;           // 0 main street, 1 lane, 2 side lane
    int parent=-1;        // the way a lane leaves (-1 for main streets)
    int joint=0;          // point of the parent nearest the lane's first point
    int side=-1;          // main streets: the inner street (spoke) it leaves the square by,
                          // TownApproach::gatePoint convention (0 -u, 1 +u, 2 -v, 3 +v)
    int join=-1;          // way a lane runs into at its far end (-1: it ends in a turning space)
    int joinAt=0;         // point of that way
    int gate=-1;          // main streets: the gate it runs out through (-1: it ends inside the town)
};
// A gate of the town: one for each direction its roads leave in (cart roads to the linked towns,
// a Crown lane, the ward bell trail). Roads whose bearings lie close together share one gate.
struct Gate {
    float du=1.f,dv=0.f;      // plan direction out through the gate
    int way=-1;               // the main street that runs out through it
    int side=-1;              // nearest plan axis
    bool fixed=false;         // held square on its axis (Crown lane, bell trail, or no route found)
    std::vector<std::pair<int,int>> towns; // world centres of the towns its cart roads lead to
};
// Patch 711 (the player, 2026-12-07: "I want different districts in the capital city ... more dangerous parts of
// town and underground systems" / "The victorian being in the more poor areas, and the stone work being in
// the nicer districts"): the wards of a wide capital. The old city inside the old wall is the Crown ward;
// the outer city is six wards, each a wedge from the old wall to the outer wall: the nobles' High Ward and
// the mages' Spire Ward and the merchants' Coin Ward, built in dressed stone; the Forge Ward and the Commons,
// timber-framed as the towns are; and the Warrens, the poor and dangerous end of the city, over the undercity.
enum Ward { WardNone, WardCrown, WardNoble, WardArcane, WardMerchant, WardArtisan, WardCommons, WardWarrens, WardCount };
inline bool stoneWard(int ward) { return ward==WardCrown || ward==WardNoble || ward==WardArcane; }
inline const wchar_t *wardName(int ward) {
    static const wchar_t *names[]={L"",L"Crown Ward",L"High Ward",L"Spire Ward",L"Coin Ward",L"Forge Ward",L"The Commons",L"The Warrens"};
    return ward>=0 && ward<WardCount ? names[ward] : L"";
}
struct Net {
    std::vector<Way> ways;
    std::vector<Gate> gates;
    // Patch 711, a wide capital only (zero elsewhere): how far the city reaches in each of 48 directions, which
    // follows the land (grandShape), and the ward of each direction outside the old wall.
    static constexpr int Sectors=48;
    float reach[Sectors]={};
    unsigned char ward[Sectors]={};
    int sector(double angle) const {
        double t=angle/(2*3.14159265358979)*Sectors;
        t-=std::floor(t/Sectors)*Sectors;
        return int(t)%Sectors;
    }
    float reachAt(double angle) const {
        double t=angle/(2*3.14159265358979)*Sectors-.5;
        t-=std::floor(t/Sectors)*Sectors;
        const int a=int(t)%Sectors,b=(a+1)%Sectors;const float f=float(t-std::floor(t));
        return reach[a]*(1-f)+reach[b]*f;
    }
    double ringR=0,ringA=0;     // patch 709: where a wide capital's first ring avenue leaves its east street (radius, angle)
    int arm[4]={-1,-1,-1,-1};   // the four inner main streets (spokes) out of the square, by side
    bool known=false;           // built from the town's resolved road links (see links())
    int lo=0,cells=0;
    static constexpr int Cell=16;
    std::vector<std::vector<int>> grid; // (way<<16)|segment
    // Distance from (u,v) to the nearest carriageway edge (<=0 on a road). Beyond the
    // indexed reach (about 10 blocks past any edge) the result is 99.
    float nearest(int u,int v,int *way=nullptr,int *seg=nullptr,float *along=nullptr) const {
        if(cells<=0) return 99.f;
        const int cu=(u-lo)/Cell,cv=(v-lo)/Cell;
        if(u<lo || v<lo || cu>=cells || cv>=cells) return 99.f;
        float best=99.f;
        for(int packed:grid[size_t(cu)*size_t(cells)+size_t(cv)]) {
            const int w=packed>>16,s=packed&0xffff;
            const Pt &a=ways[size_t(w)].pts[size_t(s)],&b=ways[size_t(w)].pts[size_t(s)+1];
            const float du=float(b.u-a.u),dv=float(b.v-a.v),len=du*du+dv*dv;
            float t=len>0.f?((u-a.u)*du+(v-a.v)*dv)/len:0.f;
            t=t<0.f?0.f:t>1.f?1.f:t;
            const float eu=float(u)-(a.u+t*du),ev=float(v)-(a.v+t*dv);
            const float d=std::sqrt(eu*eu+ev*ev)-(float(a.half)+t*float(b.half-a.half));
            if(d<best){best=d;if(way)*way=w;if(seg)*seg=s;if(along)*along=t;}
        }
        return best;
    }
};

inline unsigned mix(unsigned key,int a,int b) { return landHash(key^0x0c9a1e57u,a,b); }
inline float unit(unsigned h) { return float(h&0xffffu)/65535.f; }

// The civic lots a street may not cross: square, guild, trading yard, pond garden, civic
// hall, the ward quarter, the starting home and a city's canal and basins. margin widens
// every lot.
inline bool canalBand(const TownPlan &p,int u,int v,int margin) {
    if(openMarketTown(p.size)) return false;
    if(townriver::dry(p)) return false;   // patch 711: a dry capital keeps no ground for water
    if(p.size==Capital && p.extent>=GrandExtent && magnitude(u)>innerExtent(p)+24) {
        // Patch 709: beyond the old city a wide capital's streets and houses come down to the river.
        // Only the water and a walk along each bank stay free.
        const townriver::Section s=townriver::section(p,u);
        return std::fabs(float(v)-s.centre)<=s.core+float(townriver::Bank+12+margin);
    }
    const int water=v+p.spacing/2;
    if(magnitude(water)<=30+margin) return true;
    if(p.size==Capital && water>=-75-margin && water<=-10) return true;
    return false;
}
inline bool civicLot(const TownPlan &p,int u,int v,int margin) {
    auto box=[&](int u0,int v0,int u1,int v1){ return u>=u0-margin && u<=u1+margin && v>=v0-margin && v<=v1+margin; };
    if(box(-27,-25,27,25)) return true;                                  // square
    // guild (2.2.9: the 32 x 22 hall, WollayLands.h guildHall*, with a block to spare)
    if(box(townGuildU-22,townGuildV+guildHallSouth-1,-5,townGuildV+9)) return true;
    if(p.size==TradingVillage && box(-71,-29,-43,-7)) return true;       // trading yard
    if(openMarketTown(p.size) && box(-p.spacing/2-22,p.spacing/2-26,-p.spacing/2+22,p.spacing/2+26)) return true; // pond garden
    if(grandPrecinctAt(p,u,v,margin)>=0) return true;                    // a capital's grand precincts (the civic hall's lot before patch 705)
    if(box(8,0,111,62)) return true;                                     // ward quarter
    if(startingCapital(p) && box(47-18,-innerExtent(p)+62-16,47+18,-innerExtent(p)+62+16)) return true; // home
    return canalBand(p,u,v,margin);
}
inline int perimeter(const TownPlan &p,int v) { return p.extent-(magnitude(v)>p.extent*2/3?32:0); }
inline int tierIndex(const TownPlan &p) {
    switch(p.size) {
    case Village: return (p.key>>9)%5<2?0:1;
    case TradingVillage: return 2;
    case City: return 3;
    default: return 4;
    }
}

inline void addWayPoint(Way &w,double u,double v,int half) {
    const int iu=int(std::lround(u)),iv=int(std::lround(v));
    if(!w.pts.empty() && w.pts.back().u==iu && w.pts.back().v==iv) return;
    w.pts.push_back({iu,iv,half});
}
// Plain distance from (u,v) to the centre line of way w (no width), with its nearest point.
inline float lineDistance(const Way &w,double u,double v,int *at=nullptr) {
    float best=1e9f;
    for(size_t i=0;i+1<w.pts.size();++i) {
        const auto &a=w.pts[i],&b=w.pts[i+1];
        const double du=b.u-a.u,dv=b.v-a.v,len=du*du+dv*dv;
        double t=len>0?((u-a.u)*du+(v-a.v)*dv)/len:0;
        t=t<0?0:t>1?1:t;
        const double eu=u-(a.u+t*du),ev=v-(a.v+t*dv);
        const float d=float(std::sqrt(eu*eu+ev*ev));
        if(d<best){best=d;if(at)*at=int(t<.5?i:i+1);}
    }
    return best;
}

using TownId=std::tuple<int,int,unsigned,int,int>;
inline TownId townId(const TownPlan &p) { return TownId{p.cx,p.cy,p.key,int(p.size),p.extent}; }

// ---- Town links (where the roads leave) -----------------------------------------------
// The gates of a revision-7 town face the roads that actually leave it: the cart roads to
// the towns the road planner links it with (roads::linked over the town records, the very
// set roads::region builds), plus a Crown lane or the ward bell trail where one leaves.
// World::generateZone publishes a resolver for its thread (LinkScope). It reads only the
// seed-generated town records within four record squares of the town, all of which lie in
// the 3x3 regions generateZone has just generated, together with the seed-only wild ground
// (crownsurvey::wild) the arms are routed over, so every zone, the client and the host
// resolve the same links in any load order. A resolved town is kept for the process; a
// query before its first resolution (or off a generation thread) gets the plain four axis
// gates and nothing built from it is cached.
struct Links {
    bool known=false;
    std::vector<std::pair<int,int>> towns; // world centres of the linked towns
    std::vector<int> fixedSides;           // plan axes with a Crown lane or the bell trail
    static constexpr int Cell=12;
    int lo=0,n=0;
    std::vector<float> ground;             // seed-only wild surface, plan lattice
    // 2.2.9: river and brook water with its banks and a building's clearance (riverDistance
    // under WaterField), on a plan lattice WaterCell apart; filled by the same resolver.
    static constexpr int WaterCell=4;
    static constexpr float WaterField=.045f;
    int wlo=0,wn=0;
    std::vector<unsigned char> water;
    bool wet(int u,int v) const {
        if(wn<2) return false;
        const int i=(u-wlo+WaterCell/2)/WaterCell,j=(v-wlo+WaterCell/2)/WaterCell;
        if(i<0 || j<0 || i>=wn || j>=wn) return false;
        return water[size_t(i)*size_t(wn)+size_t(j)]!=0;
    }
    float height(double u,double v) const {
        if(n<2) return 0.f;
        double fu=(u-lo)/Cell,fv=(v-lo)/Cell;
        fu=fu<0?0:fu>n-1.001?n-1.001:fu;fv=fv<0?0:fv>n-1.001?n-1.001:fv;
        const int iu=int(fu),iv=int(fv);const float tu=float(fu-iu),tv=float(fv-iv);
        auto L=[&](int a,int b){return ground[size_t(a)*size_t(n)+size_t(b)];};
        return (L(iu,iv)*(1-tu)+L(iu+1,iv)*tu)*(1-tv)+(L(iu,iv+1)*(1-tu)+L(iu+1,iv+1)*tu)*tv;
    }
};
using LinkResolver=bool(*)(void *context,const TownPlan &p,Links &out);
struct LinkSource { LinkResolver resolve=nullptr; void *context=nullptr; };
inline LinkSource &linkSource() { thread_local LinkSource source; return source; }
struct LinkScope {
    LinkSource saved;
    LinkScope(void *context,LinkResolver resolve):saved(linkSource()) { linkSource()={resolve,context}; }
    ~LinkScope() { linkSource()=saved; }
    LinkScope(const LinkScope &)=delete; LinkScope &operator=(const LinkScope &)=delete;
};
struct LinkBook { std::mutex lock; std::map<TownId,std::shared_ptr<const Links>> entries; };
inline LinkBook &linkBook() { static LinkBook book; return book; }
inline std::shared_ptr<const Links> findLinks(const TownId &id) {
    auto &book=linkBook();
    std::lock_guard<std::mutex> hold(book.lock);
    auto it=book.entries.find(id);
    return it==book.entries.end()?nullptr:it->second;
}
inline std::shared_ptr<const Links> links(const TownPlan &p) {
    const auto id=townId(p);
    if(auto found=findLinks(id)) return found;
    thread_local int depth=0;
    const auto &source=linkSource();
    if(source.resolve && depth==0) {
        auto made=std::make_shared<Links>();
        ++depth;
        const bool ok=source.resolve(source.context,p,*made);
        --depth;
        if(ok) {
            made->known=true;
            auto &book=linkBook();
            std::lock_guard<std::mutex> hold(book.lock);
            return book.entries.emplace(id,made).first->second;
        }
    }
    static const std::shared_ptr<const Links> unknown=std::make_shared<const Links>();
    return unknown;
}

// ---- Gates ---------------------------------------------------------------------------------
constexpr double Pi=3.14159265358979;
inline double sideAngle(int side) { return side==0?Pi:side==1?0.:side==2?-Pi/2:Pi/2; }
inline int nearestSide(double a) {
    const double c=std::cos(a),s=std::sin(a);
    return std::fabs(c)>=std::fabs(s)?(c<0?0:1):(s<0?2:3);
}
inline double angleApart(double a,double b) {
    double d=std::fmod(std::fabs(a-b),2*Pi);
    return d>Pi?2*Pi-d:d;
}
// One gate per direction a road leaves in. Bearings within 40 degrees of their neighbour
// (and 60 of the first) share a gate; a Crown lane or bell trail keeps its axis. Each free
// gate turns (by up to 45 degrees, nearest first) until its last stretch inside the outline
// clears the civic lots and stands 30 degrees from every other gate.
inline std::vector<Gate> planGates(const TownPlan &p,const Links &links,int half) {
    struct Want { double angle; bool fixed; int side; std::pair<int,int> town; bool hasTown; };
    std::vector<Want> want;
    if(!links.known) {
        for(int s=0;s<4;++s) want.push_back({sideAngle(s),true,s,{0,0},false});
    } else {
        for(int s:links.fixedSides) {
            bool seen=false;
            for(const auto &w:want) seen=seen || (w.fixed && w.side==s);
            if(!seen) want.push_back({sideAngle(s),true,s,{0,0},false});
        }
        for(const auto &t:links.towns) {
            const int dx=t.first-p.cx,dy=t.second-p.cy;
            const double du=p.turn?dy:dx,dv=p.turn?dx:dy;
            if(!dx && !dy) continue;
            const double a=std::atan2(dv,du);
            want.push_back({a,false,nearestSide(a),t,true});
        }
        if(want.empty()) {
            const int s=int(mix(p.key,5,29)%4u);
            want.push_back({sideAngle(s),true,s,{0,0},false});
        }
    }
    auto norm=[](double a){ a=std::fmod(a,2*Pi); return a<0?a+2*Pi:a; };
    std::sort(want.begin(),want.end(),[&](const Want &a,const Want &b){
        const double x=norm(a.angle),y=norm(b.angle);
        if(x!=y) return x<y;
        if(a.fixed!=b.fixed) return a.fixed;
        return a.town<b.town;
    });
    // Start the sweep after the widest gap so no group wraps round.
    const size_t count=want.size();
    size_t start=0;double widest=-1;
    for(size_t k=0;k<count;++k) {
        const double a=norm(want[k].angle),b=norm(want[(k+1)%count].angle)+((k+1)%count==0?2*Pi:0.);
        if(b-a>widest){widest=b-a;start=(k+1)%count;}
    }
    const double Merge=40*Pi/180,Span=60*Pi/180,Apart=30*Pi/180;
    struct Group { std::vector<size_t> members; double first=0,last=0; };
    std::vector<Group> groups;
    double offset=0;
    for(size_t m=0;m<count;++m) {
        const size_t k=(start+m)%count;
        if(m && norm(want[k].angle)<norm(want[(start+m-1)%count].angle)) offset=2*Pi;
        const double a=norm(want[k].angle)+offset;
        if(!groups.empty()) {
            auto &g=groups.back();
            bool fixedClash=false;
            for(size_t i:g.members) fixedClash=fixedClash || (want[i].fixed && want[k].fixed);
            if(a-g.last<=Merge && a-g.first<=Span && !fixedClash) {g.members.push_back(k);g.last=a;continue;}
        }
        groups.push_back({{k},a,a});
    }
    struct Draft { double angle; bool fixed; int side; std::vector<std::pair<int,int>> towns; };
    std::vector<Draft> drafts;
    for(const auto &g:groups) {
        Draft d{0.,false,-1,{}};
        double sx=0,sy=0;
        for(size_t i:g.members) {
            const auto &w=want[i];
            if(w.fixed && !d.fixed){d.fixed=true;d.angle=w.angle;d.side=w.side;}
            sx+=std::cos(w.angle);sy+=std::sin(w.angle);
            if(w.hasTown) d.towns.push_back(w.town);
        }
        if(!d.fixed){d.angle=std::atan2(sy,sx);d.side=nearestSide(d.angle);}
        drafts.push_back(d);
    }
    auto clearAt=[&](double a) {
        const double cu=std::cos(a),cv=std::sin(a);
        for(int r=p.extent-30;r<=p.extent+2;r+=3)
            if(civicLot(p,int(std::lround(cu*r)),int(std::lround(cv*r)),half+3)) return false;
        return true;
    };
    std::vector<Gate> gates;
    auto place=[&](const Draft &d,double a,bool fixed) {
        Gate g;g.du=float(std::cos(a));g.dv=float(std::sin(a));g.fixed=fixed;g.side=fixed?d.side:nearestSide(a);
        if(fixed){g.du=float(std::lround(g.du));g.dv=float(std::lround(g.dv));}
        g.towns=d.towns;
        gates.push_back(g);
    };
    auto angleOf=[](const Gate &g){ return std::atan2(double(g.dv),double(g.du)); };
    auto mergeInto=[&](const Draft &d,int g) {
        for(const auto &t:d.towns) gates[size_t(g)].towns.push_back(t);
    };
    for(const auto &d:drafts) if(d.fixed) {
        int same=-1;
        for(size_t g=0;g<gates.size();++g) if(gates[g].fixed && gates[g].side==d.side) same=int(g);
        if(same>=0) mergeInto(d,same); else place(d,d.angle,true);
    }
    for(const auto &d:drafts) {
        if(d.fixed) continue;
        bool done=false;
        for(int k=0;k<=18 && !done;++k) {
            const double off=(k+1)/2*(5*Pi/180)*((k&1)?1:-1);
            const double a=d.angle+off;
            bool apart=true;
            for(const auto &g:gates) apart=apart && angleApart(a,angleOf(g))>=Apart;
            if(apart && clearAt(a)) {place(d,a,false);done=true;}
        }
        if(done) continue;
        // No clear bearing: share the nearest gate if it is close, else stand square on an axis.
        int nearestGate=-1;double best=1e9;
        for(size_t g=0;g<gates.size();++g){const double x=angleApart(d.angle,angleOf(gates[g]));if(x<best){best=x;nearestGate=int(g);}}
        if(nearestGate>=0 && best<=Span) {mergeInto(d,nearestGate);continue;}
        int same=-1;
        for(size_t g=0;g<gates.size();++g) if(gates[g].fixed && gates[g].side==d.side) same=int(g);
        if(same>=0) mergeInto(d,same); else place(d,sideAngle(d.side),true);
    }
    std::sort(gates.begin(),gates.end(),[&](const Gate &a,const Gate &b){
        auto n=[&](const Gate &g){ double x=std::atan2(double(g.dv),double(g.du)); return x<0?x+2*Pi:x; };
        return n(a)<n(b);
    });
    return gates;
}

// The main street from the square to a free gate: a least-cost walk over the town's own
// ground on a 6-block lattice, leaving one of the four inner streets wherever that is cheapest
// (travel along an existing street counts for a little over half), never through a civic lot,
// gentle on the grade and reluctant to turn; then pulled straight where that costs no more,
// rounded, and brought square out through the gate for its last 38 blocks.
inline bool routeArm(const TownPlan &p,const Net &net,const Links &links,const Gate &gate,int half,Way &arm) {
    constexpr int G=6;
    const int M=(p.extent+20)/G+1,W=2*M+1;
    const double cu=gate.du,cv=gate.dv,rin=p.extent-24;
    const int gi=int(std::lround(cu*rin/G)),gj=int(std::lround(cv*rin/G));
    auto index=[&](int i,int j){ return size_t(i+M)*size_t(W)+size_t(j+M); };
    std::vector<unsigned char> state(size_t(W)*size_t(W),0);
    auto allowed=[&](int i,int j)->bool {
        if(i<-M || i>M || j<-M || j>M) return false;
        if(i==gi && j==gj) return true;
        unsigned char &s=state[index(i,j)];
        if(!s) {
            const int u=i*G,v=j*G;
            s=(std::hypot(double(u),double(v))<=p.extent-14 && !civicLot(p,u,v,half+3))?1:2;
        }
        return s==1;
    };
    auto ground=[&](double u,double v){ return double(links.height(u,v)); };
    auto gradeCost=[](double d,double dz){
        const double g=std::abs(dz)/(std::max)(d,1.),over=(std::max)(0.,g-.1);
        return d*(1.+4.*g+120.*over*over);
    };
    const size_t cells=size_t(W)*size_t(W);
    std::vector<double> cost(cells,1e300);
    std::vector<int> parent(cells,-1),origin(cells,-1);
    std::vector<signed char> heading(cells,-1);
    std::vector<unsigned char> done(cells,0);
    using Entry=std::pair<double,int>;
    std::priority_queue<Entry,std::vector<Entry>,std::greater<Entry>> open;
    auto guess=[&](int i,int j){ return G*std::hypot(double(gi-i),double(gj-j)); };
    for(int s=0;s<4;++s) {
        if(net.arm[s]<0) continue;
        const auto &sp=net.ways[size_t(net.arm[s])].pts;
        for(size_t k=0;k<sp.size();++k) {
            const double r=std::hypot(double(sp[k].u),double(sp[k].v));
            if(r<32 || r>p.extent-30) continue;
            const int i=int(std::lround(sp[k].u/double(G))),j=int(std::lround(sp[k].v/double(G)));
            if(i<-M || i>M || j<-M || j>M) continue;
            const size_t n=index(i,j);
            const double c=.55*r;
            if(c<cost[n]){cost[n]=c;origin[n]=(s<<16)|int(k);open.push({c+guess(i,j),int(n)});}
        }
    }
    static constexpr int dirs[16][2]={{1,0},{1,1},{0,1},{-1,1},{-1,0},{-1,-1},{0,-1},{1,-1},
                                      {2,1},{1,2},{-1,2},{-2,1},{-2,-1},{-1,-2},{1,-2},{2,-1}};
    const int goal=int(index(gi,gj));
    bool found=false;int expanded=0;
    while(!open.empty()) {
        const int at=open.top().second;open.pop();
        if(done[size_t(at)]) continue;
        done[size_t(at)]=1;
        if(at==goal){found=true;break;}
        if(++expanded>40000) break;
        const int i=at/W-M,j=at%W-M,was=heading[size_t(at)];
        const double ha=ground(i*G,j*G);
        for(int d=0;d<16;++d) {
            const int bi=i+dirs[d][0],bj=j+dirs[d][1];
            if(!allowed(bi,bj)) continue;
            const int to=int(index(bi,bj));
            if(done[size_t(to)]) continue;
            const int mu=int(std::lround((i+bi)*G*.5)),mv=int(std::lround((j+bj)*G*.5));
            if(civicLot(p,mu,mv,half+2)) continue;
            const double dist=G*std::hypot(double(dirs[d][0]),double(dirs[d][1]));
            double step=gradeCost(dist,ground(bi*G,bj*G)-ha);
            if(was>=0) {
                const double ax=dirs[was][0],ay=dirs[was][1],bx=dirs[d][0],by=dirs[d][1];
                step+=3.*(1.-(ax*bx+ay*by)/(std::hypot(ax,ay)*std::hypot(bx,by)));
            }
            const double total=cost[size_t(at)]+step;
            if(total<cost[size_t(to)]) {
                cost[size_t(to)]=total;parent[size_t(to)]=at;origin[size_t(to)]=-1;
                heading[size_t(to)]=static_cast<signed char>(d);
                open.push({total+guess(bi,bj),to});
            }
        }
    }
    if(!found) return false;
    std::vector<int> nodes;
    for(int at=goal;at>=0;at=parent[size_t(at)]) nodes.push_back(at);
    std::reverse(nodes.begin(),nodes.end());
    const int packed=origin[size_t(nodes.front())];
    if(packed<0) return false;
    const int spoke=packed>>16,from=packed&0xffff;
    const auto &sp=net.ways[size_t(net.arm[spoke])].pts;
    struct P { double u,v; };
    std::vector<P> line{{double(sp[size_t(from)].u),double(sp[size_t(from)].v)}};
    for(size_t k=1;k+1<nodes.size();++k) line.push_back({double((nodes[k]/W-M)*G),double((nodes[k]%W-M)*G)});
    line.push_back({cu*rin,cv*rin});
    // Pull straight where a straight line is clear and costs no more than the walk it replaces.
    auto clear=[&](const P &a,const P &b) {
        const double d=std::hypot(b.u-a.u,b.v-a.v);
        const int pieces=(std::max)(1,int(std::ceil(d/3.)));
        for(int s=1;s<pieces;++s) {
            const double t=double(s)/pieces,u=a.u+(b.u-a.u)*t,v=a.v+(b.v-a.v)*t;
            if(civicLot(p,int(std::lround(u)),int(std::lround(v)),half+1) || std::hypot(u,v)>p.extent-12) return false;
        }
        return true;
    };
    auto lineCost=[&](const P &a,const P &b) {
        const double d=std::hypot(b.u-a.u,b.v-a.v);
        const int pieces=(std::max)(1,int(std::ceil(d/6.)));
        double total=0,prev=ground(a.u,a.v);
        for(int s=1;s<=pieces;++s) {
            const double t=double(s)/pieces,h=ground(a.u+(b.u-a.u)*t,a.v+(b.v-a.v)*t);
            total+=gradeCost(d/pieces,h-prev);prev=h;
        }
        return total;
    };
    std::vector<P> pulled{line.front()};
    for(size_t k=0;k+1<line.size();) {
        const size_t limit=(std::min)(line.size()-1,k+12);
        std::vector<double> prefix{0.};
        for(size_t m=k+1;m<=limit;++m) prefix.push_back(prefix.back()+lineCost(line[m-1],line[m]));
        size_t pick=k+1;
        for(size_t m=limit;m>k+1;--m)
            if(clear(line[k],line[m]) && lineCost(line[k],line[m])<=prefix[m-k]*1.04+1.){pick=m;break;}
        pulled.push_back(line[pick]);k=pick;
    }
    // Round the corners (both ends stay where they are).
    for(int pass=0;pass<2;++pass) {
        std::vector<P> next{pulled.front()};
        for(size_t k=1;k<pulled.size();++k) {
            const auto &a=pulled[k-1],&b=pulled[k];
            const bool keepA=k==1,keepB=k+1==pulled.size();
            if(keepA && keepB){next.push_back(b);continue;}
            if(!keepA) next.push_back({a.u*.75+b.u*.25,a.v*.75+b.v*.25});
            if(!keepB) next.push_back({a.u*.25+b.u*.75,a.v*.25+b.v*.75}); else next.push_back(b);
        }
        pulled.swap(next);
    }
    arm=Way{};arm.kind=0;arm.side=spoke;
    for(int k=0;k<=from;++k) arm.pts.push_back(sp[size_t(k)]);
    for(size_t k=1;k<pulled.size();++k) {
        const auto &a=pulled[k-1],&b=pulled[k];
        const double d=std::hypot(b.u-a.u,b.v-a.v);
        const int pieces=(std::max)(1,int(std::ceil(d/6.)));
        for(int s=1;s<=pieces;++s) {
            const double t=double(s)/pieces;
            addWayPoint(arm,a.u+(b.u-a.u)*t,a.v+(b.v-a.v)*t,half);
        }
    }
    for(double r=rin+6;;r+=6) {
        const double out=(std::min)(r,double(p.extent+14));
        addWayPoint(arm,cu*out,cv*out,half);
        if(out>=p.extent+14) break;
    }
    return arm.pts.size()>=3;
}

// Patch 709: what a grand capital has between its old city and its wall. Two ring avenues run right
// round the old city (the first where its wall used to stand), and avenues run out from the first ring to
// the wall's lane, between the main streets. They are lanes of the network: a ring leaves the east street
// and comes back to it, an avenue leaves the inner ring, so every house on them keeps its way back to the
// square (routeToSquare), and the lanes and side lanes branch off them as they do off the main streets.
constexpr int GrandRing[2]={306,562};
inline double angleApart(double a,double b);
// Patch 711 (the player, 2026-12-07: "please don't just make it a perfect circle. It should shape to the landscape
// in a way that makes sense to build a kingdom"): how far a wide capital is built in each direction. The
// city grows from its old wall over the seed's own wild ground (the links' surface): it keeps to ground it
// can build on and stops where the land turns steep, climbs far above the square or falls far below it, so
// the wall follows the foot of the hills and the lip of the hollows. It runs furthest along the roads that
// leave it. On easy ground its own broad lobes still give every city a different outline. The ring avenues,
// avenues, lanes, the outline and the wall all keep inside this reach. The wards are dealt on the same
// survey: the nobles take the highest wedge of the outer city and the Warrens the lowest.
inline void grandShape(const TownPlan &p,const Links &links,Net &net) {
    constexpr int S=Net::Sectors;
    constexpr double Pi2=6.283185307179586;
    const double step=Pi2/S;
    const float top=float(p.extent-8),low=float(grandTune("NOVA_GRAND_LOW",470));
    const float steep=float(grandTune("NOVA_GRAND_STEEP",30))*.01f;
    const bool land=links.n>=2;
    const float h0=land?links.height(0,0):0.f;
    // Each direction's cost to build in, from the old wall to the frame: steep ground, ground far above or
    // below the square. The city reaches furthest where that cost is least and least where it is most, so
    // every capital has an outline of its own; on level country its own broad lobes decide instead. Open
    // water stops it outright.
    float want[S],cost[S],shore[S],rise[S];
    float least=1e9f,most=-1e9f;
    for(int s=0;s<S;++s) {
        const double a=(s+.5)*step,cu=std::cos(a),su=std::sin(a);
        cost[s]=0.f;shore[s]=top;rise[s]=0.f;
        if(!land) continue;
        float prev=links.height(cu*300,su*300),sum=0.f;int n=0,wetRun=0;
        for(float rr=312.f;rr<=top;rr+=12.f) {
            const float h=links.height(cu*rr,su*rr),slope=std::fabs(h-prev)/12.f,up=h-h0;
            cost[s]+=(slope>steep?(slope-steep)*1.4f:0.f)+(up>24.f?(up-24.f)*.012f:up<-16.f?(-16.f-up)*.02f:0.f);
            // Patch 731 (the player: "the city walls near the river are broken"): one look every twelve blocks along
            // one line found only water three looks wide, and the wall was built across every river narrower
            // than that. The whole wedge is looked over now, on three lines four blocks at a time, and the
            // first water of any width ends the city's reach forty blocks short of it.
            (void)wetRun;
            if(shore[s]>=top) for(int k=-1;k<=1 && shore[s]>=top;++k) {
                const double b=a+k*step/3.,cb=std::cos(b),sb=std::sin(b);
                for(float q=rr;q<rr+12.f;q+=4.f) if(links.wet(int(cb*q),int(sb*q))) { shore[s]=rr-40.f;break; }
            }
            prev=h;sum+=h;++n;
        }
        if(n) rise[s]=sum/float(n)-h0;
        least=(std::min)(least,cost[s]);most=(std::max)(most,cost[s]);
    }
    // The wall eases in toward a wedge the water stops short, so its line never cuts a bend of the river
    // between two wedges.
    for(int pass=0;pass<2;++pass) {
        float t[S];
        for(int s=0;s<S;++s) t[s]=(std::min)(shore[s],(std::min)(shore[(s+S-1)%S],shore[(s+1)%S])+70.f);
        for(int s=0;s<S;++s) shore[s]=t[s];
    }
    const float spread=land?most-least:0.f,weight=std::clamp(spread/1.5f,0.f,1.f)*.65f;
    const double ph1=unit(mix(p.key,1,311))*Pi2,ph2=unit(mix(p.key,2,311))*Pi2,ph3=unit(mix(p.key,3,311))*Pi2;
    for(int s=0;s<S;++s) {
        const double a=(s+.5)*step;
        const double lobe=.5+.5*(.55*std::sin(2*a+ph1)+.30*std::sin(3*a+ph2)+.15*std::sin(5*a+ph3));
        const float ease=spread>1e-3f?1.f-(cost[s]-least)/spread:.5f;
        want[s]=weight*ease+(1.f-weight)*float(lobe);
    }
    // It runs further along the roads that leave it.
    for(const auto &g:net.gates) {
        const int s0=net.sector(std::atan2(double(g.dv),double(g.du)));
        for(int k=-1;k<=1;++k) { const int s=((s0+k)%S+S)%S; want[s]=(std::min)(1.f,want[s]+(k?.2f:.3f)); }
    }
    for(int pass=0;pass<2;++pass) {
        float t[S];
        for(int s=0;s<S;++s) t[s]=(want[(s+S-1)%S]+2*want[s]+want[(s+1)%S])/4.f;
        for(int s=0;s<S;++s) want[s]=t[s];
    }
    // The whole span is used: the shortest reach stops at `low` and the longest runs to the frame, so the
    // outline has deep bays and long arms, never a ring.
    float wLo=1e9f,wHi=-1e9f;
    for(int s=0;s<S;++s) { wLo=(std::min)(wLo,want[s]);wHi=(std::max)(wHi,want[s]); }
    const float bend=float(grandTune("NOVA_GRAND_BEND",75))*.01f;
    for(int s=0;s<S;++s) {
        const float w=wHi-wLo>.02f?(want[s]-wLo)/(wHi-wLo):.5f;
        const float out=low+(top-low)*std::pow(std::clamp(w,0.f,1.f),bend);
        net.reach[s]=std::clamp((std::min)(out,shore[s]),(std::min)(low,(std::max)(400.f,shore[s])),top);
    }
    // The wards: six wedges with seeded bounds, the kinds in the city's own order; then the High Ward
    // changes places with whichever wedge lies highest, and the Warrens with the lowest.
    int kinds[6]={WardNoble,WardArcane,WardMerchant,WardArtisan,WardCommons,WardWarrens};
    for(int i=5;i>0;--i) std::swap(kinds[i],kinds[mix(p.key,i,331)%unsigned(i+1)]);
    const double turn=unit(mix(p.key,7,331))*Pi2;
    double bound[7];
    for(int i=0;i<6;++i) bound[i]=turn+(i+(unit(mix(p.key,i,332))-.5)*.5)*Pi2/6.;
    bound[6]=bound[0]+Pi2;
    int wedge[S];float height[6]={0,0,0,0,0,0};int count[6]={0,0,0,0,0,0};
    for(int s=0;s<S;++s) {
        double a=(s+.5)*step;
        while(a<bound[0]) a+=Pi2;
        while(a>=bound[6]) a-=Pi2;
        int i=0;
        while(i<5 && a>=bound[i+1]) ++i;
        wedge[s]=i;height[i]+=rise[s];++count[i];
    }
    if(land) {
        int hi=0,lo=0;
        for(int i=0;i<6;++i) {
            if(count[i]) height[i]/=float(count[i]);
            if(height[i]>height[hi]) hi=i;
            if(height[i]<height[lo]) lo=i;
        }
        for(int i=0;i<6;++i) if(kinds[i]==WardNoble) { std::swap(kinds[i],kinds[hi]); break; }
        if(lo!=hi) for(int i=0;i<6;++i) if(kinds[i]==WardWarrens) { if(i!=hi) std::swap(kinds[i],kinds[lo]); break; }
    }
    for(int s=0;s<S;++s) net.ward[s]=(unsigned char)kinds[wedge[s]];
}
inline double ringSway(const TownPlan &p,int ring,double a) {
    constexpr double Pi2=6.283185307179586;
    return 9.*std::sin(3*a+unit(mix(p.key,ring,201))*Pi2)+5.*std::sin(7*a+unit(mix(p.key,ring,202))*Pi2);
}
// The old city's wall still stands, a dozen blocks inside the first ring avenue: blocks from its line.
inline float oldWallGap(const TownPlan &p,const Net &net,int u,int v) {
    if(net.ringR<=0) return 1e9f;
    const double r=std::hypot(double(u),double(v));
    if(r<236 || r>350) return 1e9f;
    const double a=std::atan2(double(v),double(u));
    const double line=(std::max)(254.,net.ringR+ringSway(p,0,a)-ringSway(p,0,net.ringA)-12.);
    return float(std::fabs(r-line));
}
inline void grandTrunks(const TownPlan &p,Net &net) {
    constexpr double Pi2=6.283185307179586;
    const int east=net.arm[1];
    if(east<0) return;
    auto sway=[&](int ring,double a) { return ringSway(p,ring,a); };
    const size_t mains=net.ways.size();
    int rings[2]={-1,-1};
    for(int k=0;k<2;++k) {
        const std::vector<Pt> arm=net.ways[size_t(east)].pts;
        int joint=-1;double best=1e9;
        // (Patch 711: the outer ring keeps seventy blocks inside the city's reach, wherever that pulls in.)
        const double target=k?(std::min)(double(GrandRing[k]),double(net.reachAt(0.))-70.):double(GrandRing[k]);
        for(size_t i=1;i+1<arm.size();++i) {
            const double d=std::fabs(std::hypot(double(arm[i].u),double(arm[i].v))-target);
            if(d<best){best=d;joint=int(i);}
        }
        if(joint<0 || best>12) continue;
        const double r0=std::hypot(double(arm[size_t(joint)].u),double(arm[size_t(joint)].v));
        const double a0=std::atan2(double(arm[size_t(joint)].v),double(arm[size_t(joint)].u));
        Way ring;ring.kind=1;ring.parent=east;ring.joint=joint;
        const int n=int(Pi2*GrandRing[k]/6.);
        addWayPoint(ring,arm[size_t(joint)].u,arm[size_t(joint)].v,5);
        for(int i=1;i<n;++i) {
            const double a=a0+Pi2*i/n;
            double r=r0+sway(k,a)-sway(k,a0);
            if(k) {
                // Ease from the joint's own radius to the ring's, then keep inside the reach.
                const double ease=(std::min)(1.,(std::min)(double(i),double(n-i))/24.);
                r=r0+(GrandRing[k]-r0)*ease+sway(k,a)-sway(k,a0);
                r=(std::min)(r,(1.-ease)*r0+ease*(double(net.reachAt(a))-70.));
            }
            addWayPoint(ring,std::cos(a)*r,std::sin(a)*r,5);
        }
        addWayPoint(ring,arm[size_t(joint)].u,arm[size_t(joint)].v,5);
        ring.join=east;ring.joinAt=joint;
        rings[k]=int(net.ways.size());
        net.ways.push_back(ring);
        if(k==0){net.ringR=r0;net.ringA=a0;}
    }
    if(rings[0]<0) return;
    // Patch 710: a quay along each bank of the river, from the first ring out toward the wall, so that the
    // outer city's houses front the water across a strip of green and its lakes have a shore to walk.
    if(townriver::flows(p)) for(int side:{-1,1}) for(int bank:{-1,1}) {
        const std::vector<Pt> ring=net.ways[size_t(rings[0])].pts;
        auto shore=[&](int u) {
            const townriver::Section s=townriver::section(p,u);
            return double(s.centre)+bank*(double(s.core)+townriver::Bank+17.);
        };
        int joint=-1;double best=1e9;
        for(size_t i=2;i+2<ring.size();++i) {
            if(ring[i].u*side<200) continue;
            const double d=std::fabs(ring[i].v-shore(ring[i].u));
            if(d<best){best=d;joint=int(i);}
        }
        if(joint<0 || best>8) continue;
        Way quay;quay.kind=1;quay.parent=rings[0];quay.joint=joint;
        addWayPoint(quay,ring[size_t(joint)].u,ring[size_t(joint)].v,4);
        for(int u=ring[size_t(joint)].u+side*6;u*side<=p.extent-80;u+=side*6) {
            const int v=int(std::lround(shore(u)));
            if(std::hypot(double(u),double(v))>net.reachAt(std::atan2(double(v),double(u)))-56) break;
            addWayPoint(quay,u,v,4);
        }
        if(quay.pts.size()<8) continue;
        quay.pts.back().half+=2;
        net.ways.push_back(quay);
    }
    int made=0;
    for(int k=0;k<16 && made<10;++k) {
        const double a=(k*22.5+11.25+(unit(mix(p.key,k,203))-.5)*9.)*Pi2/360.;
        const std::vector<Pt> ring=net.ways[size_t(rings[0])].pts;
        int joint=-1;double best=1e9;
        for(size_t i=2;i+2<ring.size();++i) {
            const double d=angleApart(a,std::atan2(double(ring[i].v),double(ring[i].u)));
            if(d<best){best=d;joint=int(i);}
        }
        if(joint<0) continue;
        const double a0=std::atan2(double(ring[size_t(joint)].v),double(ring[size_t(joint)].u));
        const double r0=std::hypot(double(ring[size_t(joint)].u),double(ring[size_t(joint)].v)),r1=double(net.reachAt(a0))-38;
        if(r1<r0+80) continue;
        const double amp=(unit(mix(p.key,k,204))-.5)*.14,phase=unit(mix(p.key,k,205))*Pi2;
        Way avenue;avenue.kind=1;avenue.parent=rings[0];avenue.joint=joint;
        addWayPoint(avenue,ring[size_t(joint)].u,ring[size_t(joint)].v,4);
        bool clear=true;
        for(double r=r0+6;clear;r+=6) {
            const double rr=(std::min)(r,r1),t=(rr-r0)/(r1-r0);
            const double b=a0+amp*std::sin(t*Pi2*.5)*std::sin(t*Pi2+phase);
            const int u=int(std::lround(std::cos(b)*rr)),v=int(std::lround(std::sin(b)*rr));
            if(civicLot(p,u,v,10)) clear=false;
            // An avenue keeps well off the main streets: it is there to open the ground between them.
            if(rr>r0+40) for(size_t w=0;w<mains && clear;++w) clear=lineDistance(net.ways[w],u,v)>=44.f;
            addWayPoint(avenue,u,v,4);
            if(rr>=r1) break;
        }
        if(!clear) continue;
        avenue.pts.back().half+=2; // a turning space under the wall
        net.ways.push_back(avenue);
        ++made;
    }
}
// The segments of the network so far, in 48-block cells, for a grand capital's many lanes (the plain
// search over every road serves the other towns exactly as it always has).
struct GrowIndex {
    static constexpr int Cell=48;
    int lo=0,cells=0;
    std::vector<std::vector<int>> grid;
    void start(int reach) { lo=-reach;cells=(2*reach)/Cell+2;grid.assign(size_t(cells)*size_t(cells),{}); }
    void add(const Net &net,int way) {
        const auto &pts=net.ways[size_t(way)].pts;
        for(size_t s=0;s+1<pts.size();++s) {
            const int u0=(std::min)(pts[s].u,pts[s+1].u),u1=(std::max)(pts[s].u,pts[s+1].u);
            const int v0=(std::min)(pts[s].v,pts[s+1].v),v1=(std::max)(pts[s].v,pts[s+1].v);
            for(int cu=(std::max)(0,(u0-lo)/Cell);cu<=(std::min)(cells-1,(u1-lo)/Cell);++cu)
                for(int cv=(std::max)(0,(v0-lo)/Cell);cv<=(std::min)(cells-1,(v1-lo)/Cell);++cv)
                    grid[size_t(cu)*size_t(cells)+size_t(cv)].push_back(way<<12|int(s));
        }
    }
    // The nearest road within 48 blocks of (u,v), as the plain search finds it: 1e9 when none is.
    float closest(const Net &net,double u,double v,int skip,int &other,int &otherAt) const {
        float best=1e9f;
        const int cu=(int(std::floor(u))-lo)/Cell,cv=(int(std::floor(v))-lo)/Cell;
        for(int a=cu-1;a<=cu+1;++a) for(int b=cv-1;b<=cv+1;++b) {
            if(a<0 || b<0 || a>=cells || b>=cells) continue;
            for(int packed:grid[size_t(a)*size_t(cells)+size_t(b)]) {
                const int w=packed>>12,i=packed&4095;
                if(w==skip) continue;
                const Pt &p0=net.ways[size_t(w)].pts[size_t(i)],&p1=net.ways[size_t(w)].pts[size_t(i)+1];
                const double du=p1.u-p0.u,dv=p1.v-p0.v,len=du*du+dv*dv;
                double t=len>0?((u-p0.u)*du+(v-p0.v)*dv)/len:0;
                t=t<0?0:t>1?1:t;
                const double eu=u-(p0.u+t*du),ev=v-(p0.v+t*dv);
                const float d=float(std::sqrt(eu*eu+ev*ev));
                if(d<best || (d==best && (w<other || (w==other && i<otherAt)))){best=d;other=w;otherAt=int(t<.5?i:i+1);}
            }
        }
        return best;
    }
};
inline Net buildNet(const TownPlan &p,const Links &links) {
    Net net;
    net.known=links.known;
    const unsigned k=p.key;
    const int tier=tierIndex(p);
    const int mainHalf[]={3,4,5,6,6};
    net.gates=planGates(p,links,mainHalf[tier]);
    int axisGate[4]={-1,-1,-1,-1};
    for(size_t g=0;g<net.gates.size();++g) if(net.gates[g].fixed) axisGate[net.gates[g].side]=int(g);
    const bool grand=grandCapital(p) && p.extent>=GrandExtent;
    if(grand) grandShape(p,links,net);
    // The four inner streets keep the old seven-block main street out of the square and past
    // the fixed civic lots. One with an axis gate runs on to it, bowing to one side beyond its
    // pin; the others end in a turning space short of the town's edge.
    // Patch 705: a capital's west street runs straight along the whole front of the citadel (the
    // King's Way) before it may bow.
    const int pins[4]={p.size==Capital?grandPrecinct(PrecinctCitadel).u0-10:-76,116,openMarketTown(p.size)?-34:(p.size==Capital?-(p.spacing+30):-(p.spacing/2+40)),66};
    for(int side=0;side<4;++side) {
        Way arm;arm.kind=0;arm.side=side;
        const bool alongU=side<2;
        const int sign=(side==0 || side==2)?-1:1;
        const int pin=magnitude(pins[side]);
        const bool through=axisGate[side]>=0;
        int inner=(std::min)((std::max)(pin,p.extent*72/100),p.extent-30);
        // (Patch 711: an inner street that ends inside a wide capital ends inside its reach.)
        if(grand) inner=(std::max)(pin+40,(std::min)(inner,int(net.reachAt(sideAngle(side)))-44));
        const int stop=through?p.extent-6:inner, out=through?p.extent+14:inner;
        const unsigned h=mix(k,side,11);
        const int free=stop-pin;
        double amp=0;
        if(free>24) {
            amp=(0.10+0.12*unit(h))*free;
            if(amp>24)amp=24;
            if(h&0x10000u)amp=-amp;
        }
        const double wobble=(unit(h>>7)-.5)*.7;
        for(int s=0;;s+=6) {
            const int axis=s<14?14:s;
            int along=axis>out?out:axis;
            double off=0;
            if(along>pin && along<stop && free>24) {
                const double t=double(along-pin)/double(free);
                off=amp*(std::sin(3.14159265*t)+wobble*std::sin(6.2831853*t));
            }
            const int taper=along-(pin>40?pin-20:20);
            const int half=taper<=0?7:taper>=12?mainHalf[tier]:7-(7-mainHalf[tier])*taper/12;
            const double a=sign*along;
            if(alongU) addWayPoint(arm,a,off,half); else addWayPoint(arm,off,a,half);
            if(along>=out) break;
        }
        if(through) {
            arm.gate=axisGate[side];
            net.gates[size_t(axisGate[side])].way=int(net.ways.size());
        } else if(!arm.pts.empty()) arm.pts.back().half+=2; // a turning space at its end
        net.arm[side]=int(net.ways.size());
        net.ways.push_back(arm);
    }
    // A main street out to every free gate. If none can be routed the gate stands on the
    // nearest axis instead, and that inner street runs on through it.
    for(size_t g=0;g<net.gates.size();++g) {
        auto &gate=net.gates[g];
        if(gate.fixed) continue;
        Way arm;
        if(routeArm(p,net,links,gate,mainHalf[tier],arm)) {
            arm.gate=int(g);gate.way=int(net.ways.size());
            net.ways.push_back(arm);
            continue;
        }
        const int side=nearestSide(std::atan2(double(gate.dv),double(gate.du)));
        gate.fixed=true;gate.side=side;gate.du=float(side==0?-1:side==1?1:0);gate.dv=float(side==2?-1:side==3?1:0);
        auto &spoke=net.ways[size_t(net.arm[side])];
        if(spoke.gate>=0) { gate.way=-2; continue; } // shares the axis gate already there
        const int sign=(side==0 || side==2)?-1:1;
        spoke.pts.back().half=(std::min)(spoke.pts.back().half,mainHalf[tier]); // no turning space now
        for(int along=(std::max)(magnitude(spoke.pts.back().u),magnitude(spoke.pts.back().v))+6;;along+=6) {
            const int a=(std::min)(along,p.extent+14);
            if(side<2) addWayPoint(spoke,sign*a,0,mainHalf[tier]); else addWayPoint(spoke,0,sign*a,mainHalf[tier]);
            if(a>=p.extent+14) break;
        }
        spoke.gate=int(g);gate.way=net.arm[side];
    }
    // Gates folded into an axis gate that was already there: hand their towns over.
    for(size_t g=0;g<net.gates.size();) {
        if(net.gates[g].way!=-2){++g;continue;}
        const int side=net.gates[g].side;
        const int into=net.ways[size_t(net.arm[side])].gate;
        for(const auto &t:net.gates[g].towns) net.gates[size_t(into)].towns.push_back(t);
        net.gates.erase(net.gates.begin()+std::ptrdiff_t(g));
        for(auto &w:net.ways) if(w.gate>int(g)) --w.gate;
    }
    // Patch 709: a grand capital's ring avenues and avenues, and an index of every road for its lanes.
    GrowIndex index;
    if(grand) {
        grandTrunks(p,net);
        index.start(p.extent+64);
        for(size_t w=0;w<net.ways.size();++w) index.add(net,int(w));
    }
    // Lanes off the main streets, then side lanes off the lanes in towns and up.
    const int laneTarget[]={1,3,5,8,grand?grandTune("NOVA_GRAND_LANES",420):12}, sideTarget[]={0,0,2,4,grand?grandTune("NOVA_GRAND_SIDES",520):6};
    const float grandApart=float(grandTune("NOVA_GRAND_APART",40));
    // A lane has left its parent once it is a full spacing clear of it: eight steps at a wide capital's spacing.
    const int clearSteps=grand?int(grandApart/5.f)+1:4;
    const int lenLow[]={40,50,60,70,80}, lenHigh[]={70,110,140,160,grand?230:200};
    const int laneHalf[]={2,3,3,3,3};
    auto inside=[&](double u,double v) {
        const int iu=int(std::lround(u)),iv=int(std::lround(v));
        if(grand) return std::hypot(u,v)<=double(net.reachAt(std::atan2(v,u)))-18.;
        return magnitude(iv)<=p.extent-18 && magnitude(iu)<=perimeter(p,iv)-18 &&
               std::hypot(u,v)<=p.extent-18;
    };
    auto grow=[&](int parent,int at,int sideSign,unsigned seed,int kind) {
        const Way &from=net.ways[size_t(parent)];
        if(at<1 || at+1>=int(from.pts.size())) return false;
        const auto &a=from.pts[size_t(at-1)],&b=from.pts[size_t(at+1)],&c=from.pts[size_t(at)];
        double tu=b.u-a.u,tv=b.v-a.v;const double tl=std::sqrt(tu*tu+tv*tv);
        if(tl<1) return false;
        tu/=tl;tv/=tl;
        // Leave at an angle, not square to the parent: lean toward the gate or the square.
        const double lean=(.18+.42*unit(seed))*((seed>>17)&1?1:-1);
        double heading=std::atan2(sideSign*tu,-sideSign*tv)+lean;
        double bend=(unit(seed>>5)-.5)*.16;
        const int length=(lenLow[tier]+int(unit(seed>>9)*(lenHigh[tier]-lenLow[tier])))/(kind==2?2:1);
        Way lane;lane.kind=kind;lane.parent=parent;lane.joint=at;
        const int half=kind==2?2:laneHalf[tier];
        double u=c.u+std::cos(heading)*(c.half+1),v=c.v+std::sin(heading)*(c.half+1);
        addWayPoint(lane,c.u,c.v,half);
        int run=0;
        for(int step=0;run<length;++step) {
            const unsigned n=mix(seed,step,77);
            heading+=bend+(unit(n)-.5)*.12;
            const double nu=u+std::cos(heading)*6,nv=v+std::sin(heading)*6;
            if(!inside(nu,nv) || civicLot(p,int(std::lround(nu)),int(std::lround(nv)),half+4)) break;
            // Keep room for a row of lots on each side; meet a road that comes too close.
            int other=-1,otherAt=0;float closest=1e9f;
            if(grand) closest=index.closest(net,nu,nv,step<clearSteps?parent:-1,other,otherAt);
            else for(size_t w=0;w<net.ways.size();++w) {
                if(int(w)==parent && step<4) continue;
                int i=0;const float d=lineDistance(net.ways[w],nu,nv,&i);
                if(d<closest){closest=d;other=int(w);otherAt=i;}
            }
            // (Patch 709: a wide capital's lanes are that many that each keeps a full row of lots clear on both sides.)
            if(closest<(grand?grandApart:26.f)) {
                if(closest<(grand?grandApart*.55f:16.f) && run>=30 && other>=0) {
                    addWayPoint(lane,u,v,half);
                    const auto &q=net.ways[size_t(other)].pts[size_t(otherAt)];
                    addWayPoint(lane,q.u,q.v,half);
                    lane.join=other;lane.joinAt=otherAt;run+=6;
                }
                break;
            }
            addWayPoint(lane,u,v,half);
            u=nu;v=nv;run+=6;
        }
        if(lane.join<0) addWayPoint(lane,u,v,half+(kind==2?1:2)); // a turning space at the end
        if(run<28 || lane.pts.size()<5) return false;
        net.ways.push_back(lane);
        if(grand) index.add(net,int(net.ways.size())-1);
        return true;
    };
    struct Branch { int way,at,side; unsigned order; };
    std::vector<Branch> branches;
    const size_t mains=net.ways.size();
    for(size_t w=0;w<mains;++w) {
        const auto &arm=net.ways[w];
        const int tag=w<4?arm.side:int(w)*7+101;
        // A main street that shares its inner stretch with a spoke branches only past the fork.
        size_t first=3;
        if(w>=4 && arm.kind==0) {
            const auto &sp=net.ways[size_t(net.arm[arm.side])].pts;
            while(first<arm.pts.size() && first<sp.size() && arm.pts[first].u==sp[first].u && arm.pts[first].v==sp[first].v) ++first;
            first+=2;
        }
        for(int i=int(first);i+3<int(arm.pts.size());i+=3+int(mix(k,tag,i)%2u))
            for(int s:{-1,1}) branches.push_back({int(w),i,s,mix(k,tag*97+i,s)});
    }
    std::sort(branches.begin(),branches.end(),[](const Branch &a,const Branch &b){
        return a.order!=b.order?a.order<b.order:a.way!=b.way?a.way<b.way:a.at!=b.at?a.at<b.at:a.side<b.side;});
    int lanes=0;
    for(const auto &b:branches) {
        if(lanes>=laneTarget[tier]) break;
        if(grow(b.way,b.at,b.side,b.order,1)) ++lanes;
    }
    const size_t primary=net.ways.size();
    std::vector<Branch> twigs;
    for(size_t w=mains;w<primary;++w) {
        const auto &lane=net.ways[w];
        for(int i=2;i+2<int(lane.pts.size());i+=3)
            for(int s:{-1,1}) twigs.push_back({int(w),i,s,mix(k,int(w)*131+i,s+5)});
    }
    std::sort(twigs.begin(),twigs.end(),[](const Branch &a,const Branch &b){
        return a.order!=b.order?a.order<b.order:a.way!=b.way?a.way<b.way:a.at!=b.at?a.at<b.at:a.side<b.side;});
    int sides=0;
    for(const auto &b:twigs) {
        if(sides>=sideTarget[tier]) break;
        if(grow(b.way,b.at,b.side,b.order,2)) ++sides;
    }
    // Index every segment in the cells its widened bounding box touches.
    const int reach=p.extent+48;
    net.lo=-reach;net.cells=(2*reach)/Net::Cell+1;
    net.grid.assign(size_t(net.cells)*size_t(net.cells),{});
    for(size_t w=0;w<net.ways.size();++w) {
        const auto &pts=net.ways[w].pts;
        for(size_t s=0;s+1<pts.size();++s) {
            const int pad=(std::max)(pts[s].half,pts[s+1].half)+11;
            const int u0=(std::min)(pts[s].u,pts[s+1].u)-pad,u1=(std::max)(pts[s].u,pts[s+1].u)+pad;
            const int v0=(std::min)(pts[s].v,pts[s+1].v)-pad,v1=(std::max)(pts[s].v,pts[s+1].v)+pad;
            for(int cu=(std::max)(0,(u0-net.lo)/Net::Cell);cu<=(std::min)(net.cells-1,(u1-net.lo)/Net::Cell);++cu)
                for(int cv=(std::max)(0,(v0-net.lo)/Net::Cell);cv<=(std::min)(net.cells-1,(v1-net.lo)/Net::Cell);++cv)
                    net.grid[size_t(cu)*size_t(net.cells)+size_t(cv)].push_back(int(w)<<16|int(s));
        }
    }
    return net;
}

// One cached network per town. The last town used on this thread is kept without a lock,
// since street queries come column by column. A network built before the town's links were
// resolved (the plain four axis gates) is rebuilt as soon as they are.
template<class T> struct TownCache {
    std::mutex lock;
    std::map<TownId,std::shared_ptr<const T>> entries;
};
// Patch 731 (a crash on the way into a wide capital): these caches hand out references. lots() lays a town
// out from net(p) while the towers it weighs ask outline(p) and net(p) again; if another thread resolved the
// town's links in between, the network was rebuilt there and the one being read was freed under the reader.
// A plan this thread is given in place of another keeps the replaced one alive until sixteen more have gone.
template<class T> inline void handOver(std::shared_ptr<const T> &last,const std::shared_ptr<const T> &next) {
    thread_local std::vector<std::shared_ptr<const T>> kept;
    if(last && last!=next) { if(kept.size()>=16) kept.erase(kept.begin()); kept.push_back(last); }
    last=next;
}
inline const Net &net(const TownPlan &p) {
    thread_local TownId lastId{0,0,0,-1,0};
    thread_local std::shared_ptr<const Net> last;
    const auto id=townId(p);
    if(last && id==lastId && last->known) return *last;
    static TownCache<Net> cache;
    std::shared_ptr<const Net> found;
    {
        std::lock_guard<std::mutex> hold(cache.lock);
        auto it=cache.entries.find(id);
        if(it!=cache.entries.end()) found=it->second;
    }
    if(!found || !found->known) {
        const auto known=links(p);
        if(!found || known->known) {
            auto built=std::make_shared<const Net>(buildNet(p,*known));
            std::lock_guard<std::mutex> hold(cache.lock);
            if(cache.entries.size()>256) cache.entries.clear();
            auto &slot=cache.entries[id];
            if(!slot || (!slot->known && built->known)) slot=built;
            found=slot;
        }
    }
    handOver(last,found);lastId=id;
    return *last;
}
// The gate a cart road to the town centred at world (x,y) leaves by: the gate that carries that
// road, else the gate whose bearing is nearest.
inline int gateToward(const TownPlan &p,int x,int y) {
    const auto &n=net(p);
    if(n.gates.empty()) return -1;
    for(size_t g=0;g<n.gates.size();++g)
        for(const auto &t:n.gates[g].towns) if(t.first==x && t.second==y) return int(g);
    const int dx=x-p.cx,dy=y-p.cy;
    const double a=std::atan2(double(p.turn?dx:dy),double(p.turn?dy:dx));
    int best=0;double apart=1e9;
    for(size_t g=0;g<n.gates.size();++g) {
        const double d=angleApart(a,std::atan2(double(n.gates[g].dv),double(n.gates[g].du)));
        if(d<apart){apart=d;best=int(g);}
    }
    return best;
}
// A point of a gate's own frame: out blocks past the frame's edge (the town's extent) along
// the gate's direction, across to its left. Axis gates give gatePoint(side,extent+out,across)
// up to the sign of across on the -u and +v sides.
inline Pt gateFrame(const TownPlan &p,const Gate &g,int out,int across) {
    const double r=p.extent+out;
    return {int(std::lround(g.du*r-g.dv*across)),int(std::lround(g.dv*r+g.du*across)),0};
}


// ---- Town outline --------------------------------------------------------------------
// The edge of a revision-7 town is traced round what is actually built, not the square of its
// frame: every lane (with room for its lots), the main streets up to their last lots and the
// civic lots are gathered in 48 angular sectors as a hull, which is softened so it bulges round
// the built quarters and pulls in where nothing stands. A walled town raises its wall on this
// line, with a gate wherever a main street runs out through it (one per road direction) and
// towers flanking each gate and on the outline's bulges; an open town has its timber gate arch
// there. The town ground blends into the country from the same line (settlementBlend), so no
// square pad is cut into the land. Pure function of the plan and its links, cached per town.
struct Outline {
    static constexpr int Sectors=48;
    float r[Sectors]={};
    struct Gate { float u=0,v=0,du=1,dv=0; int half=4; bool valid=false; };
    std::vector<Gate> gates;  // by Net::gates index
    std::vector<std::pair<float,float>> towers;
    bool known=false;
    float radius(double angle) const {
        double t=angle/(2*3.14159265358979)*Sectors;
        t-=std::floor(t/Sectors)*Sectors;
        const int a=int(t)%Sectors,b=(a+1)%Sectors;const float f=float(t-std::floor(t));
        return r[a]*(1-f)+r[b]*f;
    }
    float radiusAt(float u,float v) const { return radius(std::atan2(double(v),double(u))); }
};
inline Outline buildOutline(const TownPlan &p) {
    Outline o;
    constexpr int S=Outline::Sectors;
    const double step=2*3.14159265358979/S;
    auto add=[&](double u,double v,double margin) {
        const double rho=std::sqrt(u*u+v*v)+margin;
        const double a=std::atan2(v,u);
        int s=int(std::floor(a/step));
        for(int k=-4;k<=4;++k) {
            const double c=std::cos((a-(s+k+.5)*step));
            if(c<=0) continue;
            float &slot=o.r[((s+k)%S+S)%S];
            slot=(std::max)(slot,float(rho*c));
        }
    };
    const auto &n=net(p);
    o.known=n.known;
    const bool shaped=grandCapital(p) && p.extent>=GrandExtent;
    for(const auto &w:n.ways) for(const auto &q:w.pts) {
        const double away=std::hypot(double(q.u),double(q.v));
        if(w.kind==0 && away>p.extent-20) continue;
        // (Patch 711: a wide capital's main streets run on past its wall to the frame; the wall keeps to its reach.)
        if(shaped && w.kind==0 && away>double(n.reachAt(std::atan2(double(q.v),double(q.u))))-20.) continue;
        add(q.u,q.v,w.kind==0?24:30);
    }
    auto box=[&](int u0,int v0,int u1,int v1){add(u0,v0,12);add(u1,v0,12);add(u0,v1,12);add(u1,v1,12);};
    box(-27,-25,27,25);box(8,0,111,62);box(townGuildU-10,townGuildV-9,-5,townGuildV+9);
    if(p.size==TradingVillage) box(-71,-29,-43,-7);
    if(openMarketTown(p.size)) box(-p.spacing/2-22,p.spacing/2-26,-p.spacing/2+22,p.spacing/2+26);
    if(grandCapital(p)) for(int i=0;i<PrecinctCount;++i){const Precinct q=grandPrecinct(i);box(q.u0,q.v0,q.u1,q.v1);}
    if(startingCapital(p)) box(47-18,-innerExtent(p)+62-16,47+18,-innerExtent(p)+62+16);
    // (Patch 711: the hull above bridges any bay narrower than a sixth of the round, which made every wide
    // capital an egg. Its wall keeps to the land's reach instead, a lane's width outside the last houses.)
    if(shaped) for(int s=0;s<S;++s) o.r[s]=(std::min)(o.r[s],n.reachAt((s+.5)*step)+14.f);
    // Soften: two passes of a three-sector average, with a seeded swell of up to 6 blocks.
    for(int pass=0;pass<2;++pass) {
        float t[S];
        for(int s=0;s<S;++s) t[s]=(o.r[(s+S-1)%S]+2*o.r[s]+o.r[(s+1)%S])/4.f;
        for(int s=0;s<S;++s) o.r[s]=(std::max)(t[s],o.r[s]*.92f);
    }
    const float low=float(p.extent)*.45f,high=float(p.extent-4);
    for(int s=0;s<S;++s) {
        o.r[s]+=6.f*unit(mix(p.key,s/3,91))-2.f;
        if(shaped) o.r[s]=(std::min)(o.r[s],n.reachAt((s+.5)*step)+26.f);
        o.r[s]=std::clamp(o.r[s],low,high);
    }
    // Gates: where each gate's main street first crosses the line, with its direction there.
    o.gates.resize(n.gates.size());
    for(size_t gi=0;gi<n.gates.size();++gi) {
        const int way=n.gates[gi].way;
        if(way<0) continue;
        const auto &pts=n.ways[size_t(way)].pts;
        for(size_t i=0;i+1<pts.size();++i) {
            const auto &a=pts[i],&b=pts[i+1];
            const float ra=std::hypot(float(a.u),float(a.v))-o.radiusAt(float(a.u),float(a.v));
            const float rb=std::hypot(float(b.u),float(b.v))-o.radiusAt(float(b.u),float(b.v));
            if(ra<0 && rb>=0) {
                const float t=ra/(ra-rb);
                auto &g=o.gates[gi];
                g.u=a.u+(b.u-a.u)*t;g.v=a.v+(b.v-a.v)*t;
                const float du=float(b.u-a.u),dv=float(b.v-a.v),l=std::hypot(du,dv);
                g.du=l>0?du/l:1;g.dv=l>0?dv/l:0;g.half=(std::max)(a.half,b.half);g.valid=true;
                // Flanking towers either side of the gateway.
                for(int s:{-1,1}) o.towers.push_back({g.u-g.dv*s*float(g.half+8),g.v+g.du*s*float(g.half+8)});
                break;
            }
        }
    }
    // Towers on the outline's bulges (its local outermost turns), kept apart from the gates.
    // (Patch 709: a grand capital's wall is five thousand blocks round: a tower in every sector of it.)
    const bool everySector=grandCapital(p) && p.extent>=GrandExtent;
    for(int s=0;s<S;++s) {
        const float here=o.r[s];
        if(!everySector && (here<o.r[(s+S-1)%S] || here<o.r[(s+1)%S] || here<o.r[(s+S-2)%S] || here<o.r[(s+2)%S])) continue;
        const double a=(s+.5)*step;
        const float u=float(std::cos(a)*here),v=float(std::sin(a)*here);
        bool clear=true;
        for(const auto &t:o.towers) clear=clear && std::hypot(t.first-u,t.second-v)>30.f;
        if(clear) o.towers.push_back({u,v});
    }
    return o;
}
inline const Outline &outline(const TownPlan &p) {
    thread_local TownId lastId{0,0,0,-1,0};
    thread_local std::shared_ptr<const Outline> last;
    const auto id=townId(p);
    if(last && id==lastId && last->known) return *last;
    static TownCache<Outline> cache;
    std::shared_ptr<const Outline> found;
    {
        std::lock_guard<std::mutex> hold(cache.lock);
        auto it=cache.entries.find(id);
        if(it!=cache.entries.end()) found=it->second;
    }
    if(!found || (!found->known && net(p).known)) {
        auto built=std::make_shared<const Outline>(buildOutline(p));
        std::lock_guard<std::mutex> hold(cache.lock);
        if(cache.entries.size()>256) cache.entries.clear();
        auto &slot=cache.entries[id];
        if(!slot || (!slot->known && built->known)) slot=built;
        found=slot;
    }
    handOver(last,found);lastId=id;
    return *last;
}
// Signed distance outside the town's outline (negative inside).
inline float outside(const TownPlan &p,int u,int v) {
    const auto &o=outline(p);
    return std::hypot(float(u),float(v))-o.radiusAt(float(u),float(v));
}
// The nearest gate: along its road (signed, outward) and across it.
inline bool nearGate(const TownPlan &p,int u,int v,float &along,float &across,int &half) {
    const auto &o=outline(p);
    float best=1e9f;bool found=false;
    for(const auto &g:o.gates) {
        if(!g.valid) continue;
        const float du=u-g.u,dv=v-g.v,d=std::hypot(du,dv);
        if(d>=best) continue;
        best=d;found=true;half=g.half;
        along=du*g.du+dv*g.dv;
        across=std::fabs(-du*g.dv+dv*g.du);
        // Outward: the arm runs away from the square at its gate.
        if(g.u*g.du+g.v*g.dv<0) along=-along;
    }
    return found;
}
inline float oldWallGap(const TownPlan &p,int u,int v) {
    if(!(grandCapital(p) && p.extent>=GrandExtent)) return 1e9f;
    const int span=magnitude(u)>magnitude(v)?magnitude(u):magnitude(v);
    if(span<160 || span>350) return 1e9f;
    return oldWallGap(p,net(p),u,v);
}
// The ward of a wide capital at plan (u,v): the Crown ward inside the old wall, the wedge's own outside it.
// Patch 731 (the player, 2026-12-09: "The districts, are fine, but they're too separated. There's obvious hard cut
// offs where they are. They need to blend and fade into each other"): the wedges met on straight lines out
// from the old wall, and every house on one side of a line was one ward's and every house on the other the
// next's. Where two wards meet, the line now wanders (a slow drift of up to eighty blocks either way, and a
// quicker one of thirty over it), so over a belt some hundred and fifty blocks wide the two wards' houses
// and paving stand among one another in patches that thin out to either side. Well inside a ward nothing
// changes. Pure function of the plan.
inline float wardDrift(const TownPlan &p,int u,int v) {
    auto lattice=[&](int cell,int salt) {
        const float fu=float(u)/float(cell),fv=float(v)/float(cell);
        const int iu=int(std::floor(fu)),iv=int(std::floor(fv));
        float tu=fu-float(iu),tv=fv-float(iv);
        tu=tu*tu*(3.f-2.f*tu);tv=tv*tv*(3.f-2.f*tv);
        auto at=[&](int a,int b){return unit(mix(p.key^0x77617264u,a*7919+salt,b))*2.f-1.f;};
        return (at(iu,iv)*(1-tu)+at(iu+1,iv)*tu)*(1-tv)+(at(iu,iv+1)*(1-tu)+at(iu+1,iv+1)*tu)*tv;
    };
    return 80.f*lattice(72,1)+30.f*lattice(22,2);
}
inline int wardAt(const TownPlan &p,const Net &n,int u,int v) {
    const double r=std::hypot(double(u),double(v));
    double a=std::atan2(double(v),double(u));
    const double line=n.ringR>0?(std::max)(254.,n.ringR+ringSway(p,0,a)-ringSway(p,0,n.ringA)-12.):300.;
    if(r<line) return WardCrown;
    a+=double(wardDrift(p,u,v))/(std::max)(r,260.);
    return n.ward[n.sector(a)];
}
inline int wardAt(const TownPlan &p,int u,int v) {
    if(!(grandCapital(p) && p.extent>=GrandExtent)) return WardNone;
    thread_local TownId lastId{0,0,0,-1,0};
    thread_local int lastU=0,lastV=0,last=WardNone;
    const auto id=townId(p);
    if(id==lastId && u==lastU && v==lastV) return last;
    last=wardAt(p,net(p),u,v);lastId=id;lastU=u;lastV=v;
    return last;
}
inline float towerDistance(const TownPlan &p,int u,int v) {
    float best=1e9f;
    for(const auto &t:outline(p).towers) best=(std::min)(best,std::hypot(t.first-u,t.second-v));
    return best;
}

// ---- Town ground ---------------------------------------------------------------------
// The bare terrain sampler (World::terrainProfile without this town's pad). World::generateZone
// publishes it for its thread with a GroundScope; it reports false where the column's region is
// not loaded. The lattice is built only from a complete survey, so every zone of the town (and
// the client and the host) reads the same ground; without one the town reads level, uncached.
using Sampler=bool(*)(void *context,int x,int y,float &height);
struct GroundSource { Sampler sample=nullptr; void *context=nullptr; };
inline GroundSource &groundSource() { thread_local GroundSource source; return source; }
struct GroundScope {
    GroundSource saved;
    GroundScope(void *context,Sampler sample):saved(groundSource()) { groundSource()={sample,context}; }
    ~GroundScope() { groundSource()=saved; }
    GroundScope(const GroundScope &)=delete; GroundScope &operator=(const GroundScope &)=delete;
};
// Set while the lattice samples the bare terrain, so terrainProfile skips the town blend.
inline bool &bareTerrain() { thread_local bool bare=false; return bare; }

struct Ground {
    int lo=0,n=0;
    bool complete=false;
    static constexpr int Cell=12;
    std::vector<float> lift; // blocks above the public floor, at lattice nodes
    float at(int u,int v) const {
        if(n<2) return 0.f;
        float fu=float(u-lo)/Cell,fv=float(v-lo)/Cell;
        fu=fu<0?0:fu>n-1.001f?n-1.001f:fu;fv=fv<0?0:fv>n-1.001f?n-1.001f:fv;
        const int iu=int(fu),iv=int(fv);const float tu=fu-iu,tv=fv-iv;
        auto L=[&](int a,int b){return lift[size_t(a)*size_t(n)+size_t(b)];};
        return (L(iu,iv)*(1-tu)+L(iu+1,iv)*tu)*(1-tv)+(L(iu,iv+1)*(1-tu)+L(iu+1,iv+1)*tu)*tv;
    }
};
// Level on the square, the ward quarter, the guild and the other civic lots, and across a
// city's canal; full relief from 36 blocks out. Every box reaches one lattice cell past its
// lot, so bilinear reads inside the lot only meet level nodes and the lot is truly flat
// (its stalls, doors, lane and furniture all stand on one floor).
inline float levelShare(const TownPlan &p,int u,int v) {
    float share=1.f;
    constexpr int Pad=Ground::Cell;
    // 2.2.39: a hamlet or village lets the hillside back in sooner (24 blocks), so the small
    // places no longer read flat; market towns and up keep the 36-block skirt.
    const float ramp=tierIndex(p)<=1?24.f:36.f;
    auto box=[&](int u0,int v0,int u1,int v1) {
        u0-=Pad;v0-=Pad;u1+=Pad;v1+=Pad;
        const int du=(std::max)((std::max)(u0-u,u-u1),0),dv=(std::max)((std::max)(v0-v,v-v1),0);
        const float d=float((std::max)(du,dv));
        const float t=d>=ramp?1.f:d/ramp;
        share=(std::min)(share,t*t*(3.f-2.f*t));
    };
    box(-27,-25,27,25);                                   // square
    box(8,0,111,62);                                      // ward quarter (lane, inn, forge, stable)
    // 2.2.39 (the player: street slopes went "a random direction instead of following the hillside"):
    // the gates are no longer pinned to the public floor. A main street now climbs or falls with
    // the hill all the way out; each gate and its road foot stand level at their own height
    // (gateFlats in buildGround), and the cart road and apron read that height (terraceAt).
    box(townGuildU-10,townGuildV-9,-5,townGuildV+9);
    if(p.size==TradingVillage) box(-71,-29,-43,-7);
    if(openMarketTown(p.size)) box(-p.spacing/2-22,p.spacing/2-26,-p.spacing/2+22,p.spacing/2+26);
    if(grandCapital(p)) for(int i=0;i<PrecinctCount;++i){const Precinct q=grandPrecinct(i);box(q.u0,q.v0,q.u1,q.v1);}
    if(startingCapital(p)) box(47-28,-innerExtent(p)+62-24,47+28,-innerExtent(p)+62+24);
    if(!openMarketTown(p.size)) {
        const int w=-p.spacing/2;
        if(p.size==Capital) { if(!townriver::dry(p)) box(-p.extent-48,w-63,p.extent+48,w+28); }
        else box(-p.extent-48,w-22,p.extent+48,w+22);
    }
    return share;
}
inline Ground buildGround(const TownPlan &p) {
    Ground g;
    const auto &source=groundSource();
    if(!source.sample) return g;
    const int reach=p.extent+60;
    g.n=(2*reach)/Ground::Cell+2;g.lo=-reach;
    const size_t count=size_t(g.n)*size_t(g.n);
    std::vector<float> raw(count);
    auto world=[&](int u,int v,int &x,int &y){x=p.cx+(p.turn?v:u);y=p.cy+(p.turn?u:v);};
    struct Bare { Bare(){bareTerrain()=true;} ~Bare(){bareTerrain()=false;} } bare;
    for(int i=0;i<g.n;++i) for(int j=0;j<g.n;++j) {
        int x,y;world(g.lo+i*Ground::Cell,g.lo+j*Ground::Cell,x,y);
        if(!source.sample(source.context,x,y,raw[size_t(i)*size_t(g.n)+size_t(j)])) return Ground{};
    }
    float centre=0.f;int centres=0;
    for(int du=-12;du<=12;du+=12) for(int dv=-12;dv<=12;dv+=12) {
        int x,y;world(du,dv,x,y);float h=0.f;
        if(!source.sample(source.context,x,y,h)) return Ground{};
        centre+=h;++centres;
    }
    centre/=float(centres);
    // Two box passes leave the hillside and take out single knolls and pits.
    std::vector<float> smooth(count);
    for(int pass=0;pass<2;++pass) {
        for(int i=0;i<g.n;++i) for(int j=0;j<g.n;++j) {
            float sum=0;int c=0;
            for(int a=-1;a<=1;++a) for(int b=-1;b<=1;++b) {
                const int ii=i+a,jj=j+b;
                if(ii<0 || jj<0 || ii>=g.n || jj>=g.n) continue;
                sum+=raw[size_t(ii)*size_t(g.n)+size_t(jj)];++c;
            }
            smooth[size_t(i)*size_t(g.n)+size_t(j)]=sum/float(c);
        }
        raw.swap(smooth);
    }
    // Small places sit lower in their ground; seats climb a whole hillside.
    const int tier=tierIndex(p);
    // 2.2.39: hamlets and villages keep more of their hill (were 8/6 and 13/9).
    const float up[]={11.f,15.f,17.f,21.f,26.f}, down[]={8.f,10.f,11.f,13.f,15.f};
    g.lift.assign(count,0.f);
    for(int i=0;i<g.n;++i) for(int j=0;j<g.n;++j) {
        float r=raw[size_t(i)*size_t(g.n)+size_t(j)]-centre;
        if(r!=r) r=0.f;
        // (Patch 709: a wide capital is three times as far across and keeps more of the land's rise and fall.)
        const bool wide=p.size==Capital && p.extent>=GrandExtent;
        const float cap=wide?(r>0?38.f:20.f):r>0?up[tier]:down[tier];
        r=r*cap/(cap+std::fabs(r)*.6f);            // soft cap, near-linear for small rises
        if(r>cap) r=cap;
        if(r<-cap) r=-cap;
        g.lift[size_t(i)*size_t(g.n)+size_t(j)]=r*levelShare(p,g.lo+i*Ground::Cell,g.lo+j*Ground::Cell);
    }
    // Patch 731 (the player, 2026-12-09: "the further you get towards the center, the higher in elevation everything
    // is. So it feels more huge and grand"): a wide capital's old city (everything inside the first ring
    // avenue) is a level height, grandRise() blocks over the ground at the outer wall, and the outer wards
    // come down from it to the wall in two broad terraces with a slope between. The seat's record keeps
    // the height of the old city (World::generateRegion raises it by the same), so the ground at the wall
    // is the country's own again. The slopes are walkable: the pass below holds every fall to 1 in 6, and
    // where the wall stands near (a river's bank, a hill's foot) the city ends on a bluff over it.
    if(p.size==Capital && p.extent>=GrandExtent && grandRise()>0) {
        const auto &wall=outline(p);
        auto ease=[](float x){x=x<0.f?0.f:x>1.f?1.f:x;return x*x*(3.f-2.f*x);};
        constexpr float Top=336.f;
        for(int i=0;i<g.n;++i) for(int j=0;j<g.n;++j) {
            const float u=float(g.lo+i*Ground::Cell),v=float(g.lo+j*Ground::Cell),d=std::hypot(u,v);
            if(d<=Top) continue;
            const float span=(std::max)(60.f,wall.radiusAt(u,v)-24.f-Top),t=(d-Top)/span;
            g.lift[size_t(i)*size_t(g.n)+size_t(j)]-=float(grandRise())*(.5f*ease((t-.04f)/.30f)+.5f*ease((t-.56f)/.30f));
        }
    }
    // A walkable hillside. Rises are held under cones from every lower node and hollows
    // under cones from every higher one, at most 2 blocks per lattice step (1:6), so the
    // level core stays level, every street becomes a gentle run of single steps and a
    // house pad never stands more than a block or two off the ground around it.
    constexpr float Step=2.f;
    std::vector<float> rise(count),fall(count);
    for(size_t i=0;i<count;++i){rise[i]=(std::max)(g.lift[i],0.f);fall[i]=(std::min)(g.lift[i],0.f);}
    auto envelope=[&](std::vector<float> &h,bool lower) {
        for(int sweep=0;sweep<8;++sweep) {
            bool changed=false;
            for(int dir=0;dir<2;++dir) for(int a=0;a<g.n;++a) for(int b=0;b<g.n;++b) {
                const int i=dir?g.n-1-a:a,j=dir?g.n-1-b:b;
                float &x=h[size_t(i)*size_t(g.n)+size_t(j)];
                for(int da=-1;da<=1;++da) for(int db=-1;db<=1;++db) {
                    const int ii=i+da,jj=j+db;
                    if((!da && !db) || ii<0 || jj<0 || ii>=g.n || jj>=g.n) continue;
                    const float n=h[size_t(ii)*size_t(g.n)+size_t(jj)],d=Step*((da && db)?1.41f:1.f);
                    if(lower && x>n+d){x=n+d;changed=true;}
                    if(!lower && x<n-d){x=n-d;changed=true;}
                }
            }
            if(!changed) break;
        }
    };
    envelope(rise,true);
    envelope(fall,false);
    for(size_t i=0;i<count;++i) g.lift[i]=rise[i]+fall[i];
    // 2.2.39: every gate arch and every road foot stands level at the hillside's own height there
    // (no longer the public floor): nodes within 30 blocks take that height, easing back into the
    // hill by 54, so the arch, its towers and the 24-block cart apron sit on one floor while the
    // street between them follows the slope.
    {
        struct Flat { float u,v,h; };
        std::vector<Flat> flats;
        const auto &o=outline(p);
        const auto &gates=net(p).gates;
        // One height per gate, the hillside's at the gate arch (at the road foot where the street
        // has no arch), for the arch and the apron alike, so the two never meet at a step.
        for(size_t gi=0;gi<gates.size();++gi) {
            const Pt e=gateFrame(p,gates[gi],0,0);
            const Pt a=gateFrame(p,gates[gi],12,0);
            const bool arch=gi<o.gates.size() && o.gates[gi].valid;
            float h=arch?g.at(int(std::lround(o.gates[gi].u)),int(std::lround(o.gates[gi].v))):g.at(e.u,e.v);
            // A gate whose arch stands against a level civic lot (a city's canal band) keeps the
            // public floor, as every gate did before.
            if(arch) for(int a=-24;a<=24 && h!=0.f;a+=12) for(int b=-24;b<=24;b+=12)
                if(levelShare(p,int(std::lround(o.gates[gi].u))+a,int(std::lround(o.gates[gi].v))+b)<=0.f){h=0.f;break;}
            if(arch) flats.push_back({o.gates[gi].u,o.gates[gi].v,h});
            flats.push_back({float(a.u),float(a.v),h});
        }
        if(!flats.empty()) {
            std::vector<float> fixed=g.lift;
            for(int i=0;i<g.n;++i) for(int j=0;j<g.n;++j) {
                const float u=float(g.lo+i*Ground::Cell),v=float(g.lo+j*Ground::Cell);
                float best=1e9f,h=0.f;
                for(const auto &f:flats){const float d=std::hypot(u-f.u,v-f.v);if(d<best){best=d;h=f.h;}}
                if(best>=54.f) continue;
                // The square, the ward and the civic lots stay exactly level (share 0 there); their
                // skirts take the gate's height like open ground.
                const float share=levelShare(p,int(u),int(v))>0.f?1.f:0.f;
                const float t=best<=30.f?0.f:(best-30.f)/24.f,w=1.f-(1.f-t*t*(3.f-2.f*t))*share;
                float &x=fixed[size_t(i)*size_t(g.n)+size_t(j)];
                x=h*(1.f-w)+x*w;
            }
            g.lift.swap(fixed);
        }
    }
    g.complete=true;
    return g;
}
inline const Ground &ground(const TownPlan &p) {
    thread_local TownId lastId{0,0,0,-1,0};
    thread_local std::shared_ptr<const Ground> last;
    const auto id=townId(p);
    if(last && id==lastId) return *last;
    static std::mutex lock;
    static std::map<TownId,std::shared_ptr<const Ground>> cache;
    std::shared_ptr<const Ground> found;
    {
        std::lock_guard<std::mutex> hold(lock);
        auto it=cache.find(id);
        if(it!=cache.end()) found=it->second;
    }
    if(!found) {
        static const Ground level;
        if(!groundSource().sample || bareTerrain()) return level; // no terrain yet: level, and not cached
        // Its gate pads come from the town's links; without them nothing is cached.
        // Patch 722: asked before the lattice is sampled, not after. A region's country survey reads
        // the town's height before its neighbours' records exist, so the links are unknown, and each of
        // those hundreds of reads sampled a whole capital's ground only to throw it away: a guest (who
        // has no saved survey) sat on "Please wait" for minutes, and a new world's first load was slow.
        if(!net(p).known) return level;
        auto built=std::make_shared<const Ground>(buildGround(p));
        if(!built->complete) return level;
        std::lock_guard<std::mutex> hold(lock);
        if(cache.size()>256) cache.clear();
        found=cache.emplace(id,built).first->second;
    }
    handOver(last,found);lastId=id;
    return *last;
}
inline int lift(const TownPlan &p,int u,int v) {
    return int(std::floor(ground(p).at(u,v)+.5f));
}
}
