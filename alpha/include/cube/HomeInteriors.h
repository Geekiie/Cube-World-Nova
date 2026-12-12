#pragma once
// 2.2.9 house interiors (the player, 2.2.8: "Please stop making all houses inside just feel like boxes
// with people standing inside and some stuff along the walls. Make them look like properly
// designed buildings." and #70: "All buildings are multiple stories tall, but they're only 1
// floor."). A revision-7 home (TradeShells.h home(): cottages, townhouses, farmhouses and the
// bakery and stable lots that do not trade) is laid out as a building inside its shell:
//
//   Rooms        an entry and living room across the front behind the door, a kitchen in the
//                back corner where the side stack stands (a bakery lot's oven), and on one storey
//                a bedroom in the other back corner, each behind a partition with a framed
//                doorway. A small cottage keeps one room with a screened box bed; a stable-lot
//                home keeps a fenced byre with hay and a trough where the bedroom would be.
//   Storeys      a two-storey home's ground room is as tall as a shop's (boards at 8) and its
//                upper floor is a real floor: a straight stair two wide climbs the side wall
//                through an opening in the boards with a rail round it, and the bedrooms are
//                upstairs, split by a partition with a doorway where the house is wide enough.
//   Hearth       a stone chimney breast in front of the side stack, a fire in its mouth under an
//                oak mantel, its back sooted, flags before it; the stack smokes while supper cooks.
//   Groupings    a table under its lamp with stools round it on a rug; beds with their heads to
//                the wall, a bedside table with a candle and a chest at the foot; a worktop,
//                cupboard, barrel and sacks in the kitchen; a settle, a shelf with the
//                household's things, vases, a potted plant and something on the walls.
//   Households   the household's work (the resident's own trade: gardener, or fisher by the
//                swamp water; linen weaver; cooper), its people (an elder alone, a couple, a
//                family) and the town's tier (a hamlet plain, a city richer) choose the pieces;
//                the town's key chooses one rug palette and furniture timber for all its homes.
//
// Everything is a pure function of the plan, the lot and its seed (no rand()), so the client
// and the server build the same rooms. The voxels are laid by WollayWard.cpp layColumn over the
// shell; the objects, wares, plants and lamps by OrganicFrontage.inl (HomeFurnishing.inl) after
// every lot of the zone, appended after the zone's other objects. WollayResidents.cpp walks the
// household through the rooms to its table, its hearth and its bed (nodes, bed, seat, hearth).
//
// Frame: TradeShells.h's house frame (x along the front, y toward the street, front wall
// y==d, door |x|<=1 z1..5). Interior x -w+1..w-1, y -d+1..d-1, floor z==0.
#include "cube/TradeShells.h"
#include "cube/Item.h"
#include <algorithm>
#include <array>
#include <climits>
#include <cmath>
#include <utility>
#include <vector>

namespace cube::wollay::interiors {
using M=WardMaterial;
using shells::Family;

constexpr int UpperFloor=8;          // a two-storey home's upper boards: its ground room is z1..7, a shop's height
constexpr int Head=3;                // clear courses a traveller needs over where they stand
// 2.2.16: houses one column larger every way (OrganicTown.h buildLots): halfU up to 9, halfV up to 8.
constexpr int OX=10,OY=9,GX=2*OX+1,GY=2*OY+1,GZ=22;
constexpr unsigned char Keep=0xFF;

enum class Work { Farmer, Fisher, Weaver, Cooper };
enum class Kin { Elder, Couple, Household };
// Alpha furniture (OrganicFrontage maps these to the zone's StaticObject types).
enum Kind { Bed, BedTable, Chest, Table, Stool, Bench, Shelf, Cupboard, Barrel, Sack, Crate, OpenCrate, Vase, SpinningWheel, Loom, Desk };
enum FloraKind { PottedFlowers, PottedHerbs };

// A piece of furniture: its centre in the house frame (cell c spans [c,c+1)), the level it
// stands on (0 ground, 1 upper), its Alpha size (width, depth, height at rotation 0) and the way
// its working face looks (fx,fy in the frame), the cells it covers, and a variant (shelf and
// vase models).
struct Piece { int kind,variant; float x,y; int level; float sx,sy,sz; int fx,fy; int x0,y0,x1,y1; };
// z: blocks above the house floor (the grade).
struct Ware { int category,id,material; float x,y,z,length; };
struct Glow { float x,y,z,r,g,b,scale; };
struct Flora { int kind; float x,y,z,scale; };
// An indoor waypoint: a cell and the height a walker stands at there (1 on the ground floor);
// parent -1 is the doorstep outside the front door.
struct Node { int x,y,s,parent; };
struct Station { int node=-1,piece=-1,fx=0,fy=0; };

struct Layout {
    bool active=false;
    int w=0,d=0,e=0,low=0,L=0,R=0,B=0,F=0;
    Work work=Work::Farmer; Kin kin=Kin::Couple;
    std::array<unsigned char,GX*GY*GZ> vox{};
    std::vector<Piece> pieces;
    std::vector<Ware> wares;
    std::vector<Glow> glows;
    std::vector<Flora> flora;
    std::vector<Node> nodes;          // nodes[0] is the hall just inside the door
    Station bed,seat,hearth;
    int table=-1;
    int smokeX=0,smokeY=0,smokeZ=-1;  // the stack's mouth (frame cell, height above the floor)
    // For the probe and the walker: cells every walker must be able to reach.
    struct Need { int x,y,s; const char *what; };
    std::vector<Need> needs;
    // 2.2.16: each partition doorway (its first cell, the level, along x or y, the room its door
    // turns into); OrganicFrontage hangs a door in it (HouseDoors.h).
    struct Door { int x,y,level; bool alongX; int inX,inY; };
    std::vector<Door> doors;
    static int index(int x,int y,int z) { return (z*GY+(y+OY))*GX+(x+OX); }
    M at(int x,int y,int z,M shell) const {
        if(!active || x<-OX || x>OX || y<-OY || y>OY || z<0 || z>=GZ) return shell;
        const unsigned char v=vox[size_t(index(x,y,z))];
        return v==Keep ? shell : M(v);
    }
};

// The world position (blocks) of a point of the house frame, cell (a,b) centred at a+.5,b+.5, and
// the world direction of a frame direction. A house's frame turns with houseSpot and wardX/Y.
// World coordinates are ~2^23, beyond a float's half-block precision, so a position is the
// origin column (x0,y0) plus a small float offset.
struct Frame {
    int x0=0,y0=0;float exx=1,exy=0,eyx=0,eyy=1;
    Frame(const TownPlan &town,const WardHouse &h) {
        auto at=[&](int a,int b){ return houseSpot(h,{h.u+a,h.v+h.front*b}); };
        const auto o=at(0,0),ox=at(1,0),oy=at(0,1);
        x0=wardX(town,o);y0=wardY(town,o);
        exx=float(wardX(town,ox)-x0);exy=float(wardY(town,ox)-y0);
        eyx=float(wardX(town,oy)-x0);eyy=float(wardY(town,oy)-y0);
    }
    float ox(float fx,float fy) const { return .5f+exx*(fx-.5f)+eyx*(fy-.5f); }
    float oy(float fx,float fy) const { return .5f+exy*(fx-.5f)+eyy*(fy-.5f); }
    int cx(float fx,float fy) const { return x0+int(std::floor(ox(fx,fy))); }
    int cy(float fx,float fy) const { return y0+int(std::floor(oy(fx,fy))); }
    float dx(int fx,int fy) const { return exx*float(fx)+eyx*float(fy); }
    float dy(int fx,int fy) const { return exy*float(fx)+eyy*float(fy); }
};

// The homes that get rooms: every revision-7 home shell that is not a counter, or a bakery or
// stable that trades (those keep the shop interiors and the keeper's walk).
inline bool applies(const TownPlan &town,const WardHouse &h) {
    if(!organic::active(town) || h.shop>=0 || h.board>=0) return false;
    if(h.halfU<5 || h.halfV<4 || h.halfU>OX-1 || h.halfV>OY-1) return false;
    const Family f=shells::family(town,h);
    return f==Family::Home || f==Family::Townhouse || f==Family::Farmhouse;
}
// OrganicFrontage build: a two-storey home gets a shop-height ground room and an upper storey,
// but only where its straight stair fits (seven steps with a foot and a landing along the side
// wall: halfV 5 and up); a shallower house stays one storey, as it looks.
// 2.2.16 (the player: "All houses still feel super small and cramped because of the small space and low
// ceilings"): Alpha's camera rides about two blocks over the traveller's head, so every storey has
// at least six clear courses over its floor: the upper storey six (was four, with a tie beam at
// its plate leaving three), a single storey eight to ten (was six to eight).
constexpr int UpperClear=6;
inline void storeys(WardHouse &h,bool two) {
    if(two && h.halfV>=5) { h.lowEaves=(std::max)(h.eaves,UpperFloor); h.eaves=h.lowEaves+UpperClear; }
    else { h.lowEaves=0; h.eaves=(std::max)(h.eaves+2,8); }
}

namespace detail {
struct Cell { int x,y,s; };

struct Plan {
    const TownPlan &town; const WardHouse &h; Family fam; unsigned lot,seed; Layout &o;
    int w=0,d=0,e=0,low=0,L=0,R=0,B=0,F=0,top0=0;
    bool two=false,bakery=false,byre=false;
    settlement::Tier tier=settlement::HamletTier;
    std::array<unsigned char,GX*GY*GZ> shell{};
    std::array<unsigned char,GX*GY> furn[2]{},resv[2]{};
    std::array<int,GX*GY*2> seen{},from{};
    M rugA=M::Cloth1,rugB=M::Cloth2,rugC=M::Cloth3,timber=M::Wood,parting=M::Board;
    unsigned style=0;
    int hearthX=-99,hearthY=-99,bedAx=-99,bedAy=-99,bedLevel=0;
    std::vector<int> stools;

