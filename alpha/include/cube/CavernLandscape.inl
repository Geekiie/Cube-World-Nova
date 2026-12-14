// Included by CavernRelief.h inside namespace cube::caverns, after the
// districts. Polish-revision worlds (market territories 7+) no longer dig a
// mine floor as a hall with corridors. Each town floor and each Scar floor is
// an underground country under a high roof: rolling ground made like the
// overworld's (smooth noise rounded once, no single-block bumps), plateaus
// with cliffs and ramps, lakes with beaches, a river, rock pillars and
// massifs, theme forests, two or three great caverns joined by broad natural
// passes, and a walled lair at the far end. The town's camp, stair heads,
// gate, survey and treasury keep their exact original columns.
//
// Every floor of one town shares the same descent for a given row, so the
// rock between two stacked floors never thins below one block: ground stays
// at or above -9-D and the roof at or below pitch-10-D (2.2.8: landscape
// floors are landPitch=72 apart, so a vault rises 45-62 over its ground).
// The layout is a pure function of the plan, cached per thread.
#define NOVA_CAVERN_LANDSCAPE 1
namespace landscape {
inline float lattice(unsigned s,int x,int y) {return float(hash(s,x,y)&0xffffu)*(2.f/65535.f)-1.f;}
inline float fade(float t) {return t*t*(3.f-2.f*t);}
inline float ease(float t) {return fade(std::clamp(t,0.f,1.f));}
inline float vnoise(unsigned s,float x,float y) {
    const float fx=std::floor(x),fy=std::floor(y);
    const int ix=int(fx),iy=int(fy);
    const float u=fade(x-fx),v=fade(y-fy);
    const float a=lattice(s,ix,iy),b=lattice(s,ix+1,iy),c=lattice(s,ix,iy+1),d=lattice(s,ix+1,iy+1);
    return a+(b-a)*u+(c-a)*v+(a-b-c+d)*u*v;
}
// Value noise on a precomputed lattice: the same values as vnoise() for
// a whole grid without rehashing the corners of every cell.
struct Sampler {
    unsigned s=0;int ix0=0,iy0=0,nx=0,ny=0;std::vector<float> v;
    Sampler(unsigned seed,float u0,float u1,float w0,float w1):s(seed) {
        ix0=int(std::floor(std::min(u0,u1)))-1;iy0=int(std::floor(std::min(w0,w1)))-1;
        nx=int(std::floor(std::max(u0,u1)))-ix0+3;ny=int(std::floor(std::max(w0,w1)))-iy0+3;
        v.resize(std::size_t(nx*ny));
        for(int j=0;j<ny;++j)for(int i=0;i<nx;++i)v[std::size_t(j*nx+i)]=lattice(s,ix0+i,iy0+j);
    }
    float at(float u,float w)const;
};
inline float fbm(unsigned s,float x,float y) {
    return vnoise(s,x,y)*.64f+vnoise(s^0x2545f491u,x*2.07f+11.3f,y*2.07f-7.9f)*.27f+
           vnoise(s^0x9e3779b9u,x*4.13f-3.1f,y*4.13f+5.7f)*.09f;
}
inline float Sampler::at(float u,float w)const {
    const float fu=std::floor(u),fw=std::floor(w);
    const int i=int(fu)-ix0,j=int(fw)-iy0;
    if(i<0 || j<0 || i+1>=nx || j+1>=ny)return vnoise(s,u,w);
    const float *row=&v[std::size_t(j*nx+i)];
    const float a=row[0],b=row[1],c=row[nx],d=row[nx+1];
    const float x=fade(u-fu),y=fade(w-fw);
    return a+(b-a)*x+(c-a)*y+(a-b-c+d)*x*y;
}
// Floor-local extents. A southern town's country runs to -214, a northern
// town's to +293; the lake cup keeps its northern shore up to y=74.
constexpr int West=-104,East=104,SouthFar=-214,SouthNear=74,NorthNear=-46,NorthFar=293;
constexpr int ScarX=104,ScarY=88;
inline int frontier(bool north,int y) {return north?y-44:-44-y;}
// The shared descent of all floors of one town (depends on the row only).
// 2.2.6: the drop starts 100 rows out (the first floor's settlement and the near
// country stay level with the cup) and reaches 24 blocks 240 rows out.
inline int descent(bool north,int y) {
    const int e=frontier(north,y);
    return e<=100?0:int(std::lround(24.f*ease(float(e-100)/140.f)));
}
// 2.2.6 underlands: the extent of a town's floors. Every floor of a town shares one
// stack of columns (each column stores rock from its deepest floor up to the surface),
// so the land's area is set by a fixed block budget: about 36 M stored blocks, the share
// of the largest 2.2.5 city. Shallow villages get wide lands, deep cities the 2.2.5
// size. The first floor (the settlement) reaches further: only it lies under that ring.
struct Reach {int wide,ahead,behind;};
inline Reach reach(int floors,bool top) {
    floors=std::clamp(floors,1,14);
    // 2.2.8: floors landPitch apart under landToe (see CavernRelief.h); the budget rises from
    // 36 M to 46 M stored blocks (~184 MB while a traveler is by the tower or under the land).
    // 2.2.18 (the player: "They need to be MASSIVE ... a grand ass adventure you have to go through each floor"): the
    // budget doubles to 92 M stored blocks (~370 MB while a traveler is by the tower or under the land; the
    // client is large-address-aware), so every floor has twice the area, and the far reach may run to 560 (600
    // on the first floor). CavernRegions.inl fills it with a chain of great regions instead of a few passages.
    const float depth=float(landToe+45+landPitch*(floors-1)+12);
    // 2.2.224 (the player: "You can shrink the size of the dungeon floors to make them somewhat easier to find"): the
    // budget is 60 M (about 65% of 2.2.18's area: fewer regions and a shorter way; the regions and arenas keep their size).
    const float area=60000000.f/depth;
    const float side=std::sqrt(area/1.25f);
    Reach r;
    r.wide=std::max(104,int(side*.5f));
    const int length=int(side*1.25f);
    r.behind=std::clamp(length/5,20,170);
    r.ahead=std::clamp(length-88-r.behind,170,560);
    if(top){r.wide+=40;r.ahead=std::min(600,r.ahead+40);r.behind+=30;}
    return r;
}
// Patch 712 (the player, 2026-12-07: "each floor should be larger than the last one by a factor of 1.5x. This should
// also scale with dungeon level difficulty for the town ... at the absolute max, 6 times bigger than the current
// sizes"; "the boss room always spawns furthest from the staircase entrance"): the lands of linked floors
// (GrandStair.inl link_stair). Each floor has its own reach, half again the area of the floor over it, and runs
// back under that floor from the foot of the stair behind its keeper's doors, so the floors zigzag and the
// deepest (the largest) sets the size of the town's stack of columns. What bounds the growth is that stack: every
// column of it stores rock from the deepest floor to the surface, four bytes a block, so the stack is held to
// 150 M blocks (about 600 MB while a traveler is under the land) under a low town and 180 M under a high one
// (scale 0..4; it was about 82 M under a three-floor town), so a three-floor town's floors are about 230, 340 and
// 490 thousand columns (they were 220 each, 300 the first), and a deep city's floors, which share a deeper stack,
// grow by less than half each (its first floor is never under 55% of its last).
// shift is a floor's origin along the first floor's stair (rows from the town tower; odd floors run backward).
struct LinkedLand {int floors=0;Reach floor[14]{};int shift[14]{};int lo=0,hi=0,wide=0;};
inline LinkedLand linkedLand(int floors,int scale) {
    LinkedLand L;
    floors=std::clamp(floors,1,14);scale=std::clamp(scale,0,4);
    L.floors=floors;
    const double depth=double(landToe+45+landPitch*(floors-1)+12);
    const double budget=150000000.+7500000.*double(scale);
    // The first floor is about twice the old one (more under a high town); no floor passes six times the old size.
    const double firstMost=200000.*(1.+.1*double(scale));
    double last=std::min({budget/(depth*1.12),620000.,firstMost*std::pow(1.5,double(floors-1))});
    for(int pass=0;pass<5;++pass) {
        const double first=std::min(firstMost,std::max(last/std::pow(1.5,double(floors-1)),last*.55));
        const double grow=floors>1?std::min(1.5,std::pow(last/first,1./double(floors-1))):1.;
        L.lo=0;L.hi=0;L.wide=0;
        for(int f=0;f<floors;++f) {
            const double area=last/std::pow(grow,double(floors-1-f));
            Reach r;
            r.wide=std::max(104,int(std::sqrt(area/1.3)*.5));
            r.behind=20;
            const int nearRow=f==0?-44-r.behind:link_stair::NearRow;
            int length=int(area/double(2*r.wide+1));
            // Never shorter than the stair, a walk of two hundred rows, the arena and the way down: a deep city's
            // smaller floors are narrower instead.
            const int least=430+44-nearRow;
            if(length<least){length=least;r.wide=std::max(104,int(area/double(length))/2);}
            r.ahead=std::clamp(nearRow+length-44,430,1100);
            L.floor[f]=r;
            const int dir=(f&1)?-1:1;
            L.shift[f]=f==0?0:L.shift[f-1]-dir*(L.floor[f-1].ahead+link_stair::ArenaGap-link_stair::LinkRows+44);
            const int a=L.shift[f]+dir*nearRow,b=L.shift[f]+dir*(44+r.ahead);
            L.lo=std::min(L.lo,std::min(a,b));L.hi=std::max(L.hi,std::max(a,b));
            L.wide=std::max(L.wide,r.wide);
        }
        const double stored=double(2*L.wide+1)*double(L.hi-L.lo+1)*depth;
        if(stored<=budget)break;
        last*=budget/stored*.995;
    }
    return L;
}
enum : unsigned char {Open=1,Kept=2,Pad=4,Tunnel=8,Lair=16,Ledge=32,Wet=64,Shore=128};
// More (2.2.6): settlement ground, its streets and rails, a camp's pad, a worn trail.
enum : unsigned char {Town=1,Street=2,Rail=4,Camp=8,Trail=16};
// Haven (2.2.8): the safe ground at the arrival (floor 0's cup and outpost, a deeper floor's
// stair camp); warning signs stand where it gives onto the wild.
enum : unsigned char {Haven=128};
struct Cell {signed char ground=0,roof=0,water=-128;unsigned char flags=0,biome=0,more=0;
             // 2.2.12 layouts (CavernLayouts.inl): under, the floor below a deck (a bridge, a floating island,
             // a frozen lake's ice; -128 none: the column is rock up to its ground); deco, the built or grown
             // material of the column (low four bits, Deco) and its extras (Deco flags).
             signed char under=-128;unsigned char deco=0;};
enum Deco : unsigned char {DecoNone,DecoMasonry,DecoBark,DecoCrystal,DecoComb,DecoIce,DecoBasalt,DecoStalk,DecoPaving,
                           DecoLava,DecoFrost,DecoIceSheet,DecoPlanks,DecoStoneDeck,DecoRootDeck,DecoIceDeck,
                           DecoMaterial=15,DecoRail=16,DecoCanopy=32,DecoIcicles=64,DecoSconce=128};
enum Kind : unsigned char {Spire,Shard,Stalagmite,RootTree,Cap,Gear,Pylon,Pillar,Coffin,Stele,Brazier,Leavings,
                           House,Hall,Guild,Workshop,Stall,Headframe,LampPost,Cart,Tent,Fire,Crate,
                           Sign,Statue,    // 2.2.8: a warning sign at the haven's edge; a buried colossus
                           // 2.2.17: a themed floor's signature structures (FloorDesign.h, CavernRoute.inl): a great
                           // column, a cluster of prisms, a giant mushroom, an arch over the way, an obelisk, a book
                           // wall, a coral fan, a timber frame, a boulder, a web, a hanging lantern, a ribcage, and a
                           // great stalactite hanging from the roof (Drop).
                           GreatColumn,Prisms,GiantCap,WayArch,Monolith,BookWall,CoralFan,TimberFrame,Boulder,Cobweb,HangLamp,Ribcage,Hanging,Mangrove,RootArch,GroundCluster,LanternReeds,ChalkShelf,HollowRoot,StoneGarden};
struct Mark {
    short x=0,y=0,lx=0,ly=0,lz=0;
    signed char ground=0,top=0,lean=0;
    unsigned char kind=0,radius=0,stalk=0,style=0;
    bool light=false;
};
struct Beacon {short x=0,y=0,z=0;};
// A place people use: a door, a work bench, a stall, a camp fire (local x,y; kind as below).
enum SpotKind : unsigned char {Door,Work,Market,Inn,GuildDoor,CampFire,Lift,
                               Cache,Nest,   // 2.2.8: a find's chest; a creature habitat's nest
                               Lode,         // 2.2.15: a rich ore lode in a pocket's face (DeepVeins.h; owner 1 a gem lode)
                               Post,         // 2.2.17: a foe post on a themed floor (TownDepths puts the wanderers there)
                               ReturnGate,BonusCache,  // 2.2.18: the rock gate of a designed floor's way back (owner: its radius; TownDepths openGate)
                               PoiGuard};   // 2.2.224: a point of interest's guard (CavernPoi.inl; owner: role | site<<2)
// 2.2.17: what CavernRoute.inl made of a themed floor's cell (Grid::art): the main way, a side way, a
// chamber, the low way into a hidden room, its crumbling seam (ore voxels), a pool of the floor's liquid,
// the hidden room itself.
enum Art : unsigned char {ArtRoute=1,ArtSide=2,ArtChamber=4,ArtLow=8,ArtSeal=16,ArtPool=32,ArtHidden=64,ArtWaymark=128};
struct Spot {short x=0,y=0;unsigned char kind=0,owner=0;};
// 2.2.8 wonders: two or three named set-pieces on every land, each with its own ground, light,
// growth and silhouette (CavernWonders*.inl). Deeper floors draw the stranger ones.
enum WonderKind : unsigned char {Lanternwood,Cathedral,Falls,Gorge,Colossus,Rime,Glowpools,Garden,Chasm,WonderKinds};
struct Wonder {short x=0,y=0,r=0;unsigned char kind=0;float angle=0.f;signed char level=0,deep=0;};
// 2.2.8: the floor keeper's favourite places.
enum Haunt : unsigned char {DenHaunt,WaterHaunt,LookoutHaunt,MouthHaunt};
struct JourneyStop {short x,y;unsigned char kind;};
struct RouteFooting {short x,y,h;};
// 2.2.224 points of interest (CavernPoi.inl): a placed site, its authored voxels (sorted by cell, then height; drawn
// over the column by the painter), its fixtures (TownDepths furnishes them as zone objects) and the regions they sit in.
struct PoiVoxel {int cell;signed char h;unsigned char type,r,g,b,site;};   // type: BlockType (13 glow); bit 0x80 a door voxel
struct PoiSite {short x=0,y=0,r=0;signed char ground=0;unsigned char def=0,size=0;short region=-1;float angle=0.f;};
struct PoiFixture {short x=0,y=0;signed char z=0;unsigned char site=0,kind=0,slot=0,object=0,rot=0,arg=0;};
struct RegionSite {short x=0,y=0,r=0;unsigned char role=0;short parent=-1;};
struct Grid {
    std::vector<JourneyStop> journey;
    std::vector<RouteFooting> approach;
    std::vector<RouteFooting> landings;
    struct Leg {std::vector<RouteFooting> turns;int tenths=0;};
    std::vector<Leg> legs;
    unsigned seed=0;int theme=-1,form=-1;bool north=false,scar=false,varied=false,top=false,landscape=false,valid=false;
    bool linked=false,below=false;   // patch 712: a linked floor (link_stair); below, the keeper's doors stand behind its arena
    int oy=0;                        // patch 712: the row of the floor's origin (Plan::originY); every y here includes it
    int depth=0;
    int look=-1;   // 2.2.11: the floor's theme (deep_floors), -1 none
    int x0=0,y0=0,w=0,h=0;
    std::vector<Cell> cells;
    std::vector<Mark> marks;
    std::vector<int> spalls; // weathered stone chips on the physically surveyed public approaches
    std::vector<std::vector<unsigned short>> tiles;int tw=0,th=0;
    int lairX=0,lairY=0,lairR=0,lairGround=0;
    // 2.2.8 the keeper's range (town lands): how far from its den it hunts, and its
    // favourite places (0 the den, then water, a lookout, the trail mouth; kind as Haunt).
    int territory=0,haunts=0;Spot haunt[4]{};
    int bands=0,bandAt[3]={};
    int beacons=0;Beacon beacon[5]{};
    int repairs=0;
    int wide=104,ahead=0,behind=0;
    std::vector<Spot> spots;      // settlement doors and benches, camp fires
    // 2.2.14: the walking lanes (1 within two blocks of a way a traveler takes; build, below). No tuft
    // or ground growth stands on them (piece()). Empty: none.
    std::vector<unsigned char> lanes;
    std::vector<unsigned char> art;   // 2.2.17: Art bits per cell (themed floors with a design; empty otherwise)
    std::vector<unsigned short> currentTile; // nearest surveyed flow vector for each 8-block tile
    std::vector<std::array<short,4>> current; // position and downstream direction, sampled along a stream
    std::vector<unsigned char> landCover,ecology;  // physical underland terrain and spawn habitat
    short regionChain=0,regionSides=0;   // 2.2.18: a designed floor's great regions on the way (the arena too) and beside it
    int camps=0;Spot camp[6]{};  // camps on the routes and in the side country
    int wonders=0;Wonder wonder[4]{};
    // 2.2.8 the Stillwater ferry (FerryRoute.inl): its two stops (floor-local) and water level.
    bool ferry=false;short ferryA[2]{},ferryB[2]{};signed char ferryWater=0;
    // 2.2.224: the designed floor's regions (CavernRegions.inl order: the chain, then the side regions) and its points
    // of interest (CavernPoi.inl stampPois, after the floor is finished).
    std::vector<RegionSite> regions;
    std::vector<std::array<short,2>> trunk;   // patch 713: a linked floor's main way, a point a block (build to shapeUnderland)
    std::vector<PoiSite> pois;
    std::vector<PoiVoxel> poiVoxels;
    std::vector<PoiFixture> poiFixtures;
    // Patch 751 (CavernAnchor.inl): the pieces left with nothing holding them, as (cell<<8)|(h+128), sorted. piece()
    // leaves them out, so the painter and every reader of the floor agree.
    std::vector<unsigned> pruned;
    int poiForce=-1;   // 2.2.224 probes only (poi::forced): the point of interest forced onto the floor
    bool inside(int x,int y)const{return x>=x0 && y>=y0 && x<x0+w && y<y0+h;}
    const Cell &at(int x,int y)const{
        static const Cell rock{};
        return inside(x,y)?cells[std::size_t((y-y0)*w+(x-x0))]:rock;
    }
};
// Landform of each habitat. Lengths are blocks; noise thresholds are tuned
// on the value noise above (its values gather near zero).
struct Style {
    float hill,hillWave,knoll,knollWave;
    float ledge,ledgeAt,rampAt;          // plateau height, plateau threshold, ramp threshold
    float massAt,massWave;int massLattice,massSize;
    float lakeAt;int lakeDepth;
    int river;float riverBend;
    int pillarGrid,pillarRadius;float pillarChance;
    int terrace;float terraceSharp;
    float cupSink;
    int markGrid;float markChance;
};
inline const Style &style(int theme) {
    static const Style styles[6]={
        // Prism Quarry: fault plateaus with sheer faces, blade massifs, crystal groves, clear pools.
        {2.f,60.f,1.2f,18.f, 7.f,.20f,-.10f, .40f,40.f,0,0, .55f,3, 0,0.f, 21,3,.42f, 0,0.f, 2.5f, 12,.62f},
        // Brass Works: broad worked terraces, ruined block halls, a canal, old shaft works.
        // 2.2.9: terrace edges ease over .40 of a step (was .16: three-block risers, a wall a step).
        {4.f,62.f,.8f,24.f, 0.f,9.f,0.f, 9.f,0.f,26,12, .62f,2, 3,8.f, 0,0,0.f, 3,.40f, 2.f, 15,.50f},
        // Stillwater Reach: low shores round a great lake with islands, stalagmite columns, a river.
        {2.5f,64.f,1.f,22.f, 3.f,.30f,.15f, .55f,52.f,0,0, -.02f,5, 4,22.f, 23,3,.45f, 0,0.f, 2.f, 15,.55f},
        // Root Commons: rolling hills, a winding river valley, giant root trees.
        {4.5f,52.f,1.6f,20.f, 4.f,.30f,.15f, .50f,48.f,0,0, .50f,3, 4,26.f, 0,0,0.f, 0,0.f, 2.f, 16,.62f},
        // Cinder Exchange: hummocky knolls and spore pools under a forest of ember caps.
        {2.5f,44.f,2.6f,15.f, 3.f,.32f,.15f, .55f,46.f,0,0, .44f,2, 0,0.f, 0,0,0.f, 0,0.f, 2.f, 10,.74f},
        // Midnight Vault: a stepped necropolis of terraces, vault blocks, colonnades and tombs.
        // 2.2.9: terrace edges ease over .40 of a step (was .20, four-block risers).
        {5.f,72.f,.5f,30.f, 0.f,9.f,0.f, 9.f,0.f,22,8, .70f,2, 0,0.f, 0,0,0.f, 4,.40f, 3.f, 13,.52f},
    };
    return styles[std::clamp(theme,0,5)];
}
// Original fixtures of the town cup that keep their exact columns.
inline bool hardTown(const Plan &p,int x,int y) {
    if(landing(x,y) || originalShaft(x,y) || station(x,y) || arena(x,y))return true;
    if(box(x,y,-49,36,9,7))return true;
    // Only the first floor has the tower's flights and the landing bay overhead.
    // 2.2.9: a land's first floor has neither (its stair runs straight out, grand_stair).
    if(p.top && !(p.landscape && p.wide>0) && (box(x,y,18,0,8,9) || box(x,y,0,0,13,13)))return true;
    const auto &trap=cavern_traps::crossings[p.theme];
    if(std::abs(x-trap.x)<=trap.radiusX+3 && std::abs(y-trap.y)<=trap.radiusY+3)return true;
    for(const auto &s:mine_light::sockets[p.theme])if(std::abs(x-s.x)+std::abs(y-s.y)<=3)return true;
    if(basin_craft::pathDistance(p.seed,x,y)<=4)return true;
    for(int k=0;k<2;++k){const auto s=basin_craft::site(p.seed,k);if(districts::square(x-s.x,y-s.y)<=11*11)return true;}
    constexpr int steps[][2]={{12,31},{-15,23},{-34,15},{-23,0}};
    for(const auto &s:steps)if(box(x,y,s[0],s[1],2,2))return true;
    return false;
}
// The stair sleeve band and the sealed survey/treasury shell are never cut.
inline bool sealedTown(int x,int y) {
    return (std::abs(x)>=51 && std::abs(y)<=42) || (x>=3 && x<=30 && y>=33 && y<=51);
}
struct Anchor {int x,y,r;float level;bool natural;};
inline void chamfer(std::vector<float> &d,int w,int h) {
    constexpr float D=1.41421f;
    for(int y=0;y<h;++y)for(int x=0;x<w;++x) {
        const int i=y*w+x;float v=d[i];
        if(x>0)v=std::min(v,d[i-1]+1.f);
        if(y>0){v=std::min(v,d[i-w]+1.f);if(x>0)v=std::min(v,d[i-w-1]+D);if(x+1<w)v=std::min(v,d[i-w+1]+D);}
        d[i]=v;
    }
    for(int y=h-1;y>=0;--y)for(int x=w-1;x>=0;--x) {
        const int i=y*w+x;float v=d[i];
        if(x+1<w)v=std::min(v,d[i+1]+1.f);
        if(y+1<h){v=std::min(v,d[i+w]+1.f);if(x+1<w)v=std::min(v,d[i+w+1]+D);if(x>0)v=std::min(v,d[i+w-1]+D);}
        d[i]=v;
    }
}
// Clamp ground to within `slope` per block of every fixed source.
inline void limit(std::vector<float> &g,const std::vector<float> &lo0,const std::vector<float> &hi0,
                  const std::vector<unsigned char> &fixed,int w,int h,float slope) {
    std::vector<float> lo(lo0),hi(hi0);
    const float s1=slope,s2=slope*1.41421f;
    {
        for(int y=0;y<h;++y)for(int x=0;x<w;++x) {
            const int i=y*w+x;
            auto take=[&](int j,float s){lo[i]=std::max(lo[i],lo[j]-s);hi[i]=std::min(hi[i],hi[j]+s);};
            if(x>0)take(i-1,s1);
            if(y>0){take(i-w,s1);if(x>0)take(i-w-1,s2);if(x+1<w)take(i-w+1,s2);}
        }
        for(int y=h-1;y>=0;--y)for(int x=w-1;x>=0;--x) {
            const int i=y*w+x;
            auto take=[&](int j,float s){lo[i]=std::max(lo[i],lo[j]-s);hi[i]=std::min(hi[i],hi[j]+s);};
            if(x+1<w)take(i+1,s1);
            if(y+1<h){take(i+w,s1);if(x+1<w)take(i+w+1,s2);if(x>0)take(i+w-1,s2);}
        }
    }
    for(int i=0;i<w*h;++i)if(!fixed[i] && lo[i]<=hi[i])g[i]=std::clamp(g[i],lo[i],hi[i]);
}
#include "cube/FerryRoute.inl"
// The wonder whose disc (grown by `margin`) holds (x,y), or -1.
inline int wonderAt(const Grid &G,int x,int y,int margin=0) {
    for(int k=0;k<G.wonders;++k) {
        const auto &w=G.wonder[k];
        const int r=w.r+margin+(w.kind==Gorge || w.kind==Chasm?6:0);
        if(districts::square(x-w.x,y-w.y)<=r*r)return k;
    }
    return -1;
}
// Where a gorge or chasm runs: the distance along its line and across it.
inline void cleft(const Wonder &w,int x,int y,float &along,float &off) {
    const float ca=std::cos(w.angle),sa=std::sin(w.angle),dx=float(x-w.x),dy=float(y-w.y);
    along=dx*ca+dy*sa;off=std::fabs(-dx*sa+dy*ca);
}
inline bool bridgeDeck(const Grid &G,int x,int y,const Wonder **at=nullptr) {
    const int k=wonderAt(G,x,y);
    if(k<0 || G.wonder[k].kind!=Chasm)return false;
    float along,off;cleft(G.wonder[k],x,y,along,off);
    if(std::fabs(along)>2.5f || off>7.5f || std::fabs(along)>float(G.wonder[k].r)+6.f)return false;
    if(at)*at=&G.wonder[k];
    return true;
}
// Patch 712: the row's drop under the floor's datum (none on a linked floor, which is level from end to end).
inline int landDescent(const Grid &G,int y) {return G.linked?0:descent(G.north,y);}
// Patch 712: a linked floor below the first is laid out about its own origin (the head of its stair) like the first
// floor, then moved to where that origin lies (Plan::originY rows from the town tower). Every row the grid stores
// moves with it; the cells and the spatial indexes are kept by offset from y0 and need nothing.
inline void setDown(Grid &G,int rows) {
    if(!rows)return;
    const short d=short(rows);
    G.oy+=rows;G.y0+=rows;G.lairY+=rows;
    for(auto &q:G.journey)q.y+=d;
    for(auto &q:G.approach)q.y+=d;
    for(auto &q:G.landings)q.y+=d;
    for(auto &leg:G.legs)for(auto &q:leg.turns)q.y+=d;
    for(auto &m:G.marks){m.y+=d;m.ly+=d;}
    for(auto &q:G.haunt)q.y+=d;
    for(auto &q:G.beacon)q.y+=d;
    for(auto &q:G.spots)q.y+=d;
    for(auto &q:G.current)q[1]+=d;
    for(auto &q:G.camp)q.y+=d;
    for(auto &q:G.wonder)q.y+=d;
    G.ferryA[1]+=d;G.ferryB[1]+=d;
    for(auto &q:G.regions)q.y+=d;
    for(auto &q:G.pois)q.y+=d;
    for(auto &q:G.poiFixtures)q.y+=d;
}
// The distance of a row along the floor's stair from its origin (grand_stair's v), and the row at a distance.
inline int alongOf(const Grid &G,int y) {return grand_stair::along(G.north,y-G.oy);}
inline int rowAt(const Grid &G,int v) {return G.oy+grand_stair::yAt(G.north,v);}
#include "cube/UnderlandTerrain.inl"
inline void build(Grid &G,const Plan &p,bool scar) {
    G=Grid{};
    G.seed=p.seed;G.theme=p.theme;G.form=p.form;G.north=p.countryNorth;G.scar=scar;G.varied=p.varied;G.top=p.top;G.landscape=p.landscape;G.depth=p.depth;G.valid=true;
    G.look=(!scar && p.look>=0 && p.look<deep_floors::Count)?p.look:-1;
    const deep_floors::Theme *floorLook=G.look>=0?&deep_floors::themes[G.look]:nullptr;
    const Style &S=style(p.theme);
    const bool north=p.countryNorth;
    const float k=scar?1.3f:1.f;
    // 2.2.6: a town floor with a reach is a whole land: wider, longer, wrapped round
    // the cup on both flanks (from 68 out) and behind it.
    const bool wideLand=!scar && p.wide>0;
    // 2.2.9: a land's first floor is reached by the one straight stair (GrandStair.inl).
    // Patch 712: so is every linked floor (link_stair): a lower one by the stair from the doors of the floor above.
    const bool grand=wideLand && p.landscape && (p.top || p.linked);
    const bool linkedLower=grand && p.linked && !p.top;   // entered through the turning hall, not the tower
    // The keeper's doors stand behind every linked floor's arena, with a door hall behind them; where a floor lies
    // below, the way down leaves that hall (on the last floor the hall is the town's treasury).
    const bool gateBelow=grand && p.linked;
    const bool legsBelow=gateBelow && p.below;
    const int gateRows=legsBelow?link_stair::LinkRows:link_stair::LastRows;
    G.linked=gateBelow;G.below=legsBelow;
    const int landW=wideLand?p.wide:East;
    G.wide=landW;G.ahead=wideLand?p.ahead:0;G.behind=wideLand?p.behind:0;
    if(scar){G.x0=-ScarX;G.w=2*ScarX+1;G.y0=-ScarY;G.h=2*ScarY+1;}
    else if(north){G.x0=-landW;G.w=2*landW+1;
                   G.y0=linkedLower?link_stair::NearRow:G.linked?-44-p.behind:wideLand?std::min(NorthNear,-44-p.behind):NorthNear;
                   G.h=(wideLand?44+p.ahead:NorthFar)-G.y0+1;}
    else {G.x0=-landW;G.w=2*landW+1;G.y0=wideLand?-44-p.ahead:SouthFar;
          G.h=(linkedLower?-link_stair::NearRow:G.linked?44+p.behind:wideLand?std::max(SouthNear,52+p.behind):SouthNear)-G.y0+1;}
    const int W=G.w,H=G.h,N=W*H;
    auto X=[&](int i){return G.x0+i%W;};
    auto Y=[&](int i){return G.y0+i/W;};
    auto id=[&](int x,int y){return (y-G.y0)*W+(x-G.x0);};
    const unsigned s=p.seed^(scar?0x5ca12u:0x1a9d5u);
    // 2.2.225 (the player: the Glowworm Grotto "is always the same shape"): a grotto floor's chain of great regions takes
    // one of three figures by its seed (a ring round the cup, a trunk with deep wings, a hub with spokes; CavernRegions
    // and CavernRoute read the figure here), not always the ring.
    auto figureOf=[&](const floor_design::Design &d)->int{
        if(G.look!=11)return d.figure;
        static constexpr unsigned char figures[3]={floor_design::FigureRing,floor_design::FigureTree,floor_design::FigureHub};
        return figures[hash(s^0x9f1u,G.look,p.depth)%3u];
    };
    // Row datum and vertical bounds.
    std::vector<int> drop(H,0);
    // Patch 712: linked floors run opposite ways, so they share no descent (each is level from end to end).
    for(int j=0;j<H;++j)drop[j]=(scar || G.linked)?0:descent(north,G.y0+j);
    // The first floor keeps six more blocks of rock under the open country
    // round the town, whose surface may fall away from the town's grade.
    // 2.2.8: a land's floors are landPitch apart (the first landToe under the grade), so its
    // roof may rise to pitch-10 over the datum (toe-16 under the open country round the town).
    const int pitchHere=p.landscape?landPitch:pitch,toeHere=p.landscape?landToe:toe;
    auto roofMax=[&](int i){
        if(scar)return 40;
        const int row=i/W;
        return (p.top && (frontier(north,G.y0+row)>0 || std::abs(G.x0+i%W)>50)?toeHere-16:
                (p.top?toeHere:pitchHere)-10)-drop[std::size_t(row)];
    };
    auto groundMin=[&](int i){return scar?-10:-9-drop[i/W];};
    auto groundMax=[&](int i){return scar?14:roofMax(i)-7;};
    // The frame: "along" runs from the arrival to the lair, "across" spans it.
    const bool lakeCup=!scar && p.theme==2;
    const int cupNorth=lakeCup?74:44;
    const int eStart=north?cupNorth-44+1:1;
    const int eMax=scar?2*ScarX:wideLand?p.ahead:(north?NorthFar-44:-44-SouthFar);
    auto along=[&](int x,int y){return scar?x+ScarX:frontier(north,y);};
    auto across=[&](int x,int y){return scar?y:x;};
    // 0 plain rock, 1 natural ground, 2 kept original column, 4 sealed rock.
    std::vector<unsigned char> kind(N,0),solid(N,1),flag(N,0);
    std::vector<float> g(N,0.f);
    std::vector<signed char> keptRoof(N,0),water(N,-128);
    std::vector<unsigned char> cupCell(N,0);
    // Wall lines of the outline depend on one coordinate each.
    std::vector<float> rowA(H),rowB(H),colA(W),colB(W);
    for(int j=0;j<H;++j) {
        const float y=float(G.y0+j),e=float(frontier(north,G.y0+j));
        rowA[std::size_t(j)]=scar?vnoise(s^0x11u,y/26.f,3.f):vnoise(s^0x21u,y/17.f,2.f);
        rowB[std::size_t(j)]=scar?vnoise(s^0x11u,y/26.f,9.f):vnoise(s^0x21u,y/17.f,7.f);
        if(!scar && e>=0.f) {
            rowA[std::size_t(j)]=vnoise(s^0x31u,e/28.f,1.f);rowB[std::size_t(j)]=vnoise(s^0x32u,e/28.f,1.f);
        }
    }
    for(int i=0;i<W;++i) {
        const float x=float(G.x0+i);
        colA[std::size_t(i)]=scar?vnoise(s^0x12u,x/26.f,3.f):vnoise(s^0x22u,x/17.f,5.f);
        colB[std::size_t(i)]=scar?vnoise(s^0x12u,x/26.f,9.f):vnoise(s^0x33u,x/22.f,2.f);
    }
    // The land's natural edge: a ragged box with rounded corners, inset 3..12 blocks.
    auto outline=[&](int x,int y,int row,int col) {
        const float side=3.f+9.f*((x<0?rowA:rowB)[std::size_t(row)]+1.f)*.5f;
        const float nearIn=3.f+9.f*(colA[std::size_t(col)]+1.f)*.5f,away=3.f+9.f*(colB[std::size_t(col)]+1.f)*.5f;
        const float dx=float(std::abs(x))-(float(landW)-side);
        const float top=float(G.y0+H-1)-away,bottom=float(G.y0)+nearIn;
        if(dx>0.f || float(y)>top || float(y)<bottom)return false;
        // Round the four corners over 48 blocks.
        const float cx=float(std::abs(x))-(float(landW)-side-48.f);
        const float cy=std::max(float(y)-(top-48.f),(bottom+48.f)-float(y));
        return cx<=0.f || cy<=0.f || cx*cx+cy*cy<=48.f*48.f;
    };
    for(int i=0;i<N;++i) {
        const int x=X(i),y=Y(i),row=i/W,col=i%W;
        if(x<=G.x0+1 || x>=G.x0+W-2 || y<=G.y0+1 || y>=G.y0+H-2){kind[i]=4;continue;}
        if(wideLand) {
            const int e=frontier(north,y);
            const bool cupRow=y>=-44 && y<=cupNorth;
            const bool core=std::abs(x)<=66 && y>=-48 && y<=std::max(cupNorth,48)+4;
            // The flanks beside the cup and the country behind it, clear of the core
            // stack (cup, stair sleeve, survey and treasury shells).
            if((cupRow && std::abs(x)>=68) || (!cupRow && e<eStart && !core)) {
                kind[i]=outline(x,y,row,col)?1:0;
                continue;
            }
            if(!cupRow && e<eStart){kind[i]=4;continue;}
            if(!cupRow) {
                // Buttresses frame the cup's mouth; past them the country opens wide.
                const bool buttress=e-eStart<20 && std::abs(x)>=54 && std::abs(x)<=70;
                kind[i]=(!buttress && outline(x,y,row,col))?1:0;
                continue;
            }
        }
        if(scar) {
            const float inX=2.f+8.f*((x<0?rowA:rowB)[std::size_t(row)]+1.f)*.5f;
            const float inY=2.f+8.f*((y<0?colA:colB)[std::size_t(col)]+1.f)*.5f;
            kind[i]=(std::abs(x)<=ScarX-inX && std::abs(y)<=ScarY-inY)?1:0;
            continue;
        }
        const int e=frontier(north,y);
        const bool cup=y>=-44 && y<=cupNorth;
        if(cup) {
            cupCell[i]=1;
            // Patch 712: a linked floor keeps none of the old cup's fixtures (the sleeve stair, its landings, the shaft).
            const bool hard=!G.linked && (lakeCup || hardTown(p,x,y));
            if(hard) {
                const auto c=originalTownColumn(p,x,y);
                // 2.2.6: the tower stair ends on floor 0 at the cup's grade (its last
                // landing is at bed+0, x 9..12). The arrival hall from that landing
                // east under the bay is level, dry and high enough to walk out, so the
                // stair never ends against a form's raised ground or a closed column.
                if(p.top && !grand && x>=9 && x<=26 && std::abs(y)<=7) {
                    kind[i]=2;g[i]=0.f;water[i]=-128;
                    keptRoof[i]=static_cast<signed char>(std::max(c.open?c.roof:0,p.landscape?std::min(roofMax(i)-4,30):12));
                    continue;
                }
                if(c.open && p.landscape && !landing(x,y) && !originalShaft(x,y) && !box(x,y,-49,36,9,7) &&
                   !box(x,y,49,-36,9,7) && !arena(x,y) && !(x>=0 && x<=34 && y>=28 && y<=54)) {
                    // 2.2.8 tall lands: the cup's old fixtures keep their ground, but its vault
                    // rises far over them (the stair vestibules, sleeve and survey stay as built).
                    const int lift=24+int(10.f*(vnoise(s^0x5a1u,float(x)/23.f,float(y)/23.f)+1.f)*.5f);
                    kind[i]=2;g[i]=float(c.ground);water[i]=static_cast<signed char>(c.water>c.ground?c.water:-128);
                    keptRoof[i]=static_cast<signed char>(std::max(c.roof,std::min(roofMax(i)-4,c.ground+lift)));
                    continue;
                }
                if(c.open){kind[i]=2;g[i]=float(c.ground);keptRoof[i]=static_cast<signed char>(c.roof);
                           water[i]=static_cast<signed char>(c.water>c.ground?c.water:-128);continue;}
                // A closed rock cell of the lake cup may be cut for a passage.
                kind[i]=(!lakeCup || sealedTown(x,y) || landing(x,y) || originalShaft(x,y) || std::abs(x)>50)?4:0;
                continue;
            }
            if(!linkedLower && sealedTown(x,y)){kind[i]=4;continue;}
            const float insetX=1.f+3.f*((x<0?rowA:rowB)[std::size_t(row)]+1.f)*.5f;
            const float insetY=1.f+3.f*(colA[std::size_t(col)]+1.f)*.5f;
            const bool inX=std::abs(x)<=50-insetX;
            const bool inY=north?y>=-44+insetY:y<=44-insetY;
            kind[i]=(inX && inY)?1:(std::abs(x)<=50?0:4);
            continue;
        }
        if(e<eStart){kind[i]=4;continue;}
        const int depth=e-eStart;
        float wide=100.f-2.f-10.f*((x<0?rowA:rowB)[std::size_t(row)]+1.f)*.5f;
        if(depth<44)wide=std::min(wide,50.f+depth*1.4f);
        const float reach=float(eMax)-2.f-6.f*(colB[std::size_t(col)]+1.f)*.5f;
        kind[i]=(std::abs(x)<=wide && e<=reach)?1:0;
    }
    // Natural ground before features.
    const float strike=float(hash(s,7,7)%628u)*.01f;
    const float cs=std::cos(strike),sn=std::sin(strike);
    const float xa=float(G.x0),xb=float(G.x0+W-1),ya=float(G.y0),yb=float(G.y0+H-1);
    // A rotated field (the quarry's fault strike) needs the box of all four corners.
    auto turned=[&](float scale,float stretch,float &u0,float &u1,float &w0,float &w1) {
        u0=w0=1e9f;u1=w1=-1e9f;
        for(float x:{xa,xb})for(float y:{ya,yb}) {
            const float u=(x*cs+y*sn)*stretch*scale,w=(-x*sn+y*cs)*scale;
            u0=std::min(u0,u);u1=std::max(u1,u);w0=std::min(w0,w);w1=std::max(w1,w);
        }
    };
    // 2.2.6 habitats: a land is a patchwork of regions round seeds on a jittered
    // 104-block lattice. The region at the cup keeps the floor's own habitat; about
    // half the rest share it and the others take one of two neighbouring habitats,
    // each with its own landform, growth and landmarks. Borders blend over 12 blocks.
    struct Seed {int x,y,theme;};
    std::vector<Seed> seeds;
    std::vector<unsigned char> regionA(N,0),regionB(N,0);
    std::vector<float> border(N,99.f);
    const int sec1=(p.theme+1+int(hash(s,21,4)%5u))%6;
    int sec2=(sec1+1+int(hash(s,22,4)%4u))%6;
    if(sec2==p.theme)sec2=(sec2+1)%6;
    if(sec2==sec1)sec2=(sec1+2)%6;
    if(sec2==p.theme)sec2=(sec2+1)%6;
    {
        const int RC=scar?4096:104;
        const int lx0=(G.x0+4096)/RC-1,lx1=(G.x0+W+4096)/RC+1,ly0=(G.y0+4096)/RC-1,ly1=(G.y0+H+4096)/RC+1;
        const int lw=lx1-lx0+1;
        std::vector<int> lattice(std::size_t(lw*(ly1-ly0+1)),-1);
        int home=-1;long long homeDistance=1ll<<60;
        for(int cj=ly0;cj<=ly1;++cj)for(int ci=lx0;ci<=lx1;++ci) {
            const unsigned h=hash(s^0x77u,ci,cj);
            Seed q;
            q.x=ci*RC-4096+RC/2+int(h%unsigned(RC*2/3))-RC/3;
            q.y=cj*RC-4096+RC/2+int((h>>9)%unsigned(RC*2/3))-RC/3;
            const unsigned pick=(h>>18)%10u;
            q.theme=(!wideLand && G.w<=2*East+1 && pick<6)||pick<5?p.theme:pick<8?sec1:sec2;
            lattice[std::size_t((cj-ly0)*lw+(ci-lx0))]=int(seeds.size());
            const long long d=districts::square(q.x,q.y+(north?-30:30));
            if(d<homeDistance){homeDistance=d;home=int(seeds.size());}
            seeds.push_back(q);
        }
        if(home>=0)seeds[std::size_t(home)].theme=p.theme;
        // 2.2.11 (the player: "each floor should have one fixed biome, not multiple per floor"): a
        // revision-7 town floor is all one habitat, its theme's. The lattice draws above stay.
        if(scar || p.landscape)for(auto &q:seeds)q.theme=p.theme;
        for(int i=0;i<N;++i) {
            if(kind[i]==4)continue;
            const int x=X(i),y=Y(i),ci=(x+4096)/RC,cj=(y+4096)/RC;
            int best=-1,second=-1;long long d1=1ll<<60,d2=1ll<<60;
            for(int dj=-1;dj<=1;++dj)for(int di=-1;di<=1;++di) {
                const int li=ci+di-lx0,lj=cj+dj-ly0;
                if(li<0 || lj<0 || li>=lw || lj>ly1-ly0)continue;
                const int k2=lattice[std::size_t(lj*lw+li)];
                if(k2<0)continue;
                const long long d=districts::square(x-seeds[std::size_t(k2)].x,y-seeds[std::size_t(k2)].y);
                if(d<d1){d2=d1;second=best;d1=d;best=k2;}
                else if(d<d2){d2=d;second=k2;}
            }
            if(best<0)continue;
            regionA[i]=static_cast<unsigned char>(best&255);
            regionB[i]=static_cast<unsigned char>((second<0?best:second)&255);
            if(second>=0) {
                const auto &a=seeds[std::size_t(best)],&b=seeds[std::size_t(second)];
                const float gap=std::sqrt(float(districts::square(a.x-b.x,a.y-b.y)));
                border[i]=float(d2-d1)/(2.f*std::max(1.f,gap));
            }
        }
    }
    auto themeAt=[&](int i){return cupCell[i] || kind[i]==2?p.theme:seeds[std::size_t(regionA[i])].theme;};
    // One set of lattice noise per habitat in use.
    struct Relief {
        bool used=false;float hk=0,kk=0,qk=0,rk=0;
        std::unique_ptr<Sampler> hill1,hill2,hill3,knolls,ledges,ramps;
    };
    std::array<Relief,6> relief;
    auto noise=[&](int t)->const Relief&{
        auto &r=relief[std::size_t(t)];
        if(r.used)return r;
        const Style &T=style(t);
        r.used=true;
        r.hk=1.f/(T.hillWave*k);r.kk=1.f/(T.knollWave*k);r.qk=1.f/(40.f*k);r.rk=1.f/(26.f*k);
        const float hk=r.hk,kk=r.kk,qk=r.qk,rk=r.rk;
        r.hill1.reset(new Sampler(s^0x41u,xa*hk,xb*hk,ya*hk,yb*hk));
        r.hill2.reset(new Sampler(s^0x41u^0x2545f491u,xa*hk*2.07f+11.3f,xb*hk*2.07f+11.3f,ya*hk*2.07f-7.9f,yb*hk*2.07f-7.9f));
        r.hill3.reset(new Sampler(s^0x41u^0x9e3779b9u,xa*hk*4.13f-3.1f,xb*hk*4.13f-3.1f,ya*hk*4.13f+5.7f,yb*hk*4.13f+5.7f));
        r.knolls.reset(new Sampler(s^0x42u,xa*kk,xb*kk,ya*kk,yb*kk));
        float lu0=xa*qk,lu1=xb*qk,lw0=ya*qk,lw1=yb*qk;
        if(t==0)turned(qk,.45f,lu0,lu1,lw0,lw1);
        r.ledges.reset(new Sampler(s^0x43u,lu0,lu1,lw0,lw1));
        r.ramps.reset(new Sampler(s^0x44u,xa*rk,xb*rk,ya*rk,yb*rk));
        return r;
    };
    auto landform=[&](int t,float x,float y,bool &ledge) {
        const Style &T=style(t);
        const auto &r=noise(t);
        const float hx=x*r.hk,hy=y*r.hk;
        float n=T.hill*(r.hill1->at(hx,hy)*.64f+r.hill2->at(hx*2.07f+11.3f,hy*2.07f-7.9f)*.27f+
                        r.hill3->at(hx*4.13f-3.1f,hy*4.13f+5.7f)*.09f)+
                T.knoll*r.knolls->at(x*r.kk,y*r.kk);
        if(T.ledge>0.f) {
            float qx=x*r.qk,qy=y*r.qk;
            if(t==0){qx=(x*cs+y*sn)*.45f*r.qk;qy=(-x*sn+y*cs)*r.qk;}
            const float q=r.ledges->at(qx,qy);
            const bool ramp=r.ramps->at(x*r.rk,y*r.rk)<T.rampAt;
            const float wide=ramp?.62f:.035f;
            const float lift=ease((q-T.ledgeAt)/wide);
            n+=T.ledge*(scar?1.5f:1.f)*lift;
            if(lift>.5f)ledge=true;
        }
        if(T.terrace>0) {
            const float tt=n/float(T.terrace),base=std::floor(tt),f=tt-base;
            n=float(T.terrace)*(base+ease((f-.5f)/T.terraceSharp+.5f));
        }
        return n;
    };
    for(int i=0;i<N;++i) {
        if(kind[i]==2 || kind[i]==4)continue;
        const float x=float(X(i)),y=float(Y(i));
        const int ta=themeAt(i);
        bool ledge=false,otherLedge=false;
        float n=landform(ta,x,y,ledge);
        if(!cupCell[i] && border[i]<12.f) {
            const int tb=seeds[std::size_t(regionB[i])].theme;
            if(tb!=ta) {
                const float w=.5f*(1.f-ease(border[i]/12.f));
                n=n*(1.f-w)+landform(tb,x,y,otherLedge)*w;
            }
        }
        if(ledge)flag[i]|=Ledge;
        if(scar)n*=1.4f;
        else if(cupCell[i])n=n*.6f-S.cupSink;
        else n-=float(drop[i/W]);
        g[i]=n;
        if(kind[i]==1)solid[i]=0;
    }
    for(int i=0;i<N;++i)if(kind[i]==2)solid[i]=0;
    // Lair: a walled hollow at the far end with one broad and one narrow mouth.
    int lairX=72,lairY=0;
    const auto &land=countryOf(p);
    if(!scar){const auto K=land.keeper();lairX=K.x;lairY=K.y;}
    // 2.2.18: a designed floor's arena keeps its whole round inside the land (the keeper's country spot, node 9,
    // where it is set down, stays well inside the arena): drawn in from the far end and the sides as needed.
    if(!scar && floorLook && wideLand && p.landscape && G.look>=0 && floor_design::of(G.look)) {
        const int need=std::max<int>(37,floor_design::of(G.look)->arena)+10;
        const int e=frontier(north,lairY);
        const int inE=std::clamp(need-(eMax-14-e),0,need-16),inX=std::clamp(need-(landW-14-std::abs(lairX)),0,need-16);
        const int e2=e-inE;
        lairY=north?e2+44:-44-e2;
        lairX-=(lairX<0?-1:1)*inX;
    }
    // Patch 712 (the player: "the boss room always spawns furthest from the staircase entrance"): a linked floor's arena
    // is on the land's centre line at its far end, with room past it for the keeper's doors and the way down.
    // Patch 713 (the player, 2026-12-08: "Make sure that the boss isn't always just a straight path from the entrance to
    // the boss. The layouts are too consistent. It doesn't have to be like a symmetrical dungeon"): the stair came
    // down on the centre line, the arena lay on it at the far end, and a trunk or hub floor (Mudroot Burrows, Firefly
    // Hollow, the Brass Works, the Beetle Hive: the floors a new traveler meets first) ran its chain of regions
    // straight between them. Each linked floor now takes a side by its seed (linkSide): its arena stands off the
    // centre line toward that side and is entered from that side, never from the front; a trunk's chain must first
    // swing out to the other side of the land and then cross back (CavernRegions.inl), a hub's heart lies off the
    // centre; and a block of region slots in one corner of the land, a different corner and size by seed, stays
    // rock, so the land is not a rectangle about the centre line.
    const int linkSide=(hash(s^0x713u,p.depth,3)&1u)?1:-1;
    if(G.linked) {
        const int r=(G.look>=0 && floor_design::of(G.look))?std::max<int>(37,floor_design::of(G.look)->arena):37;
        const int e2=eMax-gateRows-r;
        // The doors stay on the centre line (the way down is cut there); the arena's centre is 12 to 20 off it.
        lairX=linkSide*(12+int(hash(s^0x713u,p.depth,5)%9u));lairY=north?e2+44:-44-e2;
    }
    const int lairI=id(lairX,lairY);
    // 2.2.18: a descent's den lies at the bottom of the descent (FloorDesign FigureDescent, CavernRoute.inl).
    const bool descentDen=!scar && floorLook && wideLand && p.landscape && G.look>=0 && floor_design::of(G.look) &&
                          figureOf(*floor_design::of(G.look))==floor_design::FigureDescent;
    const float lairLevel=(scar || gateBelow)?0.f:descentDen?std::max(float(groundMin(lairI)+1),std::round(std::min(g[lairI],float(-drop[lairI/W]))-13.f)):
                          std::round(std::min(g[lairI],float(-drop[lairI/W]))-2.f);
    // 2.2.18 (the player: "The boss fight area was also way too fucking small for an enemy that huge ... These areas need
    // to be HUUUUGE"): a designed floor's den is the keeper's arena at the very end of its chain of regions, at
    // least 66 across (FloorDesign arena), level, under the land's full vault.
    const floor_design::Design *lairDesign=(floorLook && wideLand && !scar && p.landscape && G.look>=0)?floor_design::of(G.look):nullptr;
    const float baseR=scar?22.f:lairDesign?float(std::max<int>(37,lairDesign->arena)):20.f;
    const float mainAngle=scar?3.14159f:(north?-1.5708f:1.5708f);
    const float sideAngle=mainAngle+((hash(s,3,9)&1)?1.f:-1.f)*(1.9f+float(hash(s,4,9)%50u)*.01f);
    auto ringRadius=[&](float a){return baseR+3.f*vnoise(s^0x51u,std::cos(a)*2.2f+5.f,std::sin(a)*2.2f+5.f);};
    auto angleGap=[](float a,float b){float d=std::fabs(a-b);while(d>6.28318f)d-=6.28318f;return std::min(d,6.28318f-d);};
    std::vector<unsigned char> lair(N,0);   // 1 inside, 2 ring wall / cliff, 3 surroundings, 4 moat
    // 2.2.8 town lands: no walled arena. The den opens toward the way in, is backed by a
    // ragged cliff on its far side (a lake island ringed by a moat on Stillwater floors),
    // and the ground round it stays open, so the keeper fights in the country.
    // 2.2.18: the grid a designed floor's regions are planned on (CavernRegions.inl), laid out here so the keeper's
    // arena opens toward the region the way comes in from (the neighbour of its slot farthest from the way in),
    // never toward the cup (where the first regions lie: the arena would be a step from the entry).
    struct RegionGrid {float xs0=0.f,xs1=0.f,es0=0.f,es1=0.f,cell=0.f,cx=0.f,ce=0.f;int nx=0,ny=0,arenaSlot=-1,arenaEntry=-1;};
    RegionGrid regionGrid;
    float arenaFacing=0.f;bool arenaFaced=false;
    if(lairDesign) {
        auto &R=regionGrid;
        int eLo=1<<30,eHi=-(1<<30);
        for(int j=0;j<H;++j){const int e=frontier(north,G.y0+j);eLo=std::min(eLo,e);eHi=std::max(eHi,e);}
        R.xs0=float(-landW)+10.f;R.xs1=float(landW)-10.f;
        R.es0=float(eLo)+10.f;R.es1=float(std::min(eHi,eMax))-8.f;
        // Patch 712: no region is planned in the rock the way down is cut through, past the arena.
        if(gateBelow)R.es1=float(frontier(north,lairY))+baseR+6.f;
        const float R0=float(lairDesign->region),gap=2.f*float(lairDesign->pass)+8.f;
        // The slot: two region radii and a passage, but never so large that a deep city's smaller land holds fewer
        // than about fifteen (a design of very great regions takes smaller ones there; never under 30).
        // 2.2.224: about ten on the smaller lands (fewer regions, never smaller ones).
        const float fit=std::sqrt(std::max(1.f,(R.xs1-R.xs0)*(R.es1-R.es0)*.85f)/10.f);
        R.cell=std::clamp(fit,2.f*std::min(R0,36.f)+gap,2.f*R0+gap);   // regions never under about 34 (the lead)
        R.nx=std::max(1,int(std::lround((R.xs1-R.xs0)/R.cell)));R.ny=std::max(1,int(std::lround((R.es1-R.es0)/R.cell)));
        // Four columns at least where they fit: with three, the cup holds the middle one and the chain round it is short.
        if(R.nx<4 && (R.xs1-R.xs0)/4.f>=2.f*34.f+gap)R.nx=4;
        R.cx=(R.xs1-R.xs0)/float(R.nx);R.ce=(R.es1-R.es0)/float(R.ny);
        auto yAtE=[&](float e){return north?e+44.f:-44.f-e;};
        float best=1e9f;
        for(int gy=0;gy<R.ny;++gy)for(int gx=0;gx<R.nx;++gx) {
            const float x=R.xs0+(float(gx)+.5f)*R.cx,y=yAtE(R.es0+(float(gy)+.5f)*R.ce);
            const float d=std::hypot(x-float(lairX),y-float(lairY));
            if(d<best){best=d;R.arenaSlot=gy*R.nx+gx;}
        }
        const float startE=float(grand?grand_stair::Foot+grand_stair::Reach-44:eStart+4);
        const float sxA=0.f,syA=yAtE(startE);
        float farthest=-1e9f;
        const int ax=R.arenaSlot%R.nx,ay=R.arenaSlot/R.nx;
        for(const auto &d:{std::array<int,2>{1,0},std::array<int,2>{-1,0},std::array<int,2>{0,1},std::array<int,2>{0,-1}}) {
            const int qx=ax+d[0],qy=ay+d[1];
            if(qx<0 || qy<0 || qx>=R.nx || qy>=R.ny)continue;
            const float x=R.xs0+(float(qx)+.5f)*R.cx,y=yAtE(R.es0+(float(qy)+.5f)*R.ce);
            const int ix=int(std::lround(x)),iy=int(std::lround(y));
            if(!G.inside(ix,iy) || kind[id(ix,iy)]!=1 || cupCell[id(ix,iy)])continue;
            // A ring comes into the arena from its far side; a trunk or a hub straight up from the way in.
            const bool straight=figureOf(*lairDesign)==floor_design::FigureTree || figureOf(*lairDesign)==floor_design::FigureHub;
            float dist=straight?-std::hypot(x-sxA,y-syA):std::hypot(x-sxA,y-syA);
            // Patch 713: a linked floor's arena is entered from its seeded side (else the other side, else the front).
            if(G.linked)dist=d[0]==linkSide?3.f:d[0]==-linkSide?2.f:1.f;
            if(dist>farthest){farthest=dist;R.arenaEntry=qy*R.nx+qx;arenaFacing=std::atan2(y-float(lairY),x-float(lairX));arenaFaced=true;}
        }
    }
    const float homeAngle=scar?mainAngle:arenaFaced?arenaFacing:std::atan2(float(-lairY),float(-lairX));
    const float backAngle=homeAngle+3.14159f;
    auto denRadius=[&](float a){
        const float n=vnoise(s^0x52u,std::cos(a)*1.7f+9.f,std::sin(a)*1.7f+9.f);
        // A cave mouth: the den reaches further toward the way in than into the cliff.
        if(lairDesign)return baseR+3.f*n+5.f*std::max(0.f,std::cos(angleGap(a,homeAngle)));
        return 15.f+4.f*n+5.f*std::max(0.f,std::cos(angleGap(a,homeAngle)));
    };
    for(int i=0;i<N;++i) {
        if(kind[i]==4)continue;
        const float dx=float(X(i)-lairX),dy=float(Y(i)-lairY);
        const float r=std::sqrt(dx*dx+dy*dy);
        if(r>baseR+24.f)continue;
        const float a=std::atan2(dy,dx);
        if(!scar) {
            const float R=denRadius(a);
            if(r<R){lair[i]=1;continue;}
            if(p.theme==2) {
                // A ford of natural ground crosses the moat on the way-in side.
                lair[i]=(r<=R+7.f && angleGap(a,homeAngle)*R>4.f)?4:3;continue;
            }
            const float behind=angleGap(a,backAngle);
            const float face=7.f+3.f*vnoise(s^0x53u,float(X(i))/7.f,float(Y(i))/7.f);
            lair[i]=(behind<1.25f && r<=R+face*(1.25f-behind)*1.2f)?2:3;
            continue;
        }
        const float R=ringRadius(a);
        if(r<R){lair[i]=1;continue;}
        if(r<=R+5.f) {
            const bool gap=angleGap(a,mainAngle)*R<=8.f || angleGap(a,sideAngle)*R<=5.f;
            lair[i]=gap?3:2;continue;
        }
        lair[i]=3;
    }
    // Rock massifs, pillars, cavern partitions.
    struct Band {float at;int gap[2];int gapW[2];};
    std::vector<Band> bands;
    {
        // Partitions across the floor, clear of the enrolled chambers and the lair.
        std::vector<int> keep;
        if(!scar)for(int node:{2,3,4,5,6,7,8,10})keep.push_back(frontier(north,land.worldY(land.nodes[node].p.y)));
        const int lairAlong=along(lairX,lairY);
        std::vector<int> wanted;
        if(scar)wanted={ScarX-26};
        else if(wideLand)wanted={};   // a land's caverns are its habitat regions (below)
        else if(north)wanted={eStart+58,eStart+122,eStart+178};
        else wanted={eStart+44,eStart+100};
        for(std::size_t b=0;b<wanted.size();++b) {
            int best=-1;
            for(int t=0;t<9;++t) {
                const int at=wanted[b]+((t+1)/2)*((t&1)?4:-4)+int(hash(s,int(b),31)%7u)-3;
                if(!scar && at>lairAlong-int(baseR)-16)continue;
                bool clear=true;
                for(int e:keep)if(std::abs(e-at)<12){clear=false;break;}
                if(clear){best=at;break;}
            }
            if(best<0)continue;
            Band band{};band.at=float(best);
            const int span=scar?ScarY:90;
            for(int q=0;q<2;++q) {
                const unsigned h=hash(s,int(b)*7+q,0x6a);
                band.gap[q]=(q?1:-1)*(span/5+int(h%unsigned(span*2/5)));
                band.gapW[q]=7+int((h>>8)%4u);
            }
            bands.push_back(band);
        }
    }
    G.bands=int(bands.size());
    for(int b=0;b<G.bands && b<3;++b)G.bandAt[b]=int(bands[std::size_t(b)].at);
    // A land is named near, middle and far by thirds of the way to the keeper.
    if(wideLand){G.bands=2;G.bandAt[0]=eStart+(eMax-eStart)/3;G.bandAt[1]=eStart+2*(eMax-eStart)/3;}
    // Each partition's line and thickness depend only on the across position.
    const int acrossMin=scar?G.y0:G.x0,acrossCount=scar?H:W;
    std::vector<float> bandMid(bands.size()*std::size_t(acrossCount)),bandHalf(bands.size()*std::size_t(acrossCount));
    for(std::size_t b=0;b<bands.size();++b)for(int t=0;t<acrossCount;++t) {
        const float c=float(acrossMin+t),at=bands[b].at;
        bandMid[b*std::size_t(acrossCount)+std::size_t(t)]=at+5.f*vnoise(s^0x61u,c/36.f,at*.1f);
        bandHalf[b*std::size_t(acrossCount)+std::size_t(t)]=(9.f+5.f*(vnoise(s^0x62u,c/30.f,at*.1f)+1.f)*.5f)*.5f;
    }
    const float mk=1.f/(S.massWave*k);
    float mu0=xa*mk,mu1=xb*mk,mw0=ya*mk,mw1=yb*mk;
    if(p.theme==0)turned(mk,.42f,mu0,mu1,mw0,mw1);
    const Sampler massif(s^0x72u,mu0,mu1,mw0,mw1);
    for(int i=0;i<N;++i) {
        if(kind[i]!=1)continue;
        const int x=X(i),y=Y(i),a=along(x,y),c=across(x,y);
        if(lair[i]==1){solid[i]=0;flag[i]|=Lair;continue;}
        if(lair[i]==2){solid[i]=1;continue;}
        bool rock=false;
        const bool country=scar || !cupCell[i];
        for(std::size_t b=0;b<bands.size();++b) {
            const auto &band=bands[b];
            const std::size_t at=b*std::size_t(acrossCount)+std::size_t(c-acrossMin);
            if(std::fabs(float(a)-bandMid[at])>bandHalf[at])continue;
            if(std::abs(c-band.gap[0])<=band.gapW[0] || std::abs(c-band.gap[1])<=band.gapW[1])continue;
            rock=true;
        }
        const bool nearLair=lair[i]>=3;
        const int t=themeAt(i);
        const Style &T=style(t);
        // Habitat borders stand as ridges of rock, broken by passes about a third of their length.
        if(!rock && wideLand && country && !nearLair && border[i]<2.4f && regionA[i]!=regionB[i] &&
           frontier(north,y)>eStart+16 && vnoise(s^0x5eu,float(x)/19.f,float(y)/19.f)>-.12f)rock=true;
        if(!rock && country && !nearLair) {
            if(T.massLattice>0) {
                const int L=int(T.massLattice*k);
                const int ci=(x+1024)/L,cj=(y+1024)/L;
                const unsigned h=hash(s^0x71u,ci,cj);
                if(h%100u<36u) {
                    const int cx=ci*L-1024+L/2+int((h>>8)%unsigned(L/3+1))-L/6;
                    const int cy=cj*L-1024+L/2+int((h>>13)%unsigned(L/3+1))-L/6;
                    const int hx=3+int((h>>18)%unsigned(std::max(1,T.massSize/2-2)));
                    const int hy=3+int((h>>23)%unsigned(std::max(1,T.massSize/2-2)));
                    if(std::abs(x-cx)<=hx && std::abs(y-cy)<=hy) {
                        // The brass halls are ruins: their edges have fallen in.
                        const bool edge=std::abs(x-cx)==hx || std::abs(y-cy)==hy;
                        rock=!(t==1 && edge && hash(s,x,y)%3u==0);
                    }
                }
            } else {
                float mx=float(x)*mk,my=float(y)*mk;
                if(t==0){mx=(x*cs+y*sn)*.42f*mk;my=(-x*sn+y*cs)*mk;}
                const float m=massif.at(mx,my);
                const int depth=scar?99:frontier(north,y)-eStart;
                rock=m>T.massAt+(depth<10?.3f:0.f);
            }
        }
        if(!rock && T.pillarGrid>0 && !nearLair) {
            const int L=int(T.pillarGrid*k);
            const int ci=(x+1024)/L,cj=(y+1024)/L;
            const unsigned h=hash(s^0x73u,ci,cj);
            if(float(h%1000u)<T.pillarChance*1000.f) {
                const int cx=ci*L-1024+3+int((h>>10)%unsigned(L-6));
                const int cy=cj*L-1024+3+int((h>>16)%unsigned(L-6));
                const int r=1+int((h>>22)%unsigned(T.pillarRadius));
                if(districts::square(x-cx,y-cy)<=r*r+r)rock=true;
            }
        }
        if(rock)solid[i]=1;
    }
    // Anchor pads: enrolled chambers, the keeper's hollow and the stations.
    std::vector<Anchor> pads;
    if(scar) {
        pads.push_back({-73,42,8,6.f,false});pads.push_back({-76,42,5,6.f,false});
        pads.push_back({-65,35,5,6.f,false});pads.push_back({-54,51,5,5.f,false});
        pads.push_back({-55,48,3,5.f,false});pads.push_back({54,48,5,0.f,true});
    } else {
        for(int node:{2,3,4,5,6,7,8,10}) {
            const auto q=land.nodes[node].p;
            pads.push_back({q.x,land.worldY(q.y),5,0.f,true});
        }
        for(int node:{4,5}){const auto q=mine_country::wick(land,node);pads.push_back({q.x,q.y,4,0.f,true});}
    }
    for(auto &pad:pads) {
        if(!G.inside(pad.x,pad.y))continue;
        if(pad.natural)pad.level=std::round(g[id(pad.x,pad.y)]);
        for(int dy=-pad.r;dy<=pad.r;++dy)for(int dx=-pad.r;dx<=pad.r;++dx) {
            if(dx*dx+dy*dy>pad.r*pad.r+pad.r || !G.inside(pad.x+dx,pad.y+dy))continue;
            const int j=id(pad.x+dx,pad.y+dy);
            if(kind[j]==4 || kind[j]==2)continue;
            kind[j]=1;solid[j]=0;flag[j]|=Pad;g[j]=pad.level;
        }
    }
    // The relic of a Scar floor stands on a level floor.
    if(scar) {
        const int rx=17+p.offset,ry=-13+p.bend;
        for(int dy=-19;dy<=19;++dy)for(int dx=-26;dx<=26;++dx) {
            if(!G.inside(rx+dx,ry+dy))continue;
            const int j=id(rx+dx,ry+dy);
            if(kind[j]!=1 || lair[j]==2)continue;
            solid[j]=0;flag[j]|=Pad;g[j]=0.f;
        }
        // The winding house and the bay round it.
        for(int dy=-10;dy<=10;++dy)for(int dx=scar_gear::gateX-4;dx<=scar_gear::stationX+8;++dx) {
            if(!G.inside(dx,dy))continue;
            const int j=id(dx,dy);
            if(kind[j]==4)continue;
            kind[j]=1;solid[j]=0;flag[j]|=Pad|Lair;g[j]=lairLevel;
        }
    }
    for(int i=0;i<N;++i)if(lair[i]==1 && kind[i]==1){g[i]=lairLevel;flag[i]|=Lair;}
    // 2.2.6 underlands: the first floor's settlement and the camps on every land.
    std::vector<unsigned char> more(N,0);
    std::vector<Mark> planned;
    auto yOf=[&](int e){return north?e+44:-44-e;};
    auto plannedMark=[&](unsigned char kindOf,int x,int y,int hx,int hy,int height,int look,bool light) {
        if(!G.inside(x,y))return;
        Mark m;m.kind=kindOf;m.x=short(x);m.y=short(y);m.radius=static_cast<unsigned char>(hx);
        m.stalk=static_cast<unsigned char>(hy);m.style=static_cast<unsigned char>(look);
        m.ground=static_cast<signed char>(std::lround(g[std::size_t(id(x,y))]));
        m.top=static_cast<signed char>(m.ground+height);m.light=light;m.lx=m.x;m.ly=m.y;
        m.lz=short(m.ground+std::max(2,height-1));
        planned.push_back(m);
    };
    auto spot=[&](int x,int y,unsigned char kindOf,unsigned char owner) {
        if(G.inside(x,y)){Spot q;q.x=short(x);q.y=short(y);q.kind=kindOf;q.owner=owner;G.spots.push_back(q);}
    };
    // Door side: 0 +x, 1 -x, 2 +y, 3 -y; the spot is two blocks out from the door.
    auto doorSpot=[&](int x,int y,int hx,int hy,int side,unsigned char kindOf,unsigned char owner) {
        const int dx=side==0?hx+2:side==1?-hx-2:0,dy=side==2?hy+2:side==3?-hy-2:0;
        spot(x+dx,y+dy,kindOf,owner);
    };
    int townE1=0,townX=0;
    if(grand) {
        // 2.2.9 (the player: "no underground town/buildings; the settlement is an open area with a couple
        // of small vendor stands"): Deephollow's huts, inn tent, guild post and headframe are gone.
        // The one straight stair (GrandStair.inl) runs out of the tower toward the land, cut
        // through a solid spine of rock (its walls), and its foot opens on the Landing: a broad
        // level floor of clean stone ahead of the portal, the first floor's haven. Two stands
        // flank the way out a few steps from the portal (the miner's, with ore on its counter and
        // an ore cart, and the provisioner's), a fire burns to one side and lamps stand at the
        // portal and round the clearing. The worn trail sets out from its far end.
        namespace S=grand_stair;
        namespace K=link_stair;
        // Patch 712: w, a row in the frame of the floor below (link_stair), is gateW less the row here.
        const int gateW=gateBelow?S::along(north,lairY)+int(baseR)+K::ArenaGap:0;
        for(int i=0;i<N;++i) {
            const int a=X(i),v=S::along(north,Y(i));
            if(gateBelow && gateW-v<=K::ArenaGap-4) {
                // The rock past the arena's rim: the doors, their hall and the way down are cut through it afterward.
                kind[i]=4;solid[i]=1;water[i]=-128;flag[i]=0;more[i]=0;lair[i]=0;
                continue;
            }
            const bool stairRock=linkedLower?(K::rock(a,v) || (std::abs(a)<=K::LegOut+3 && v<K::TurnFar)):
                                             (S::band(a,v) || S::underTower(a,v));
            // Keep the former town bowl solid behind a linked landing.
            // The real treads and switchbacks are cut back in by lay().
            // Stop at the reserved core so lateral regions still connect.
            const int flank=std::abs(a);
            const int lip=S::Foot+std::clamp((flank-10)/3,0,8);
            const bool backfill=G.linked && flank<=68 && v>=-49 && v<=lip
                && !S::landing(a,v) && !lair[i];
            if(stairRock || backfill) {
                // The stair's rock: its walls and the tower's foot (the lane is laid in afterward).
                kind[i]=4;solid[i]=1;water[i]=-128;flag[i]=0;more[i]=backfill?Haven:0;
                continue;
            }
            if(!S::landing(a,v) || a<=G.x0+1 || a>=G.x0+W-2)continue;
            kind[i]=1;solid[i]=0;flag[i]|=Pad;flag[i]&=static_cast<unsigned char>(~Ledge);
            g[i]=float(-drop[std::size_t(i/W)]);water[i]=-128;
            more[i]|=Town|Haven;
        }
        townX=0;townE1=S::Foot+S::Reach-44;   // frontier(north,y)==v-44 for both sides
        auto at=[&](int a,int u,int &x,int &y){x=a;y=S::yAt(north,S::Foot+u);};
        int x,y;
        // The miner's stand (ore on its counter, red awning) on the right of the way out, the
        // provisioner's (crates, blue awning) on the left; each keeper stands at its front, on
        // the side of the way (spot owner 0 the miner, 1 the provisioner).
        // Patch 712: a lower floor's Landing is a stair camp (the fire, crates and lamps; no stands).
        // Patch 729 (the player: "The 2 NPC's at the bottom of the staircase in the dungeon have their shop icons being
        // covered by their stands so I can't see them. Move them out from under the edge of their little hut"):
        // a keeper stood at a 7, the roof's own edge (the cloth runs 7..11), so the roof hid the shop sign over its
        // head. It now stands at a 5, a block and a half clear of the roof, before its counter.
        if(!linkedLower){at(9,9,x,y);plannedMark(Stall,x,y,1,1,4,2,false);spot(5,y,Market,0);}
        at(11,5,x,y);plannedMark(Crate,x,y,0,0,1,0,false);
        at(12,6,x,y);plannedMark(Crate,x,y,0,0,2,1,false);
        at(11,14,x,y);plannedMark(Cart,x,y,2,2,1,91,false);
        if(!linkedLower){at(-9,9,x,y);plannedMark(Stall,x,y,1,1,4,1,false);spot(-5,y,Market,1);}
        at(-11,5,x,y);plannedMark(Crate,x,y,0,0,2,0,false);
        at(-12,7,x,y);plannedMark(Crate,x,y,0,0,1,1,false);
        // The fire (style 1: an Alpha campfire stands on it, TownDepths addPopulation) and seats.
        at(-12,19,x,y);plannedMark(Fire,x,y,1,1,1,1,true);spot(x,y,Work,0);
        at(-15,21,x,y);plannedMark(Crate,x,y,0,0,1,0,false);
        at(-9,22,x,y);plannedMark(Crate,x,y,0,0,1,1,false);
        // Lamps at the portal, by the stands and round the clearing.
        for(const auto &q:{std::array<int,2>{-7,2},std::array<int,2>{7,2},std::array<int,2>{-16,14},
                           std::array<int,2>{16,14},std::array<int,2>{-8,29},std::array<int,2>{8,29}})
            {at(q[0],q[1],x,y);plannedMark(LampPost,x,y,0,0,5,0,true);}
    }
#include "cube/CavernRegions.inl"   // 2.2.18: a designed floor's chain of great regions (the camps stand in its camp regions)
    // Camps: rest sites on the way to the keeper and in the side country.
    {
        const int mouthE=townE1>0?townE1+18:eStart+12;
        const int wantCamps=wideLand?5:2;
        for(int k=0;k<wantCamps && G.camps<6;++k) {
            const unsigned h=hash(s^0x7d1u,k,3);
            int cx=0,cy=0;
            if(regionDesign && regionChain>=2) {
                // 2.2.18: the entry region's camp (a waypoint by the way in), the last camp before the arena, and a
                // waystation halfway on a long chain; no camp out in the beasts' territories.
                int at=-1;
                if(k==0)at=0;
                else if(k==1){for(int q=regionChain-2;q>0;--q)if(regionPlan[std::size_t(q)].role==RoleRest){at=q;break;}}
                else if(k==2){int seen=0;for(int q=regionChain-2;q>0;--q)if(regionPlan[std::size_t(q)].role==RoleRest && seen++==1){at=q;break;}}
                if(at<0)continue;
                const auto &rg=regionPlan[std::size_t(at)];
                const float a=float(h%628u)*.01f;
                cx=int(std::lround(rg.x+std::cos(a)*rg.r*.42f));cy=int(std::lround(rg.y+std::sin(a)*rg.r*.42f));
            } else if(k<3) {
                const float t=.30f+.22f*float(k);
                const float ay=float(yOf(mouthE));
                cx=int(float(lairX)*t);cy=int(ay+(float(lairY)-ay)*t);
                cx+=int(float(int(h%1000u)-500)/500.f*float(landW)*.4f);
            } else if(k==3) {
                cx=((h&1u)?1:-1)*(landW-50);cy=yOf(-30);
            } else {
                cx=((h&1u)?-1:1)*(landW-60);cy=yOf(-88-std::max(20,p.behind/2));
            }
            if(!G.inside(cx,cy))continue;
            const int c0=id(cx,cy);
            if(kind[c0]==4 || kind[c0]==2 || lair[c0] || (more[c0]&Town))continue;
            const float level=std::round(g[c0]);
            for(int dy=-7;dy<=7;++dy)for(int dx=-7;dx<=7;++dx) {
                if(dx*dx+dy*dy>52 || !G.inside(cx+dx,cy+dy))continue;
                const int j=id(cx+dx,cy+dy);
                if(kind[j]==4 || kind[j]==2 || lair[j])continue;
                kind[j]=1;solid[j]=0;flag[j]|=Pad;g[j]=level;water[j]=-128;more[j]|=Camp;
            }
            Spot c;c.x=short(cx);c.y=short(cy);c.kind=CampFire;c.owner=static_cast<unsigned char>(k);
            G.camp[G.camps++]=c;G.spots.push_back(c);
            const int turn=int(h>>8)&1;
            // 2.2.9: style 1, an Alpha campfire stands on it (TownDepths addPopulation), not one lit block.
            plannedMark(Fire,cx,cy,1,1,1,wideLand?1:0,true);
            plannedMark(Tent,cx+(turn?-4:0),cy+(turn?0:4),turn?2:1,turn?1:2,3,int((h>>10)%3u),false);
            plannedMark(Tent,cx+(turn?4:-3),cy+(turn?-2:-4),turn?2:1,turn?1:2,3,int((h>>12)%3u),false);
            plannedMark(Crate,cx+3,cy+3,0,0,1,0,false);
            plannedMark(Crate,cx-3,cy+3,0,0,2,1,false);
        }
    }
    // Lakes with beaches. Each lake lies at the level of its lowest ground.
    std::vector<unsigned char> bank(N,0);
    {
        std::vector<unsigned char> wet(N,0);
        const float lk=1.f/(46.f*k);
        const Sampler pools(s^0x81u,xa*lk,xb*lk,ya*lk,yb*lk);
        for(int i=0;i<N;++i) {
            if(kind[i]!=1 || solid[i] || (flag[i]&(Pad|Lair)) || lair[i])continue;
            const float l=pools.at(float(X(i))*lk,float(Y(i))*lk);
            if(l>style(themeAt(i)).lakeAt)wet[i]=1;
        }
        std::vector<int> label(N,-1),queue;std::vector<float> level;
        for(int i=0;i<N;++i) {
            if(!wet[i] || label[i]>=0)continue;
            const int comp=int(level.size());
            queue.assign(1,i);label[i]=comp;float lowest=1e9f;
            for(std::size_t q=0;q<queue.size();++q) {
                const int c=queue[q];lowest=std::min(lowest,g[c]);
                const int cx=c%W,cy=c/W;
                const int next[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
                for(const auto &d:next) {
                    const int nx=cx+d[0],ny=cy+d[1];
                    if(nx<0 || ny<0 || nx>=W || ny>=H)continue;
                    const int j=ny*W+nx;
                    if(wet[j] && label[j]<0){label[j]=comp;queue.push_back(j);}
                }
            }
            level.push_back(std::floor(lowest));
        }
        std::vector<float> in(N,1e6f),out(N,1e6f);
        for(int i=0;i<N;++i){if(!wet[i])in[i]=0.f;else out[i]=0.f;}
        chamfer(in,W,H);
        // Carry the nearest lake's level outward with the distance.
        std::vector<float> shoreLevel(N,0.f);
        for(int i=0;i<N;++i)if(wet[i])shoreLevel[i]=level[std::size_t(label[i])];
        {
            constexpr float D=1.41421f;
            for(int pass=0;pass<2;++pass) {
                const int step=pass?-1:1;
                for(int k2=0;k2<N;++k2) {
                    const int i=pass?N-1-k2:k2,x=i%W,y=i/W;
                    const int nb[4][3]={{-step,0,10},{0,-step,10},{-step,-step,14},{step,-step,14}};
                    for(const auto &d:nb) {
                        const int nx=x+d[0],ny=y+d[1];
                        if(nx<0 || ny<0 || nx>=W || ny>=H)continue;
                        const int j=ny*W+nx;const float c=d[2]==10?1.f:D;
                        if(out[j]+c<out[i]){out[i]=out[j]+c;shoreLevel[i]=shoreLevel[j];}
                    }
                }
            }
        }
        for(int i=0;i<N;++i) {
            if(kind[i]!=1)continue;
            const int depth=style(themeAt(i)).lakeDepth+(scar?2:0);
            if(wet[i]) {
                const float lv=level[std::size_t(label[i])];
                g[i]=std::max(lv-std::min(float(depth),1.f+.6f*in[i]),float(groundMin(i)));
                water[i]=static_cast<signed char>(lv);
            } else if(out[i]<9.f && !(flag[i]&(Pad|Lair))) {
                if(out[i]<4.f)bank[i]=1;
                // A beach above the waterline, never a dry hollow beside it.
                // 2.2.12: on a themed land the first ring of beach stands one block over the water, not
                // two (lv+1.55 rounded up, so a swimmer could not climb out anywhere along a high shore).
                g[i]=std::clamp(g[i],shoreLevel[i]+.6f,shoreLevel[i]+1.f+.55f*(floorLook?std::max(0.f,out[i]-1.f):out[i]));
            }
        }
    }
    // A river crosses one cavern from wall to wall, with fords.
    if(S.river>0) {
        float at;
        if(scar)at=float(ScarX+30+int(hash(s,5,5)%14u));
        else {
            const float a0=float(eStart+8),a1=G.bands?float(G.bandAt[0])-10.f:a0+30.f;
            const float b0=G.bands?float(G.bandAt[0])+12.f:a0+40.f;
            const float b1=G.bands>1?float(G.bandAt[1])-10.f:b0+30.f;
            // The settlement floor's river runs beyond its houses, in the middle reach.
            at=((hash(s,6,6)&1u) || (p.top && wideLand)) && b1>b0+6.f?(b0+b1)*.5f:std::max(a0,(a0+a1)*.5f);
        }
        const float phase=float(hash(s,8,8)%628u)*.01f;
        const float lv=(scar || G.linked)?-1.f:float(-descent(north,north?int(at)+44:-44-int(at)))-1.f;
        std::vector<float> mid(std::size_t(acrossCount),0.f),width(std::size_t(acrossCount),0.f);
        std::vector<unsigned char> shallow(std::size_t(acrossCount),0);
        for(int t=0;t<acrossCount;++t) {
            const float c=float(acrossMin+t);
            mid[std::size_t(t)]=at+S.riverBend*std::sin(c/52.f+phase)+S.riverBend*.35f*std::sin(c/19.f+phase*2.f);
            width[std::size_t(t)]=float(S.river)+1.2f*std::sin(c/23.f+phase);
            shallow[std::size_t(t)]=vnoise(s^0x91u,c/14.f,1.f)>.45f;
        }
        for(int i=0;i<N;++i) {
            if(kind[i]!=1 || solid[i] || (flag[i]&(Pad|Lair)) || lair[i])continue;
            const int x=X(i),y=Y(i);
            const std::size_t t=std::size_t(across(x,y)-acrossMin);
            const float centre=mid[t],half=width[t];
            const float d=std::fabs(float(along(x,y))-centre);
            if(d>half+8.f)continue;
            if(d<=half) {
                const bool ford=shallow[t]!=0;
                const float bed=lv-(ford?1.f:std::min(3.f,1.f+(half-d)*.8f));
                g[i]=std::max(std::min(g[i],bed),float(groundMin(i)));
                water[i]=static_cast<signed char>(lv);
            } else {
                g[i]=std::clamp(g[i],lv+.6f,lv+1.f+.6f*(d-half));
                if(d<half+3.f)bank[i]=1;
            }
        }
    }
    // 2.2.8: the Stillwater keeper's island. Its moat stands a block below the island's
    // ground; the bank beyond it is raised to the waterline so no water stands in the air.
    if(!scar && p.theme==2) {
        const int waterline=int(lairLevel)-1;
        for(int i=0;i<N;++i) {
            if(kind[i]!=1 || solid[i])continue;
            if(lair[i]==4) {
                g[i]=std::max(std::min(g[i],float(waterline)-3.f),float(groundMin(i)));
                water[i]=static_cast<signed char>(waterline);
                flag[i]&=static_cast<unsigned char>(~Tunnel);
            } else if(lair[i]==3 && g[i]<float(waterline)+1.f && water[i]==-128) {
                const float dx=float(X(i)-lairX),dy=float(Y(i)-lairY);
                if(dx*dx+dy*dy<=(baseR+14.f)*(baseR+14.f))g[i]=float(waterline)+1.f;
            }
        }
    }
#include "cube/CavernWondersShape.inl"
#include "cube/CavernLayouts.inl"
#include "cube/CavernRoute.inl"   // 2.2.17: the way, its chambers, side caves and hidden rooms (FloorDesign.h)
    // Blend natural ground into every kept column and pad (half a block per block).
    auto settle=[&]() {
        std::vector<float> lo(N,-1e6f),hi(N,1e6f);
        std::vector<unsigned char> fixed(N,0);
        for(int i=0;i<N;++i)if(kind[i]==2 || (flag[i]&(Pad|Lair|Tunnel)))
            {lo[i]=hi[i]=g[i];fixed[i]=1;}
        // 2.2.12: a themed land's structure keeps its own ground; the places fixed in it ease in at a
        // walkable slope rather than over the wide cone of half a block a block.
        limit(g,lo,hi,fixed,W,H,layout>=0?.9f:.5f);
    };
    settle();
    auto level=[&](int i){return int(std::lround(std::clamp(g[i],float(groundMin(i)),float(groundMax(i)))));};
    // 2.2.18: on a designed floor the repairs keep to the chain of regions (CavernRoute.inl routeRegion): a place
    // in a region is reached from that region's own ground or its neighbour on the way (the region before or after
    // it on the chain, a side region's own), never cut in from a region far along the way (a shortcut past it).
    auto regionNear=[&](int a,int b){
        if(a==b)return true;
        if(a<0 || b<0)return (a<0 && b==0) || (b<0 && a==0);
        const int n=int(regionPlan.size());
        if(a>=n || b>=n)return false;
        if(a<regionChain && b<regionChain)return std::abs(a-b)==1;
        const auto &A=regionPlan[std::size_t(a)],&B=regionPlan[std::size_t(b)];
        return (b>=regionChain && (B.parent==a || B.also==a)) || (a>=regionChain && (A.parent==b || A.also==b));
    };
    // Walking survey from the stair heads and the camp to every anchor.
    std::vector<int> starts;
    if(scar)starts.push_back(id(-73,42));
    std::vector<int> targets;
    // 2.2.6: one arrival (the tower stair's hall on floor 0, the sleeve landing
    // below it), and every other stair head and the camp are walked to from it.
    // Before, all four were starts, so a stair end cut off from the rest of the
    // floor counted as reached and was never repaired.
    if(!scar) {
        // 2.2.9: a land's first floor is entered on the Landing at the foot of the straight stair.
        const std::array<int,2> arrival=grand?std::array<int,2>{0,grand_stair::yAt(north,grand_stair::Foot+4)}:
                                        p.top?std::array<int,2>{18,0}:std::array<int,2>{-49,36};
        if(G.inside(arrival[0],arrival[1]))starts.push_back(id(arrival[0],arrival[1]));
        if(!G.linked)for(const auto &q:{std::array<int,2>{-49,36},std::array<int,2>{49,-36},std::array<int,2>{-30,21}})
            if(q!=arrival && G.inside(q[0],q[1]) && kind[id(q[0],q[1])]!=4)targets.push_back(id(q[0],q[1]));
    }
    for(const auto &pad:pads)if(G.inside(pad.x,pad.y) && !solid[id(pad.x,pad.y)])targets.push_back(id(pad.x,pad.y));
    targets.push_back(lairI);
    if(scar)targets.push_back(id(scar_gear::stationX,0));
    // Every camp, the settlement's square and the heart of every habitat region are
    // walked to as well, so no part of a land is left sealed behind its ridges.
    for(int c=0;c<G.camps;++c)if(G.inside(G.camp[c].x,G.camp[c].y))targets.push_back(id(G.camp[c].x,G.camp[c].y));
    if(townE1>0 && G.inside(townX,yOf(townE1-17)))targets.push_back(id(townX,yOf(townE1-17)));
    for(int k=0;k<G.wonders;++k)if(!solid[id(G.wonder[k].x,G.wonder[k].y)])targets.push_back(id(G.wonder[k].x,G.wonder[k].y));
    if(wideLand)for(const auto &q:seeds) {
        if(!G.inside(q.x,q.y))continue;
        const int j=id(q.x,q.y);
        if(kind[j]==1 && !solid[j] && !lair[j])targets.push_back(j);
    }
    std::vector<unsigned char> seen(N,0);
    std::vector<int> heights(N,0);
    auto secretCell=[&](int i) {return !routeArt.empty() && (routeArt[std::size_t(i)]&(ArtSeal|ArtLow|ArtHidden));};
    auto walk=[&]() {
        std::fill(seen.begin(),seen.end(),0);
        for(int i=0;i<N;++i)heights[i]=solid[i]?0:level(i);
        // 2.2.12: on a themed land one swims across water at its surface (and climbs out where the
        // bank stands at most a block over it), as the traveler does; the bed is not walked.
        if(layout>=0)for(int i=0;i<N;++i)if(!solid[i] && water[i]!=-128 && water[i]>heights[i])heights[i]=water[i];
        std::vector<int> queue;
        for(int i:starts)if(!solid[i] && !seen[i]){seen[i]=1;queue.push_back(i);}
        for(std::size_t q=0;q<queue.size();++q) {
            const int i=queue[q],x=i%W,y=i/W,a=heights[i];
            const int next[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
            for(const auto &d:next) {
                const int nx=x+d[0],ny=y+d[1];
                if(nx<0 || ny<0 || nx>=W || ny>=H)continue;
                const int j=ny*W+nx;
                if(seen[j] || solid[j])continue;
                if(secretCell(j) || (kind[j]==2 && keptRoof[j]-int(g[j])<3))continue;
                if(std::abs(heights[j]-a)>1)continue;
                seen[j]=1;queue.push_back(j);
            }
        }
    };
    bool repaired=false;
    std::vector<int> unreachable;
    int lastLost=-1;
    bool stale=true;
    // 2.2.12: a themed land's structure adds its own waymarks (rooms, dens, islands, the gorge's bed),
    // and once every target is reached the largest pocket of ground still cut off is walked to as
    // well (up to twelve), so no part of the floor is left out of reach.
    for(int t:layoutGoals)if(t>=0 && t<N && !solid[t] && kind[t]==1)targets.push_back(t);
    int pockets=0;
    // 2.2.12: a themed land walks twice: the easing after the first repairs can re-cut a way, so the
    // survey runs again over the eased ground (its own repairs then keep their banks).
    for(int pass=0;pass<(layout>=0?2:1);++pass) {
    if(pass>0){stale=true;lastLost=-1;unreachable.clear();}
    bool repairedNow=false;
    for(int round=0;round<(layout>=0?64:wideLand?40:16);++round) {
        if(stale){walk();stale=false;}
        int lost=-1;
        for(int t:targets)if(!seen[t] && std::find(unreachable.begin(),unreachable.end(),t)==unreachable.end()){lost=t;break;}
        if(lost<0 && layout>=0 && pockets<12) {
            // The largest cut-off pocket, and its cell nearest the walked ground.
            std::vector<int> label(std::size_t(N),-1),q;
            int bestSize=0,bestLabel=-1,labels=0;
            std::vector<int> sizes;
            for(int i=0;i<N;++i) {
                if(seen[i] || solid[i] || kind[i]!=1 || secretCell(i) || label[std::size_t(i)]>=0)continue;
                q.assign(1,i);label[std::size_t(i)]=labels;
                for(std::size_t k2=0;k2<q.size();++k2) {
                    const int c0=q[k2],cx=c0%W,cy=c0/W;
                    const int nb[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
                    for(const auto &d:nb) {
                        const int nx=cx+d[0],ny=cy+d[1];
                        if(nx<0 || ny<0 || nx>=W || ny>=H)continue;
                        const int j=ny*W+nx;
                        if(seen[j] || solid[j] || kind[j]!=1 || secretCell(j) || label[std::size_t(j)]>=0 || std::abs(heights[j]-heights[c0])>1)continue;
                        label[std::size_t(j)]=labels;q.push_back(j);
                    }
                }
                sizes.push_back(int(q.size()));
                ++labels;
            }
            // A pocket a repair already failed to reach is left as it is.
            for(int u:unreachable)if(u>=0 && u<N && label[std::size_t(u)]>=0)sizes[std::size_t(label[std::size_t(u)])]=0;
            for(int l=0;l<labels;++l)if(sizes[std::size_t(l)]>bestSize){bestSize=sizes[std::size_t(l)];bestLabel=l;}
            if(bestLabel>=0 && bestSize>=160) {
                std::vector<int> dist(std::size_t(N),-1);q.clear();
                for(int i=0;i<N;++i)if(seen[i]){dist[std::size_t(i)]=0;q.push_back(i);}
                int pick=-1;
                for(std::size_t k2=0;k2<q.size() && pick<0;++k2) {
                    const int c0=q[k2],cx=c0%W,cy=c0/W;
                    const int nb[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
                    for(const auto &d:nb) {
                        const int nx=cx+d[0],ny=cy+d[1];
                        if(nx<0 || ny<0 || nx>=W || ny>=H)continue;
                        const int j=ny*W+nx;
                        if(dist[std::size_t(j)]>=0 || kind[j]==4)continue;
                        dist[std::size_t(j)]=dist[std::size_t(c0)]+1;q.push_back(j);
                        if(label[std::size_t(j)]==bestLabel){pick=j;break;}
                    }
                }
                if(pick>=0){targets.push_back(pick);++pockets;lost=pick;}
            }
        }
        if(lost<0)break;
        // 2.2.18: a designed floor mends its chain in order: a place in a region not yet walked to is reached
        // through the first region of the chain before it that is not walked to either.
        int lostRegion=-1;
        if(!routeRegion.empty() && regionChain>0) {
            std::vector<unsigned char> walkedR(regionPlan.size(),0);
            for(int i=0;i<N;++i)if(seen[i]){const int r=routeRegion[std::size_t(i)];if(r>=0 && r<int(regionPlan.size()))walkedR[std::size_t(r)]=1;}
            lostRegion=routeRegion[std::size_t(lost)];
            // A place out of every region (a pad, a pocket by a way) belongs to the region of the nearest way to it.
            if(lostRegion<0) {
                const int lx=lost%W,ly=lost/W;
                float bestD=1e9f;
                for(int dy=-40;dy<=40;dy+=2)for(int dx=-40;dx<=40;dx+=2) {
                    const int nx=lx+dx,ny=ly+dy;
                    if(nx<0 || ny<0 || nx>=W || ny>=H)continue;
                    const int r=routeRegion[std::size_t(ny*W+nx)];
                    const float d=float(dx*dx+dy*dy);
                    if(r>=0 && d<bestD){bestD=d;lostRegion=r;}
                }
            }
            if(lostRegion>=regionChain && !walkedR[std::size_t(lostRegion)] && !walkedR[std::size_t(regionPlan[std::size_t(lostRegion)].parent)])
                lostRegion=regionPlan[std::size_t(lostRegion)].parent;
            if(lostRegion>=0 && lostRegion<regionChain && !walkedR[std::size_t(lostRegion)]) {
                for(int k3=0;k3<lostRegion;++k3) {
                    if(walkedR[std::size_t(k3)])continue;
                    const auto &rg=regionPlan[std::size_t(k3)];
                    int c3=-1;
                    for(int r3=0;r3<12 && c3<0;++r3)for(int dy=-r3;dy<=r3 && c3<0;++dy)for(int dx=-r3;dx<=r3;++dx) {
                        const int x=int(rg.x)+dx,y=int(rg.y)+dy;
                        if(!G.inside(x,y))continue;
                        const int j=id(x,y);
                        if(!solid[j] && kind[j]==1 && routeRegion[std::size_t(j)]==k3){c3=j;break;}
                    }
                    if(c3>=0 && !seen[c3] && std::find(unreachable.begin(),unreachable.end(),c3)==unreachable.end()){lost=c3;lostRegion=k3;}
                    break;
                }
            }
        }
        // A target one repair did not reach (its way runs over fixed ground) is left as it is.
        if(lost==lastLost){unreachable.push_back(lost);--round;continue;}
        lastLost=lost;
#ifdef NOVA_REGION_DEBUG
        std::printf("   survey pass %d round %d lost %d,%d region %d unreachable %d\n",pass,round,X(lost),Y(lost),lostRegion,int(unreachable.size()));
#endif
        // Shortest line through any cuttable rock from the walked ground.
        // 2.2.12: on a themed land the repair aims for the nearest cell the target can already walk to
        // (its own ground), so a target inside the cup is reached at its own door.
        std::vector<unsigned char> home;
        if(layout>=0) {
            home.assign(std::size_t(N),0);
            std::vector<int> q{lost};home[std::size_t(lost)]=1;
            for(std::size_t k2=0;k2<q.size();++k2) {
                const int c0=q[k2],cx=c0%W,cy=c0/W;
                const int nb[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
                for(const auto &d:nb) {
                    const int nx=cx+d[0],ny=cy+d[1];
                    if(nx<0 || ny<0 || nx>=W || ny>=H)continue;
                    const int j=ny*W+nx;
                    if(home[std::size_t(j)] || solid[j] || seen[j] || secretCell(j) || std::abs(heights[j]-heights[c0])>1)continue;
                    if(kind[j]==2 && keptRoof[j]-int(g[j])<3)continue;
                    home[std::size_t(j)]=1;q.push_back(j);
                }
            }
        }
        std::vector<int> from(N,-2),queue;
        // 2.2.18: from the walked ground of the region itself or its neighbour on the chain when there is any.
        bool regional=false;
        if(lostRegion>=0)for(int i=0;i<N && !regional;++i)if(seen[i] && regionNear(routeRegion[std::size_t(i)],lostRegion))regional=true;
        // A place on a designed floor with no walked ground near it on the chain is left until the chain reaches it
        // (never cut in from far along the way).
        if(lostRegion>=0 && !regional){unreachable.push_back(lost);continue;}
        for(int i=0;i<N;++i)if(seen[i] && (!regional || regionNear(routeRegion[std::size_t(i)],lostRegion))){from[i]=-1;queue.push_back(i);}
        bool found=false;
        int reachedAt=lost;
        // 2.2.12: a themed land's search runs on past the first of the target's ground it meets, and
        // takes the nearest cell of it that a walkable grade (under one block a block, from the
        // height the way sets out at) can reach; else the nearest.
        std::vector<int> stepOf(layout>=0?std::size_t(N):0,0),startH(layout>=0?std::size_t(N):0,0);
        if(layout>=0)for(int i:queue)startH[std::size_t(i)]=heights[i];
        int nearest=-1;
        for(std::size_t q=0;q<queue.size() && !found;++q) {
            const int i=queue[q],x=i%W,y=i/W;
            const int next[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
            for(const auto &d:next) {
                const int nx=x+d[0],ny=y+d[1];
                if(nx<0 || ny<0 || nx>=W || ny>=H)continue;
                const int j=ny*W+nx;
                if(from[j]!=-2 || kind[j]==4)continue;
                from[j]=i;queue.push_back(j);
                if(layout>=0){stepOf[std::size_t(j)]=stepOf[std::size_t(i)]+1;startH[std::size_t(j)]=startH[std::size_t(i)];}
                if(layout<0){if(j==lost){found=true;reachedAt=j;break;}continue;}
                if(!home[std::size_t(j)])continue;
                if(nearest<0)nearest=j;
                if(float(std::abs(heights[j]-startH[std::size_t(j)]))<=.8f*float(stepOf[std::size_t(j)]-1)){found=true;reachedAt=j;break;}
                if(stepOf[std::size_t(j)]>stepOf[std::size_t(nearest)]+90){found=true;reachedAt=nearest;break;}
            }
        }
        if(!found && nearest>=0){found=true;reachedAt=nearest;}
        // A target walled in by sealed rock is given up; the others are still repaired.
        if(!found){unreachable.push_back(lost);continue;}
        std::vector<int> path;
        for(int i=reachedAt;i>=0;i=from[i])path.push_back(i);
        std::reverse(path.begin(),path.end());
        float g0=g[path.front()],g1=g[path.back()];
        if(layout>=0){g0=float(heights[path.front()]);g1=float(heights[path.back()]);}
        // 2.2.12: a themed land's repair leaves the water at its surface (a causeway, not a trench).
        if(layout>=0) {
            if(water[path.front()]!=-128)g0=std::max(g0,float(water[path.front()]));
            if(water[path.back()]!=-128)g1=std::max(g1,float(water[path.back()]));
        }
        const int L=int(path.size());
        for(int t=0;t<L;++t) {
            const float grade=g0+(g1-g0)*float(t)/float(std::max(1,L-1));
            const int cx=path[std::size_t(t)]%W,cy=path[std::size_t(t)]/W;
            for(int dy=-5;dy<=5;++dy)for(int dx=-5;dx<=5;++dx) {
                if(dx*dx+dy*dy>27)continue;
                const int nx=cx+dx,ny=cy+dy;
                if(nx<0 || ny<0 || nx>=W || ny>=H)continue;
                const int j=ny*W+nx;
                if(kind[j]==4 || kind[j]==2 || (flag[j]&Pad))continue;
                // 2.2.12: a themed land's repair cuts only ground not yet walked to (its own path
                // aside), so it never re-grades a way an earlier repair or the structure opened.
                if(layout>=0 && seen[j] && (dx || dy))continue;
                kind[j]=1;solid[j]=0;flag[j]|=Tunnel;water[j]=-128;g[j]=grade;
                if(!deckUnder.empty()){deckUnder[std::size_t(j)]=-128;deco[std::size_t(j)]=0;narrow[std::size_t(j)]=0;ceilCap[std::size_t(j)]=0;}
            }
        }
        repaired=true;repairedNow=true;++G.repairs;stale=true;
    }
    // The banks of every new passage ease back into the country round it.
    if(pass==0 && repaired)settle();
    if(!repairedNow)break;
    }
    // Despeckle: no lone block stands above or sinks below all four neighbours.
    std::vector<int> grade(N,0);
    for(int i=0;i<N;++i)grade[i]=level(i);
    for(int i=0;i<N;++i) {
        if(kind[i]!=1 || solid[i] || (flag[i]&(Pad|Lair)))continue;
        const int x=i%W,y=i/W;
        if(x<1 || y<1 || x>=W-1 || y>=H-1)continue;
        int lo=99,hi=-99,count=0;
        for(int j:{i-1,i+1,i-W,i+W}){if(solid[j])continue;lo=std::min(lo,grade[j]);hi=std::max(hi,grade[j]);++count;}
        if(count<3)continue;
        if(grade[i]>hi)grade[i]=hi;
        else if(grade[i]<lo)grade[i]=lo;
    }
    // Seal any natural pocket that air cannot reach from the stairs.
    {
        std::fill(seen.begin(),seen.end(),0);
        std::vector<int> queue;
        for(int i:starts)if(!solid[i]){seen[i]=1;queue.push_back(i);}
        for(std::size_t q=0;q<queue.size();++q) {
            const int i=queue[q],x=i%W,y=i/W;
            const int next[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
            for(const auto &d:next) {
                const int nx=x+d[0],ny=y+d[1];
                if(nx<0 || ny<0 || nx>=W || ny>=H)continue;
                const int j=ny*W+nx;
                if(seen[j] || solid[j])continue;
                seen[j]=1;queue.push_back(j);
            }
        }
        for(int i=0;i<N;++i)if(kind[i]==1 && !solid[i] && !seen[i])solid[i]=1;
    }
    // Standing water fills every connected hollow below its surface, so no
    // dry pit ever lies beside a raised pool.
    {
        std::vector<int> queue;
        for(int i=0;i<N;++i)if(!solid[i] && water[i]>grade[i] && kind[i]!=2)queue.push_back(i);
        std::vector<unsigned char> reach(layout>=0?std::size_t(N):0,0);   // 2.2.12: blocks from the water's edge
        // 2.2.12: on a themed land a hollow within three blocks of the water fills as well (no dry pit
        // under a wall of water where the land was eased or cleared round a pool), not only the beaches.
        const std::size_t cap=layout>=0?std::size_t(N):40000;
        for(std::size_t q=0;q<queue.size() && q<cap;++q) {
            const int i=queue[q],x=i%W,y=i/W;
            const int next[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
            for(const auto &d:next) {
                const int nx=x+d[0],ny=y+d[1];
                if(nx<0 || ny<0 || nx>=W || ny>=H)continue;
                const int j=ny*W+nx;
                if(solid[j] || kind[j]==2 || (flag[j]&(Pad|Lair|Tunnel)) || water[j]>=water[i] || grade[j]>=water[i])continue;
                if(!bank[j] && (layout<0 || reach[std::size_t(i)]>=3))continue;
                if(layout>=0 && !deckUnder.empty() && deckUnder[std::size_t(j)]!=-128)continue;
                if(layout>=0)reach[std::size_t(j)]=static_cast<unsigned char>(bank[j]?0:reach[std::size_t(i)]+1);
                water[j]=water[i];queue.push_back(j);
            }
        }
    }
    // 2.2.18: on a designed floor the proof and the water's banks (below) run twice: the banks can flood or drain a
    // pocket the proof had joined (a dip on a ramp filled to a lake's surface), so the floor is proved again over
    // its held water, and the water held again over the proof's ramps.
    for(int settleRound=0;settleRound<(lairDesign?2:1);++settleRound) {
    // 2.2.12: the proof on a themed land. The walk above ran before the ground was rounded, eased and
    // its hollows filled; this one walks the finished floor as a traveler would (swimming at the water's
    // surface, a block up or down a step, two blocks of air) from the arrival. While a pocket of more
    // than one block in a hundred of the floor is still cut off, a ramp is cut to it: from the walked
    // ground to the nearest cell of the pocket that a grade of under a block a block can reach, three
    // wide, through any rock it may cut (never across the kept original columns, which keep theirs).
    if(layout>=0) {
        auto eff=[&](int i){return (water[i]!=-128 && water[i]>grade[i])?int(water[i]):grade[i];};
        auto stand=[&](int i){return !solid[i] && kind[i]!=4 && !secretCell(i) && !(kind[i]==2 && keptRoof[i]-grade[i]<3);};
        std::vector<unsigned char> ok(std::size_t(N),0);
        std::vector<int> label(std::size_t(N),-1),q;
        const int nb[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
        int lastPocket=-1;bool loosen=false;   // 2.2.18: walked cells after the last ramp; a ramp that joined nothing loosens the rule
        for(int fix=0;fix<(lairDesign?12+2*regionChain:8);++fix) {
            std::fill(ok.begin(),ok.end(),0);
            q.clear();
            for(int i:starts)if(stand(i)){ok[std::size_t(i)]=1;q.push_back(i);}
            for(std::size_t k2=0;k2<q.size();++k2) {
                const int i=q[k2],cx=i%W,cy=i/W;
                for(const auto &d:nb) {
                    const int nx=cx+d[0],ny=cy+d[1];
                    if(nx<0 || ny<0 || nx>=W || ny>=H)continue;
                    const int j=ny*W+nx;
                    if(ok[std::size_t(j)] || !stand(j) || std::abs(eff(j)-eff(i))>1)continue;
                    ok[std::size_t(j)]=1;q.push_back(j);
                }
            }
            int open=0;
            for(int i=0;i<N;++i)if(!solid[i] && kind[i]!=4)++open;
            // The largest pocket still cut off.
            std::fill(label.begin(),label.end(),-1);
            int best=-1,bestSize=0,labels=0;
            for(int i=0;i<N;++i) {
                if(ok[std::size_t(i)] || !stand(i) || label[std::size_t(i)]>=0)continue;
                q.assign(1,i);label[std::size_t(i)]=labels;
                for(std::size_t k2=0;k2<q.size();++k2) {
                    const int c0=q[k2],cx=c0%W,cy=c0/W;
                    for(const auto &d:nb) {
                        const int nx=cx+d[0],ny=cy+d[1];
                        if(nx<0 || ny<0 || nx>=W || ny>=H)continue;
                        const int j=ny*W+nx;
                        if(ok[std::size_t(j)] || !stand(j) || label[std::size_t(j)]>=0 || std::abs(eff(j)-eff(c0))>1)continue;
                        label[std::size_t(j)]=labels;q.push_back(j);
                    }
                }
                if(int(q.size())>bestSize){bestSize=int(q.size());best=labels;}
                ++labels;
            }
            // The stair heads are always walked to, however small their pocket.
            // 2.2.18: a designed floor ramps every pocket of 120 cells or more (the void under its bridges too).
            if(best<0 || bestSize<(lairDesign?120:std::max(120,open/100))) {
                best=-1;
                for(const auto &q2:{std::array<int,2>{49,-36},std::array<int,2>{-49,36}}) {
                    if(!G.inside(q2[0],q2[1]))continue;
                    const int c0=id(q2[0],q2[1]);
                    if(!ok[std::size_t(c0)] && stand(c0) && label[std::size_t(c0)]>=0){best=label[std::size_t(c0)];break;}
                }
                if(best<0)break;
            }
            // The way to it. 2.2.18: from the walked ground of the pocket's own region when it has any.
            std::vector<int> from(std::size_t(N),-2),steps(std::size_t(N),0),startH(std::size_t(N),0);
            q.clear();
            // The pocket's region: the one most of its cells lie in.
            {
                int walkedNow=0;for(int i=0;i<N;++i)if(ok[std::size_t(i)])++walkedNow;
                if(walkedNow<=lastPocket && loosen)break;   // nor did the ramp from anywhere: it cannot be joined
                loosen=walkedNow<=lastPocket;   // the last ramp joined nothing: this one reaches it any way
                lastPocket=walkedNow;
            }
            int pocketRegion=-1;
            if(!routeRegion.empty() && !regionPlan.empty()) {
                std::vector<int> votes(regionPlan.size(),0);
                for(int i=0;i<N;++i)if(label[std::size_t(i)]==best && routeRegion[std::size_t(i)]>=0 && routeRegion[std::size_t(i)]<int(regionPlan.size()))
                    ++votes[std::size_t(routeRegion[std::size_t(i)])];
                int most=0;
                for(std::size_t r=0;r<votes.size();++r)if(votes[r]>most){most=votes[r];pocketRegion=int(r);}
            }
            bool regional=false;
            if(pocketRegion>=0)for(int i=0;i<N && !regional;++i)if(ok[std::size_t(i)] && regionNear(routeRegion[std::size_t(i)],pocketRegion))regional=true;
            // Never a ramp in from far along the way: a pocket of a region whose neighbours on the chain are not
            // walked to stays as it is (the survey has already proved the way itself).
            int mendTo=-1;
            if(pocketRegion>=0 && !regional) {
                // The chain broken before it: mend it in order, from the first region of the chain that is not walked
                // to (its neighbour before it is), toward the pocket's cells there.
                std::vector<unsigned char> walkedR(regionPlan.size(),0);
                for(int i=0;i<N;++i)if(ok[std::size_t(i)]){const int r=routeRegion[std::size_t(i)];if(r>=0 && r<int(regionPlan.size()))walkedR[std::size_t(r)]=1;}
                for(int k3=0;k3<regionChain;++k3) {
                    if(walkedR[std::size_t(k3)])continue;
                    // Its cells' pocket (the one holding most of them) is the one reached next.
                    std::vector<int> share;
                    int bestL=-1,bestN=0;
                    for(int i=0;i<N;++i) {
                        const int l=label[std::size_t(i)];
                        if(l<0 || routeRegion[std::size_t(i)]!=k3)continue;
                        if(int(share.size())<=l)share.resize(std::size_t(l)+1,0);
                        if(++share[std::size_t(l)]>bestN){bestN=share[std::size_t(l)];bestL=l;}
                    }
                    if(bestL>=0){best=bestL;pocketRegion=k3;regional=true;mendTo=k3;}
                    break;
                }
            }
            // Nothing on the chain to mend from: the pocket is reached from the nearest walked ground (as before).
            if(pocketRegion>=0 && !regional)pocketRegion=-1;
            // Loosened (the last ramp joined nothing): from any ground of the chain within three regions of it.
            auto seedOk=[&](int r){if(!regional)return true;if(!loosen)return regionNear(r,pocketRegion);
                return r<0 || (r<regionChain && pocketRegion<regionChain && std::abs(r-pocketRegion)<=3) || regionNear(r,pocketRegion);};
            for(int i=0;i<N;++i)if(ok[std::size_t(i)] && seedOk(routeRegion[std::size_t(i)])){from[std::size_t(i)]=-1;startH[std::size_t(i)]=eff(i);q.push_back(i);}
            int reachedAt=-1,nearest=-1;
            for(std::size_t k2=0;k2<q.size() && reachedAt<0;++k2) {
                const int i=q[k2],cx=i%W,cy=i/W;
                for(const auto &d:nb) {
                    const int nx=cx+d[0],ny=cy+d[1];
                    if(nx<0 || ny<0 || nx>=W || ny>=H)continue;
                    const int j=ny*W+nx;
                    if(from[std::size_t(j)]!=-2 || kind[j]==4 || (kind[j]==2 && label[std::size_t(j)]!=best))continue;
                    from[std::size_t(j)]=i;steps[std::size_t(j)]=steps[std::size_t(i)]+1;startH[std::size_t(j)]=startH[std::size_t(i)];q.push_back(j);
                    if(label[std::size_t(j)]!=best)continue;
                    if(mendTo>=0 && routeRegion[std::size_t(j)]!=mendTo)continue;   // 2.2.18: into the region the chain mends
                    if(nearest<0)nearest=j;
                    if(float(std::abs(eff(j)-startH[std::size_t(j)]))<=.8f*float(steps[std::size_t(j)]-1)){reachedAt=j;break;}
                    if(steps[std::size_t(j)]>steps[std::size_t(nearest)]+90){reachedAt=nearest;break;}
                }
            }
            if(reachedAt<0)reachedAt=nearest;
#ifdef NOVA_REGION_DEBUG
            std::printf("   proof fix %d pocket %d cells region %d regional %d mend %d loosen %d seeds %d -> %d,%d\n",fix,bestSize,pocketRegion,int(regional),mendTo,int(loosen),
                        int(q.size()),reachedAt>=0?X(reachedAt):0,reachedAt>=0?Y(reachedAt):0);
#endif
            if(reachedAt<0)break;
            std::vector<int> path;
            for(int i=reachedAt;i>=0;i=from[std::size_t(i)])path.push_back(i);
            std::reverse(path.begin(),path.end());
            const float h0=float(eff(path.front())),h1=float(eff(path.back()));
            const int L=int(path.size());
            for(int t=0;t<L;++t) {
                const int lv=int(std::lround(h0+(h1-h0)*float(t)/float(std::max(1,L-1))));
                const int cx=path[std::size_t(t)]%W,cy=path[std::size_t(t)]/W;
                // 2.2.18 (the player: "narrow openings that didn't feel intentional"): on a designed floor the ramp is seven
                // wide, never a one-body hole.
                const int rw=lairDesign?3:1;
                for(int dy=-rw;dy<=rw;++dy)for(int dx=-rw;dx<=rw;++dx) {
                    if(rw>1 && dx*dx+dy*dy>rw*rw+1)continue;
                    const int nx=cx+dx,ny=cy+dy;
                    if(nx<0 || ny<0 || nx>=W || ny>=H)continue;
                    const int j=ny*W+nx;
                    if(kind[j]==4 || kind[j]==2 || (flag[j]&(Pad|Lair)))continue;
                    if((dx || dy) && ok[std::size_t(j)])continue;   // the walked ground keeps its own
                    kind[j]=1;solid[j]=0;flag[j]|=Tunnel;water[j]=-128;grade[j]=lv;
                    if(!deckUnder.empty()){deckUnder[std::size_t(j)]=-128;deco[std::size_t(j)]=0;narrow[std::size_t(j)]=0;ceilCap[std::size_t(j)]=0;vaultHi[std::size_t(j)]=0;}
                }
            }
            ++G.repairs;
        }
    }
    // 2.2.15 (the player: "a lot of water in the dungeons is getting cut off which ruins the illusion of water
    // flowing"): on a themed land no standing water ends in a sheet against air. The lakes, the river,
    // the wonders' pools and the structure's canals and streams are laid down one after another, and the
    // walk repairs, the proof's ramps, the camps and the pads cut through them afterward, so a surface
    // could stand over dry ground beside it (a blue wall up to twenty blocks high), or over a lower pool.
    // Each body of water (one surface, joined four ways) is now held by its banks: where its surface
    // stands over the ground or water next to it, the lower ground floods to the surface as a pool or an
    // inlet would (a ramp running into a lake, a pit under a cleared wonder, the hollow under a bridge,
    // a lower pool joined into the higher), if that hollow is small and holds nothing that must stay dry
    // (a camp, a pad, the den, the haven, the kept town). Otherwise a low step (three blocks or less)
    // becomes the water's bank (its edge column rises to the surface), and a higher one lowers the whole
    // body to the ground it spills onto (a perched pool drains to where it would really stand), its
    // shallows left dry. Repeated until every surface is held (or twelve rounds). Pure function of the
    // grid: no rand(), no spawn or save change.
    if(layout>=0) {
        auto wetAt=[&](int i){return !solid[i] && kind[i]!=4 && water[i]!=-128 && water[i]>grade[i];};
        auto hasDeck=[&](int i){return !deckUnder.empty() && deckUnder[std::size_t(i)]!=-128 && !(flag[i]&(Tunnel|Pad|Lair)) &&
                                       deckUnder[std::size_t(i)]<grade[i]-1;};
        // 2.2.18: a designed floor's way (its passages, graded to cross water as a causeway) is never flooded: a
        // body of water that would spill onto it keeps its bank there, or falls to the way's level.
        auto keepDry=[&](int i){return kind[i]==2 || (flag[i]&(Pad|Lair)) || lair[i]==1 || cupCell[i] ||
                                       (more[i]&(Town|Camp|Street|Haven)) || (!p.top && !G.linked && refuge(X(i),Y(i))) ||
                                       (!wayCore.empty() && wayCore[std::size_t(i)]);};
        // The surface a body of water at `level` meets in column j: its water, a deck's hollow, or its ground.
        auto surface=[&](int j,int level) {
            if(wetAt(j))return int(water[j]);
            if(hasDeck(j)) {
                // The hollow under a bridge or an island's rim: full to the deck when the water stands at
                // or over the deck's top, its pool's own surface otherwise.
                const int pool=water[j]!=-128?int(water[j]):-128;
                if(level>=grade[j])return pool>=grade[j]-1?level:std::max(pool,int(deckUnder[std::size_t(j)]));
                return std::max(pool,int(deckUnder[std::size_t(j)]));
            }
            return grade[j];
        };
        const int nb[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
        std::vector<int> body(std::size_t(N),-1),q,flood;
        std::vector<int> mark(std::size_t(N),-1);
        for(int round=0;round<12;++round) {
            std::fill(body.begin(),body.end(),-1);
            bool changed=false;
            int bodies=0;
            for(int i0=0;i0<N;++i0) {
                if(!wetAt(i0) || body[std::size_t(i0)]>=0)continue;
                const int level=water[i0],me=bodies++;
                q.assign(1,i0);body[std::size_t(i0)]=me;
                for(std::size_t k2=0;k2<q.size();++k2) {
                    const int c0=q[k2],cx=c0%W,cy=c0/W;
                    for(const auto &d:nb) {
                        const int nx=cx+d[0],ny=cy+d[1];
                        if(nx<0 || ny<0 || nx>=W || ny>=H)continue;
                        const int j=ny*W+nx;
                        if(body[std::size_t(j)]<0 && wetAt(j) && water[j]==level){body[std::size_t(j)]=me;q.push_back(j);}
                    }
                }
                const std::vector<int> cells(q);
                // Where the surface stands over its neighbour.
                int drainTo=-1000;
                for(int i:cells) {
                    if(!wetAt(i) || water[i]!=level)continue;   // banked or drained this round
                    const int cx=i%W,cy=i/W;
                    for(const auto &d:nb) {
                        const int nx=cx+d[0],ny=cy+d[1];
                        if(nx<0 || ny<0 || nx>=W || ny>=H)continue;
                        const int j=ny*W+nx;
                        if(solid[j] || kind[j]==4 || body[std::size_t(j)]==me)continue;
                        const int s0=surface(j,level);
                        if(s0>=level)continue;
                        // Flood the hollow beyond, if it is small and may hold water.
                        const std::size_t budget=std::size_t(std::clamp(int(cells.size())/2,48,3000));
                        flood.assign(1,j);mark[std::size_t(j)]=i0;
                        bool ok=true;
                        for(std::size_t k2=0;k2<flood.size() && ok;++k2) {
                            const int c0=flood[k2];
                            if(keepDry(c0) || flood.size()>budget){ok=false;break;}
                            const int fx=c0%W,fy=c0/W;
                            for(const auto &e:nb) {
                                const int mx=fx+e[0],my=fy+e[1];
                                if(mx<0 || my<0 || mx>=W || my>=H)continue;
                                const int m=my*W+mx;
                                if(mark[std::size_t(m)]==i0 || solid[m] || kind[m]==4 || body[std::size_t(m)]==me)continue;
                                if(surface(m,level)>=level)continue;
                                mark[std::size_t(m)]=i0;flood.push_back(m);
                            }
                        }
                        if(ok) {
                            for(int m:flood) {
                                // Under a deck the pool rises to the deck's underside at most (the deck
                                // stands over it); elsewhere to the surface.
                                if(hasDeck(m)){water[m]=static_cast<signed char>(std::min(level,grade[m]-1));continue;}
                                water[m]=static_cast<signed char>(level);bank[m]=0;
                            }
                            for(int m:flood)mark[std::size_t(m)]=-1;
                            changed=true;
                            continue;
                        }
                        for(int m:flood)mark[std::size_t(m)]=-1;
                        if(level-s0<=3 && !keepDry(i) && !hasDeck(i)) {
                            // A low step: the water's edge becomes its bank.
                            grade[i]=level;water[i]=-128;changed=true;
                            break;
                        }
                        drainTo=std::max(drainTo,s0);
                    }
                }
                if(drainTo>-1000) {
                    // A perched pool: the body falls to the ground it spills onto.
                    for(int i:cells)if(water[i]==level)water[i]=drainTo>grade[i]?static_cast<signed char>(drainTo):static_cast<signed char>(-128);
                    changed=true;
                }
            }
            if(!changed)break;
        }
    }
    }   // 2.2.18 settleRound
    // Roof: a high vault that curves down into every wall.
    std::vector<float> wall(N,1e6f);
    for(int i=0;i<N;++i)if(solid[i])wall[i]=0.f;
    chamfer(wall,W,H);
    G.cells.assign(std::size_t(N),Cell{});
    const float vk=1.f/34.f;
    const Sampler vaults(s^0xa1u,xa*vk,xb*vk,ya*vk,yb*vk);
    for(int i=0;i<N;++i) {
        auto &c=G.cells[std::size_t(i)];
        if(!deco.empty())c.deco=deco[std::size_t(i)];
        if(solid[i]){
            // The later underland pass can re-open solid cells. Preserve
            // the stair backing as reserved rock, just like the landing.
            if(kind[i]==4 && (more[i]&Haven))c.more=Haven;
            continue;
        }
        // 2.2.8 the haven: floor 0's whole cup (its wanderers keep to the far country) and a
        // deeper floor's stair camp and landing.
        if(!scar && wideLand && ((p.top && cupCell[i]) || (!p.top && !G.linked && refuge(X(i),Y(i)))))more[i]|=Haven;
        if(kind[i]==2) {
            c.ground=static_cast<signed char>(std::lround(g[i]));c.roof=keptRoof[i];c.water=water[i];
            c.flags=Open|Kept;c.biome=static_cast<unsigned char>(p.theme);c.more=more[i];continue;
        }
        const int x=X(i),y=Y(i);
        const int top=roofMax(i);
        const bool hall=(flag[i]&Lair)!=0;
        // 2.2.8 tall lands: great domes and lower saddles (a 2..14 dip under the top), rising
        // from every wall over 2.3 blocks a block, so open ground stands under 45-60 of air.
        const bool tall=p.landscape && !scar;
        float vault=float(top)-(hall?0.f:2.f+(tall?12.f:4.f)*(vaults.at(float(x)*vk,float(y)*vk)+1.f)*.5f);
        if(!vaultHi.empty() && vaultHi[std::size_t(i)])vault=float(top)-1.f;   // 2.2.12: the vault keeps its height
        const int ground=grade[i];
        if(hall && !scar && p.theme!=2) {
            // 2.2.8: the back of the den runs in under the cliff as a low cave mouth.
            const float dx=float(x-lairX),dy=float(y-lairY),a=std::atan2(dy,dx);
            const float t=std::clamp((std::sqrt(dx*dx+dy*dy)/denRadius(a)-.5f)/.5f,0.f,1.f)*
                          std::max(0.f,1.f-angleGap(a,backAngle)/1.1f);
            vault-=std::max(0.f,vault-float(ground)-12.f)*.55f*t;
        }
        float rise=tall?float(ground)+8.f+2.3f*wall[i]:float(ground)+6.f+1.7f*wall[i];
        if(design) {
            // 2.2.17 (the player: "the noise of protrusions"): the roof met every wall over 2.3 blocks a block, so
            // each wall stood as a stack of one-block shelves, each hung with growth. A designed floor's walls
            // rise by its profile: sheer or built faces fourteen high before they lean in, a vaulted nave
            // steeply, a natural dome or an organic hollow more gently, but always in tall steps.
            // Patch 761 (the player: "Terrain generation in these dungeons still feels very messy and claustrophobic"): every
            // profile's wall stands taller before it leans in and climbs faster, so the roof is off the traveler's
            // head a few steps from any wall (an organic hollow was nine at the wall foot, three more a block out).
            switch(design->walls) {
            case floor_design::WallsSheer: case floor_design::WallsBuilt:rise=float(ground)+16.f+7.5f*wall[i];break;
            case floor_design::WallsVaulted:rise=float(ground)+15.f+6.f*wall[i];break;
            case floor_design::WallsOrganic:rise=float(ground)+13.f+4.4f*wall[i];break;
            default:rise=float(ground)+14.f+4.8f*wall[i];break;
            }
        }
        int roof=int(std::lround(std::min(vault,rise)));
        roof=std::clamp(roof,std::min(ground+(tall?8:6),top),top);
        // 2.2.12: a built ceiling over halls, corridors and maze ways (never under nine).
        if(!ceilCap.empty() && ceilCap[std::size_t(i)]>0)roof=std::max(std::min(roof,ground+int(ceilCap[std::size_t(i)])),std::min(ground+9,top));
        // 2.2.17: the way's roof (CavernRoute.inl): passages lower, chambers under domes, eased into each other;
        // the low way into a hidden room under its lintel.
        if(design && !routeCap.empty()) {
            const float cap=routeCap[std::size_t(i)];
            if(routeArt[std::size_t(i)]&ArtLow)roof=std::min(top,ground+5);
            else if(cap>0.f)roof=std::max(std::min(roof,ground+int(std::lround(cap))),std::min(ground+9,top));
        }
        c.ground=static_cast<signed char>(ground);c.roof=static_cast<signed char>(roof);
        c.water=water[i]>ground?water[i]:static_cast<signed char>(-128);
        if(!deckUnder.empty() && deckUnder[std::size_t(i)]!=-128 && !(flag[i]&(Tunnel|Pad|Lair)) && deckUnder[std::size_t(i)]<ground-1) {
            // A deck: a bridge, a floating island, the ice over a frozen lake. The water under it stays.
            c.under=deckUnder[std::size_t(i)];
            if(water[i]!=-128 && water[i]>c.under && water[i]<ground)c.water=water[i];
        } else if(!deco.empty() && ((c.deco&DecoMaterial)==DecoIceSheet || (c.deco&DecoMaterial)>=DecoPlanks))
            c.deco=static_cast<unsigned char>(c.deco&~DecoMaterial);   // a deck that did not hold is plain ground
        c.flags=static_cast<unsigned char>(Open|(flag[i]&(Pad|Tunnel|Lair|Ledge))|(c.water>ground?Wet:0));
        c.biome=static_cast<unsigned char>(themeAt(i));c.more=more[i];
    }
    if(design)G.art=routeArt;   // 2.2.17: the way's cells, its seams and pools, for the painter and the marks
    G.regionChain=short(regionChain);G.regionSides=short(int(regionPlan.size())-regionChain);
    {
        // Dry ground within two blocks of standing water is shore.
        std::vector<unsigned char> wet(N,0),row(N,0);
        for(int i=0;i<N;++i)wet[i]=(G.cells[std::size_t(i)].flags&Wet)?1:0;
        for(int i=0;i<N;++i){const int x=i%W;unsigned char v=0;for(int d=-2;d<=2;++d)if(x+d>=0 && x+d<W)v|=wet[i+d];row[i]=v;}
        for(int i=0;i<N;++i) {
            auto &c=G.cells[std::size_t(i)];
            if(!(c.flags&Open) || (c.flags&(Wet|Kept)))continue;
            const int y=i/W;unsigned char v=0;
            for(int d=-2;d<=2;++d)if(y+d>=0 && y+d<H)v|=row[i+d*W];
            if(v)c.flags|=Shore;
        }
    }
    if(grand) {
        // 2.2.9: the straight stair's lane beyond the tower (GrandStair.inl): one tread a column,
        // its ceiling twelve over it, paved, lamplit and part of the haven. Under the tower it is
        // carved by TownDepths (grand stair voxels); its walls stay rock.
        namespace S=grand_stair;
        namespace K=link_stair;
        auto lay=[&](int a,int v,int ground,int roof) {
            const int y=S::yAt(north,v);
            if(!G.inside(a,y))return;
            auto &c=G.cells[std::size_t(id(a,y))];
            c=Cell{};
            c.ground=static_cast<signed char>(ground);c.roof=static_cast<signed char>(roof);
            c.water=-128;c.flags=Open|Pad;c.biome=static_cast<unsigned char>(p.theme);c.more=Town|Street|Haven;
        };
        for(int v=linkedLower?K::LegStart:S::Tower+1;v<=S::Foot;++v)for(int a=-S::Half;a<=S::Half;++a)
            lay(a,v,S::tread(v),S::ceiling(v));
        if(linkedLower) {
            // Patch 712: the turning hall at the head of a lower floor's stair, and the level feet of the two upper
            // legs that come down into it from the floor above (that floor lays the same cells: link_stair).
            for(int v=K::TurnFar;v<=K::TurnNear+K::FootRows;++v)for(int a=-K::LegOut;a<=K::LegOut;++a)
                if(K::turnHall(a,v) || K::leg(a,v))lay(a,v,K::LegLevel,K::LegLevel+14);
        }
        if(gateBelow) {
            // Patch 712: the way down behind the keeper's arena, on this floor: the passage out of the arena through
            // the doors (TownDepths stands the door leaves in it and takes them away when the keeper falls), the
            // door hall, and the two upper legs down to the turning hall of the floor below.
            const int gateW=S::along(north,lairY)+int(baseR)+K::ArenaGap;
            // Patch 713: the arena stands off the centre line, so its rim is farther from the doors on one side of
            // the passage: the passage is cut on through that rock (never through ground already open) to the rim.
            const float offEdge=std::min(baseR-1.f,float(std::abs(lairX)+K::DoorHalf));
            const int throat=std::abs(lairX)>0?int(std::ceil(baseR-std::sqrt(baseR*baseR-offEdge*offEdge)))+4:0;
            for(int w=K::TurnNear+1;w<=K::ArenaGap+9+throat;++w)for(int a=-K::LegOut;a<=K::LegOut;++a) {
                const int v=gateW-w;
                if(w>K::ArenaGap+9) {
                    const int y2=S::yAt(north,v);
                    if(std::abs(a)>K::DoorHalf || !G.inside(a,y2) || (G.cells[std::size_t(id(a,y2))].flags&Open))continue;
                    lay(a,v,0,K::DoorTall+1);
                    G.cells[std::size_t(id(a,y2))].flags|=Lair;
                    continue;
                }
                if(K::leg(a,w)){if(!legsBelow)continue;const int ground=K::legRise(w)-landPitch;lay(a,v,ground,ground+14);continue;}
                if(K::doorHall(a,w)){lay(a,v,0,K::HallTall);continue;}
                if(w<K::DoorNear || std::abs(a)>K::DoorHalf)continue;
                const int y=S::yAt(north,v);
                if(!G.inside(a,y))continue;
                // Past the doors the passage keeps whatever height the arena's edge already has over it.
                const auto &was=G.cells[std::size_t(id(a,y))];
                const int roof=(!K::doorRow(w) && (was.flags&Open))?std::max<int>(was.roof,K::DoorTall+1):K::DoorTall+1;
                lay(a,v,0,roof);
                G.cells[std::size_t(id(a,y))].flags|=Lair;
            }
        }
    }
    G.lairX=lairX;G.lairY=lairY;G.lairR=int(baseR);G.lairGround=int(lairLevel);
    if(!scar) {
        // 2.2.8: the keeper's range stops short of every camp and the settlement.
        int range=72;
        for(int c=0;c<G.camps;++c) {
            const int d=int(std::sqrt(float(districts::square(G.camp[c].x-lairX,G.camp[c].y-lairY))));
            range=std::min(range,d-16);
        }
        G.territory=std::max(40,range);
        // 2.2.18: a designed floor's keeper keeps to its arena (it never walks out of the fight into the land).
        if(lairDesign)G.territory=std::max(30,int(baseR)-2);
        G.haunts=0;
        auto dry=[&](const Cell &c){return (c.flags&Open) && !(c.flags&(Wet|Kept|Pad|Tunnel)) && !(c.more&(Town|Camp|Street)) &&
                                            c.roof-c.ground>=10;};
        auto distance=[&](int x,int y){return std::sqrt(float(districts::square(x-lairX,y-lairY)));};
        // The den's bed, under the cliff at its back where there is room.
        Spot den;den.kind=DenHaunt;den.x=short(lairX);den.y=short(lairY);
        for(int r=8;r>=0;r-=2) {
            const int bx=lairX+int(std::lround(std::cos(backAngle)*float(r))),by=lairY+int(std::lround(std::sin(backAngle)*float(r)));
            if(G.inside(bx,by) && (G.at(bx,by).flags&Lair) && !(G.at(bx,by).flags&Wet)){den.x=short(bx);den.y=short(by);break;}
        }
        G.haunt[G.haunts++]=den;
        const float reach=float(G.territory-6);
        int water=-1,lookout=-1,mouth=-1;float waterD=1e9f,lookH=-1e9f,mouthD=1e9f;
        const float mx=float(lairX)+std::cos(homeAngle)*std::min(52.f,reach),my=float(lairY)+std::sin(homeAngle)*std::min(52.f,reach);
        for(int i=0;i<N;i+=2) {
            const int x=X(i),y=Y(i);
            const float d=distance(x,y);
            if(d<22.f || d>reach)continue;
            const auto &c=G.cells[std::size_t(i)];
            if(!dry(c))continue;
            if((c.flags&Shore) && d<waterD){waterD=d;water=i;}
            if(float(c.ground)-d*.04f>lookH){lookH=float(c.ground)-d*.04f;lookout=i;}
            const float m=std::hypot(float(x)-mx,float(y)-my);
            if(m<mouthD){mouthD=m;mouth=i;}
        }
        for(const auto &pick:{std::array<int,2>{water,WaterHaunt},std::array<int,2>{lookout,LookoutHaunt},std::array<int,2>{mouth,MouthHaunt}}) {
            if(pick[0]<0)continue;
            Spot h;h.x=short(X(pick[0]));h.y=short(Y(pick[0]));h.kind=static_cast<unsigned char>(pick[1]);
            bool repeat=false;
            for(int q=0;q<G.haunts;++q)if(districts::square(G.haunt[q].x-h.x,G.haunt[q].y-h.y)<100)repeat=true;
            if(!repeat)G.haunt[G.haunts++]=h;
        }
    }
    // 2.2.6: worn trails join the settlement (or the cup's mouth), the camps and the
    // keeper's broad mouth, with a waymark lamp every 40 blocks. They are only trodden
    // ground on the way; the land itself decides where they climb or turn.
    if(wideLand) {
        std::vector<std::array<int,2>> way;
        way.push_back({townX,yOf(townE1>0?townE1:eStart+4)});
        for(int c=0;c<G.camps;++c)if(G.camp[c].owner<3)way.push_back({G.camp[c].x,G.camp[c].y});
        way.push_back({lairX+int(std::cos(homeAngle)*(baseR+10.f)),lairY+int(std::sin(homeAngle)*(baseR+10.f))});
        std::vector<std::array<int,4>> legs;
        for(std::size_t i=1;i<way.size();++i)legs.push_back({way[i-1][0],way[i-1][1],way[i][0],way[i][1]});
        for(int c=0;c<G.camps;++c)if(G.camp[c].owner>=3)legs.push_back({way[0][0],way[0][1],G.camp[c].x,G.camp[c].y});
        for(const auto &leg:legs) {
            const float dx=float(leg[2]-leg[0]),dy=float(leg[3]-leg[1]),length=std::sqrt(dx*dx+dy*dy);
            const int steps=int(length);
            for(int t=0;t<=steps;++t) {
                const float u=steps?float(t)/float(steps):0.f;
                // A gentle sway keeps a long trail from reading as a ruled line.
                const float sway=4.f*std::sin(u*6.28318f*1.5f+float(leg[0]&7));
                const int px=leg[0]+int(dx*u-dy/std::max(1.f,length)*sway),py=leg[1]+int(dy*u+dx/std::max(1.f,length)*sway);
                for(int oy=-1;oy<=1;++oy)for(int ox=-1;ox<=1;++ox) {
                    if(!G.inside(px+ox,py+oy))continue;
                    auto &c=G.cells[std::size_t(id(px+ox,py+oy))];
                    if(!(c.flags&Open) || (c.flags&(Wet|Kept|Lair)) || (c.more&(Town|Camp)))continue;
                    c.more|=Trail;
                }
                if(t%40==20 && G.inside(px+2,py)) {
                    const auto &c=G.at(px+2,py);
                    if((c.flags&Open) && !(c.flags&(Wet|Kept|Lair)) && c.roof-c.ground>=8) {
                        Mark m;m.kind=LampPost;m.x=short(px+2);m.y=short(py);m.ground=c.ground;
                        m.top=static_cast<signed char>(c.ground+4);m.light=true;m.lx=m.x;m.ly=m.y;m.lz=m.top;
                        G.marks.push_back(m);
                    }
                }
            }
        }
    }
    // Landmarks: groves, forests, ruins and tombs on open dry ground.
    std::vector<float> keep(N,1e6f);
    for(int i=0;i<N;++i)if(kind[i]==2 || (flag[i]&(Pad|Tunnel)))keep[i]=0.f;
    chamfer(keep,W,H);
    auto usable=[&](int x,int y,int reach,bool wetOk) {
        if(!G.inside(x,y))return false;
        const int i=id(x,y);
        const auto &c=G.cells[std::size_t(i)];
        if(!(c.flags&Open) || (c.flags&(Kept|Pad|Tunnel)) || keep[i]<float(reach+3))return false;
        if(!wetOk && (c.flags&Wet))return false;
        if(c.under!=-128 || (!narrow.empty() && narrow[std::size_t(i)]))return false;   // 2.2.12: corridors, streets, decks
        for(int dy=-reach;dy<=reach;++dy)for(int dx=-reach;dx<=reach;++dx) {
            const auto &n=G.at(x+dx,y+dy);
            if(!(n.flags&Open) || std::abs(n.ground-c.ground)>1 || n.under!=-128)return false;
        }
        // 2.2.12: on a themed land a landmark leaves a way round it: open ground two blocks past its
        // footing on every side, so a spire or a stele never plugs a passage.
        if(layout>=0)for(int dy=-reach-2;dy<=reach+2;++dy)for(int dx=-reach-2;dx<=reach+2;++dx) {
            if(std::max(std::abs(dx),std::abs(dy))<=reach)continue;
            if(!(G.at(x+dx,y+dy).flags&Open))return false;
        }
        return true;
    };
    auto addMark=[&](Mark m) {
        for(const auto &o:G.marks) {
            const int r=o.radius+m.radius+1;
            if(districts::square(o.x-m.x,o.y-m.y)<r*r)return false;
        }
        G.marks.push_back(m);return true;
    };
    // 2.2.14 (the player, 2.2.13: "the mushrooms were so unbelievably overwhelming, it was so hard to see where
    // I was going and it was impossible to walk around ... It's been an issue in every biome on every
    // version"): clear walking lanes. The ways a traveler takes are the shortest walks over the finished
    // floor (a block up or down a step, swimming at the surface) from the arrival to every stair head, the
    // den, the anchor pads, the camps, the wonders and the structure's own places, and the worn trails.
    // They are kept five wide (G.lanes: no tufts or ground growth there), and wild growth (crystal,
    // dripstone, ice, caps, trees) keeps its footing clear of them by its own reach plus three blocks, a
    // cap its crown by five, so nothing tall stands over the way the camera follows. At most two tall
    // growths (rising 6+ blocks) have their foot in any 32x32 square (three in a wonder's own grove).
    std::vector<float> laneDist(std::size_t(N),1e6f);
    {
        std::vector<int> stand(std::size_t(N),-999),from(std::size_t(N),-2),queue;
        for(int i=0;i<N;++i) {
            const auto &c=G.cells[std::size_t(i)];
            if(!(c.flags&Open) || c.roof-c.ground<3)continue;
            stand[std::size_t(i)]=(c.water!=-128 && c.water>c.ground)?int(c.water):int(c.ground);
        }
        for(int i:starts)if(i>=0 && i<N && stand[std::size_t(i)]!=-999 && from[std::size_t(i)]==-2){from[std::size_t(i)]=-1;queue.push_back(i);}
        for(std::size_t q=0;q<queue.size();++q) {
            const int i=queue[q],x=i%W,y=i/W;
            const int next[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
            for(const auto &d:next) {
                const int nx=x+d[0],ny=y+d[1];
                if(nx<0 || ny<0 || nx>=W || ny>=H)continue;
                const int j=ny*W+nx;
                if(from[std::size_t(j)]!=-2 || stand[std::size_t(j)]==-999 || std::abs(stand[std::size_t(j)]-stand[std::size_t(i)])>1)continue;
                from[std::size_t(j)]=i;queue.push_back(j);
            }
        }
        std::vector<int> ends;
        for(const auto &q:{std::array<int,2>{-49,36},std::array<int,2>{49,-36},std::array<int,2>{-30,21}})
            if(G.inside(q[0],q[1]))ends.push_back(id(q[0],q[1]));
        ends.push_back(lairI);
        for(const auto &pad:pads)if(G.inside(pad.x,pad.y))ends.push_back(id(pad.x,pad.y));
        for(int c=0;c<G.camps;++c)if(G.inside(G.camp[c].x,G.camp[c].y))ends.push_back(id(G.camp[c].x,G.camp[c].y));
        for(int q=0;q<G.wonders;++q)if(G.inside(G.wonder[q].x,G.wonder[q].y))ends.push_back(id(G.wonder[q].x,G.wonder[q].y));
        for(int t:layoutGoals)if(t>=0 && t<N)ends.push_back(t);
        for(int e:ends) {
            // The walked cell nearest the place (a stair head's landing, a den's floor), then back.
            int at=-1;
            const int ex=e%W,ey=e/W;
            for(int r=0;r<=5 && at<0;++r)for(int dy=-r;dy<=r && at<0;++dy)for(int dx=-r;dx<=r;++dx) {
                const int x=ex+dx,y=ey+dy;
                if(x<0 || y<0 || x>=W || y>=H || from[std::size_t(y*W+x)]==-2)continue;
                at=y*W+x;break;
            }
            for(int i=at;i>=0;i=from[std::size_t(i)]) {
                if(laneDist[std::size_t(i)]==0.f)break;   // it joins a way already traced
                laneDist[std::size_t(i)]=0.f;
            }
        }
        for(int i=0;i<N;++i)if(G.cells[std::size_t(i)].more&Trail)laneDist[std::size_t(i)]=0.f;
        chamfer(laneDist,W,H);
        G.lanes.assign(std::size_t(N),0);
        for(int i=0;i<N;++i)if(laneDist[std::size_t(i)]<=2.5f)G.lanes[std::size_t(i)]=1;
    }
    const int tallW=W/32+1;
    std::vector<unsigned char> tallIn(std::size_t(tallW*(H/32+1)),0);
    auto addFlora=[&](Mark m,int tallCap=2) {
        if(!G.inside(m.x,m.y))return false;
        const float clear=float(m.radius)+(m.kind==Cap?5.f:m.kind==Spire?4.f:3.f);
        if(laneDist[std::size_t(id(m.x,m.y))]<clear)return false;
        const bool tall=m.top-m.ground>=6;
        const std::size_t t=std::size_t(((m.y-G.y0)/32)*tallW+(m.x-G.x0)/32);
        if(tall && tallIn[t]>=tallCap)return false;
        if(!addMark(m))return false;
        if(tall)++tallIn[t];
        return true;
    };
    // The settlement's buildings, lamps and carts and the camps go down first, on
    // their finished ground; the wild landmarks keep clear of them.
    for(auto m:planned) {
        const auto &c=G.at(m.x,m.y);
        const int rise=m.top-m.ground,glow=m.lz-m.ground;
        m.ground=c.ground;m.top=static_cast<signed char>(c.ground+std::min(rise,std::max(2,c.roof-c.ground-2)));
        m.lz=short(std::min<int>(c.ground+glow,c.roof-2));
        G.marks.push_back(m);
    }
#include "cube/CavernWondersDress.inl"
    // 2.2.12: the structure's own houses, piers, lamps and growth, on its finished ground (a rise of
    // 127 stands to the vault). One that lands on rock or water is left out.
    for(auto m:layoutMarks) {
        if(!G.inside(m.x,m.y))continue;
        const auto &c=G.at(m.x,m.y);
        if(!(c.flags&Open) || (c.flags&(Wet|Tunnel|Kept)) || c.roof-c.ground<6)continue;
        const int rise=m.top;
        m.ground=c.ground;
        m.top=static_cast<signed char>(c.ground+std::max(1,std::min(rise,c.roof-c.ground-(rise>=127?1:2))));
        m.lz=short(std::min<int>(c.ground+std::max(1,int(m.lz)),c.roof-2));
        if(m.kind==Pillar && m.lz>m.top-1)m.lz=short(m.top-1);
        // 2.2.14: the structure's own growth (ice spires, a grotto's stalagmite clusters, a magma
        // floor's basalt, a hive's shards) keeps clear of the lanes and under the tall cap as the wild
        // growth does. A cathedral's nave spires are its columns and stay where they stand.
        if(layout!=deep_floors::LayoutCathedral && (m.kind==Spire || m.kind==Shard || m.kind==Stalagmite)){addFlora(m,3);continue;}
        G.marks.push_back(m);
    }
    // 2.2.8 finds in the wild, about one every 70 blocks: an old ruin (sometimes with a cache),
    // a wayside shrine, a beast's nest (its creatures live there), a lamp-lit cache of an
    // expedition that never came back. Clear of the haven, camps, trails, wonders and the den.
    // 2.2.17 (the player: "chests are just out in the open randomly ... thrown in without purpose"): a designed
    // floor's finds are its side caves, hidden rooms and foe posts (CavernRoute.inl, below), not one on every
    // 64-block square.
    if(!scar && wideLand && !design) {
        constexpr int L=64;
        for(int y=G.y0+L/2;y<G.y0+H;y+=L)for(int x=G.x0+L/2;x<G.x0+W;x+=L) {
            const unsigned h=hash(s^0xf3u,x,y);
            const int mx=x+int(h%unsigned(L/2))-L/4,my=y+int((h>>8)%unsigned(L/2))-L/4;
            if(!usable(mx,my,3,false))continue;
            const auto &c=G.at(mx,my);
            if((c.more&(Town|Camp|Haven|Trail)) || (c.flags&(Lair|Shore)) || c.roof-c.ground<10)continue;
            if(wonderAt(G,mx,my,14)>=0 || districts::square(mx-lairX,my-lairY)<(int(baseR)+40)*(int(baseR)+40))continue;
            bool crowded=false;
            for(int k=0;k<G.camps;++k)if(districts::square(mx-G.camp[k].x,my-G.camp[k].y)<26*26)crowded=true;
            if(crowded)continue;
            const unsigned v=h>>16;
            auto put=[&](unsigned char kindOf,int dx,int dy,int radius,int rise,bool light,int lookOf) {
                if(!G.inside(mx+dx,my+dy))return false;
                const auto &b=G.at(mx+dx,my+dy);
                if(!(b.flags&Open) || (b.flags&Wet) || std::abs(b.ground-c.ground)>1)return false;
                Mark m;m.kind=kindOf;m.x=short(mx+dx);m.y=short(my+dy);m.ground=b.ground;m.radius=static_cast<unsigned char>(radius);
                m.top=static_cast<signed char>(b.ground+std::min(rise,b.roof-b.ground-2));m.light=light;m.style=static_cast<unsigned char>(lookOf);
                m.lx=m.x;m.ly=m.y;m.lz=short(kindOf==Pillar?b.ground+3:m.top);
                return addMark(m);
            };
            switch(v%5u==4u?3u:v%5u==3u?2u:v%5u) {
            case 0: // A ruin: broken corner piers round a tomb or a fallen stele.
                for(int q=0;q<4;++q)put(Pillar,(q&1)?5:-5,(q&2)?5:-5,2,3+int(hash(h,q,1)%8u),q==0,0);
                if((v>>2)%2u)put(Coffin,0,0,3,2,false,int((v>>3)&1u));else put(Stele,0,0,2,7,true,0);
                if((v>>4)%5u<2u){Spot q;q.x=short(mx);q.y=short(my-4);q.kind=Cache;q.owner=static_cast<unsigned char>(G.spots.size()&255u);G.spots.push_back(q);}
                break;
            case 1: // A wayside shrine with offerings of bone round it.
                put(Stele,0,0,2,8,true,0);
                for(int q=0;q<6;++q){const float a=float(q)*1.047f;put(Leavings,int(std::lround(std::cos(a)*3.5f)),int(std::lround(std::sin(a)*3.5f)),1,1,false,q&3);}
                break;
            case 2: { // A nest: a ring of bones and gnawed gear, its beasts about it.
                for(int q=0;q<12;++q){const float a=float(q)*.5236f,r=3.f+float(hash(h,q,2)%4u);
                                      put(Leavings,int(std::lround(std::cos(a)*r)),int(std::lround(std::sin(a)*r)),1,1+int(q&1),false,q&3);}
                Spot q;q.x=short(mx);q.y=short(my);q.kind=Nest;q.owner=static_cast<unsigned char>(themeAt(id(mx,my)));G.spots.push_back(q);
                break;
            }
            default: // A cache left by a lost expedition: crates, a low lamp, a chest.
                put(Crate,-2,0,0,1,false,0);put(Crate,-2,1,0,2,false,1);put(LampPost,2,-1,0,3,true,0);
                {Spot q;q.x=short(mx);q.y=short(my);q.kind=Cache;q.owner=static_cast<unsigned char>(G.spots.size()&255u);G.spots.push_back(q);}
                break;
            }
        }
    }
    // 2.2.15 (the player: "I find these little pockets of a different kind of land in the caves, but there's
    // never anything interesting at them. Nothing extra to mine, no items, no enemies, nothing"): on a
    // themed land every patch of ground that stands apart from the floor round it holds a reason to walk
    // over. Those patches are the land's own cave left inside a built structure (an enrolled chamber in a
    // maze, hall, hive, city or warren, the blend round a camp or the den) and the wonders, whose ground
    // is their own. A patch of 30 to 1500 cells with no chest, nest, find or vein within six blocks gets
    // one discovery, by hash: a rich lode in the face at its edge (more ore voxels, a richer deposit;
    // DeepVeins.h), a stocked chest left by an expedition (crates, a low lamp), or a beasts' nest of the
    // floor's own swarm (a ring of leavings; TownDepths' finds loop). A wonder without a chest near its
    // heart gets one, by a crate. All after the land's finds, so the earlier marks keep their places;
    // the new spots are appended (TownDepths reads them in order with the old ones). No rand().
    if(layout>=0) {
        const auto built=[&](const Cell &c){const int m=c.deco&DecoMaterial;return m==DecoMasonry || m==DecoPaving || m>=DecoLava;};
        long long natural=0,structure=0;
        for(const auto &c:G.cells)if((c.flags&Open) && !(c.flags&Wet)){if(built(c))++structure;else ++natural;}
        auto busy=[&](int x0b,int y0b,int x1b,int y1b) {
            for(std::size_t k2=0;k2<G.spots.size();++k2) {
                const auto &q=G.spots[k2];
                if((q.kind==Cache || q.kind==Nest || q.kind==Lode || q.kind==CampFire) && q.x>=x0b && q.x<=x1b && q.y>=y0b && q.y<=y1b)return true;
            }
            for(const auto &m:G.marks)
                if((m.kind==Coffin || m.kind==Stele || m.kind==Leavings || m.kind==Crate || m.kind==Brazier) &&
                   m.x>=x0b && m.x<=x1b && m.y>=y0b && m.y<=y1b)return true;
            return false;
        };
        // A level dry cell to stand a find on, nearest (cx,cy) within the patch (or anywhere if `in` is empty).
        auto stand=[&](int cx,int cy,int radius,const std::vector<int> *in) {
            int best=-1;long long bestD=1ll<<40;bool offLanes=true;
            auto test=[&](int i) {
                const auto &c=G.cells[std::size_t(i)];
                if(!(c.flags&Open) || (c.flags&(Wet|Kept|Tunnel)) || c.under!=-128 || c.roof-c.ground<6)return;
                if(c.more&(Town|Street|Camp|Haven) || (offLanes && !G.lanes.empty() && G.lanes[std::size_t(i)]))return;
                const int x=X(i),y=Y(i);
                for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx){const auto &n=G.at(x+dx,y+dy);if(!(n.flags&Open) || (n.flags&Wet) || std::abs(n.ground-c.ground)>1)return;}
                const long long d=districts::square(x-cx,y-cy);
                if(d<bestD){bestD=d;best=i;}
            };
            // Off the walking lanes where it can be (a find to come upon), on them if the patch is all way.
            for(int pass=0;pass<2 && best<0;++pass) {
                offLanes=pass==0;
                if(in)for(int i:*in)test(i);
                else for(int dy=-radius;dy<=radius;++dy)for(int dx=-radius;dx<=radius;++dx)if(G.inside(cx+dx,cy+dy))test(id(cx+dx,cy+dy));
            }
            return best;
        };
        auto crate=[&](int x,int y,int rise,int look) {
            if(!G.inside(x,y))return;
            const auto &b=G.at(x,y);
            if(!(b.flags&Open) || (b.flags&Wet))return;
            Mark m;m.kind=Crate;m.x=short(x);m.y=short(y);m.ground=b.ground;m.radius=0;
            m.top=static_cast<signed char>(b.ground+rise);m.style=static_cast<unsigned char>(look);m.lx=m.x;m.ly=m.y;m.lz=m.top;
            addMark(m);
        };
        auto chest=[&](int i) {
            const int x=X(i),y=Y(i);
            crate(x-2,y,1,0);crate(x-2,y+1,2,1);
            const auto &b=G.cells[std::size_t(i)];
            if(G.inside(x+2,y-1) && std::abs(G.at(x+2,y-1).ground-b.ground)<=1) {
                Mark m;m.kind=LampPost;m.x=short(x+2);m.y=short(y-1);m.ground=G.at(x+2,y-1).ground;m.radius=0;
                m.top=static_cast<signed char>(m.ground+3);m.light=true;m.lx=m.x;m.ly=m.y;m.lz=m.top;addMark(m);
            }
            Spot q;q.x=short(x);q.y=short(y);q.kind=Cache;q.owner=static_cast<unsigned char>(G.spots.size()&255u);G.spots.push_back(q);
        };
        // The patches: the land's own ground inside a built land. (2.2.17: a designed floor has no stray
        // patches; its side places each have their reason.)
        if(structure>natural && !design) {
            std::vector<int> label(std::size_t(N),-1),cellsOf;
            int found=0;
            for(int i0=0;i0<N && found<24;++i0) {
                const auto &c0=G.cells[std::size_t(i0)];
                if(label[std::size_t(i0)]>=0 || !(c0.flags&Open) || (c0.flags&Wet) || built(c0) || c0.roof-c0.ground<3)continue;
                cellsOf.assign(1,i0);label[std::size_t(i0)]=i0;
                int bx0=W,by0=H,bx1=-1,by1=-1;bool skip=false;
                for(std::size_t k2=0;k2<cellsOf.size();++k2) {
                    const int i=cellsOf[k2],x=i%W,y=i/W;
                    bx0=std::min(bx0,x);bx1=std::max(bx1,x);by0=std::min(by0,y);by1=std::max(by1,y);
                    const auto &c=G.cells[std::size_t(i)];
                    if((c.flags&(Lair|Kept)) || (c.more&(Town|Camp|Haven|Street)))skip=true;
                    for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx) {
                        const int nx=x+dx,ny=y+dy;
                        if(nx<0 || ny<0 || nx>=W || ny>=H)continue;
                        const int j=ny*W+nx;const auto &n=G.cells[std::size_t(j)];
                        if(label[std::size_t(j)]>=0 || !(n.flags&Open) || (n.flags&Wet) || built(n) || n.roof-n.ground<3)continue;
                        label[std::size_t(j)]=i0;cellsOf.push_back(j);
                    }
                }
                const int size=int(cellsOf.size());
                if(skip || size<30 || size>1500)continue;
                const int cx=G.x0+(bx0+bx1)/2,cy=G.y0+(by0+by1)/2;
                if(wonderAt(G,cx,cy,8)>=0)continue;
                if(busy(G.x0+bx0-6,G.y0+by0-6,G.x0+bx1+6,G.y0+by1+6))continue;
                const unsigned h=hash(s^0x15c0u,cx,cy);
                const unsigned pick=h%10u;
                bool done=false;
                if(pick<4u) {
                    // A rich lode: the foot of a face at the patch's edge.
                    int best=-1;long long bestD=1ll<<40;
                    for(int i:cellsOf) {
                        const auto &c=G.cells[std::size_t(i)];
                        if(c.roof-c.ground<5 || c.under!=-128)continue;
                        const int x=X(i),y=Y(i);
                        bool face=false;
                        for(const auto &d:{std::array<int,2>{1,0},std::array<int,2>{-1,0},std::array<int,2>{0,1},std::array<int,2>{0,-1}}) {
                            const auto &n=G.at(x+d[0],y+d[1]);
                            if(!(n.flags&Open) || n.ground>=c.ground+4)face=true;
                        }
                        if(!face)continue;
                        const long long d=districts::square(x-cx,y-cy);
                        if(d<bestD){bestD=d;best=i;}
                    }
                    if(best>=0) {
                        Spot q;q.x=short(X(best));q.y=short(Y(best));q.kind=Lode;q.owner=static_cast<unsigned char>((h>>8)%3u==0?1:0);
                        G.spots.push_back(q);done=true;
                    }
                }
                if(!done && pick<8u) {
                    const int at=stand(cx,cy,0,&cellsOf);
                    if(at>=0){chest(at);done=true;}
                }
                if(!done) {
                    // A nest of the floor's swarm: leavings round its hollow.
                    const int at=stand(cx,cy,0,&cellsOf);
                    if(at>=0) {
                        const int mx=X(at),my=Y(at);
                        for(int q2=0;q2<10;++q2) {
                            const float a=float(q2)*.6283f,r=2.5f+float(hash(h,q2,2)%3u);
                            const int lx=mx+int(std::lround(std::cos(a)*r)),ly=my+int(std::lround(std::sin(a)*r));
                            if(!G.inside(lx,ly))continue;
                            const auto &b=G.at(lx,ly);
                            if(!(b.flags&Open) || (b.flags&Wet) || std::abs(b.ground-G.at(mx,my).ground)>1)continue;
                            Mark m;m.kind=Leavings;m.x=short(lx);m.y=short(ly);m.ground=b.ground;m.radius=1;
                            m.top=static_cast<signed char>(b.ground+1+int(q2&1));m.style=static_cast<unsigned char>(q2&3);m.lx=m.x;m.ly=m.y;m.lz=m.top;
                            addMark(m);
                        }
                        Spot q;q.x=short(mx);q.y=short(my);q.kind=Nest;q.owner=static_cast<unsigned char>(p.theme);G.spots.push_back(q);
                        done=true;
                    }
                }
                if(done)++found;
            }
        }
        // The wonders: a chest near the heart of each one that has none.
        for(int k2=0;k2<G.wonders;++k2) {
            const auto &wd=G.wonder[k2];
            const int r=wd.r/2;
            bool has=false;
            for(std::size_t q=0;q<G.spots.size();++q) {
                const auto &sp=G.spots[q];
                if((sp.kind==Cache) && districts::square(sp.x-wd.x,sp.y-wd.y)<=wd.r*wd.r)has=true;
            }
            if(has)continue;
            const int at=stand(wd.x,wd.y,r,nullptr);
            if(at>=0 && districts::square(X(at)-wd.x,Y(at)-wd.y)>=16)chest(at);
            else if(at>=0) {
                // At the very heart (a statue, a spire) a chest would stand inside it: step out a ring.
                const int ring=stand(wd.x+int(std::lround(std::cos(wd.angle)*7.f)),wd.y+int(std::lround(std::sin(wd.angle)*7.f)),4,nullptr);
                if(ring>=0)chest(ring);
            }
        }
    }
#include "cube/CavernSignature.inl"   // 2.2.17: a designed floor's signature structures, chests and foe posts
    const int grid=int(S.markGrid*k);
    // 2.2.17: a designed floor grows no wild landmark on every grid square (its signature structures stand
    // with intent along its way, CavernSignature.inl).
    for(int y=G.y0+grid/2;y<G.y0+H && !design;y+=grid)for(int x=G.x0+grid/2;x<G.x0+W;x+=grid) {
        const unsigned h=hash(s^0xb1u,x,y);
        const int mx=x+int((h>>10)%unsigned(grid))-grid/2,my=y+int((h>>16)%unsigned(grid))-grid/2;
        if(!G.inside(mx,my))continue;
        const auto &c=G.at(mx,my);
        // 2.2.14: the wild growth is about half as thick: crystal, dripstone and caps (trees by theme, below).
        const float thin=(c.biome==0 || c.biome==2)?.55f:c.biome==4?.5f:1.f;
        if(float(h%1000u)>=style(c.biome).markChance*thin*1000.f)continue;
        if(c.flags&Lair)continue;
        if(wonderAt(G,mx,my,8)>=0)continue;   // a wonder keeps its own growth
        const int head=c.roof-c.ground;
        Mark m;m.x=short(mx);m.y=short(my);m.ground=c.ground;m.lx=m.x;m.ly=m.y;
        const unsigned v=h>>22;
        switch(c.biome) {
        case 0: {
            if(!usable(mx,my,2,false) || head<11)break;
            m.kind=Spire;m.radius=static_cast<unsigned char>(2+v%2);
            m.top=static_cast<signed char>(c.ground+std::min(head-3,9+int(v%9)));
            m.lean=static_cast<signed char>(int(v>>3)%3-1);m.light=true;
            m.lx=short(mx+m.lean*(m.top-c.ground-1)/5);m.lz=short(m.top-1);
            if(!addFlora(m))break;
            for(int q=0;q<1;++q) {   // 2.2.14: one shard at its foot (was three)
                const unsigned r=hash(h,q,77);
                const int sx=mx+int(r%9u)-4,sy=my+int((r>>4)%9u)-4;
                if(!usable(sx,sy,1,false))continue;
                const auto &b=G.at(sx,sy);
                Mark t;t.kind=Shard;t.x=short(sx);t.y=short(sy);t.ground=b.ground;t.radius=1;
                t.top=static_cast<signed char>(b.ground+std::min(b.roof-b.ground-3,3+int((r>>8)%5u)));
                t.lean=static_cast<signed char>(int(r>>12)%3-1);t.lx=t.x;t.ly=t.y;t.lz=short(t.top);t.light=(r>>14)%3u==0;
                addFlora(t);
            }
            break;
        }
        case 1: {
            // 2.2.9 (the player: "huge trident-looking things EVERYWHERE ... big cog wheels everywhere with
            // no reason"): no pylons, and no wheel standing on its own. About one landmark in five is
            // an old shaft works: a headframe over its capped shaft, the spare winding wheel propped
            // beside it and an ore cart; two in five are the piers of a fallen hall.
            if(v%5u==0u) {
                if(!usable(mx,my,4,false) || head<20)break;
                m.kind=Headframe;m.radius=3;m.stalk=3;
                m.top=static_cast<signed char>(c.ground+std::min(16,head-5));m.light=true;m.lz=short(m.top+1);
                if(!addMark(m))break;
                const bool alongX=((v>>3)&1u)!=0;
                const int wx=mx+(alongX?6:0),wy=my+(alongX?0:6);
                if(usable(wx,wy,1,false) && std::abs(G.at(wx,wy).ground-c.ground)<=1) {
                    Mark w;w.kind=Gear;w.x=short(wx);w.y=short(wy);w.ground=G.at(wx,wy).ground;w.lx=w.x;w.ly=w.y;
                    w.radius=3;w.style=static_cast<unsigned char>((alongX?1:0)|((v>>4)&2u));
                    w.top=static_cast<signed char>(w.ground+6);w.light=false;w.lz=short(w.ground+2);
                    addMark(w);
                }
                const int kx=mx-(alongX?5:0)+(alongX?0:4),ky=my-(alongX?0:5)+(alongX?4:0);
                if(usable(kx,ky,1,false)) {
                    Mark k2;k2.kind=Cart;k2.x=short(kx);k2.y=short(ky);k2.ground=G.at(kx,ky).ground;k2.lx=k2.x;k2.ly=k2.y;
                    k2.radius=static_cast<unsigned char>(alongX?2:1);k2.stalk=static_cast<unsigned char>(alongX?1:2);
                    k2.top=static_cast<signed char>(k2.ground+2);k2.style=1;
                    addMark(k2);
                }
            } else if(v%5u<3u) {
                if(!usable(mx,my,1,false) || head<10)break;
                m.kind=Pillar;m.radius=2;m.top=static_cast<signed char>(c.ground+std::min(head-2,3+int(v>>3)%8));
                m.lz=short(c.ground+3);m.light=false;
                addMark(m);
            }
            break;
        }
        case 2: {
            const bool wet=(c.flags&Wet)!=0;
            if(!usable(mx,my,2,true) || head<8)break;
            m.kind=Stalagmite;m.radius=static_cast<unsigned char>(2+v%2);
            const int base=wet?c.water:c.ground;
            m.ground=static_cast<signed char>(c.ground);
            m.top=static_cast<signed char>(base+std::min(head-3,5+int(v>>2)%8));
            m.light=(v>>6)%3u==0;m.lz=short(m.top);
            addFlora(m);
            break;
        }
        case 3: {
            if(!usable(mx,my,2,false) || head<14)break;
            if(floorLook) {
                // 2.2.11 (the player: "trees everywhere, all identical, roots don't fit the ground"): a
                // themed floor grows trees only where its theme calls for them (none, a few, or a
                // grove), of four kinds at their own heights: a broad rootwood, a pale spire-crowned
                // ghostbark, a weeping glow-willow and a dead snag. Roots follow each column's own
                // ground (markPart).
                // 2.2.14: a grove one point in 3 (was 2), a few trees one in 8 (was 5).
                const unsigned share=floorLook->trees>=2?3u:floorLook->trees==1?8u:0u;
                if(!share || (v>>6)%share!=0u)break;
                const int kindOf=int((v>>2)%4u);
                m.kind=RootTree;m.style=static_cast<unsigned char>(kindOf);
                m.stalk=static_cast<unsigned char>(kindOf==1?1:1+v%2);
                m.radius=static_cast<unsigned char>(kindOf==1?3+v%2:kindOf==3?2:5+v%3);
                const int rise=kindOf==0?9+int((v>>4)%12u):kindOf==1?12+int((v>>4)%10u):kindOf==2?8+int((v>>4)%8u):6+int((v>>4)%6u);
                m.top=static_cast<signed char>(c.ground+std::min(head-5,rise));
                if(m.top-c.ground<6)break;
                m.light=kindOf==0 || kindOf==2;m.lx=short(mx+m.stalk+1);m.lz=short(m.top);
                addFlora(m);
                break;
            }
            m.kind=RootTree;m.stalk=static_cast<unsigned char>(1+v%2);m.radius=static_cast<unsigned char>(5+v%4);
            m.top=static_cast<signed char>(c.roof-4);m.light=true;m.lx=short(mx+2);m.lz=short(m.top);
            addFlora(m);
            break;
        }
        case 4: {
            if(!usable(mx,my,1,false) || head<10)break;
            const int big=int(v%7u);
            // 2.2.14: a broad cap holds its crown high, 13+ blocks over the floor where the camera
            // passes under it, or it grows as a small one (crown 5-6 up, 5-7 wide). None of the
            // middling crowns at eye level that walled the view.
            int radius=big==0?8:big<3?6:big<5?5:3,rise=5+int(v>>9)%2;
            if(radius>=5) {
                rise=13+int(v>>5)%5+(radius-5);
                if(rise>head-4){radius=2+int(v>>8)%2;rise=5+int(v>>9)%2;}
            } else radius=2+int(v>>8)%2;
            m.kind=Cap;m.radius=static_cast<unsigned char>(radius);
            m.stalk=static_cast<unsigned char>(m.radius>=6?2:1);m.style=static_cast<unsigned char>((v>>3)%3u);
            m.top=static_cast<signed char>(c.ground+std::min(head-4,rise));
            m.light=m.style==2 || (v>>7)%3u==0;m.lx=short(mx+m.stalk+1);m.lz=short(m.top);
            if(m.top-c.ground<5)break;
            addFlora(m);
            break;
        }
        default: {
            // 2.2.9: lit grave markers and, more rarely, a tomb (was two tombs in three: low grey
            // boxes all over the open floor that a traveler had to walk round).
            if(v%4==0) {
                if(!usable(mx,my,1,false) || head<8)break;
                m.kind=Stele;m.radius=2;m.top=static_cast<signed char>(c.ground+std::min(head-3,6+int(v>>2)%4));
                m.light=true;m.lz=short(m.top-1);
            } else if(v%4==1) {
                if(!usable(mx,my,3,false) || head<6)break;
                m.kind=Coffin;m.radius=3;m.style=static_cast<unsigned char>((v>>2)&1);m.top=static_cast<signed char>(c.ground+2);
            } else break;
            addMark(m);
            break;
        }
        }
    }
    // Colonnades stand in rows across the vault terraces (2.2.17: not on a designed floor).
    if(p.theme==5 && !design) {
        const int rows=scar?5:6;
        for(int r=0;r<rows;++r) {
            const unsigned h=hash(s^0xc1u,r,0);
            const int ax0=G.x0+12+int(h%unsigned(W-24)),ay0=G.y0+12+int((h>>9)%unsigned(H-24));
            const bool alongX=(h>>20)&1u;
            for(int q=-3;q<=3;++q) {
                const int cx=ax0+(alongX?q*6:0),cy=ay0+(alongX?0:q*6);
                if(!usable(cx,cy,1,false))continue;
                const auto &c=G.at(cx,cy);
                if(c.flags&Lair)continue;
                Mark m;m.kind=Pillar;m.x=short(cx);m.y=short(cy);m.ground=c.ground;m.radius=2;
                m.top=static_cast<signed char>(c.roof-1);m.lx=m.x;m.ly=m.y;m.lz=short(c.ground+4);
                m.light=q==0;
                addMark(m);
            }
        }
    }
    // The keeper's hollow: braziers round the arena and spoor on its approaches.
    // 2.2.8 town lands: no braziers. The den is dressed in its own habitat (a crystal
    // grotto, a fallen hall, an island of stalagmites, a root arch, a ring of caps, a
    // broken colonnade), with bones and scraps on its trampled floor.
    if(!scar) {
        // 2.2.17: a designed floor's den is ringed by its own signature (CavernSignature.inl), not its
        // habitat's growth.
        for(int q=0;q<9 && !design;++q) {
            const unsigned h=hash(s^0xd3u,q,2);
            const float a=backAngle+(float(h%200u)*.01f-1.f)*2.2f;
            const float rim=denRadius(a)-2.f+float((h>>8)%5u);
            const int bx=lairX+int(std::lround(std::cos(a)*rim)),by=lairY+int(std::lround(std::sin(a)*rim));
            if(!G.inside(bx,by))continue;
            const auto &c=G.at(bx,by);
            if(!(c.flags&Open) || (c.flags&(Wet|Kept|Pad)) || c.roof-c.ground<8)continue;
            const int head=c.roof-c.ground;
            Mark m;m.x=short(bx);m.y=short(by);m.ground=c.ground;m.lx=m.x;m.ly=m.y;
            const unsigned v=h>>12;
            switch(p.theme) {
            case 0:
                m.kind=q==0?Spire:Shard;m.radius=static_cast<unsigned char>(q==0?3:1+v%2);
                m.top=static_cast<signed char>(c.ground+std::min(head-3,(q==0?12:4)+int(v%6)));
                m.lean=static_cast<signed char>(int(v>>3)%3-1);m.light=q==0 || v%3==0;m.lz=short(m.top);
                break;
            case 1:
                if(q%4==1){m.kind=Gear;m.radius=3;m.style=static_cast<unsigned char>(v&1);m.top=static_cast<signed char>(c.ground+6);
                           m.light=false;m.lz=short(c.ground+2);}
                else {m.kind=Pillar;m.radius=2;m.top=static_cast<signed char>(c.ground+std::min(head-2,3+int(v%9)));m.lz=short(c.ground+3);}
                break;
            case 2:
                m.kind=Stalagmite;m.radius=static_cast<unsigned char>(1+v%2);
                m.top=static_cast<signed char>(c.ground+std::min(head-3,3+int(v%7)));m.light=v%3==0;m.lz=short(m.top);
                break;
            case 3:
                if(q==0 && head>=14){m.kind=RootTree;m.stalk=2;m.radius=static_cast<unsigned char>(7+v%3);
                    m.top=static_cast<signed char>(c.roof-4);m.light=true;m.lx=short(bx+2);m.lz=short(m.top);}
                else {m.kind=Leavings;m.radius=1;m.top=static_cast<signed char>(c.ground+2);}
                break;
            case 4:
                m.kind=Cap;m.radius=static_cast<unsigned char>(3+v%3);m.stalk=1;m.style=static_cast<unsigned char>(v%3u);
                m.top=static_cast<signed char>(c.ground+std::min(head-4,5+m.radius));m.light=m.style==2 || q%3==0;
                m.lx=short(bx+2);m.lz=short(m.top);
                if(m.top-c.ground<5)continue;
                break;
            default:
                if(q%3==2){m.kind=Coffin;m.radius=3;m.style=static_cast<unsigned char>(v&1);m.top=static_cast<signed char>(c.ground+2);}
                else {m.kind=Pillar;m.radius=2;m.top=static_cast<signed char>(c.ground+std::min(head-2,2+int(v%8)));m.lz=short(c.ground+3);}
                break;
            }
            // 2.2.14: the den's growth keeps clear of the way in and under the tall cap (its keeper's
            // fight wants room); its piers, wheels, roots and scraps go down as before.
            if(m.kind==Spire || m.kind==Shard || m.kind==Stalagmite || m.kind==Cap)addFlora(m,3);
            else addMark(m);
        }
        // Bones and scraps on the den floor, clear of its middle where it turns to fight.
        for(int q=0;q<14;++q) {
            const unsigned h=hash(s^0xd5u,q,3);
            const float a=float(h%628u)*.01f,r=7.f+float((h>>10)%12u);
            const int bx=lairX+int(std::lround(std::cos(a)*r)),by=lairY+int(std::lround(std::sin(a)*r));
            if(!G.inside(bx,by) || !(G.at(bx,by).flags&Lair) || (G.at(bx,by).flags&Wet))continue;
            const auto &c=G.at(bx,by);
            Mark m;m.kind=Leavings;m.x=short(bx);m.y=short(by);m.ground=c.ground;m.radius=1;
            m.top=static_cast<signed char>(c.ground+1+int((h>>16)&1u));m.style=static_cast<unsigned char>((h>>18)&3u);
            m.lx=m.x;m.ly=m.y;
            addMark(m);
        }
        // Scraps where it drinks.
        for(int q=0;q<G.haunts;++q)if(G.haunt[q].kind==WaterHaunt)for(int t=0;t<3;++t) {
            const unsigned h=hash(s^0xd7u,q,t);
            const int bx=G.haunt[q].x+int(h%7u)-3,by=G.haunt[q].y+int((h>>4)%7u)-3;
            if(!usable(bx,by,0,false))continue;
            const auto &c=G.at(bx,by);
            Mark m;m.kind=Leavings;m.x=short(bx);m.y=short(by);m.ground=c.ground;m.radius=1;
            m.top=static_cast<signed char>(c.ground+1);m.lx=m.x;m.ly=m.y;
            addMark(m);
        }
    }
    for(int q=0;q<6 && scar;++q) {
        const float a=mainAngle+.5f+float(q)*1.0472f;
        const int bx=lairX+int(std::lround(std::cos(a)*(baseR-4.f))),by=lairY+int(std::lround(std::sin(a)*(baseR-4.f)));
        if(!G.inside(bx,by))continue;
        const auto &c=G.at(bx,by);
        if(!(c.flags&Open) || (c.flags&Wet) || (scar && scar_gear::chamber(bx,by)))continue;
        Mark m;m.kind=Brazier;m.x=short(bx);m.y=short(by);m.ground=c.ground;m.radius=1;
        m.top=static_cast<signed char>(c.ground+3);m.light=true;m.lx=m.x;m.ly=m.y;m.lz=short(m.top);
        G.marks.push_back(m);
    }
    for(int q=0;q<(design?8:26);++q) {   // 2.2.17: a designed floor's den approach keeps a few scraps
        const unsigned h=hash(s^0xd1u,q,1);
        const float a=float(h%628u)*.01f,r=baseR+8.f+float((h>>10)%30u);
        const int bx=lairX+int(std::lround(std::cos(a)*r)),by=lairY+int(std::lround(std::sin(a)*r));
        if(!usable(bx,by,0,false))continue;
        const auto &c=G.at(bx,by);
        Mark m;m.kind=Leavings;m.x=short(bx);m.y=short(by);m.ground=c.ground;m.radius=1;
        m.top=static_cast<signed char>(c.ground+1+int((h>>16)&1u));m.style=static_cast<unsigned char>((h>>18)&3u);
        m.lx=m.x;m.ly=m.y;
        addMark(m);
    }
    // 2.2.8: a Stillwater land's ferry crosses its great lake (FerryRoute.inl), from a
    // pier near the way in (where the trails start) to a camp on the far shore.
    if(!scar && wideLand && p.theme==2)ferryRoute(G,townX,yOf(townE1>0?townE1:eStart+4));
    // Patch 713: the main way's line, for the rock kept between its far-apart stretches (shapeUnderland).
    G.trunk.clear();
    if(G.linked)for(const auto &rp:routePath)G.trunk.push_back({short(std::lround(rp.x)),short(std::lround(rp.y))});
    shapeUnderland(G,p);
    G.trunk.clear();
    // 2.2.224: the regions, for the points of interest (CavernPoi.inl).
    for(const auto &rg:regionPlan) {
        RegionSite q;q.x=short(std::lround(rg.x));q.y=short(std::lround(rg.y));q.r=short(std::lround(rg.r));
        q.role=rg.role;q.parent=short(rg.parent);G.regions.push_back(q);
    }
    // Spatial index for the voxel queries.
    G.tw=(W+15)/16;G.th=(H+15)/16;
    G.tiles.assign(std::size_t(G.tw*G.th),{});
    for(std::size_t n=0;n<G.marks.size() && n<65535;++n) {
        const auto &m=G.marks[n];
        const int r=std::max(m.radius,m.stalk)+2;
        const int ax=std::max(0,(m.x-r-G.x0)/16),bx=std::min(G.tw-1,(m.x+r-G.x0)/16);
        const int ay=std::max(0,(m.y-r-G.y0)/16),by=std::min(G.th-1,(m.y+r-G.y0)/16);
        for(int ty=ay;ty<=by;++ty)for(int tx=ax;tx<=bx;++tx)G.tiles[std::size_t(ty*G.tw+tx)].push_back(static_cast<unsigned short>(n));
    }
    // Five beacons for the moving lights: the lair first, then the lit
    // landmarks farthest from every beacon already chosen.
    G.beacons=0;
    G.beacon[G.beacons++]={short(lairX),short(lairY),short(lairLevel+8)};
    while(G.beacons<5) {
        int best=-1;long long farthest=0;
        for(std::size_t n=0;n<G.marks.size();++n) {
            const auto &m=G.marks[n];
            if(!m.light || m.kind==Brazier)continue;
            long long nearest=1ll<<40;
            for(int b=0;b<G.beacons;++b)
                nearest=std::min<long long>(nearest,districts::square(m.lx-G.beacon[b].x,m.ly-G.beacon[b].y));
            if(nearest>farthest){farthest=nearest;best=int(n);}
        }
        if(best<0)break;
        const auto &m=G.marks[std::size_t(best)];
        G.beacon[G.beacons++]={m.lx,m.ly,m.lz};
    }
    // Patch 712: the floor was laid out about its own origin; set it down where its origin lies under the town.
    if(!scar && p.originY)setDown(G,p.originY);
}
// 2.2.6: one cache for the whole process. A land's grid takes tens of milliseconds;
// the zone thread builds it while generating the town, and every other thread (the
// renderer's light and fog, the host's patrols) shares that copy instead of building
// its own. At most 12 are cached (about 2 MB each); each thread keeps its last 6 alive,
// so a reference stays valid until that thread has asked for 6 others.
// 2.2.224: probes force one point of interest (an index into the floor's set, -1 none) onto every designed floor.
inline int &poiForced(){static int forced=-1;return forced;}
inline void clearCuts(Grid &G,const Plan &p);   // 2.2.12, below: no set-piece cuts a themed land's ways
inline void fitSeams(Grid &G,const Plan &p);
inline void stampPois(Grid &G,const Plan &p);   // 2.2.224, CavernPoi.inl: the floor's points of interest
inline void anchorPieces(Grid &G);              // patch 751, CavernAnchor.inl: nothing is left hanging in the air
// Patch 712 (the player: "There's still too many chests just randomly out in the open for no reason"): a linked floor keeps
// two of its loose caches (the pair its worksite tools belong to, well apart) and the hidden rooms' own. The rest
// were chests standing in the open with nothing to them; the floor's chests are in its places now (CavernPoi.inl).
inline void thinCaches(Grid &G) {
    if(!G.linked)return;
    std::vector<Spot> kept;kept.reserve(G.spots.size());
    int placed=0,firstX=0,firstY=0;
    for(const auto &q:G.spots) {
        if(q.kind!=Cache || (q.owner&0x80)){kept.push_back(q);continue;}
        if(placed>=2 || (placed && std::hypot(double(q.x-firstX),double(q.y-firstY))<72.))continue;
        if(!placed){firstX=q.x;firstY=q.y;}
        ++placed;kept.push_back(q);
    }
    G.spots.swap(kept);
}
inline bool sameGrid(const Grid &g,const Plan &p,bool scar) {
        return g.valid && g.seed==p.seed && g.theme==p.theme && g.form==p.form && g.north==p.countryNorth &&
               g.scar==scar && g.varied==p.varied && g.top==p.top && g.depth==p.depth && g.landscape==p.landscape &&
               (scar || g.oy==p.originY) &&
               (scar || (g.linked==(p.linked && p.landscape && p.wide>0) && g.below==(p.linked && p.below && p.landscape && p.wide>0))) &&
               g.look==(!scar && p.look>=0 && p.look<deep_floors::Count?p.look:-1) &&
               (scar || (g.wide==(p.wide>0?p.wide:East) && g.ahead==(p.wide>0?p.ahead:0) && g.behind==(p.wide>0?p.behind:0))) &&
               (scar || g.poiForce==poiForced());
}
struct GridCache {std::mutex lock;std::vector<std::shared_ptr<const Grid>> entries;};
inline GridCache &publishedGrids(){static GridCache cache;return cache;}
// Audio, motes and other read-only clients must never build a floor on a cache miss.
inline std::shared_ptr<const Grid> cachedGrid(const Plan &p,bool scar) {
    thread_local std::shared_ptr<const Grid> recent;
    if(recent && sameGrid(*recent,p,scar))return recent;
    auto &cache=publishedGrids();
    std::unique_lock<std::mutex> guard(cache.lock,std::try_to_lock);
    if(guard.owns_lock())for(const auto &g:cache.entries)if(sameGrid(*g,p,scar)){recent=g;return g;}
    return {};
}
inline const Grid &grid(const Plan &p,bool scar) {
    auto same=[&](const Grid &g){return sameGrid(g,p,scar);};
    struct Held {std::array<std::shared_ptr<const Grid>,6> slot;int next=0,last=0;};
    thread_local Held held;
    if(held.slot[std::size_t(held.last)] && same(*held.slot[std::size_t(held.last)]))return *held.slot[std::size_t(held.last)];
    for(int i=0;i<int(held.slot.size());++i)
        if(held.slot[std::size_t(i)] && same(*held.slot[std::size_t(i)])){held.last=i;return *held.slot[std::size_t(i)];}
    auto &store=publishedGrids();auto &lock=store.lock;auto &shared=store.entries;
    std::shared_ptr<const Grid> found;
    {
        std::lock_guard<std::mutex> hold(lock);
        for(const auto &g:shared)if(same(*g)){found=g;break;}
    }
    if(!found) {
        auto made=std::make_shared<Grid>();
        {
            NOVA_SCOPE(CavernGrid);   // 2.2.14: a cache miss, timed on whichever thread asked
            build(*made,p,scar);
        }
        if(!scar){clearCuts(*made,p);fitSeams(*made,p);finishCountryVault(*made);finishWater(*made);thinCaches(*made);stampPois(*made,p);anchorPieces(*made);}
        std::lock_guard<std::mutex> hold(lock);
        for(const auto &g:shared)if(same(*g)){found=g;break;}
        if(!found) {
            if(shared.size()>=12)shared.erase(shared.begin());
            shared.push_back(made);
            found=made;
        }
    }
    const int i=held.next;held.next=(i+1)%int(held.slot.size());
    held.slot[std::size_t(i)]=found;held.last=i;
    return *found;
}
inline Column of(const Grid &G,int x,int y) {
    const auto &c=G.at(x,y);
    if(!(c.flags&Open))return {};
    return {true,c.ground,c.roof,c.water==-128?-99:int(c.water)};
}
inline Column town(const Plan &p,int x,int y) {return of(grid(p,false),x,y);}
inline Column scarFloor(const Plan &p,int x,int y) {return of(grid(p,true),x,y);}
// Kept columns are the original fixtures; the renderer leaves them as they were.
inline bool kept(const Plan &p,int x,int y) {return (grid(p,false).at(x,y).flags&Kept)!=0;}
// The rock beside open ground is drawn in the habitat's own stone, from
// the lowest neighbouring floor to the highest neighbouring roof.
struct Span {bool draw=false;int low=0,high=0,floorBelow=0,roofAbove=0;};
inline Span span(const Grid &G,int x,int y) {
    Span r;
    const auto &c=G.at(x,y);
    int low=99,high=-99;
    for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx) {
        const auto &n=G.at(x+dx,y+dy);
        if(!(n.flags&Open))continue;
        low=std::min(low,int(n.ground));high=std::max(high,int(n.roof));
        // 2.2.17: a rock face beside the hollow under a deck (a bridge, a floating island) is drawn down to
        // that hollow's floor too, not left as the bare stone the column held (the probe found it under
        // every island's rim).
        if(n.under!=-128)low=std::min(low,int(n.under));
    }
    if(high<low)return r;
    r.draw=true;
    if(c.flags&Open) {
        r.floorBelow=std::min(low,int(c.ground));r.roofAbove=std::max(high,int(c.roof));
        if(c.under!=-128)r.floorBelow=std::min(r.floorBelow,int(c.under));   // 2.2.12: the hollow under a deck
        r.low=r.floorBelow-1;r.high=r.roofAbove;
    } else {r.low=low-1;r.high=high;r.floorBelow=low;r.roofAbove=high;}
    return r;
}
inline int distanceToLair(const Grid &G,int x,int y) {
    return int(std::sqrt(float(districts::square(x-G.lairX,y-G.lairY))));
}
inline bool inLair(const Grid &G,int x,int y) {return (G.at(x,y).flags&Lair)!=0;}
// 0 first cavern (with the cup), 1 middle, 2 far, 3 the lair.
inline int region(const Grid &G,int x,int y) {
    if(inLair(G,x,y))return 3;
    const int a=G.scar?x+ScarX:frontier(G.north,y-G.oy);
    int r=0;
    for(int b=0;b<G.bands && b<3;++b)if(a>G.bandAt[b])++r;
    return std::min(r,2);
}
enum class Part {None,Rock,Crystal,Glow,Wood,Leaf,LeafGlow,Stalk,CapRust,CapOchre,CapViolet,Gill,GillGlow,
                 Iron,Brass,Lamp,Stone,Bone,Calcite,Moss,
                 Plaster,PlasterOchre,Slate,Thatch,RoofRed,Plank,Window,Cloth,ClothBlue,Rail,Fire,Ore,Crate,Setts,Earth,
                 Ice,IceGlow,Lava,Rope,FallWater,Basalt,Vine,VineGlow,Gold,   // 2.2.8 wonders and signs
                 // 2.2.17: a themed floor's own colours (FloorDesign.h): its rock, its floor, its accent, its light,
                 // the rock in shadow, and the floor's liquid.
                 DMain,DSecond,DAccent,DShine,DDark,DLiquid,Silk,LeafShade,LichenBark,LeafTip,LeafGrey};
#include "cube/CavernBranchwork.inl"
// standing: the ground of this column (2.2.11: roots and trunks stand on it, not on the mark's own).
inline Part markPart(const Mark &m,int x,int y,int h,int standing=-1000) {
    const int dx=x-m.x,dy=y-m.y,r2=dx*dx+dy*dy,R=m.radius,k=h-m.ground;
    if(m.kind==GroundCluster)return clusterPart(m,x,y,h,standing);
    if(m.kind==LanternReeds || m.kind==ChalkShelf || m.kind==StoneGarden || m.kind==HollowRoot)return countryGrowth(m,x,y,h,standing);
    if((m.kind==RootTree || m.kind==Mangrove) && (m.style&128))return woodlandPart(m,x,y,h,standing);
    switch(m.kind) {
    case Spire: case Shard: {
        const int height=m.top-m.ground;
        if(k<1 || k>height)return Part::None;
        const int lean=m.lean*k/5,width=(R*(height-k)+height/2)/std::max(1,height);
        if((dx-lean)*(dx-lean)+dy*dy>width*width+(width>0?1:0))return Part::None;
        if(m.style==7)return (m.light && k==height)?Part::IceGlow:Part::Ice;   // 2.2.8 the rime grotto
        if(m.kind==Shard)return (m.light && k==height)?Part::Glow:Part::Crystal;
        return k>=height-2?Part::Glow:Part::Crystal;
    }
    case Stalagmite: {
        const int height=m.top-m.ground;
        if(k<1 || k>height)return Part::None;
        const int width=(R*(height-k)+height/2)/std::max(1,height);
        if(r2>width*width+(width>0?1:0))return Part::None;
        if(m.style==7)return (m.light && k==height)?Part::IceGlow:Part::Ice;      // ice columns
        if(m.style==8)return (k==height || (m.light && k==1))?Part::GillGlow:Part::Moss;   // lit pool rims
        if(m.style==9)return (k==height && (m.x+m.y)%3==0)?Part::Lava:Part::Basalt;  // basalt columns
        return (m.light && k==height)?Part::Glow:Part::Calcite;
    }
    case RootArch: {
        // A living bank tree sends one long, crooked buttress into the other bank.
        // Its high end grows from a rooted trunk; the lower end divides into toes.
        static constexpr float axes[8][2]={{1,0},{.7071f,.7071f},{0,1},{-.7071f,.7071f},
                                          {-1,0},{-.7071f,-.7071f},{0,-1},{.7071f,-.7071f}};
        const auto &a=axes[m.lean&7];
        const float u=dx*a[0]+dy*a[1],v=-dx*a[1]+dy*a[0],t=(u+float(R))/(2.f*R);
        const int base=standing>-1000?standing:int(m.ground),up=h-base,height=m.top-m.ground;
        if(up<1 || t<-.12f || t>1.1f)return Part::None;
        const float climb=std::clamp(float(h-m.ground)/float(height),0.f,1.f);
        const float trunk=-.70f*R+2.8f*climb*climb;
        if((u-trunk)*(u-trunk)+(v+1.f-climb)*(v+1.f-climb)<4.8f-2.1f*climb && climb<.81f)return Part::Wood;
        for(int limb:{-1,1}){
            const float s=std::clamp((climb-.46f)/.35f,0.f,1.f);
            const float bx=-.65f*R+2.8f*s,by=-.7f+limb*3.7f*s;
            if(climb>.43f && climb<.86f && (u-bx)*(u-bx)+(v-by)*(v-by)<2.f)return Part::Wood;
            const float fx=(u+.65f*R-2.8f)*.26f,fy=(v+.7f-limb*3.7f)*.31f;
            const float fz=(h-m.top+2+limb)*.37f;
            if(fx*fx+fy*fy+fz*fz<1.1f)return fz<-.3f?Part::LeafShade:Part::Leaf;
        }
        const float bow=std::max(0.f,1.f-(2.f*t-1.f)*(2.f*t-1.f));
        const float centre=bow*(m.style&1?-2.4f:2.4f);
        const int crown=m.ground+int(height*(bow*.46f+(1.f-std::clamp(t,0.f,1.f))*.23f));
        const float width=2.1f-std::clamp(t,0.f,1.f);
        if(std::fabs(v-centre)<=width && h>=crown-1 && h<=crown+1)return Part::Wood;
        if(t>.78f && h<=crown+1 && std::fabs(std::fabs(v-centre)-(t-.78f)*8.f)<1.2f)return Part::Wood;
        return Part::None;
    }
    case Mangrove: {
        const int base=standing>-1000?standing:int(m.ground),up=h-base;
        if(up<1 || r2>R*R || h>m.top)return Part::None;
        const int height=m.top-m.ground;
        int u=dx,v=dy;if(m.lean&1)std::swap(u,v);if(m.lean&2)u=-u;
        const int bend=std::clamp((h-m.ground)/5,0,3);
        if(up<height-2 && (u-bend)*(u-bend)+v*v<=5)return Part::Wood;
        // Prop roots splay toward three distinct anchors instead of a trunk on top of the mud.
        for(int arm=0;arm<3 && up<=9;++arm){
            const int ax=arm==0?-R+1:arm==1?R-2:1,ay=arm==0?-2:arm==1?-R/2:R-1;
            const float z=float(up-1)/9.f;const int ex=int(std::lround(ax*(1.f-z)+2.f*z)),ey=int(std::lround(ay*(1.f-z)));
            if((u-ex)*(u-ex)+(v-ey)*(v-ey)<=2)return Part::Wood;
        }
        const int depth=m.top-h,spread=R-std::abs(depth-2);
        const int west=(u+3)*(u+3)+(v-1)*(v-1),east=(u-3)*(u-3)+(v+2)*(v+2);
        if(depth<=4 && spread>1 && ((u-1)*(u-1)+v*v<(spread-1)*(spread-1) ||
           west+depth*3<(R-2)*(R-2) || east+std::abs(depth-3)*6<(R-2)*(R-2)))return Part::Leaf;
        if(depth>4 && depth<9 && r2>(R-3)*(R-3) && hash(unsigned(m.x),dx,dy)%13u==0)return Part::Vine;
        return Part::None;
    }
    case RootTree: {
        const int S=m.stalk,kind=m.style&3;
        // 2.2.11: the trunk rises from this column's own ground and the roots hug it, one or two
        // blocks high, so neither floats over a dip nor buries itself in a rise.
        const int base=standing>-1000?standing:int(m.ground),up=h-base;
        if(h<m.top && up>=1) {
            if(r2<=S*S+S)return kind==1?Part::Stalk:Part::Wood;
            const int d=std::max(std::abs(dx),std::abs(dy));
            const bool arm=(dx==0 || dy==0 || (kind!=1 && std::abs(dx)==std::abs(dy) && d<=S+2));
            if(arm && d>S && d<=S+(kind==1?2:4) && up<=(d<=S+1?2:1))return kind==1?Part::Stalk:Part::Wood;
            // The weeping willow's strands hang from the rim of its crown.
            if(kind==2 && h>=m.top-6 && r2>=(R-2)*(R-2) && r2<=R*R) {
                const unsigned strand=hash(unsigned(m.x*31+m.y),dx,dy);
                const int len=2+int(strand%5u);
                if(strand%3u==0 && h>=m.top-len)return h==m.top-len?Part::VineGlow:Part::Vine;
            }
            // The snag's two broken limbs.
            if(kind==3 && (h==m.top-3 || h==m.top-2) && ((dx==0 && std::abs(dy)<=3) || (dy==0 && std::abs(dx)<=2)) &&
               (h==m.top-3?dy!=0:dx!=0))return Part::Wood;
            if(!(kind==1 && h>=m.top-4))return Part::None;
        }
        if(kind==3)return Part::None;   // a dead snag has no crown
        if(kind==1) {
            // A narrow spire of pale leaves from four under its top to two over it.
            if(h<m.top-4 || h>m.top+2)return Part::None;
            const int t=h-(m.top-4),rr=std::max(0,R-t*R/7);
            if(r2>rr*rr+1)return Part::None;
            return ((dx*5+dy*3+h+64)%9)==0?Part::LeafGlow:Part::Leaf;
        }
        if(h<m.top || h>m.top+2)return Part::None;
        const int spread=R*R-(h-m.top)*(h-m.top)*4;
        if(r2>spread)return Part::None;
        if(h==m.top && r2>=(S+2)*(S+2) && ((dx*3+dy*5+64)%7)==0)return Part::LeafGlow;
        if(h==m.top && r2<=(S+1)*(S+1))return Part::Wood;
        return Part::Leaf;
    }
    case Cap: {
        const int S=m.stalk;
        const unsigned shape=hash(0x6da21u,m.x,m.y);
        const int form=shape%4u;
        const Part skin=m.style==0?Part::CapRust:m.style==1?Part::CapOchre:Part::CapViolet;
        const Part gill=m.light?Part::GillGlow:Part::Gill;
        const int H=m.top-m.ground;
        if(k<1 || R<1)return Part::None;
        if(form==1) { // Chanterelle: a flared stem opens into a raised, scalloped rim.
            const int base=m.top-3+(3*r2)/(R*R);
            if(r2<=R*R && h>=base && h<=base+1+int(r2>(R-1)*(R-1)))return h==base?gill:skin;
            const int stem=S+(k>H/2 && k<H-2);
            return h<=m.top-3 && r2<=stem*stem?Part::Stalk:Part::None;
        }
        if(form==2) { // Twin caps split from a common foot and mature at different heights.
            const int along=(shape&16)?dx:dy, across=(shape&16)?dy:dx;
            for(int side:{-1,1}) {
                const int height=side<0?H:std::max(3,2*H/3);
                const int axis=side*(R/2)*std::min(k,height)/std::max(1,height);
                const int q=(along-axis)*(along-axis)+across*across;
                const int radius=std::max(1,R/2),stem=std::max(0,S/2);
                if(k<=height && q<=stem*stem)return Part::Stalk;
                if(q<=radius*radius && k>=height && k<=height+2-2*q/(radius*radius))
                    return k==height && q>1?gill:skin;
            }
            return Part::None;
        }
        if(form==3) { // Bracket fungus: offset shelves climb alternating sides of a stump.
            if(h<=m.top && r2<=std::max(1,S*S))return Part::Stalk;
            for(int shelf=1;shelf<=3;++shelf) {
                const int z=std::max(2,H*shelf/3);
                if(k<z || k>z+1)continue;
                const int axis=(shelf%2?1:-1)*(R/2),a=(shape&16)?dy:dx,b=(shape&16)?dx:dy;
                const int span=std::max(1,R-std::abs(axis));
                if((a-axis)*(a-axis)+b*b<=span*span)return k==z?gill:skin;
            }
            return Part::None;
        }
        if(k>=1 && h<m.top && r2<=S*S+(S?1:0))return Part::Stalk;
        if(r2>R*R || k<4)return Part::None;
        const int dome=(R*R-r2)*3/std::max(1,R*R);
        const int bottom=m.top-(r2>=(R-1)*(R-1)?1:0);
        if(h<bottom || h>m.top+dome)return Part::None;
        if(h==m.top && r2>=(S+1)*(S+1) && r2<(R-1)*(R-1))return m.light?Part::GillGlow:Part::Gill;
        return m.style==0?Part::CapRust:m.style==1?Part::CapOchre:Part::CapViolet;
    }
    case Gear: {
        const int hub=m.ground+R-1,a=(m.style&1)?dy:dx,perp=(m.style&1)?dx:dy,z=h-hub,q=a*a+z*z;
        if(k>=1 && k<=1 && std::abs(a)<=2 && std::abs(perp)<=1)return Part::Stone;
        if(std::abs(perp)>0 || k<1)return Part::None;
        if((m.style&2) && a>0 && z>0)return Part::None;
        if(!a && !z)return Part::Lamp;
        if(q>=(R-1)*(R-1) && q<=R*R)return Part::Brass;
        if(q>R*R && q<=(R+1)*(R+1) && ((a+z+64)&3)==0)return Part::Brass;
        if(q<(R-1)*(R-1) && (a==0 || z==0))return Part::Iron;
        return Part::None;
    }
    case Pylon: {
        if(k<1 || h>m.top)return Part::None;
        if(h==m.top && !dx && !dy)return Part::Lamp;
        if(std::abs(dx)<=1 && std::abs(dy)<=1 && k<=1)return Part::Stone;
        if(!dx && !dy)return Part::Iron;
        const int arm=(m.style?dy:dx),off=(m.style?dx:dy);
        if(h==m.top-2 && !off && std::abs(arm)<=3)return Part::Iron;
        if(h==m.top-1 && !off && std::abs(arm)==3)return Part::Brass;
        return Part::None;
    }
    case Pillar: {
        if(k<1 || h>m.top)return Part::None;
        const int ax=std::abs(dx),ay=std::abs(dy);
        if((k<=1 || h>=m.top-1) && ax<=2 && ay<=2)return Part::Stone;
        if(ax<=1 && ay<=1 && ax+ay<=1)return Part::Stone;
        if(m.light && h==m.lz && ax+ay==2 && ax==ay)return Part::Lamp;
        return Part::None;
    }
    case Coffin: {
        const int a=m.style?dy:dx,b=m.style?dx:dy;
        if(k<1 || k>2 || std::abs(a)>1 || std::abs(b)>2)return Part::None;
        return k==2?Part::Stone:Part::Rock;
    }
    case Stele: {
        if(k<=1 && std::abs(dx)<=2 && std::abs(dy)<=2)return Part::Stone;
        if(std::abs(dx)<=1 && std::abs(dy)<=1 && h<=m.top-2 && k>=1)return Part::Stone;
        if(!dx && !dy && h==m.top-1)return Part::Lamp;
        if(!dx && !dy && h==m.top)return Part::Stone;
        return Part::None;
    }
    case Brazier: {
        if(k<1 || h>m.top || std::abs(dx)>1 || std::abs(dy)>1)return Part::None;
        if(h==m.top)return (!dx && !dy)?Part::Lamp:Part::None;
        return (k==m.top-m.ground-1 || (!dx && !dy))?Part::Iron:Part::None;
    }
    case House: case Hall: case Guild: case Workshop: {
        // Miners' houses, the inn or canteen, the guild post and the open-fronted workshops:
        // coursed walls with timber corners, lit windows, a door facing the street and a
        // gabled roof across the narrow span.
        const int hx=m.radius,hy=m.stalk,H=m.top-m.ground;
        const int ax=std::abs(dx),ay=std::abs(dy);
        if(k<1 || k>H || ax>hx+1 || ay>hy+1)return Part::None;
        const int span=std::min(hx,hy),wallTop=std::max(4,H-span-1);
        const bool acrossY=hx>=hy;               // the ridge runs along x
        const int a=acrossY?ay:ax,b=acrossY?ax:ay,half=acrossY?hy:hx,len=acrossY?hx:hy;
        const int paint=(m.style>>2)&3;
        const Part wall=paint==0?Part::Plaster:paint==1?Part::PlasterOchre:paint==2?Part::Stone:Part::Plank;
        const Part roof=m.kind==Guild?Part::RoofRed:paint==1?Part::Thatch:Part::Slate;
        if(k>wallTop) {
            const int L=k-wallTop,rr=half+1-L;
            if(rr<0)return Part::None;
            if(b<=len+1 && (a==rr || a==rr+1 || (k==H && a<rr)) && a<=half+1)return roof;   // the last course closes the ridge
            if(b==len && a<rr)return wall;     // the gable end
            return Part::None;
        }
        if(ax>hx || ay>hy)return Part::None;
        const bool rim=ax==hx || ay==hy;
        const int side=m.style&3;
        const bool doorWall=(side==0 && dx==hx) || (side==1 && dx==-hx) || (side==2 && dy==hy) || (side==3 && dy==-hy);
        const int along=(side<2)?dy:dx;
        if(!rim) {
            if(m.kind==Workshop && k<=2 && std::abs(dx+(side==0?hx-2:side==1?-hx+2:0))<=0 &&
               std::abs(dy+(side==2?hy-2:side==3?-hy+2:0))<=1)return k==2?Part::Fire:Part::Stone;
            if(m.kind==Hall && k==1 && ((ax+ay)%4==0) && ax<hx-1 && ay<hy-1)return Part::Plank;   // tables
            return Part::None;
        }
        if(ax==hx && ay==hy)return Part::Plank;
        if(k==wallTop)return Part::Plank;
        if(doorWall) {
            if(m.kind==Workshop && k<wallTop && std::abs(along)<(side<2?hy:hx))return Part::None;  // open front
            if(std::abs(along)<=1 && k<=3)return Part::None;
            if(std::abs(along)<=1 && k==4)return Part::Plank;
            if(m.kind==Guild && std::abs(along)==3 && k>=2 && k<=wallTop-1)return Part::Cloth;     // banners
            if((m.kind==Hall) && std::abs(along)==2 && k==4)return Part::Window;                    // the sign lamps
        }
        const int run=ax==hx?ay:ax;
        if(k==3 && run%3==1 && run<(ax==hx?hy:hx))return Part::Window;
        return wall;
    }
    case Stall: {
        const int ax=std::abs(dx),ay=std::abs(dy);
        if(k<1 || k>m.top-m.ground)return Part::None;
        if(k==m.top-m.ground)return ax<=2 && ay<=2?(m.style&1?Part::Cloth:Part::ClothBlue):Part::None;
        if(ax==1 && ay==1)return Part::Plank;
        if(k==1 && ax<=1 && ay<=1 && !(ax==0 && ay==0))return Part::Plank;
        if(k==2 && ax==0 && ay==0)return (m.style&2)?Part::Ore:Part::Crate;
        return Part::None;
    }
    case Headframe: {
        // The lift's headframe: four iron legs, braces, a winding wheel and the cage.
        const int ax=std::abs(dx),ay=std::abs(dy),H=m.top-m.ground;
        if(k<1 || k>H+1 || ax>3 || ay>3)return Part::None;
        if(ax==3 && ay==3 && k<=H)return Part::Iron;
        if((ax==3 || ay==3) && (k==H || k==H/2))return Part::Iron;
        if(k>=H-1 && dx==0 && ay<=2)return (ay==0 && k==H+1)?Part::Lamp:Part::Brass;
        if(ax<=1 && ay<=1 && k<=3 && (ax==1 || ay==1) && (k==3 || (ax==1 && ay==1)))return Part::Iron;
        if(k==1 && ax<=1 && ay<=1)return Part::Plank;
        if(ax==0 && ay==0 && k>3 && k<H-1)return Part::Rail;   // the cable
        return Part::None;
    }
    case LampPost: {
        // A wooden mine post with the lamp hanging off its iron hook.
        if(dy || k<1 || h>m.top)return Part::None;
        if(dx==0)return h==m.top?Part::Iron:Part::Wood;
        if(dx!=1)return Part::None;
        if(h==m.top || h==m.top-2)return Part::Iron;
        return h==m.top-1?Part::Lamp:Part::None;
    }
    case Cart: {
        const int ax=std::abs(dx),ay=std::abs(dy);
        if(m.style==91) {
            // Stair camp drinking trough. Leave the walking surface open over the water.
            if(k!=1 || dx< -2 || dx>1 || ay>2)return Part::None;
            return dx==-2 || dx==1 || ay==2?Part::Iron:Part::FallWater;
        }
        if(k<1 || k>2 || ax>m.radius || ay>m.stalk)return Part::None;
        if(k==1)return (ax==m.radius && ay==m.stalk)?Part::Iron:Part::Plank;
        return (ax==m.radius || ay==m.stalk)?Part::Iron:Part::Ore;
    }
    case Tent: {
        const int ax=std::abs(dx),ay=std::abs(dy);
        const bool longX=m.radius>=m.stalk;
        const int across=longX?ay:ax,along=longX?ax:ay,lenT=longX?m.radius:m.stalk;
        if(k<1 || k>3 || along>lenT)return Part::None;
        if(across==3-k)return m.style==0?Part::Cloth:m.style==1?Part::ClothBlue:Part::Thatch;
        return Part::None;
    }
    case Fire: {
        // 2.2.9: style 1 is a hearth that carries an Alpha campfire object (its light stays here).
        if(m.style!=1 && k==1 && !dx && !dy)return Part::Fire;
        return Part::None;
    }
    case Crate: {
        if(dx || dy || k<1 || h>m.top)return Part::None;
        return Part::Crate;
    }
    case Sign: {
        // 2.2.8: a warning post where the haven gives onto the wild: a board across the way,
        // a red daub on it and a skull on top.
        const int across=(m.style&1)?dy:dx,other=(m.style&1)?dx:dy;
        if(k<1 || k>5 || other || std::abs(across)>1)return Part::None;
        if(!across && k<=4)return k>=3?Part::Cloth:Part::Wood;
        if(!across && k==5)return Part::Bone;
        return (k==3 || k==4)?Part::Plank:Part::None;
    }
    case Statue: {
        // 2.2.8: a colossus buried to the chin: a great stone head with glowing eyes and a
        // cracked brow, facing the way in, and one hand risen from the ground beside it.
        const int R=m.radius;
        const float a=float(m.style)*.7854f-3.14159f,fx=std::cos(a),fy=std::sin(a);
        const float px=-fy,py=fx;
        const float hz=float(m.ground)+float(R)*.35f;
        const float ddx=float(dx),ddy=float(dy),ddz=float(h)-hz;
        const float forward=ddx*fx+ddy*fy,side=ddx*px+ddy*py;
        if(k>=1 && ddx*ddx+ddy*ddy+ddz*ddz*1.2f<=float(R*R)) {
            // Eye sockets, deep and lit, a third of the way up the face.
            for(int e:{-1,1}) {
                const float ex=side-float(e)*float(R)*.38f,ez=ddz-float(R)*.18f;
                if(forward>float(R)*.55f && ex*ex+ez*ez<=2.3f)return forward>float(R)*.8f?Part::None:Part::Lamp;
            }
            if(forward>float(R)*.6f && std::fabs(side)<=1.f && ddz>-float(R)*.35f && ddz<float(R)*.05f)return Part::Rock;  // the nose
            if(ddz>float(R)*.45f && std::fabs(side-ddz*.4f)<=.6f)return Part::Basalt;                                  // a crack in the brow
            return ((int(h)+dx*3+dy*5+512)%7==0)?Part::Moss:Part::Stone;
        }
        // The hand: a palm and four fingers rising, some way to one side.
        const float hx=side-float(R)-5.f,hy=forward+2.f;
        if(k>=1 && k<=2 && std::fabs(hx)<=2.5f && std::fabs(hy)<=2.f)return Part::Stone;
        for(int f=0;f<4;++f) {
            const float fxo=hx-float(f-1)*1.4f+.7f,tall=float(5+((f*7)%4));
            if(k>=1 && float(k)<=tall && fxo*fxo+(hy-1.f)*(hy-1.f)<=.7f)return Part::Stone;
        }
        if(k>=1 && k<=4 && std::fabs(hx-3.4f)<=.8f && std::fabs(hy+1.5f)<=.8f)return Part::Stone;   // the thumb
        return Part::None;
    }
    // ---- 2.2.17: a designed floor's signature structures (CavernSignature.inl), in its own colours ----
    case GreatColumn: {
        // A great column from the floor to the roof (its top is each column's own roof; lz is the roof over
        // its middle, for the profile). Styles: 0 smooth, 1 prism, 2 fluted, 3 dripstone, 4 trunk, 5 ice,
        // 6 basalt, 7 bone, 8 machined.
        if(k<1)return Part::None;
        const int st=m.style&15,H=std::max(4,int(m.lz)-int(m.ground));
        const bool lit=(m.style&16)!=0;   // its glints glow (the light pool is not at its top: lz is the roof)
        const float t=std::clamp(float(k)/float(H),0.f,1.f);
        float rad=float(R);
        if(st==3)rad=float(R)*(.42f+.58f*std::pow(std::fabs(2.f*t-1.f),1.6f));       // waist between the formations
        else if(st==4)rad=float(R)+std::max(0.f,2.5f-float(k)*.8f);                  // root flare
        else if(k<=2 || h>=int(m.lz)-1)rad=float(R)+1.f;                              // foot and head
        if(st==7 && ((k/3)&1))rad-=1.f;                                                // vertebrae
        const float ax=float(std::abs(dx)),ay=float(std::abs(dy));
        const float metric=(st==1 || st==6)?std::max(ax,ay*.866f+ax*.5f):std::sqrt(float(r2));   // hexagonal prisms
        if(metric>rad+.35f)return Part::None;
        const bool rim=metric>rad-1.05f;
        switch(st) {
        case 1:return (rim && ((h+dx*3+dy*5+512)%(lit?11:23))==0)?Part::DShine:Part::DAccent;
        case 2:
            if(k<=2 || h>=int(m.lz)-2)return Part::DSecond;
            return (rim && ((int(std::lround(std::atan2(float(dy),float(dx))*2.6f))+64)%2)==0)?Part::DMain:Part::DSecond;
        case 3:return ((h+512)%4==0)?Part::DMain:Part::DSecond;
        case 4:return (rim && ((dx*3+dy*5+h/4+512)%4)==0)?Part::DDark:Part::DMain;
        case 5:return (rim && ((dx+dy+h+512)%7)==0 && lit)?Part::IceGlow:Part::Ice;
        case 6:return (rim && ((dx*2+dy+512)%3)==0)?Part::DDark:(lit && rim && (h+512)%9==0)?Part::DShine:Part::Basalt;
        case 7:return Part::Bone;
        case 8:return ((h+512)%5==0)?Part::Brass:(rim && ((dx+dy+512)%4)==0 && (h+512)%5==2)?Part::Iron:Part::DMain;
        default:return ((h+512)%7==0)?Part::DDark:Part::DMain;
        }
    }
    case Prisms: {
        // Three to five great prisms from one foot, leaning out (style: 0 crystal, 1 ice, 2 salt cubes,
        // 3 obsidian shards). Each is its own height, its foot within the cluster's radius.
        const int height=m.top-m.ground;
        if(k<1 || k>height)return Part::None;
        const unsigned seed=hash(unsigned(m.x)*7919u+unsigned(m.y),m.radius,m.style);
        const int prisms=3+int(seed%3u);
        for(int q=0;q<prisms;++q) {
            const unsigned ph=hash(seed,q,5);
            const float ang=float(ph%628u)*.01f,off=q==0?0.f:float(R)*(.35f+.4f*float((ph>>10)%100u)/100.f);
            const int hp=q==0?height:std::max(2,int(float(height)*(.45f+.4f*float((ph>>17)%100u)/100.f)));
            if(k>hp)continue;
            const float lean=q==0?0.f:float(k)*.18f;
            const float cx=std::cos(ang)*(off+lean),cy=std::sin(ang)*(off+lean);
            const int w=std::max(1,q==0?R/2+1:R/3+1);
            const float taper=float(w)*std::min(1.f,float(hp-k+1)/std::max(1.f,float(hp)*.35f));
            const float ex=float(dx)-cx,ey=float(dy)-cy;
            const bool in=m.style==2?(std::fabs(ex)<=taper && std::fabs(ey)<=taper):(std::max(std::fabs(ex),std::fabs(ey)*.866f+std::fabs(ex)*.5f)<=taper+.2f);
            if(!in)continue;
            const bool tip=k>=hp;   // only the point (2.2.17: a glowing cap read as a blob)
            switch(m.style&3) {
            case 1:return tip?Part::IceGlow:Part::Ice;
            case 2:return (tip && m.light && q==0)?Part::DShine:Part::Calcite;
            case 3:return tip?Part::DShine:Part::DDark;
            default:return (tip && (m.light || q==0))?Part::DShine:Part::DAccent;
            }
        }
        return Part::None;
    }
    case GiantCap: {
        // A giant mushroom (style 0 dome cap, 1 shelf cap, 2 puffball, 3 tall spindle).
        const int S=m.stalk,st=hash(0x213bu,m.x,m.y)&3u;
        if(st==2) {
            // A puffball: a ball half sunk in the ground, speckled.
            const float zc=float(m.ground)+float(R)*.75f,dz=float(h)-zc;
            if(k<1 || float(r2)+dz*dz*1.15f>float(R*R)+.5f)return Part::None;
            return ((dx*5+dy*3+h*7+512)%11==0)?Part::DSecond:(m.light && k==1 && r2>=(R-1)*(R-1))?Part::DShine:Part::DAccent;
        }
        if(k>=1 && h<m.top && r2<=S*S+(S?1:0))return Part::Stalk;
        if(st==3) {
            // A spindle: a narrow cone cap twice as tall as it is wide.
            const int up=h-m.top;
            if(up<-1 || up>2*R)return Part::None;
            const int w=R-up/2;
            if(w<0 || r2>w*w+1)return Part::None;
            if(up==-1)return r2>=(S+1)*(S+1)?(m.light?Part::DShine:Part::DSecond):Part::None;
            return Part::DAccent;
        }
        if(r2>R*R || k<3)return Part::None;
        const int dome=st==1?1:(R*R-r2)*3/std::max(1,R*R)+1;
        const int bottom=m.top-(r2>=(R-1)*(R-1)?1:0);
        if(h<bottom || h>m.top+dome)return Part::None;
        if(h==bottom && r2>=(S+1)*(S+1) && r2<(R-1)*(R-1))return m.light?Part::DShine:Part::DSecond;   // the gills
        return Part::DAccent;
    }
    case WayArch: case Ribcage: case TimberFrame: case Cobweb: {
        // Across the way: `a` runs along the span (the way's width), `b` along the way. The axis is the
        // style's high nibble (sixteenths of a turn).
        const float ang=float((m.style>>4)&15)*.392699f,ca=std::cos(ang),sa=std::sin(ang);
        const float a=float(dx)*ca+float(dy)*sa,b=-float(dx)*sa+float(dy)*ca;
        const int H=m.top-m.ground;
        const float span=float(R);
        if(m.kind==Cobweb) {
            // A web high across the way: strands from its middle and rings round it, its foot well over heads.
            // Patch 751: it hangs from the roof by a thread over its middle (its top ended a block or more under
            // the roof, so the whole web stood in the air).
            if(k>H)return (dx==0 && dy==0)?Part::Silk:Part::None;
            if(std::fabs(b)>.5f || k<int(m.stalk))return Part::None;
            const float kc=float(m.stalk+H)*.5f,ra=span,rk=float(H-int(m.stalk))*.5f;
            const float ua=a/std::max(1.f,ra),uk=(float(k)-kc)/std::max(1.f,rk);
            const float rr=std::sqrt(ua*ua+uk*uk);
            if(rr>1.f)return Part::None;
            const float ring=rr*5.f,spoke=std::atan2(uk,ua)/.5236f;
            const bool onRing=std::fabs(ring-std::round(ring))<.18f && rr>.12f;
            const bool onSpoke=std::fabs(spoke-std::round(spoke))*rr*std::max(ra,rk)*.52f<.45f;
            return (onRing || onSpoke)?Part::Silk:Part::None;
        }
        // Patch 751: the feet of an arch, a frame and a ribcage stand on each column's own ground. They ended at
        // the level of the mark's middle, so on a bank or a slope the whole span hung over the lower ground. A
        // block under that level repeats the outline of the first level (kk).
        const int kk=(k<1 && standing>-1000 && h>standing)?1:k;
        if(kk<1 || kk>H)return Part::None;
        // Across a diagonal a thin member keeps a band its blocks can meet in by their faces (one block wide
        // along the axes, as before).
        if(m.kind==TimberFrame) {
            if(!(b>-.705f && b<=.71f))return Part::None;
            const bool post=std::fabs(std::fabs(a)-span)<=.71f,beam=kk>=H-1 && std::fabs(a)<=span+.5f;
            if(m.light && std::fabs(a)<=.5f && kk==H-3)return Part::Lamp;
            if(m.light && std::fabs(a)<=.5f && kk==H-2)return Part::Rail;
            if(!post && !beam)return Part::None;
            return (m.style&15)==1?(beam?Part::Rail:Part::Iron):(beam?Part::Plank:Part::Wood);
        }
        // An arch: its legs at the way's sides, its curve over the way, two blocks thick (a ribcage: four
        // thin ribs along the way under a spine).
        if(m.kind==Ribcage) {
            const float pitchB=3.5f,nRibs=float(m.stalk);
            const float along=b/pitchB;
            const float bi=std::round(along),offRib=(along-bi)*pitchB;
            if(std::fabs(bi)<=nRibs*.5f && offRib>-.705f && offRib<=.71f) {
                const float k0=float(H)-span-.5f,d=std::sqrt(a*a+std::max(0.f,float(kk)-k0)*std::max(0.f,float(kk)-k0));
                if(float(kk)<=k0?std::fabs(std::fabs(a)-span)<=.7f:(d>=span-.8f && d<=span+.6f))return Part::Bone;
            }
            if(kk>=H-1 && std::fabs(a)<=1.f && std::fabs(b)<=pitchB*nRibs*.5f+1.f)return Part::Bone;   // the spine
            return Part::None;
        }
        if(std::fabs(b)>float(m.stalk)+.5f)return Part::None;
        const float Ro=span+1.2f,Ri=span-1.f,k0=float(H)-Ro;
        bool on=false;
        if(float(kk)<=k0)on=std::fabs(a)>=Ri && std::fabs(a)<=Ro;
        else {const float d=std::sqrt(a*a+(float(kk)-k0)*(float(kk)-k0));on=d>=Ri && d<=Ro;}
        if(!on)return Part::None;
        switch(m.style&15) {
        case 1:return (std::fabs(a)<=.6f && float(kk)>k0)?Part::DAccent:(((k+512)%3==0)?Part::DDark:Part::DSecond);   // keystone, courses
        case 2:return Part::Bone;
        case 3:return ((int(a)+k+512)%4==0)?Part::DDark:Part::Wood;
        case 4:return (kk==H || std::fabs(std::fabs(a)-span)<=.7f)?Part::Iron:((int(a)+512)%2==0?Part::Rail:Part::None);
        default:return (std::fabs(a)<Ri+.5f || float(kk)>=float(H)-1.f)?Part::DDark:Part::DMain;
        }
    }
    case Monolith: {
        // A square shaft with a pointed top (style 0 rune stone with lit glyph bands, 1 standing stone,
        // 2 crystal monolith).
        const int height=m.top-m.ground;
        if(k<1 || k>height)return Part::None;
        const int ax=std::abs(dx),ay=std::abs(dy);
        const int w=k>height-2?std::max(0,R-(k-(height-2))):R;
        if(ax>w || ay>w)return Part::None;
        if(k==1 && (ax>R || ay>R))return Part::None;
        switch(m.style&3) {
        case 0:return (m.light && (k%5)==2 && (ax==w || ay==w) && ((dx+dy+k+512)%2)==0)?Part::DShine:Part::DDark;
        case 2:return (ax==w && ay==w)?(m.light?Part::DShine:Part::DAccent):Part::DAccent;
        default:return ((h+dx+512)%5==0)?Part::DDark:Part::DMain;
        }
    }
    case BookWall: {
        // A wall of books along the way's side: shelves every third block, books in the floor's colours.
        const float ang=float((m.style>>4)&15)*.392699f,ca=std::cos(ang),sa=std::sin(ang);
        const float a=float(dx)*ca+float(dy)*sa,b=-float(dx)*sa+float(dy)*ca;
        const int H=m.top-m.ground;
        if(k<1 || k>H || std::fabs(a)>float(R)+.5f || std::fabs(b)>.5f)return Part::None;
        if(std::fabs(std::fabs(a)-float(R))<=.5f || k==H || (k%3)==1)return Part::Plank;
        const unsigned book=hash(unsigned(m.x*31+m.y),int(std::lround(a)),k);
        return book%3u==0?Part::DAccent:book%3u==1?Part::DSecond:Part::DDark;
    }
    case CoralFan: {
        // A fan of coral: a short trunk, then branches spreading over a plane (style's low bit its axis).
        const int height=m.top-m.ground;
        if(k<1 || k>height)return Part::None;
        const int across=(m.style&1)?dx:dy,flat=(m.style&1)?dy:dx;
        if(std::abs(flat)>((m.style&2)?1:0))return Part::None;
        const float t=float(k)/float(std::max(1,height));
        if(t<.3f)return across==0?Part::DAccent:Part::None;
        const float wide=float(R)*std::min(1.f,(t-.2f)*1.6f);
        if(std::fabs(float(across))>wide)return Part::None;
        if(((across*3+k*5+512)%4)==0 || ((across+k+512)%3)==0)return Part::None;   // the gaps between branches
        return (m.light && std::fabs(float(across))>=wide-1.f && k>=height-2)?Part::DShine:Part::DAccent;
    }
    case Boulder: {
        // A great rounded rock, half sunk (style's low bit: a mossy crown).
        const float zc=float(m.ground)+float(R)*.45f,dz=float(h)-zc;
        if(k<1 || float(r2)+dz*dz*1.6f>float(R*R)+.6f)return Part::None;
        if((m.style&1) && dz>float(R)*.35f)return Part::DSecond;
        return ((dx*3+dy*7+h*5+512)%13==0)?Part::DDark:Part::DMain;
    }
    case HangLamp: {
        // Hung from the roof on a chain; the lamp at lz.
        if(dx || dy || h>m.top || h<m.lz)return Part::None;
        return h==m.lz?Part::Lamp:Part::Iron;
    }
    case Hanging: {
        // A great formation hanging from the roof: a cone from its top down `stalk` blocks (style 0
        // dripstone, 1 ice, 2 crystal); its tip may glow.
        const int d=m.top-h,len=m.stalk;
        if(d<0 || d>len)return Part::None;
        const int w=(R*(len-d)+len/2)/std::max(1,len);
        if(r2>w*w+(w>0?1:0))return Part::None;
        const bool tip=d>=len-1;
        switch(m.style&3) {
        case 1:return tip && m.light?Part::IceGlow:Part::Ice;
        case 2:return tip && m.light?Part::DShine:Part::DAccent;
        default:return tip && m.light?Part::DShine:(((h+512)%3)==0?Part::DMain:Part::Calcite);
        }
    }
    default: { // Leavings: bones and scraps on the keeper's approaches.
        if(k<1 || h>m.top || r2>1)return Part::None;
        if(h==m.top && r2)return Part::None;
        return Part::Bone;
    }
    }
}
// Decoration in the air of an open landscape column, as its makers lay it (`from`: the mark it belongs to, if any).
// Everything but CavernAnchor.inl reads piece(), below.
inline Part pieceRaw(const Grid &G,int x,int y,int h,const Mark **from=nullptr) {
    if(!G.inside(x,y) || G.tw<=0)return Part::None;
    const auto &c=G.at(x,y);
    if(!(c.flags&Open) || h<=c.ground || h>=c.roof)return Part::None;
    const int column=(y-G.y0)*G.w+x-G.x0;
    if(h<=c.ground+4 && ((!G.art.empty() && (G.art[column]&(ArtLow|ArtHidden|ArtSeal))) ||
       (!G.lanes.empty() && (G.lanes[column]&2))))return Part::None;
    const auto &tile=G.tiles[std::size_t(((y-G.y0)/16)*G.tw+(x-G.x0)/16)];
    for(unsigned short n:tile) {
        const auto &m=G.marks[n];
        const int reach=std::max<int>(m.radius,m.kind>=House?m.stalk:0)+(m.kind==Spire?3:m.kind==Stall?2:1);
        if(std::abs(x-m.x)>reach || std::abs(y-m.y)>reach)continue;
        const auto part=markPart(m,x,y,h,c.ground);
        if(part!=Part::None){if(from)*from=&m;return part;}
    }
    if(!G.landCover.empty() && G.landCover[column]) {
        if((c.flags&(Kept|Lair)) || (c.more&(Town|Camp|Ferry)) || (!G.art.empty() && G.art[column]&(ArtSeal|ArtLow|ArtHidden)))return Part::None;
        const bool leafy=G.look==0 || G.look==12 || G.look==18 || G.look==33 || G.look==65 || G.look==72 || G.look==99;
        if(leafy && (!G.lanes.empty() && !G.lanes[column]) && (h<=c.ground+2 || h>=c.roof-7)) {
            const unsigned seed=hash(G.seed^0xae12u,(x+4096)/6,(y+4096)/6);
            const int u=(x+4096)%6-int(1+seed%4u),v=(y+4096)%6-int(1+(seed>>8)%4u);
            const bool roots=(G.ecology[column]&HabitatRoots)!=0,bank=(G.ecology[column]&HabitatBank)!=0;
            if(h<=c.ground+2 && c.water<=c.ground && seed%(roots?3u:bank?8u:19u)==0) {
                // Small attached fern pads, with their fronds stepping out around a shared stem.
                if(h==c.ground+1 && u*u+v*v<=2)return roots?Part::Moss:Part::LeafShade;
                if(h==c.ground+2 && u==0 && v==0)return Part::Leaf;
            }
            if(c.roof-c.ground>=12 && (roots || bank) && seed%7u==0 && u==0 &&
               (v==0 || (v==1 && (seed&16u))) && h>=c.roof-2-int((seed>>14)%5u))return Part::Vine;
        }
        return Part::None;
    }
    if((c.flags&(Kept|Pad|Tunnel)) || (c.more&Ferry))return Part::None;
    const unsigned grain=hash(G.seed^0xe1u,x,y);
    // 2.2.14: no tuft or ground growth on a walking lane (build).
    const bool onLane=!G.lanes.empty() && G.lanes[std::size_t((y-G.y0)*G.w+(x-G.x0))];
    const int head=c.roof-c.ground;
    // 2.2.17 (the player: "the noise of protrusions ... a bunch of things sticking out"): a designed floor hangs only
    // what its design names from its roof, in patches over its way and chambers, and grows nothing at the
    // foot of its walls.
    const floor_design::Design *design=G.look>=0?floor_design::of(G.look):nullptr;
    // 2.2.12 layouts: a bridge's rails (rope on posts, or a stone parapet), a root forest's hanging
    // canopy, icicles (hanging crystal under a cathedral's vault).
    if(c.deco) {
        const int mat=c.deco&DecoMaterial;
        if((c.deco&DecoRail) && c.under!=-128 && !onLane) {
            // Only an exposed deck edge carries rails. The route painter also marks
            // broad deck interiors, which otherwise enclosed the whole crossing.
            bool edge=false;
            for(const auto &d:{std::array<int,2>{1,0},{-1,0},{0,1},{0,-1}}) {
                const auto &n=G.at(x+d[0],y+d[1]);
                if(!(n.flags&Open) || n.ground<c.ground-2){edge=true;break;}
            }
            if(!edge)return Part::None;
            const bool stoneDeck=mat==DecoStoneDeck;
            if(h==c.ground+1)return stoneDeck?Part::Stone:(((x+y+512)%3==0)?Part::Wood:Part::None);
            if(h==c.ground+2)return stoneDeck?Part::None:Part::Rope;
        }
        const int hang=c.roof-h;
        if((c.deco&DecoCanopy) && head>=12 && hang<=4 &&
           (!design || design->hang==floor_design::HangRoots || design->hang==floor_design::HangVines)) {
            const bool caps=G.look>=0 && deep_floors::themes[G.look].base==4;
            const int len=1+int((grain>>8)%4u);
            if(grain%5u==0 && hang<=len && h>c.ground+2)return hang==len && (grain>>4)%4u==0?(caps?Part::GillGlow:Part::LeafGlow):
                                                  (caps?((grain>>6)%2u?Part::CapViolet:Part::Gill):Part::Leaf);
        }
        if((c.deco&DecoIcicles) && head>=10 &&
           (!design || design->hang==floor_design::HangIcicles || design->hang==floor_design::HangCrystals)) {
            const bool crystal=G.look>=0 && deep_floors::layouts[G.look]==deep_floors::LayoutCathedral;
            const int len=1+int((grain>>8)%(crystal?7u:4u));
            if(grain%(design?11u:5u)==0 && hang<=len && h>c.ground+2)return hang==len?(crystal?Part::Glow:Part::IceGlow):(crystal?Part::Crystal:Part::Ice);
        }
    }
    // 2.2.8 wonders: the falls, vines, icicles, hanging crystal, the bridge's ropes.
    if(G.wonders>0) {
        const int wk=wonderAt(G,x,y);
        if(wk>=0) {
            const auto &w=G.wonder[wk];
            const int hang=c.roof-h;
            switch(w.kind) {
            case Falls: {
                if(!G.landCover.empty())break; // flowing water on these floors has its own bed and outlet
                const float fx=float(w.x)+std::cos(w.angle)*9.f,fy=float(w.y)+std::sin(w.angle)*9.f;
                const float ddx=float(x)+.5f-fx,ddy=float(y)+.5f-fy;
                if(ddx*ddx+ddy*ddy<=2.6f && h>std::max<int>(c.ground,c.water) && h<c.roof)return Part::FallWater;
                break;
            }
            case Garden: {
                // 2.2.12: every hanging thing ends at least three over the floor (never a curtain across a way).
                const int len=std::min(head-9,6+int((grain>>8)%22u));
                if(grain%3u==0 && len>0 && hang<=len && h>c.ground+2)return hang==len && grain%2u?Part::VineGlow:Part::Vine;
                break;
            }
            case Rime: {
                const int len=1+int((grain>>8)%7u);
                if(grain%4u==0 && hang<=len && h>c.ground+2)return hang==len?Part::IceGlow:Part::Ice;
                if(h==c.ground+1 && grain%13u==0)return Part::Ice;
                break;
            }
            case Cathedral: {
                const int len=2+int((grain>>8)%9u);
                if(grain%7u==0 && hang<=len && h>c.ground+2)return hang==len?Part::Glow:Part::Crystal;
                break;
            }
            case Lanternwood:
                // 2.2.14: the understorey's sprouts one column in 23 (was 9), never on a lane.
                // 2.2.17: none on a designed floor (a field of small glowing stubs; its caps carry the grove).
                if(design)break;
                if(h==c.ground+1 && grain%23u==0 && !onLane && !(c.flags&Wet))return (grain>>12)%3u?Part::Stalk:Part::GillGlow;
                if(h==c.ground+2 && grain%23u==0 && !onLane && (grain>>12)%3u)return Part::GillGlow;
                break;
            case Chasm: {
                if(onLane || !bridgeDeck(G,x,y))break;
                float along,off;cleft(w,x,y,along,off);
                if(std::fabs(along)<2.f)break;
                if(h==c.ground+1)return ((int(off)+64)%3==0)?Part::Wood:Part::None;
                if(h==c.ground+2)return Part::Rope;
                break;
            }
            default:break;
            }
        }
    }
    if(design) {
        // In patches (one seven-block square in three) over the way, its side ways and chambers, high under
        // the roof: root tips, vines, webs in the corners, a lone chain, glowworm threads. The great hanging
        // formations (dripstone, ice, crystal) are marks of their own (Drop, CavernSignature.inl).
        if(head<12 || h<c.roof-7 || G.art.empty())return Part::None;
        const unsigned char a=G.art[std::size_t((y-G.y0)*G.w+(x-G.x0))];
        if(!(a&(ArtChamber|ArtRoute|ArtSide)) || (a&(ArtLow|ArtHidden)))return Part::None;
        // In chambers mostly: a passage keeps one patch in three of a chamber's.
        if(hash(G.seed^0x4a11u,(x+4096)/7,(y+4096)/7)%((a&ArtChamber)?4u:9u))return Part::None;
        const int hang=c.roof-h,len=1+int((grain>>8)%5u);
        switch(design->hang) {
        case floor_design::HangRoots:if(grain%7u==0 && hang<=len+1)return (hang==len+1 && grain%9u==0)?Part::LeafGlow:Part::Wood;break;
        case floor_design::HangVines:if(grain%8u==0 && hang<=len+2)return (hang==len+2 && grain%5u==0)?Part::VineGlow:Part::Vine;break;
        case floor_design::HangWebs:if(grain%3u==0 && hang<=2)return Part::Silk;break;
        case floor_design::HangChains:if(grain%41u==0 && hang<=3+int(grain%4u))return Part::Iron;break;
        case floor_design::HangGlowworms:if(grain%11u==0 && hang<=len+1)return hang==len+1?Part::DShine:Part::Silk;break;
        default:break;
        }
        return Part::None;
    }
    // Hanging growth and dripstone from a high roof, never in reach of a walker.
    if(head>=11 && h>=c.roof-6) {
        const int hang=c.roof-h;
        switch(c.biome) {
        case 0: if(grain%17u==0 && hang<=1+int(grain>>8)%4)return hang==1+int(grain>>8)%4?Part::Glow:Part::Crystal;break;
        case 3: if(grain%11u==0 && hang<=2+int(grain>>8)%5)return (hang==2+int(grain>>8)%5 && grain%5u==0)?Part::LeafGlow:Part::Wood;break;
        case 4: if(grain%29u==0 && hang<=1)return Part::GillGlow;break;
        default: if(grain%23u==0 && hang<=1+int(grain>>8)%3)return Part::Calcite;break;
        }
    }
    // Low growth only at the foot of a rock face, never on the open floor (2.2.12: nor on a built or
    // grown floor: a hall's paving, a street, a deck).
    if(h<=c.ground+2 && !(c.flags&Wet) && !(c.deco&DecoMaterial)) {
        bool face=false;
        int openSides=0;bool level=true;
        for(const auto &d:{std::array<int,2>{1,0},std::array<int,2>{-1,0},std::array<int,2>{0,1},std::array<int,2>{0,-1}}) {
            const auto &n=G.at(x+d[0],y+d[1]);
            if(!(n.flags&Open) || n.ground>=c.ground+3)face=true;
            if(n.flags&Open){++openSides;if(n.ground!=c.ground && n.ground<c.ground+3)level=false;}
        }
        // 2.2.12: on a themed land a tuft grows only on level ground open on three sides, never in a
        // one-block gap or on a slope where its step would make two.
        if(G.look>=0 && (openSides<3 || !level))face=false;
        // 2.2.14: one face column in 9 (was 4), and none on a walking lane.
        if(face && !onLane && grain%9u==0) {
            // 2.2.12: on a themed land a tuft is one block, a step (two closed narrow ways at a wall's foot).
            const int k=h-c.ground,tall=G.look>=0?1:1+int((grain>>6)%2u);
            if(k<=tall) {
                switch(c.biome) {
                case 0:return k==tall && (grain>>9)%3u==0?Part::Glow:Part::Crystal;
                case 1:return (grain>>9)%2u?Part::Iron:Part::Brass;
                case 2:return Part::Calcite;
                case 3:return Part::Moss;
                case 4:return k==tall?((grain>>9)%3u==0?Part::GillGlow:Part::CapOchre):Part::Stalk;
                default:return k==tall && (grain>>9)%4u==0?Part::Lamp:Part::Bone;
                }
            }
        }
    }
    // 2.2.9: the brass country's "broken walls" are gone. They were grey stone runs 1-3 high on an
    // 18-block grid over all its open ground, standing in the way with nothing behind them (the player:
    // "random gray walls ~2 blocks tall with no purpose that make walking annoying"). Its fallen
    // halls are the ruined massifs and the piers among them.
    return Part::None;
}
// Patch 751 (the player: "I found a lot of random floating blocks"): the decoration that is drawn. A piece that the
// finished floor leaves with nothing to hold it (CavernAnchor.inl) is not there.
inline Part piece(const Grid &G,int x,int y,int h) {
    const Part part=pieceRaw(G,x,y,h);
    if(part==Part::None || G.pruned.empty())return part;
    const unsigned key=(unsigned((y-G.y0)*G.w+(x-G.x0))<<8)|unsigned(h+128);
    return std::binary_search(G.pruned.begin(),G.pruned.end(),key)?Part::None:part;
}
// 2.2.12: the set-pieces' proof on a themed land. The landmarks, dens, camps and the structure's own
// pieces go down after the ground was proved walkable, so one can still stand in a narrow way. This walks
// the finished floor twice from the arrival, once through its pieces (a solid piece at body height blocks
// a cell, one at the step raises it) and once without, and takes away the marks that stand where only
// they cut a way off, until a part of more than one block in a hundred, or a stair head, is no longer cut
// off by them (four times at most). Stalls and fires (people's places) stay.
inline void clearCuts(Grid &G,const Plan &p) {
    if(G.look<0 || G.scar || !G.valid || p.wide<=0 || G.tw<=0)return;
    const int W=G.w,H=G.h,N=W*H;
    const bool grand=(p.top || G.linked) && p.landscape;
    const int ax=grand?0:p.top?18:-49,ay=grand?rowAt(G,grand_stair::Foot+4):p.top?0:36;
    if(!G.inside(ax,ay))return;
    auto id=[&](int x,int y){return (y-G.y0)*W+(x-G.x0);};
    std::vector<int> bare(std::size_t(N),-999),dressed(std::size_t(N),-999);
    std::vector<unsigned char> a(std::size_t(N),0),b(std::size_t(N),0);
    const int nb[4][2]={{1,0},{-1,0},{0,1},{0,-1}};
    auto fill=[&](const std::vector<int> &h,std::vector<unsigned char> &seen) {
        std::fill(seen.begin(),seen.end(),0);
        const int s0=id(ax,ay);
        if(h[std::size_t(s0)]==-999)return;
        std::vector<int> q{s0};seen[std::size_t(s0)]=1;
        for(std::size_t k=0;k<q.size();++k) {
            const int i=q[k],x=i%W,y=i/W;
            for(const auto &d:nb) {
                const int nx=x+d[0],ny=y+d[1];
                if(nx<0 || ny<0 || nx>=W || ny>=H)continue;
                const int j=ny*W+nx;
                if(seen[std::size_t(j)] || h[std::size_t(j)]==-999 || std::abs(h[std::size_t(j)]-h[std::size_t(i)])>1)continue;
                seen[std::size_t(j)]=1;q.push_back(j);
            }
        }
    };
    for(int pass=0;pass<4;++pass) {
        int open=0;
        for(int i=0;i<N;++i) {
            const auto &c=G.cells[std::size_t(i)];
            bare[std::size_t(i)]=dressed[std::size_t(i)]=-999;
            if(!(c.flags&Open) || c.roof-c.ground<3 || (!G.art.empty() && (G.art[std::size_t(i)]&ArtSeal)))continue;
            ++open;
            const int x=G.x0+i%W,y=G.y0+i/W;
            int h=c.ground;
            if(c.water!=-128 && c.water>c.ground)h=c.water;
            bare[std::size_t(i)]=h;
            auto solidAt=[&](int z){const Part q=piece(G,x,y,z);return q!=Part::None && q!=Part::FallWater;};
            if(solidAt(h+2))continue;
            if(solidAt(h+1)){if(solidAt(h+3) || c.roof-h<4)continue;++h;}
            dressed[std::size_t(i)]=h;
        }
        fill(dressed,a);fill(bare,b);
        int cut=0;
        // Ground cut off is ground one could stand on (not the footing a piece stands on itself).
        for(int i=0;i<N;++i)if(b[std::size_t(i)] && !a[std::size_t(i)] && dressed[std::size_t(i)]!=-999)++cut;
        bool stair=false;
        for(const auto &q:{std::array<int,2>{49,-36},std::array<int,2>{-49,36}}) {
            if(!G.inside(q[0],q[1]) || (q[0]==ax && q[1]==ay))continue;
            const int j=id(q[0],q[1]);
            if(b[std::size_t(j)] && !a[std::size_t(j)] && dressed[std::size_t(j)]!=-999)stair=true;
        }
        if(cut<std::max(40,open/100) && !stair)break;
        // The marks standing on cells between the walked ground and ground only they cut off: every blob
        // of blocked (or raised) cells that touches both.
        std::vector<int> blob(std::size_t(N),-1);
        std::vector<unsigned char> touchA,touchLost;
        std::vector<int> q;
        int blobs=0;
        for(int i=0;i<N;++i) {
            if(blob[std::size_t(i)]>=0 || bare[std::size_t(i)]==-999 || dressed[std::size_t(i)]==bare[std::size_t(i)])continue;
            q.assign(1,i);blob[std::size_t(i)]=blobs;touchA.push_back(0);touchLost.push_back(0);
            for(std::size_t k2=0;k2<q.size();++k2) {
                const int c0=q[k2],x=c0%W,y=c0/W;
                for(const auto &d:nb) {
                    const int nx=x+d[0],ny=y+d[1];
                    if(nx<0 || ny<0 || nx>=W || ny>=H)continue;
                    const int k=ny*W+nx;
                    if(a[std::size_t(k)])touchA[std::size_t(blobs)]=1;
                    else if(b[std::size_t(k)] && dressed[std::size_t(k)]!=-999)touchLost[std::size_t(blobs)]=1;
                    if(blob[std::size_t(k)]>=0 || bare[std::size_t(k)]==-999 || dressed[std::size_t(k)]==bare[std::size_t(k)])continue;
                    blob[std::size_t(k)]=blobs;q.push_back(k);
                }
            }
            ++blobs;
        }
        std::vector<unsigned char> drop(G.marks.size(),0);
        int culprits=0;
        for(int j=0;j<N;++j) {
            const int bl=blob[std::size_t(j)];
            if(bl<0 || !touchA[std::size_t(bl)] || !touchLost[std::size_t(bl)])continue;
            const int x=j%W,y=j/W;
            const int wx=G.x0+x,wy=G.y0+y,base=bare[std::size_t(j)],ground=G.cells[std::size_t(j)].ground;
            const auto &tile=G.tiles[std::size_t((y/16)*G.tw+x/16)];
            for(unsigned short n:tile) {
                const auto &m=G.marks[n];
                if(drop[n] || m.kind==Stall || m.kind==Fire)continue;
                bool hit=false;
                for(int z=base+1;z<=base+2 && !hit;++z)hit=markPart(m,wx,wy,z,ground)!=Part::None;
                if(hit){drop[n]=1;++culprits;}
            }
        }
        if(!culprits)break;
        std::vector<Mark> kept;
        for(std::size_t n=0;n<G.marks.size();++n)if(!drop[n])kept.push_back(G.marks[n]);
        G.marks.swap(kept);
        G.tiles.assign(std::size_t(G.tw*G.th),{});
        for(std::size_t n=0;n<G.marks.size() && n<65535;++n) {
            const auto &m=G.marks[n];
            const int r=std::max(m.radius,m.stalk)+2;
            const int bx0=std::max(0,(m.x-r-G.x0)/16),bx1=std::min(G.tw-1,(m.x+r-G.x0)/16);
            const int by0=std::max(0,(m.y-r-G.y0)/16),by1=std::min(G.th-1,(m.y+r-G.y0)/16);
            for(int ty=by0;ty<=by1;++ty)for(int tx=bx0;tx<=bx1;++tx)G.tiles[std::size_t(ty*G.tw+tx)].push_back(static_cast<unsigned short>(n));
        }
    }
}
#include "ExpeditionRoute.inl"
inline void fitSeams(Grid &G,const Plan &p) {
    if(G.art.empty() || G.scar)return;
    const int W=G.w,N=W*G.h;
    const bool grand=(G.top || G.linked) && G.landscape;
    const bool north=G.north;
    auto id=[&](int x,int y){return (y-G.y0)*W+x-G.x0;};
    // Fit the seam to the finished floor. A repaired public gallery can expose
    // the far wall or leave the original low tunnel a step above its doorway.
    auto secret=[&](int i){return (G.art[i]&(ArtLow|ArtHidden|ArtSeal)) && (G.cells[i].flags&Open);};
    auto stand=[&](int i){const auto &c=G.cells[i];return std::max<int>(c.ground,c.water);};
    std::vector<int> physical(N,-999);
    for(int i=0;i<N;++i){
        const auto &c=G.cells[i];if(!(c.flags&Open) || secret(i))continue;
        int h=stand(i);const int x=G.x0+i%W,y=G.y0+i/W;
        auto blocked=[&](int z){const auto part=piece(G,x,y,z);return part!=Part::None && part!=Part::FallWater;};
        while(h<c.roof && blocked(h+1))++h;
        if(h>stand(i)+4 || h>c.roof-3 || blocked(h+2) || blocked(h+3))continue;
        physical[i]=h;
    }
    std::vector<unsigned char> seen(N,0),visited(N,0);
    std::vector<int> q;
    std::vector<signed char> previousStep(N);
    const int arrival=id(grand?0:p.top?18:-49,grand?rowAt(G,grand_stair::Foot+4):p.top?0:36);
    auto walkPublic=[&](){
        std::fill(seen.begin(),seen.end(),0);q.clear();
        for(int dy=-3;dy<=3;++dy)for(int dx=-3;dx<=3;++dx){
            int i=arrival+dy*W+dx;if(physical[i]!=-999){q.push_back(i);seen[i]=1;previousStep[i]=0;}
        }
        for(std::size_t n=0;n<q.size();++n) {
            int i=q[n];
            for(int d:{-W,W,-1,1}) {
                int j=i+d;if(j<0 || j>=N || std::abs(i%W-j%W)>1 || seen[j] || secret(j))continue;
                if(physical[j]==-999 || std::abs(physical[i]-physical[j])>1)continue;
                previousStep[j]=d==-W?1:d==W?-1:d==-1?2:-2;
                seen[j]=1;q.push_back(j);
            }
        }
    };
    walkPublic();
    const int arena=id(G.lairX,G.lairY);
    if(!G.landCover.empty() && !seen[arena] && !q.empty() && joinUnderlandArena(G,q.front(),arena,physical))
        walkPublic();
    // Patch 712 (the player, 2026-12-07: "the rune quests are still pretty bad ... ALL of the puzzles are just find and
    // interact with x things ... I can't even tell what they are"): a linked floor has no expedition journey (no
    // signal fires, field kits, sealed vault or pointer trail). Its keeper waits in the arena at the far end from the
    // first, and the way down is behind the keeper's doors.
    if(!G.linked){expeditionStops(G,physical,seen);expeditionTrail(G,arrival,physical,seen);}
    if(seen[arena] && (!G.journey.empty() || G.linked)) {
        std::vector<int> trail;
        for(int i=arena;previousStep[i];) {
            trail.push_back(i);
            const int step=previousStep[i];
            i+=std::abs(step)==1?step*W:step/2;
        }
        // Sample the public footpath after the settlement, through the middle country and at the den.
        for(int pct:{12,31,49,66,82})if(!trail.empty()) {
            if(G.linked && pct<30)continue;   // patch 712: no beasts posted on the way just outside the stair camp
            const int i=trail[(trail.size()-1)*(100-pct)/100];
            G.approach.push_back({short(G.x0+i%W),short(G.y0+i/W),short(physical[i])});
        }
    }
    std::vector<int> chamber,depth(N,-1),approach(N,-1);
    for(int first=W+1;first<N-W-1;++first) {
        if(visited[first] || !secret(first))continue;
        chamber.assign(1,first);visited[first]=1;
        int door=-1,out=-1,best=1000000;
        for(std::size_t k=0;k<chamber.size();++k) {
            int i=chamber[k];
            for(int d:{-W,W,-1,1}) {
                const int j=i+d;
                if(secret(j)){if(!visited[j]){visited[j]=1;chamber.push_back(j);}continue;}
                if(!seen[j] || (G.cells[j].flags&Kept))continue;
                const int score=std::abs(stand(i)-physical[j])*5+((G.art[i]&ArtSeal)?0:(G.art[i]&ArtLow)?30:100);
                if(score<best){best=score;door=i;out=j;}
            }
        }
        if(door<0) {
            // The mouth may have landed in a cut-off piece of a main passage.
            // Connect it to the closest physically reached tread and grade it in.
            q.clear();
            for(int i:chamber)if(G.art[i]&ArtSeal){approach[i]=i;q.push_back(i);}
            if(q.empty())for(int i:chamber){approach[i]=i;q.push_back(i);}
            int entry=-1;
            for(std::size_t k=0;k<q.size() && entry<0;++k){
                const int i=q[k];
                for(int d:{-W,W,-1,1}){
                    const int j=i+d;
                    if(j<=W || j>=N-W || j%W<2 || j%W>=W-2 || approach[j]>=0 || secret(j) || (G.cells[j].flags&Kept))continue;
                    approach[j]=i;q.push_back(j);
                    if(seen[j]){entry=j;break;}
                }
            }
            if(entry>=0) {
                int prev=entry,level=physical[entry],i=approach[entry];
                while(approach[i]!=i){
                    const auto &at=G.cells[i];
                    if(at.flags&Open)level=std::clamp(stand(i),level-1,level+1);
                    for(int off:{0,-1,1,-W,W}){
                        int j=i+off;if(secret(j) || seen[j] || (G.cells[j].flags&Kept))continue;
                        auto &c=G.cells[j];c.flags=Open|Pad;c.ground=static_cast<signed char>(level);
                        c.roof=static_cast<signed char>(std::max(int(c.roof),level+8));c.water=-128;c.under=-128;c.deco=0;
                        G.art[j]|=ArtSide;G.lanes[j]|=2;
                    }
                    G.cells[i].ground=static_cast<signed char>(level);physical[i]=level;
                    prev=i;i=approach[i];
                }
                door=i;out=prev;
            }
            for(int i:q)approach[i]=-1;
        }
        if(door>=0) {
            // The gate has a shoulder on either side, with a one-block grade
            // from the known walkable public tread into the chamber beyond.
            const int level=physical[out];
            // Broken rock fans out from the traversable side. Where the landing meets
            // water, the first few chips rest on a low shelf at the existing walking height.
            if(!G.ecology.empty()) {
                std::vector<std::pair<int,int>> front{{out,0}};
                for(std::size_t step=0;step<front.size();++step){
                    const auto [i,distance]=front[step];
                    auto &c=G.cells[i];const int x=G.x0+i%W,y=G.y0+i/W;
                    const unsigned grain=caverns::hash(G.seed,x,y);
                    const bool shelf=distance<=2 && c.water>c.ground && physical[i]==c.water && !(G.ecology[i]&FlowingCell);
                    if((distance==0 || grain%12u<unsigned(10-distance)) && (c.ground==physical[i] || shelf)){
                        if(shelf){c.ground=c.water;c.water=-128;c.flags&=static_cast<unsigned char>(~Wet);G.landCover[i]=3;}
                        if(distance<3)G.lanes[i]|=2;
                        G.spalls.push_back(i);
                    }
                    if(distance==9)continue;
                    for(int dir:{-W,W,-1,1}){
                        const int j=i+dir;
                        if(j<=W || j>=N-W || (!seen[j] && !(G.art[j]&ArtSide)) || secret(j) ||
                           physical[j]==-999 || std::abs(physical[j]-physical[i])>1 ||
                           (G.cells[j].flags&Kept))continue;
                        if(std::none_of(front.begin(),front.end(),[&](const auto &v){return v.first==j;}))
                            front.emplace_back(j,distance+1);
                    }
                }
            }
            q.assign(1,door);depth[door]=0;
            for(std::size_t n=0;n<q.size();++n) {
                int i=q[n],radius=depth[i];
                auto &c=G.cells[i];
                int old=c.ground;
                c.ground=static_cast<signed char>(std::clamp(old,level-radius,level+radius));
                c.roof=static_cast<signed char>(std::max(int(c.roof),int(c.ground)+7));
                c.under=-128;c.water=-128;c.deco=0;
                if(radius<=2)G.art[i]|=ArtSeal;
                for(int d:{-W,W,-1,1})if(secret(i+d) && depth[i+d]<0){depth[i+d]=radius+1;q.push_back(i+d);}
            }
        }
        std::vector<int> rim;
        for(int i:chamber) {
            if(G.art[i]&ArtSeal)continue;
            for(int d:{-W-1,-W,-W+1,-1,1,W-1,W,W+1})if((G.cells[i+d].flags&Open) && !secret(i+d)) {rim.push_back(i);break;}
        }
        for(int i:rim){G.cells[i].flags=0;G.art[i]=0;}
    }
    std::sort(G.spalls.begin(),G.spalls.end());
    G.spalls.erase(std::unique(G.spalls.begin(),G.spalls.end()),G.spalls.end());
}
// The strongest lit landmark near a column, for the baked air light.
// Patch 761: distance, the round distance to that landmark (blocks; 99 when none), for a pool that falls off
// faster than value's straight line (underland_light::pool).
struct Glow {int value=0,z=0;float distance=99.f;};
inline Glow glowNear(const Grid &G,int x,int y) {
    Glow best;
    if(G.tw<=0)return best;
    const int tx=(x-G.x0)/16,ty=(y-G.y0)/16;
    for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx) {
        const int ax=tx+dx,ay=ty+dy;
        if(ax<0 || ay<0 || ax>=G.tw || ay>=G.th)continue;
        for(unsigned short n:G.tiles[std::size_t(ay*G.tw+ax)]) {
            const auto &m=G.marks[n];
            if(!m.light)continue;
            // Patch 701: a round pool of light (the block-count distance drew every lamp's light as a diamond).
            const int d=int(std::lround(1.3f*std::sqrt(float((m.lx-x)*(m.lx-x)+(m.ly-y)*(m.ly-y)))));
            if(d>15 || 120-7*d<=best.value)continue;
            // Reject occluded sources. Walk the ray at head height toward the
            // emitter, keeping the same absolute coordinates across zone seams.
            bool clear=true;
            const int steps=std::max(std::abs(m.lx-x),std::abs(m.ly-y));
            const float eye=float(G.at(x,y).ground)+2.f;
            for(int j=1;j<steps && clear;++j) {
                const float u=float(j)/steps;
                const auto &v=G.at(x+int(std::lround((m.lx-x)*u)),y+int(std::lround((m.ly-y)*u)));
                const float z=eye+(m.lz-eye)*u;
                clear=(v.flags&Open) && z>v.ground && z<v.roof;
            }
            if(!clear)continue;
            best.value=120-7*d;best.z=m.lz;
            best.distance=std::sqrt(float((m.lx-x)*(m.lx-x)+(m.ly-y)*(m.ly-y)));
        }
    }
    return best;
}
#include "cube/CavernPoi.inl"   // 2.2.224: points of interest on a designed floor
#include "cube/CavernAnchor.inl"   // patch 751: the last pass over a floor, nothing is left hanging in the air
} // namespace landscape