    Plan(const TownPlan &t,const WardHouse &hh,Family f,unsigned l,unsigned s,Layout &out)
        : town(t),h(hh),fam(f),lot(l),seed(s),o(out) {}

    static int cell(int x,int y) { return (y+OY)*GX+(x+OX); }
    M sh(int x,int y,int z) const {
        if(x<-OX || x>OX || y<-OY || y>OY || z<0 || z>=GZ) return M::Air;
        return M(shell[size_t(Layout::index(x,y,z))]);
    }
    M cur(int x,int y,int z) const { return o.at(x,y,z,sh(x,y,z)); }
    bool solid(int x,int y,int z) const { return z<0 || cur(x,y,z)!=M::Air; }
    void put(int x,int y,int z,M m) {
        if(x<-OX || x>OX || y<-OY || y>OY || z<0 || z>=GZ) return;
        o.vox[size_t(Layout::index(x,y,z))]=static_cast<unsigned char>(m);known=-1;
    }
    bool inside(int x,int y) const { return x>=L && x<=R && y>=B && y<=F; }
    int base(int level) const { return level ? low : 0; }
    int levelOf(int s) const { return two && s>low ? 1 : 0; }
    // A wall opening (window or door) of the shell.
    bool opening(int x,int y,int z) const { return sh(x,y,z)==M::Air; }
    bool clearAbove(int level,int x,int y) const {
        const int b=base(level);
        if(!solid(x,y,b)) return false;
        for(int z=b+1;z<=b+Head;++z) if(solid(x,y,z)) return false;
        return true;
    }
    bool free(int level,int x,int y) const {
        return inside(x,y) && !furn[level][size_t(cell(x,y))] && !resv[level][size_t(cell(x,y))] && clearAbove(level,x,y);
    }
    // Open floor a walker may cross (a reserved cell is kept clear for exactly that).
    bool walkable(int level,int x,int y) const {
        return inside(x,y) && !furn[level][size_t(cell(x,y))] && clearAbove(level,x,y);
    }
    bool freeRect(int level,int x0,int y0,int x1,int y1) const {
        for(int x=x0;x<=x1;++x) for(int y=y0;y<=y1;++y) if(!free(level,x,y)) return false;
        return true;
    }
    void markRect(int level,int x0,int y0,int x1,int y1) {
        for(int x=x0;x<=x1;++x) for(int y=y0;y<=y1;++y) if(inside(x,y)) furn[level][size_t(cell(x,y))]=1;
        known=-1;
    }
    void reserve(int level,int x,int y) { if(inside(x,y)) resv[level][size_t(cell(x,y))]=1; }
    void need(int level,int x,int y,const char *what) { if(inside(x,y)) { o.needs.push_back({x,y,base(level)+1,what});known=-1; } }
    int piece(int kind,int variant,int level,int x0,int y0,int x1,int y1,float sx,float sy,float sz,int fx,int fy) {
        o.pieces.push_back({kind,variant,(x0+x1+1)*.5f,(y0+y1+1)*.5f,level,sx,sy,sz,fx,fy,x0,y0,x1,y1});
        markRect(level,x0,y0,x1,y1);
        return int(o.pieces.size())-1;
    }
    // The lowest open course of a window in the outer wall behind a cell at the wall (one that
    // looks out: the stack or a neighbour's wall is not behind it), or INT_MAX.
    int windowFloor(int level,int x,int y) const {
        const int b=base(level);
        int best=INT_MAX;
        const int walls[4][2]={{x==L?-w:INT_MIN,y},{x==R?w:INT_MIN,y},{x,y==B?-d:INT_MIN},{x,y==F?d:INT_MIN}};
        for(const auto &c:walls) {
            if(c[0]==INT_MIN || c[1]==INT_MIN) continue;
            const int ox=c[0]+(c[0]-x),oy=c[1]+(c[1]-y);
            for(int z=b+1;z<=b+5 && z<best;++z)
                if(opening(c[0],c[1],z) && sh(ox,oy,z)==M::Air) { best=z;break; }
        }
        return best;
    }
    // A piece stands clear of a window behind it (no cupboard or shelf across the glass).
    bool underWindows(int level,int x0,int y0,int x1,int y1,float sz) const {
        const float top=float(base(level)+1)+sz;
        for(int x=x0;x<=x1;++x) for(int y=y0;y<=y1;++y) {
            const int zb=windowFloor(level,x,y);
            if(zb!=INT_MAX && top>float(zb)+.3f) return false;
        }
        return true;
    }
    int tryPiece(int kind,int variant,int level,int x0,int y0,int x1,int y1,float sx,float sy,float sz,int fx,int fy) {
        if(!freeRect(level,x0,y0,x1,y1) || !underWindows(level,x0,y0,x1,y1,sz)) return -1;
        return piece(kind,variant,level,x0,y0,x1,y1,sx,sy,sz,fx,fy);
    }
    void ware(int category,int id,float x,float y,float z,float length=.5f) { o.wares.push_back({category,id,0,x,y,z,length}); }
    void glow(float x,float y,float z,float r,float g,float b,float scale) { o.glows.push_back({x,y,z,r,g,b,scale}); }

    // ---- Reachability ----------------------------------------------------------------
    // A walker stands at height s in a column over a solid course with three clear courses
    // above it, and not on furniture standing on that floor; it climbs or drops one course a
    // step. The search starts in the hall just inside the door.
    bool stand(int x,int y,int s) const {
        if(!inside(x,y) || s<1 || s+Head>GZ) return false;
        if(!solid(x,y,s-1)) return false;
        for(int z=s;z<s+Head;++z) if(solid(x,y,z)) return false;
        const int lv=levelOf(s);
        if(s==base(lv)+1 && furn[lv][size_t(cell(x,y))]) return false;
        return true;
    }
    int key(int x,int y,int s) const { return levelOf(s)*GX*GY+cell(x,y); }
    void reach() {
        seen.fill(INT_MIN);from.fill(-1);
        if(!stand(0,F-1,1)) return;
        std::vector<int> q;q.reserve(GX*GY*2);
        seen[size_t(key(0,F-1,1))]=1;q.push_back(key(0,F-1,1));
        for(size_t i=0;i<q.size();++i) {
            const int k=q[i],c=k%(GX*GY),x=c%GX-OX,y=c/GX-OY,s=seen[size_t(k)];
            const int nb[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
            for(const auto &n:nb) {
                const int nx=x+n[0],ny=y+n[1];
                for(int t=s-1;t<=s+1;++t) {
                    if(!stand(nx,ny,t)) continue;
                    if(t>s && solid(x,y,s+Head)) continue;   // headroom to climb the step
                    if(t<s && solid(nx,ny,s+Head-1)) continue;
                    const int nk=key(nx,ny,t);
                    if(seen[size_t(nk)]!=INT_MIN) continue;
                    seen[size_t(nk)]=t;from[size_t(nk)]=k;q.push_back(nk);
                }
            }
        }
    }
    bool reached(int x,int y,int s) const { return inside(x,y) && seen[size_t(key(x,y,s))]==s; }
    int unmet() {
        reach();
        int n=0;
        for(const auto &q:o.needs) if(!reached(q.x,q.y,q.s)) n+=8;
        // Floor left walled off behind furniture counts too: no cut-off corners.
        for(int lv=0;lv<(two?2:1);++lv) for(int x=L;x<=R;++x) for(int y=B;y<=F;++y)
            if(stand(x,y,base(lv)+1) && !reached(x,y,base(lv)+1)) ++n;
        return n;
    }
    // Undo a grouping that would wall a room or a doorway off.
    struct Mark {
        size_t pieces,wares,glows,flora,needs,stools;
        std::array<unsigned char,GX*GY> furn0,furn1,resv0,resv1;
        std::array<unsigned char,GX*GY*GZ> vox;
    };
    void save(Mark &m) const {
        m.pieces=o.pieces.size();m.wares=o.wares.size();m.glows=o.glows.size();m.flora=o.flora.size();
        m.needs=o.needs.size();m.stools=stools.size();
        m.furn0=furn[0];m.furn1=furn[1];m.resv0=resv[0];m.resv1=resv[1];m.vox=o.vox;
    }
    void restore(const Mark &m) {
        o.pieces.resize(m.pieces);o.wares.resize(m.wares);o.glows.resize(m.glows);o.flora.resize(m.flora);
        o.needs.resize(m.needs);stools.resize(m.stools);
        furn[0]=m.furn0;furn[1]=m.furn1;resv[0]=m.resv0;resv[1]=m.resv1;o.vox=m.vox;
    }
    // Lay a piece (and whatever goes with it) only if every room stays reachable.
    template<class Fn> bool attempt(Fn &&fn) {
        Mark m;save(m);
        const int before=known>=0 ? known : unmet();
        if(fn()) {
            const int after=unmet();
            if(after<=before) { known=after;return true; }
        }
        restore(m);known=before;
        return false;
    }
    int known=-1;   // unmet() of the plan as it stands, while nothing has changed since

    // ---- Details -------------------------------------------------------------------------
    // A woven hanging on a solid wall above head height: cells (x0..x1, y) against wall row
    // wallY, or along a side wall (alongY: cells (x, y0..y1) against wall column wallX).
    bool hang(int x0,int y0,int x1,int y1,int wx,int wy,int z0,int z1,M a,M b2) {
        for(int x=x0;x<=x1;++x) for(int y=y0;y<=y1;++y) {
            if(!inside(x,y)) return false;
            for(int z=z0;z<=z1;++z) {
                const int ox=wx==INT_MIN?x:wx,oy=wy==INT_MIN?y:wy;
                if(opening(ox,oy,z) || solid(x,y,z)) return false;
            }
        }
        for(int x=x0;x<=x1;++x) for(int y=y0;y<=y1;++y) for(int z=z0;z<=z1;++z)
            put(x,y,z,((x+y+z)&1) ? a : b2);
        return true;
    }
    void rug(int level,int x0,int y0,int x1,int y1) {
        const int b=base(level);
        for(int x=x0;x<=x1;++x) for(int y=y0;y<=y1;++y) {
            if(!inside(x,y)) continue;
            const M f=cur(x,y,b);
            if(f!=M::Board && f!=M::Hay && f!=M::Wood) continue;
            if(solid(x,y,b+1) && !furn[level][size_t(cell(x,y))]) continue;
            const bool edge=x==x0 || x==x1 || y==y0 || y==y1;
            const bool middle=(x0+x1)/2==x && (y0+y1)/2==y;
            put(x,y,b,edge?rugA:middle?rugC:rugB);
        }
    }
    // A tie beam across the room from the back wall to the front at plate height.
    void beamY(int x,int z) { for(int y=B;y<=F;++y) if(!solid(x,y,z)) put(x,y,z,M::DarkWood); }
    // A partition cell from the floor to top, plank or plaster with a dark top course.
    void partition(int level,int x,int y,int top) {
        const int b=base(level);
        for(int z=b+1;z<=top;++z) put(x,y,z,z==top ? M::DarkWood : parting);
        markRect(level,x,y,x,y);
    }
    // A fence cell (a byre's): posts and a rail, two courses.
    void fence(int x,int y,bool post) {
        put(x,y,1,post?M::DarkWood:M::Air);put(x,y,2,post?M::DarkWood:M::Wood);
        markRect(0,x,y,x,y);
    }
    // A framed doorway two wide in a partition, cells (x0,y0) and the next along the wall.
    void doorway(int level,int x0,int y0,bool alongX,int top) {
        const int b=base(level),high=(std::min)(top-1,b+4);
        for(int i=0;i<2;++i) {
            const int x=alongX?x0+i:x0,y=alongX?y0:y0+i;
            for(int z=b+1;z<=high;++z) put(x,y,z,M::Air);
            if(high+1<=top) put(x,y,high+1,M::DarkWood);
            furn[level][size_t(cell(x,y))]=0;known=-1;reserve(level,x,y);
            // The cells either side of the opening stay clear for walking through it.
            if(alongX) { reserve(level,x,y-1);reserve(level,x,y+1);need(level,x,y-1,"doorway");need(level,x,y+1,"doorway"); }
            else { reserve(level,x-1,y);reserve(level,x+1,y);need(level,x-1,y,"doorway");need(level,x+1,y,"doorway"); }
        }
        // Jambs: dark posts either side of the opening.
        for(int j:{-1,2}) {
            const int x=alongX?x0+j:x0,y=alongX?y0:y0+j;
            if(inside(x,y) && solid(x,y,b+1)) for(int z=b+1;z<=high;++z) put(x,y,z,M::DarkWood);
        }
        // Its door turns into the back room (a partition across the house) or the main bedroom.
        o.doors.push_back({x0,y0,level,alongX,alongX?0:1,alongX?-1:0});
    }

    void run();
    void stair(int n,int dir,int &arrivalRow);
    void kitchen(bool rooms,int xb,int yp);
    int bedroom(int level,int x0,int x1,int y0,int y1,int beds,bool fromLeft,bool headBack,bool screened);
    void living(bool rooms,int xb,int yp,int lampX,bool lamp);
    void decorate(int level,int x0,int x1,int y0,int y1,bool homeFloor);
    void upper(int arrivalRow,int lampX,bool lamp);
    void workroom(int level,int x0,int x1,int y0,int y1,bool desk=true);
    bool lineClear(const Cell &a,const Cell &b) const;
    int route(int tx,int ty,int ts);
    void stations();
};

// ---- Stair ---------------------------------------------------------------------------------
inline void Plan::stair(int n,int dir,int &arrivalRow) {
    // Step k (1..n) rises one course per row along the left side wall, two wide, toward the back
    // (dir -1) or the front. Treads in light oak over a dark string and boarded risers.
    auto row=[&](int k){ return dir<0 ? B+n-(k-1) : F-n+(k-1); };
    for(int k=1;k<=n;++k) for(int x:{L,L+1}) {
        const int y=row(k);
        for(int z=1;z<=k;++z) put(x,y,z,z==k ? M::Wood : x==L+1 ? M::DarkWood : M::Board);
        reserve(0,x,y);
        // The opening over every step a traveller climbs with their head above the boards.
        if(k>=low-4) { put(x,y,low,M::Air);markRect(1,x,y,x,y); }
    }
    const int approach=dir<0 ? row(1)+1 : row(1)-1;
    for(int x:{L,L+1,L+2}) reserve(0,x,approach);
    need(0,L,approach,"stair foot");
    arrivalRow=dir<0 ? B : F;
    // A rail along the opening's open side and across its lower end, with a newel post.
    for(int k=low-4;k<=n;++k) { put(L+2,row(k),low+1,M::DarkWood);markRect(1,L+2,row(k),L+2,row(k)); }
    const int end=row(low-5);
    for(int x:{L,L+1}) { put(x,end,low+1,M::DarkWood);markRect(1,x,end,x,end); }
    put(L+2,end,low+1,M::DarkWood);put(L+2,end,low+2,M::DarkWood);markRect(1,L+2,end,L+2,end);
    // Trim the wall beside the steps and give the top rail spaced posts with a second rail.
    // The two walking columns and the turn onto the landing remain clear to head height.
    for(int k=1;k<=n;++k) {
        const int y=row(k);
        if(solid(L-1,y,k+2))put(L-1,y,k+2,M::DarkWood);
        if(k>=low-4) {
            put(L+2,y,low+2,M::Wood);
            if((k&1)==0 && k!=n)put(L+2,y,low+1,M::Air);
        }
    }
    for(int x=L;x<=L+3;++x)put(x,arrivalRow,low,x==L || x==L+3?M::DarkWood:timber);
    glow(L+2.5f,end+.5f,float(low)+2.3f,.9f,.65f,.36f,.03f);
    for(int x:{L,L+1,L+2,L+3}) reserve(1,x,arrivalRow);
    need(1,L,arrivalRow,"landing");need(1,L+3,arrivalRow,"landing");
}

// ---- Kitchen ------------------------------------------------------------------------------
inline void Plan::kitchen(bool rooms,int xb,int yp) {
    const int kx0=rooms ? xb+1 : 1,ky1=rooms ? yp-1 : (std::min)(F-3,B+3);
    int hx=-99,hy=-99;
    if(bakery) {
        // The bakery lot's oven (TradeShells.h home: 3x3 about (w-3,-(d-2)), embers toward the room).
        const int ox=w-3,oy=B+1;
        if(sh(ox,oy+1,1)!=M::Air) {
            markRect(0,ox-1,oy-1,ox+1,oy+1);
            hx=ox;hy=oy+2;o.hearth.fx=0;o.hearth.fy=-1;
            int top=0;for(int z=1;z<GZ;++z) if(sh(ox,oy,z)!=M::Air) top=z;
            o.smokeX=ox;o.smokeY=oy;o.smokeZ=top+1;
            reserve(0,hx,hy);
        }
        // Flour sacks beside the oven and a kneading board along the back wall.
        tryPiece(Sack,0,0,R,B,R,B,1.1f,1.1f,1.f,-1,0);
        tryPiece(Sack,0,0,R,B+1,R,B+1,1.1f,1.1f,1.f,-1,0);
        for(int x=ox-2;x>=kx0+1;--x) {
            if(!free(0,x,B)) break;
            put(x,B,1,timber);markRect(0,x,B,x,B);
            if(x==ox-2) ware(ItemCategoryConsumable,ConsumablePumpkinMuffin,x+.5f,B+.5f,2.f,.45f);
        }
    } else if(sh(w+1,B,1)!=M::Air) {
        // The chimney breast in front of the side stack: a stone cheek in the corner, the fire's
        // mouth beside it under a dark oak mantel, its back sooted, hearth flags before it.
        const bool dressed=fam==Family::Townhouse || tier>=settlement::CityTier;
        for(int z=1;z<=top0;++z) put(R,B,z,dressed && z%3==0 ? M::Limestone : M::Stone);
        put(R,B+1,1,M::Ember);put(R,B+1,2,M::Air);put(R,B+1,3,M::DarkWood);
        for(int z=4;z<=top0;++z) put(R,B+1,z,dressed && z%3==0 ? M::Limestone : M::Stone);
        put(w,B+1,1,M::Soot);put(w,B+1,2,M::Soot);
        markRect(0,R,B,R,B+1);
        put(R-1,B+1,0,M::Flagstone);put(R-1,B+2,0,M::Flagstone);put(R,B+2,0,M::Flagstone);
        hx=R-1;hy=B+1;o.hearth.fx=1;o.hearth.fy=0;
        glow(R+.5f,B+1.5f,1.55f,.95f,.48f,.18f,.035f);
        int top=0;for(int z=1;z<GZ;++z) if(sh(w+1,B,z)!=M::Air) top=z;
        o.smokeX=w+1;o.smokeY=B;o.smokeZ=top+1;
        reserve(0,hx,hy);
        // The worktop along the back wall from the breast, waist high, the day's food on it.
        int laid=0;
        for(int x=R-1;x>=kx0+1 && laid<4;--x) {
            if(!free(0,x,B)) break;
            put(x,B,1,timber);markRect(0,x,B,x,B);
            if(laid==1) ware(ItemCategoryMaterial,MaterialItemPumpkin,x+.5f,B+.5f,2.f,.55f);
            if(laid==2 && tier>=settlement::VillageTier)
                ware(ItemCategoryMaterial,o.work==Work::Fisher?MaterialItemWaterFlask:MaterialItemOnionSlice,x+.5f,B+.5f,2.f,.4f);
            ++laid;
        }
    }
    if(hx>-99) { hearthX=hx;hearthY=hy;need(0,hx,hy,"hearth"); }
    // A cupboard against the partition, then a barrel and a sack toward the kitchen's front.
    if(rooms && !byre && tier>=settlement::VillageTier && ky1-B>=3)
        attempt([&]{ return tryPiece(Cupboard,0,0,kx0,B,kx0,B+2,2.5f,1.f,3.f,1,0)>=0; });
    if(ky1>B+2) {
        attempt([&]{ return tryPiece(Barrel,0,0,R,ky1,R,ky1,1.2f,1.2f,1.35f,-1,0)>=0; });
        if(ky1-1>B+2) attempt([&]{ return tryPiece(Sack,0,0,R,ky1-1,R,ky1-1,1.1f,1.1f,1.f,-1,0)>=0; });
    }
    if(o.work==Work::Cooper) attempt([&]{ return tryPiece(Barrel,0,0,kx0,ky1,kx0,ky1,1.2f,1.2f,1.35f,0,1)>=0; });
}

// ---- Bedrooms ------------------------------------------------------------------------------
// Beds two wide and three long, heads to the back wall (headBack) or the front wall, from the
// room's left or right end, a bedside table with a candle between, a chest at the first bed's
// foot and a hanging over its head. Returns the first bed's piece.
inline int Plan::bedroom(int level,int x0,int x1,int y0,int y1,int beds,bool fromLeft,bool headBack,bool screened) {
    const int b=base(level),top=level ? e : top0;
    const int hy0=headBack ? y0 : y1-2,hy1=hy0+2,head=headBack ? y0 : y1,foot=headBack ? y0+3 : y1-3;
    const int fy=headBack ? 1 : -1,wallY=headBack ? head-1 : head+1;
    int first=-1;
    for(int i=0,placed=0;i<4 && placed<beds;++i) {
        const int bx=fromLeft ? x0+i*3 : x1-1-i*3;
        if(bx<x0 || bx+1>x1) break;
        if(!freeRect(level,bx,hy0,bx+1,hy1)) continue;
        int sx=fromLeft ? bx+2 : bx-1;
        if(screened) sx=bx+2;
        const int ay=screened ? hy0+2 : headBack ? hy0+1 : hy1-1;
        auto sideOk=[&](int c){
            if(c<x0 || c>x1 || !walkable(level,c,ay)) return false;
            if(screened) return freeRect(level,c,hy0,c,hy0+1);
            return true;
        };
        if(!sideOk(sx)) { sx=fromLeft ? bx-1 : bx+2; if(screened || !sideOk(sx)) continue; }
        const bool ok=attempt([&]{
            const int p=piece(Bed,0,level,bx,hy0,bx+1,hy1,2.f,3.f,1.f,0,fy);
            reserve(level,sx,ay);need(level,sx,ay,"bedside");
            if(screened) {
                // A box bed: a boarded screen along its open side, the far end left open.
                // Not across a window: there the screen stops short of the wall.
                for(int y=headBack?hy0:hy0+1;y<=(headBack?hy0+1:hy1);++y)
                    if(windowFloor(level,bx+2,y)==INT_MAX) {
                        partition(level,bx+2,y,b+1);
                    }
            } else if(tryPiece(BedTable,0,level,sx,head,sx,head,1.f,1.f,1.f,0,fy)>=0)
                glow(sx+.5f,head+.5f,float(b)+2.05f,.98f,.74f,.42f,.022f);
            if(first<0) first=p;
            if(bedAx==-99) { bedAx=sx;bedAy=ay;bedLevel=level; }
            return true;
        });
        if(!ok) continue;
        // A chest at the foot and a hanging over the head of the first bed.
        if(placed==0) {
            if(tier>=settlement::VillageTier && foot>=y0 && foot<=y1)
                attempt([&]{ return tryPiece(Chest,0,level,bx,foot,bx,foot,1.2f,.8f,.8f,0,fy)>=0; });
            if(tier>=settlement::VillageTier && top>=b+5)
                hang(bx,head,bx+1,head,INT_MIN,wallY,b+4,(std::min)(top,b+5),rugA,rugB);
        }
        ++placed;
    }
    return first;
}

// ---- Decoration of a room's free walls -------------------------------------------------
// A shelf with the household's things, a vase or two, a potted plant and the work's own marks.
inline void Plan::decorate(int level,int x0,int x1,int y0,int y1,bool homeFloor) {
    const int b=base(level),top=level ? e : top0;
    const bool savanna=town.workshopLand==Savanna,ash=town.workshopLand==DeadLands;
    const int shelfVariant=int((seed>>9)%3u);
    // The shelf against a side wall (or the partition behind), its two things on top.
    int wareA=MaterialItemPumpkin,wareB=MaterialItemGinsengRoot;
    switch(o.work) {
    case Work::Fisher: wareA=MaterialItemWaterFlask;wareB=MaterialItemFlask;break;
    case Work::Weaver: wareA=MaterialItemYarn;wareB=MaterialItemFiber;break;
    case Work::Cooper: wareA=MaterialItemLog;wareB=MaterialItemNugget;break;
    default: break;
    }
    if(o.kin==Kin::Elder) { wareA=MaterialItemCrystal;wareB=MaterialItemFlask; }
    const int shelfKind=savanna ? 1 : ash ? 2 : (tier>=settlement::SeatTier && fam==Family::Townhouse) ? 3 : 0;
    const int shelf=shelfKind*3+shelfVariant;
    // 2.2.16 (the player: display objects float): on the top of the model the shelf draws (Alpha's shelf
    // sets differ: wood 19/15/15 voxels of 14 wide, sandstone 9/8/12, stone 9/9/10, castle 19/11/11);
    // a flat 1.57 floated over the low stone and sandstone shelves and sank into the tall ones.
    static const int shelfTop[12]={19,15,15,9,8,12,9,9,10,19,11,11};
    const float onShelf=float(b)+1.f+float(shelfTop[shelf])*2.f/14.f;
    bool shelved=false;
    for(int side:{1,-1}) {
        if(shelved) break;
        const int x=side>0 ? x1 : x0;
        if((side>0 && x!=R) || (side<0 && x!=L)) continue;      // against an outer wall only
        for(int y=y0;y+1<=y1 && !shelved;++y) {
            shelved=attempt([&]{
                if(tryPiece(Shelf,shelf,level,x,y,x,y+1,2.f,1.f,1.57f,-side,0)<0) return false;
                ware(ItemCategoryMaterial,wareA,x+.5f,y+.5f,onShelf,.5f);
                if(tier>=settlement::VillageTier) ware(ItemCategoryMaterial,wareB,x+.5f,y+1.5f,onShelf,.45f);
                // Over the shelf: the work's marks on the wall (a net, iron hoops, a hanging).
                if(top>=b+5) {
                    const int wx=x+side;
                    switch(o.work) {
                    case Work::Fisher: hang(x,y,x,y+1,wx,INT_MIN,b+4,b+5,M::CanvasLight,M::Canvas);break;
                    case Work::Cooper: hang(x,y,x,y+1,wx,INT_MIN,b+4,b+4,M::IronBand,M::IronBand);break;
                    default: if(tier>=settlement::TownTier) hang(x,y,x,y+1,wx,INT_MIN,b+4,b+5,rugA,rugC);break;
                    }
                }
                return true;
            });
        }
    }
    // An elder's bookcase: a dark frame of shelves with leather, paper and ink spines.
    if(o.kin==Kin::Elder || (tier>=settlement::CityTier && ((seed>>14)&1u))) {
        bool done=false;
        for(int x=x0;x+1<=x1 && !done;++x) for(int y:{y0,y1}) {
            if(done) break;
            const int wy=y==B ? -d : y==F ? d : INT_MIN;
            if(wy==INT_MIN) continue;
            if(windowFloor(level,x,y)<=b+5 || windowFloor(level,x+1,y)<=b+5) continue;
            done=attempt([&]{
                if(!freeRect(level,x,y,x+1,y)) return false;
                const int high=(std::min)(top,b+5);
                for(int c=x;c<=x+1;++c) for(int z=b+1;z<=high;++z) {
                    const bool frame=z==b+1 || z==high || (z-b)%2==1;
                    static const M spines[]={M::Leather,M::Paper,M::Ink,M::Stew,M::Leather};
                    put(c,y,z,frame ? M::DarkWood : spines[unsigned(c+16+z*3+int(seed&7u))%5u]);
                }
                markRect(level,x,y,x+1,y);
                return true;
            });
        }
    }
    // A weaver's spinning wheel by a window.
    if(o.work==Work::Weaver && homeFloor) {
        bool done=false;
        for(int x=x0;x<=x1 && !done;++x) for(int y:{y1,y0}) {
            if(done) break;
            done=attempt([&]{ return tryPiece(SpinningWheel,0,level,x,y,x,y,1.f,1.f,1.15f,0,y==y1?-1:1)>=0; });
        }
    }
    // Vases in the corners of a town's rooms, a potted plant in a village's.
    const int corners[4][2]={{x0,y1},{x1,y1},{x1,y0},{x0,y0}};
    int vases=tier>=settlement::CityTier ? 2 : tier>=settlement::TownTier ? 1 : 0;
    bool plant=tier>=settlement::VillageTier;
    for(int i=0;i<4;++i) {
        const int cx=corners[(i+int(seed>>17))%4][0],cy=corners[(i+int(seed>>17))%4][1];
        if(vases>0) {
            if(attempt([&]{ return tryPiece(Vase,int((seed>>(3+i*3))%9u),level,cx,cy,cx,cy,1.f,1.f,1.f,0,1)>=0; })) { --vases;continue; }
        } else if(plant) {
            plant=!attempt([&]{
                if(!freeRect(level,cx,cy,cx,cy)) return false;
                put(cx,cy,b+1,timber);markRect(level,cx,cy,cx,cy);
                o.flora.push_back({o.work==Work::Farmer ? PottedHerbs : PottedFlowers,cx+.5f,cy+.5f,float(b)+2.f,.075f});
                return true;
            });
        }
    }
}

// ---- Living room ---------------------------------------------------------------------------
inline void Plan::living(bool rooms,int xb,int yp,int lampX,bool lamp) {
    const int ylo=rooms ? yp+1 : B+1;
    // The table with stools round it: the place with the most stools, right of the door first.
    const int want=o.kin==Kin::Elder ? 2 : o.kin==Kin::Couple ? (tier>=settlement::TownTier ? 3 : 2) : 4;
    // A stool's place beside the table, and the free cell it is reached from (not the table's).
    struct Seat { int x,y,fx,fy; };
    auto seatsOf=[&](int x0,int y0,int S,Seat out[4]) {
        const int m=S/2;
        out[0]={x0-1,y0+m,1,0};out[1]={x0+S,y0+(S-1)-m,-1,0};
        out[2]={x0+(S-1)-m,y0-1,0,1};out[3]={x0+m,y0+S,0,-1};
    };
    auto reachFrom=[&](const Seat &s,int &ax,int &ay) {
        const int nb[3][2]={{-s.fx,-s.fy},{s.fy,s.fx},{-s.fy,-s.fx}};
        for(const auto &n:nb) {
            const int cx=s.x+n[0],cy=s.y+n[1];
            if(inside(cx,cy) && !furn[0][size_t(cell(cx,cy))] && clearAbove(0,cx,cy)) { ax=cx;ay=cy;return true; }
        }
        return false;
    };
    struct Try { int x0,y0,S,score; };
    std::vector<Try> tries;
    const int mid=(ylo+F)/2;
    for(int S:{3,2}) for(int x0=L;x0+S-1<=R;++x0) for(int y0=ylo;y0+S-1<=F;++y0) {
        if(!freeRect(0,x0,y0,x0+S-1,y0+S-1)) continue;
        Seat st[4];seatsOf(x0,y0,S,st);
        int n=0;
        for(const auto &s:st) { int ax,ay;n+=free(0,s.x,s.y) && reachFrom(s,ax,ay) ? 1 : 0; }
        if(n<2) continue;
        const int cx=x0+S/2,cy=y0+S/2;
        tries.push_back({x0,y0,S,(std::min)(n,want)*100+(S==3?60:0)+(cx>=2?30:0)-std::abs(cy-mid)*6-std::abs(cx-(R+2)/2)*2});
    }
    std::sort(tries.begin(),tries.end(),[](const Try &a,const Try &b){
        return a.score>b.score || (a.score==b.score && (a.x0>b.x0 || (a.x0==b.x0 && a.y0<b.y0)));
    });
    for(const auto &t:tries) {
        const bool ok=attempt([&]{
            const float size=t.S==3 ? 3.f : 2.f;
            o.table=piece(Table,0,0,t.x0,t.y0,t.x0+t.S-1,t.y0+t.S-1,size,size,size/3.f,0,1);
            Seat st[4];seatsOf(t.x0,t.y0,t.S,st);
            int n=0;
            for(const auto &s:st) {
                if(n>=want) break;
                int ax=0,ay=0;
                if(!free(0,s.x,s.y) || !reachFrom(s,ax,ay)) continue;
                const int p=piece(Stool,0,0,s.x,s.y,s.x,s.y,1.f,1.f,.5f,s.fx,s.fy);
                stools.push_back(p);++n;
                reserve(0,ax,ay);need(0,ax,ay,"stool");
            }
            return n>=2;
        });
        if(!ok) { o.table=-1;continue; }
        const float cx=t.x0+t.S*.5f,cy=t.y0+t.S*.5f;
        const int bx=t.x0+t.S/2;
        if(tier>=settlement::VillageTier) rug(0,t.x0-1,t.y0-1,t.x0+t.S,t.y0+t.S);
        // The lamp over the table: under the boards of a two-storey house, from a tie beam
        // under the roof of a single storey.
        if(two) glow(cx,cy,float(low)-1.3f,.80f,.56f,.30f,.06f);
        else { beamY(bx,e);glow(bx+.5f,cy,float(e)-1.05f,.80f,.56f,.30f,.06f); }
        // A farmer's herbs drying from the beam (or the boards) over the room.
        if(o.work==Work::Farmer && tier>=settlement::VillageTier) {
            const int hz=two ? low-1 : e-1;
            for(int y:{t.y0-2,t.y0+t.S+1}) if(inside(bx,y) && !solid(bx,y,hz) && hz>=Head+2 && solid(bx,y,hz+1)) put(bx,y,hz,M::HerbDry);
        }
        break;
    }
    // OrganicFrontage's lamp in the room (three houses in four) hangs from its own beam.
    (void)lampX;(void)lamp;
    // A settle under a front window or against the partition, for a family or a town.
    if(o.kin!=Kin::Couple || tier>=settlement::TownTier) {
        bool done=false;
        for(int x=R-2;x>=L && !done;--x) done=attempt([&]{ return tryPiece(Bench,0,0,x,F,x+2,F,3.f,1.f,.4f,0,-1)>=0; });
        if(rooms) for(int x=R-2;x>=L && !done;--x) done=attempt([&]{ return tryPiece(Bench,0,0,x,yp+1,x+2,yp+1,3.f,1.f,.4f,0,1)>=0; });
    }
    // A big room's second grouping: two stools at a small table against a wall on a rug of
    // their own; and a writing desk under a front window in a town house or an elder's.
    int open=0;
    for(int x=L;x<=R;++x) for(int y=ylo;y<=F;++y) open+=free(0,x,y) ? 1 : 0;
    if(open>=30) {
        bool done=false;
        for(int y=ylo;y<=F && !done;++y) for(int x=L;x+2<=R && !done;++x) {
            if(y!=ylo && y!=F) continue;       // against the partition or the front wall
            done=attempt([&]{
                if(!freeRect(0,x,y,x+2,y)) return false;
                const int dy=y==F ? -1 : 1;
                if(!walkable(0,x,y+dy) || !walkable(0,x+2,y+dy)) return false;
                piece(Stool,0,0,x,y,x,y,1.f,1.f,.5f,1,0);
                piece(BedTable,0,0,x+1,y,x+1,y,1.f,1.f,1.f,0,dy);
                piece(Stool,0,0,x+2,y,x+2,y,1.f,1.f,.5f,-1,0);
                reserve(0,x,y+dy);reserve(0,x+2,y+dy);
                if(o.kin==Kin::Elder) ware(ItemCategoryMaterial,MaterialItemCrystal,x+1.5f,y+.5f,2.f,.35f);
                else ware(ItemCategoryConsumable,ConsumableCookie,x+1.5f,y+.5f,2.f,.35f);
                if(tier>=settlement::VillageTier) rug(0,x-1,(std::min)(y,y+dy),x+3,(std::max)(y,y+dy));
                return true;
            });
        }
    }
    if(tier>=settlement::TownTier || o.kin==Kin::Elder) {
        for(int x=L;x+2<=R;++x) {
            if(attempt([&]{
                if(tryPiece(Desk,0,0,x,F,x+2,F,3.f,1.f,1.f,0,-1)<0) return false;
                return tryPiece(Stool,0,0,x+1,F-1,x+1,F-1,1.f,1.f,.5f,0,1)>=0;
            })) break;
        }
    }
    decorate(0,L,R,ylo,F,true);
    (void)xb;
}

// ---- Upper floor ---------------------------------------------------------------------------
inline void Plan::upper(int arrivalRow,int lampX,bool lamp) {
    if(!two) return;
    // A partition across the upper floor where both rooms can hold a bed beside the stair rail.
    int xu=INT_MIN;
    const size_t groundDoors=o.doors.size();
    const int xs[]={1,2,0,3,-1};
    for(int c:xs) {
        if(c-L<6 || R-c<4) continue;
        if(opening(c,-d,low+2) || opening(c,d,low+2) || opening(c,-d,low+3) || opening(c,d,low+3)) continue;
        xu=c;break;
    }
    if(xu!=INT_MIN) {
        for(int y=B;y<=F;++y) partition(1,xu,y,e);
        const int rows[]={0,-1,1,-2,2};
        for(int r:rows) {
            if(r<B+1 || r+1>F-1) continue;
            doorway(1,xu,r,false,e);
            break;
        }
    }
    // In a narrow house the two sleeping areas share one open loft: the partition comes out whole.
    // Patch 758 (the player, 2026-12-12: "There's a random door freestanding in a house"): the doorway and its
    // jambs had been kept as a "privacy screen", which stood in the open loft as a door between two posts
    // with no wall either side. Now the doorway, its posts and its door go with the partition (the tie beam
    // at the top course stays). The old test read o.doors.back() even when no upper doorway was cut, so it
    // could open the partition around a ground-floor door's row instead.
    if(xu!=INT_MIN && (R-xu<=5 || xu-L-2<=5)) {
        for(int y=B;y<=F;++y)
            for(int z=low+1;z<e;++z)put(xu,y,z,M::Air);
        if(o.doors.size()>groundDoors) o.doors.resize(groundDoors);
    }
    // A lamp in each upper room, hung from a tie beam across it at plate height.
    (void)lampX;(void)lamp;
    auto hangLamp=[&](int x0,int x1) {
        if(x1<x0) return;
        const int xm=(x0+x1)/2,ym=(B+F)/2;
        // Over head height: on a beam a course above the plate where the roof leaves room.
        int bz=e+1;
        for(int y=B;y<=F && bz>e;++y) if(solid(xm,y,bz)) bz=e;
        if(!inside(xm,ym) || solid(xm,ym,bz-1) || solid(xm,ym,bz-2)) return;
        beamY(xm,bz);
        glow(xm+.5f,ym+.5f,float(bz)-1.05f,.78f,.54f,.30f,.055f);
    };
    if(xu!=INT_MIN) { hangLamp(L+3,xu-1);hangLamp(xu+1,R); } else hangLamp(L+3,R);
    const int beds=o.kin==Kin::Elder ? 1 : 2;
    const int mx0=xu!=INT_MIN ? xu+1 : L+3;
    bedroom(1,mx0,R,B,F,beds,false,true,false);
    // A wardrobe against the front wall of the main bedroom (towns and up).
    if(tier>=settlement::TownTier)
        for(int x=R-2;x>=mx0;--x) if(attempt([&]{ return tryPiece(Cupboard,0,1,x,F,x+2,F,2.5f,1.f,3.f,0,-1)>=0; })) break;
    if(xu!=INT_MIN) {
        // The landing room: the children's beds, or the household's workroom.
        if(o.kin==Kin::Household) {
            const bool back=arrivalRow!=B;
            if(bedroom(1,L+3,xu-1,B,F,2,false,back,false)<0) bedroom(1,L+3,xu-1,B,F,1,false,!back,false);
        } else workroom(1,L+3,xu-1,B,F);
        decorate(1,L+3,xu-1,B,F,false);
    } else workroom(1,L+3,R,B,F);
    decorate(1,mx0,R,B,F,false);
    // A window seat with the household's work beside it, fitted after the bedroom is planned.
    // Use building voxels so the existing fixed furniture and its saved object slots keep their order.
    for(int y=B+1;y<F;++y) {
        if(!opening(w,y,low+3) || !attempt([&]{
            if(!freeRect(1,R-1,y,R,y))return false;
            put(R-1,y,low+1,timber);put(R,y,low+1,M::DarkWood);
            markRect(1,R-1,y,R,y);
            return true;
        }))continue;
        const int sample=o.work==Work::Weaver?MaterialItemYarn:o.work==Work::Cooper?MaterialItemLog:
                         o.work==Work::Fisher?MaterialItemWaterFlask:MaterialItemPumpkin;
        ware(ItemCategoryMaterial,sample,R+.5f,y+.5f,float(low)+2.f,.55f);
        break;
    }
    if(tier>=settlement::VillageTier && bedAx>-99 && bedLevel==1) rug(1,bedAx,bedAy-1,bedAx,bedAy+1);
}

// The household's work in a room of its own: crafting stations, stores and stock.
inline void Plan::workroom(int level,int x0,int x1,int y0,int y1,bool desk) {
    auto along=[&](int kind,int variant,float sx,float sy,float sz,int span) {
        for(int y:{y0,y1}) for(int x=x1-span+1;x>=x0;--x)
            if(attempt([&]{ return tryPiece(kind,variant,level,x,y,x+span-1,y,sx,sy,sz,0,y==y0?1:-1)>=0; })) return true;
        return false;
    };
    const float b=float(base(level));
    // A pantry (desk false: the corner beside a stair) keeps stores, not work.
    if(!desk) {
        along(Barrel,0,1.2f,1.2f,1.35f,1);along(Sack,0,1.1f,1.1f,1.f,1);
        const size_t before=o.pieces.size();
        if(along(OpenCrate,0,1.1f,1.1f,.55f,1) && o.pieces.size()>before) {
            const auto &p=o.pieces.back();
            ware(ItemCategoryMaterial,o.work==Work::Fisher?MaterialItemWaterFlask:MaterialItemOnionSlice,p.x,p.y,b+1.6f,.45f);
        }
        return;
    }
    switch(o.work) {
    case Work::Weaver:
        along(Loom,0,2.f,1.f,1.5f,2);
        along(OpenCrate,0,1.1f,1.1f,.55f,1);
        break;
    case Work::Cooper:
        along(Barrel,0,1.2f,1.2f,1.35f,1);along(Barrel,0,1.2f,1.2f,1.35f,1);along(Crate,0,1.1f,1.1f,1.1f,1);
        break;
    case Work::Fisher:
        along(Barrel,0,1.2f,1.2f,1.35f,1);along(OpenCrate,0,1.1f,1.1f,.55f,1);
        break;
    default: {
        along(Sack,0,1.1f,1.1f,1.f,1);along(Sack,0,1.1f,1.1f,1.f,1);
        const size_t before=o.pieces.size();
        if(along(OpenCrate,0,1.1f,1.1f,.55f,1) && o.pieces.size()>before) {
            const auto &p=o.pieces.back();
            ware(ItemCategoryMaterial,MaterialItemPumpkin,p.x,p.y,b+1.6f,.6f);
        }
        break;
    }
    }
    // A writing desk with its stool by a window in a town or city house.
    if(desk && tier>=settlement::TownTier) {
        for(int x=x0;x+2<=x1;++x) {
            if(attempt([&]{
                if(tryPiece(Desk,0,level,x,y1,x+2,y1,3.f,1.f,1.f,0,-1)<0) return false;
                return tryPiece(Stool,0,level,x+1,y1-1,x+1,y1-1,1.f,1.f,.5f,0,1)>=0;
            })) break;
        }
    }
}

// ---- Walking the rooms -----------------------------------------------------------------
inline bool Plan::lineClear(const Cell &a,const Cell &b) const {
    const float ax=a.x+.5f,ay=a.y+.5f,bx=b.x+.5f,by=b.y+.5f;
    const float span=(std::max)(std::fabs(bx-ax),std::fabs(by-ay));
    const int steps=int(span*5.f)+1;
    const int lo=(std::min)(a.s,b.s),hi=(std::max)(a.s,b.s);
    int prev=a.s;
    for(int i=0;i<=steps;++i) {
        const float t=float(i)/float(steps),px=ax+(bx-ax)*t,py=ay+(by-ay)*t;
        int here=INT_MIN;
        const float off[5][2]={{0,0},{.34f,.34f},{-.34f,.34f},{.34f,-.34f},{-.34f,-.34f}};
        for(const auto &o2:off) {
            const int cx=int(std::floor(px+o2[0])),cy=int(std::floor(py+o2[1]));
            if(!inside(cx,cy)) return false;
            bool ok=false;
            for(int lv=0;lv<2 && !ok;++lv) {
                const int s=seen[size_t(lv*GX*GY+cell(cx,cy))];
                if(s==INT_MIN || s<lo || s>hi || std::abs(s-prev)>1) continue;
                ok=true;
                if(o2[0]==0 && o2[1]==0) here=s;
            }
            if(!ok) return false;
        }
        if(here!=INT_MIN) prev=here;
    }
    return true;
}
inline int Plan::route(int tx,int ty,int ts) {
    if(o.nodes.empty() || !reached(tx,ty,ts)) return -1;
    std::vector<Cell> chain;
    for(int k=key(tx,ty,ts);k>=0;k=from[size_t(k)]) {
        const int c=k%(GX*GY);
        chain.push_back({c%GX-OX,c/GX-OY,seen[size_t(k)]});
    }
    std::reverse(chain.begin(),chain.end());
    std::vector<Cell> kept{chain.front()};
    for(size_t i=0;i+1<chain.size();) {
        size_t j=chain.size()-1;
        while(j>i+1 && !lineClear(chain[i],chain[j])) --j;
        kept.push_back(chain[j]);i=j;
    }
    int parent=0;
    for(size_t n=1;n<kept.size();++n) {
        int found=-1;
        for(size_t m=0;m<o.nodes.size();++m)
            if(o.nodes[m].x==kept[n].x && o.nodes[m].y==kept[n].y && o.nodes[m].s==kept[n].s) found=int(m);
        if(found<0) { o.nodes.push_back({kept[n].x,kept[n].y,kept[n].s,parent});found=int(o.nodes.size())-1; }
        parent=found;
    }
    return parent;
}
inline void Plan::stations() {
    reach();
    if(!reached(0,F-1,1)) return;
    o.nodes.push_back({0,F-1,1,-1});
    if(hearthX>-99) o.hearth.node=route(hearthX,hearthY,1);
    for(int p:stools) {
        const auto &s=o.pieces[size_t(p)];
        const int sx=s.x0,sy=s.y0;
        const int nb[4][2]={{-s.fx,-s.fy},{s.fy,s.fx},{-s.fy,-s.fx},{s.fx,s.fy}};
        for(const auto &n:nb) {
            const int cx=sx+n[0],cy=sy+n[1];
            if(!reached(cx,cy,1)) continue;
            const int node=route(cx,cy,1);
            if(node<0) continue;
            o.seat.node=node;o.seat.piece=p;o.seat.fx=s.fx;o.seat.fy=s.fy;
            break;
        }
        if(o.seat.node>=0) break;
    }
    for(size_t p=0;p<o.pieces.size() && o.bed.piece<0;++p) if(o.pieces[p].kind==Bed) o.bed.piece=int(p);
    if(o.bed.piece>=0 && bedAx>-99) o.bed.node=route(bedAx,bedAy,base(bedLevel)+1);
}

// ---- The plan ----------------------------------------------------------------------------
inline void Plan::run() {
    w=h.halfU;d=h.halfV;e=h.eaves;low=h.lowEaves;two=low>0;
    L=-w+1;R=w-1;B=-d+1;F=d-1;
    top0=two ? low-1 : e;
    bakery=h.kind==WardBuilding::Bakery;byre=h.kind==WardBuilding::Stable;
    tier=settlement::tierOf(town);
    for(int z=0;z<GZ;++z) for(int y=-d-1;y<=d+1;++y) for(int x=-w-1;x<=w+1;++x)
        shell[size_t(Layout::index(x,y,z))]=static_cast<unsigned char>(shells::voxel(town,h,fam,{h.u+x,h.v+h.front*y},z,lot));
    o.vox.fill(Keep);
    o.w=w;o.d=d;o.e=e;o.low=low;o.L=L;o.R=R;o.B=B;o.F=F;
    // The town's own way with its homes: one rug palette and furniture timber for all of them.
    style=landHash(unsigned(town.key)^0x484f4d45u,11,29);
    const M cloth[3]={M::Cloth1,M::Cloth2,M::Cloth3};
    rugA=cloth[style%3u];rugB=cloth[(style%3u+1u+(style>>4)%2u)%3u];
    rugC=rugA;
    for(const M c:cloth) if(c!=rugA && c!=rugB) rugC=c;
    timber=(style>>7)&1u ? M::DarkWood : M::Wood;
    parting=tier<=settlement::VillageTier || fam==Family::Farmhouse || town.workshopLand==Swamp ? M::Board : M::Plaster;
    // The household: the resident's trade (WollayResidents placeHousehold: seed%3) and its people.
    const int trade=int(seed%3u);
    o.work=trade==1 ? Work::Weaver : trade==2 ? Work::Cooper : town.workshopLand==Swamp ? Work::Fisher : Work::Farmer;
    const unsigned k=(seed>>23)%5u;
    o.kin=k==0 ? Kin::Elder : k<=2 ? Kin::Couple : Kin::Household;
    // The hall inside the door stays open.
    for(int x=-1;x<=1;++x) for(int y=F-1;y<=F;++y) reserve(0,x,y);
    // 2.2.16: and the cells the front door's leaf turns over (HouseDoors.h: hinged at the jamb on the
    // frame's +x side where the frame keeps the world's handedness, else on -x; the leaf a block
    // thick about the jamb's face, so half in each of the two columns there).
    {
        const int hand=(town.turn?-1:1)*(h.across?-1:1)*h.front;
        for(int y=F-2;y<=F;++y) for(int x:{hand>0?1:-2,hand>0?2:-1}) reserve(0,x,y);
    }
    need(0,0,F-1,"hall");
    int arrival=B;
    if(two) stair(low-1,((seed>>5)&1u) ? -1 : 1,arrival);
    // The back rooms: a partition across the house behind the living room, and one between the
    // two back rooms, each meeting an outer wall where it has no window.
    int yp=INT_MIN,xb=INT_MIN;
    for(int kk:{4,5,3}) {
        const int y=B+kk;
        if(F-y<3 || (bakery && kk<4)) continue;
        if(opening(w,y,3) || opening(w,y,4) || (!two && (opening(-w,y,3) || opening(-w,y,4)))) continue;
        yp=y;break;
    }
    if(yp!=INT_MIN) {
        const int order[5]={0,-1,1,-2,2};
        const int turn=int((seed>>11)%5u);
        for(int i=0;i<5;++i) {
            const int c=order[(i+turn)%5];
            if(two ? c<L+4 : c-L<4) continue;
            if(R-c<4 || (bakery && c>w-5)) continue;
            if(opening(c,-d,3) || opening(c,-d,4)) continue;
            xb=c;break;
        }
    }
    // Patch 725 (the player, 2026-12-09: "This house has 2 doors going into the same room and it's super cramped.
    // Fix both"). A one-storey home whose back rooms came out under six wide or five deep had the wall
    // between them taken out again, which left one shallow room across the back behind a partition with
    // both rooms' doors in it, side by side, and a living room of four or five rows in front. Such a home
    // is now one open room: no partition and no inner doors, the bed in its screened corner (the one-room
    // cottage's own layout below), the kitchen and the table sharing the whole floor.
    const bool shared=yp!=INT_MIN && xb!=INT_MIN && !byre && !two && (xb-L<=5 || yp-B<=4);
    const bool rooms=yp!=INT_MIN && xb!=INT_MIN && !shared;
    if(rooms) {
        if(byre) {
            // The byre: a post-and-rail fence round the back-left corner, a gap to walk in.
            for(int x=L;x<=xb;++x) if(x!=xb-2 && x!=xb-1) fence(x,yp,x==L || x==xb || ((x-L)%2)==0);
            for(int y=B;y<yp;++y) fence(xb,y,y==B || ((yp-y)%2)==0);
            for(int x:{xb-2,xb-1}) { reserve(0,x,yp);reserve(0,x,yp-1);reserve(0,x,yp+1);need(0,x,yp-1,"byre gate"); }
            // Boards over the house outside the byre; hay bales, a trough and feed inside it.
            for(int x=L;x<=R;++x) for(int y=B;y<=F;++y) if(!(x<xb && y<yp) && cur(x,y,0)==M::Hay) put(x,y,0,M::Board);
            put(L,B,1,M::Hay);put(L,B,2,M::Hay);put(L+1,B,1,M::Hay);markRect(0,L,B,L+1,B);
            if(yp-B>=4) {
                for(int y=B+2;y<=B+3 && y<yp-0;++y) { put(L,y,1,M::GlassBlue);put(L+1,y,1,M::Wood); }
                markRect(0,L,B+2,L+1,(std::min)(B+3,yp-1));
            }
            tryPiece(Sack,0,0,xb-1,B,xb-1,B,1.1f,1.1f,1.f,0,1);
        } else {
            const int xa=two ? xb : L;
            for(int x=xa;x<=R;++x) partition(0,x,yp,top0);
            for(int y=B;y<yp;++y) partition(0,xb,y,top0);
            if(!two) doorway(0,xb-2,yp,true,top0);
            doorway(0,xb+1,yp,true,top0);
        }
    } else if(byre) {
        for(int x=L;x<=R;++x) for(int y=B;y<=F;++y) if(cur(x,y,0)==M::Hay) put(x,y,0,M::Board);
    }
    kitchen(rooms,xb,yp);
    // Ground-floor sleeping: the back-left bedroom, a screened box bed in a one-room cottage,
    // or a bed at the front of a byre home. A two-storey house sleeps upstairs.
    if(!two) {
        const int beds=o.kin==Kin::Elder ? 1 : 2;
        if(rooms && !byre) bedroom(0,L,xb-1,B,yp-1,beds,true,true,false);
        else if(rooms && byre) {
            for(int y=F-1;y>=yp+1 && o.bed.piece<0 && bedAx==-99;--y) {
                attempt([&]{
                    if(!freeRect(0,L,y-1,L+2,y) || !walkable(0,L+3,y)) return false;
                    const int p=piece(Bed,0,0,L,y-1,L+2,y,2.f,3.f,1.f,1,0);(void)p;
                    reserve(0,L+3,y);need(0,L+3,y,"bedside");
                    bedAx=L+3;bedAy=y;bedLevel=0;
                    return true;
                });
            }
            // A narrow byre home: the bed's head to the front wall instead.
            if(bedAx==-99 && bedroom(0,L,R,yp+1,F,1,true,false,false)<0) bedroom(0,L,R,yp+1,F,1,false,false,false);
        } else bedroom(0,L,(std::min)(R,L+3),B,(std::min)(F-3,B+3),1,true,true,true);
    }
    const int lampX=((seed>>3)&1u) ? 1 : -1;
    const bool lamp=true;
    living(rooms,xb,yp,lampX,lamp);
    // A two-storey house's back-left corner beside the stair is its pantry.
    if(two && rooms) workroom(0,L+2,xb-1,B,yp,false);
    upper(arrival,lampX,lamp);
    stations();
}
}

// The layout of one house, computed once and kept while the house's columns are laid.
inline const Layout &layout(const TownPlan &town,const WardHouse &h,unsigned lot,unsigned seed) {
    thread_local Layout cache;
    thread_local long long last[12]={0};
    thread_local bool have=false;
    const long long id[12]={(long long)town.key,town.cx,town.cy,h.u,h.v,h.halfU*64+h.halfV,h.eaves*64+h.lowEaves,
                            int(h.kind)*16+h.front*4+(h.across?1:0),(long long)lot,(long long)seed,int(town.workshopLand),town.revision};
    bool same=have;
    for(int i=0;i<12 && same;++i) same=id[i]==last[i];
    if(same) return cache;
    cache=Layout{};
    if(applies(town,h)) {
        cache.active=true;      // the plan reads its own voxels back as it lays them
        detail::Plan p(town,h,shells::family(town,h),lot,seed,cache);
        p.run();
    }
    for(int i=0;i<12;++i) last[i]=id[i];
    have=true;
    return cache;
}
}
