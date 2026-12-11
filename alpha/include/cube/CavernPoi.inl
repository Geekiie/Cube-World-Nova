// Included by CavernLandscape.inl at the end of caverns::landscape. 2.2.224 (the player: "pre-made points of interest for
// each underground dungeon biome ... super mystical or beautiful to see, or ruins puzzles to figure out to get some
// kind of treasure, or like a big massive cavern with a really tough enemy in it ... both entire areas of that floor,
// and also smaller less important things. Don't just spawn every single one every time"):
//
// Each kept biome has a set of authored points of interest (poi::Def: a size, a placement, a builder that stamps
// ground, voxels, fixtures and guards). stampPois picks a few for each designed floor by the floor's seed (about one
// large, two or three medium and three or four small, never all of them), finds each a site (a large one takes a
// whole side region, smaller ones a level patch off the way, a wall, a pool's edge or a nook dug into the rock),
// runs its builder in the site's frame, proves the floor is still walkable from the arrival (every cell that was
// reachable outside the site still is, and its open rewards can be reached), and otherwise takes it back. The
// painter (CavernLandscapeRender.inl) draws the voxels over the column; TownDepths furnishes the fixtures (chests,
// puzzle parts, things to read) as zone objects and spawns the guards (DungeonPoi.inl); describe() names the place
// on arrival and the Field guide files its line once. Pure function of the plan: no rand().
//
// Content: one file per engineer (poi/PoiFramework.inl, poi/PoiContentA..D.inl), each a `setX(look)` returning that
// biome's Set (a static array of Def). Nothing else is shared: a new biome's set never touches this file.
#define NOVA_DUNGEON_POI 1
#ifdef NOVA_POI_DEBUG
#define POI_WHY(n) (++poiWhy()[n])
inline int *poiWhy(){static int why[8]={};return why;}
#else
#define POI_WHY(n) ((void)0)
#endif
namespace poi {
// Patch 754: Secret, a hidden pocket behind a cracked wall (CavernCracks.inl). Dealt apart from the others, after them
// (so no earlier place moves), at most one a floor and on few floors.
enum Size : unsigned char {Large,Medium,Small,Secret};
// Where a point of interest stands. Every fit faces its front (+v) toward the way a traveler comes from.
//   FitRegion: a whole region (a side region, else a territory region on the way); r is the region's radius.
//   FitFloor:  a level patch of dry open floor inside a region, off the walking lanes (radius `radius`).
//   FitWall:   as FitFloor, its back (-v) against a rock face within radius+4 (the builder may dig into it).
//   FitWater:  as FitFloor, beside the floor's water (its front, +v, toward the water); FitFloor where there is none.
//   FitNook:   a room dug into solid rock beside a region's floor; its mouth (+v) opens onto that floor. The builder
//              digs it (Build::dig). Hidden rooms behind a seam use it with Build::seam at the mouth.
enum Fit : unsigned char {FitRegion,FitFloor,FitWall,FitWater,FitNook};
// Fixtures (zone objects TownDepths makes; DungeonPoi.inl): a chest (arg: tier 0 small, 1 good, 2 great; flag Locked:
// opens only when the site's puzzle is solved or its key is held), a puzzle part (slot: its index in the puzzle), a
// thing to read (its prompt verb is the label's first word; the line is spoken after the traveler interacts), and a
// key (taken once per world and floor; any lock on that floor naming its slot opens).
enum FixtureKind : unsigned char {FixChest,FixPart,FixRead,FixKey,FixPlate,FixScenery};
// Patch 747 (the player, of a rune stone that told him a root was carved into a sleeping face: "Why are there runes to
// describe the environment? That's stupid"): a thing to read holds words somebody wrote (a note, an epitaph, a
// puzzle's hint), and they show over the thing itself. A prop that only described the scene when used is FixScenery
// (Build::scenery): nothing is offered at it, and the rune stone or artifact that stood in for the scenery is not made
// (DungeonPoi.inl furnishPois). It keeps its place in the floor's fixture list, so every other fixture keeps its index
// and the walk proof its answer in worlds already made.
// Patch 712: Climb, a chest reached by a climb or a jump (the walk proof leaves it out); Guarded, a chest that stays
// shut while a foe lives within the site. FixPlate: a puzzle part a traveler wakes by standing on it (no prompt).
enum FixtureFlag : unsigned char {Locked=1,KeyLocked=2,Climb=4,Guarded=8};
constexpr int PlateObject=15;   // StaticObjectStoneStool; drawn as the tread plate (models712.py)
// Puzzles: Order (use the parts in the order `order` gives, e.g. "2031"; a wrong one resets), All (every part, any
// order), Timed (every part within `seconds` of the first). Solving opens the site's doors (Build::door voxels) and
// unlocks its Locked chests; the state is saved per world and floor.
enum PuzzleKind : unsigned char {PuzzleNone,PuzzleOrder,PuzzleAll,PuzzleTimed};
// key: the key slot (0-7, Build::key on the same floor) the site's KeyLocked chests need; -1 none. With kind PuzzleNone
// the key also opens the site's doors when a traveler holding it uses one of the site's parts or chests.
struct Puzzle {unsigned char kind=PuzzleNone,parts=0;const char *order=nullptr;unsigned short seconds=0;
               const wchar_t *clue=nullptr,*solved=nullptr;signed char key=-1;};
struct Build;
// One authored point of interest. `texts`: the labels and lines its fixtures name by index (Build::read/part/key).
struct Def {
    const char *key;          // stable id, "overgrown.heartroot" (never reused: the Field guide's fact)
    const wchar_t *name;      // the place name shown on arrival
    const char *guide;        // its Field guide line: one plain sentence, no counts
    unsigned char size,fit;   // Size, Fit
    unsigned char radius;     // footprint radius (blocks; FitRegion: the least region radius it accepts)
    unsigned char headroom;   // the least roof over its ground
    unsigned char weight;     // chance among its size (0: never dealt; probes may still force it)
    unsigned char minFloor;   // the shallowest floor index it is dealt on
    void (*build)(Build &);
    Puzzle puzzle;
    const wchar_t *const *texts;
};
struct Set {const Def *defs=nullptr;int count=0;};
struct Rgb {unsigned char r=0,g=0,b=0;};
inline Rgb rgb(int r,int g,int b){return {static_cast<unsigned char>(std::clamp(r,0,255)),static_cast<unsigned char>(std::clamp(g,0,255)),
                                          static_cast<unsigned char>(std::clamp(b,0,255))};}
inline Rgb rgb(const unsigned char c[3]){return {c[0],c[1],c[2]};}
// a toward b by t sixteenths
inline Rgb mix(Rgb a,Rgb b,int t){return rgb(a.r+(int(b.r)-int(a.r))*t/16,a.g+(int(b.g)-int(a.g))*t/16,a.b+(int(b.b)-int(a.b))*t/16);}
inline Rgb shade(Rgb a,int amount){return rgb(a.r+amount,a.g+amount,a.b+amount);}
// Block types for voxels (CavernLandscapeRender.inl; Block.h values): built stone and wood, natural rock, glowing,
// water, and air (dig a voxel out of rock or ground). A bomb-only seam is Build::seam (the floor's own hidden-room seal).
enum VoxelType : unsigned char {Air=0,Water=2,Built=6,Wood=7,Leaf=8,Rock=12,Glow=13};
constexpr unsigned char DoorBit=0x80;
// The builder's view of its site. (u, v): the site's frame, +v its front (toward the way in), +u its right; one of
// four quarter turns of the floor, so authored shapes keep their blocks. Heights are the floor's own (Cell::ground's
// units): g0 is the site's base ground (the middle of its footprint), ground(u,v) a cell's.
struct Build {
    Grid &G;const Plan &p;const floor_design::Design *D;
    int site=0,cx=0,cy=0,rot=0,r=0,g0=0,floor=0,look=0;
    unsigned seed=0;
    bool region=false;   // the site is a whole region
    int wall=0;          // how far behind the middle (-v) the first rock is: v = wall (negative; -(r+6) none)
    mutable bool refused=false;
    // The builder turns the site down (no room for its piece here): everything it did is undone, the next place tried.
    void reject()const{refused=true;}
    // ---- the frame ----
    void at(int u,int v,int &x,int &y)const{
        switch(rot&3){case 0:x=cx+u;y=cy+v;break;case 1:x=cx-v;y=cy+u;break;case 2:x=cx-u;y=cy-v;break;default:x=cx+v;y=cy-u;break;}
    }
    bool has(int u,int v)const{int x,y;at(u,v,x,y);return G.inside(x,y) && x>G.x0+2 && y>G.y0+2 && x<G.x0+G.w-3 && y<G.y0+G.h-3;}
    int index(int u,int v)const{int x,y;at(u,v,x,y);return (y-G.y0)*G.w+(x-G.x0);}
    Cell *cell(int u,int v)const{return has(u,v)?&G.cells[std::size_t(index(u,v))]:nullptr;}
    bool open(int u,int v)const{const Cell *c=cell(u,v);return c && (c->flags&Open);}
    bool wet(int u,int v)const{const Cell *c=cell(u,v);return c && (c->flags&Wet);}
    int ground(int u,int v)const{const Cell *c=cell(u,v);return c && (c->flags&Open)?int(c->ground):-999;}
    int roof(int u,int v)const{const Cell *c=cell(u,v);return c && (c->flags&Open)?int(c->roof):-999;}
    // ---- chance (stable per site) ----
    unsigned hash(int a,int b=0,int c=0)const{return caverns::hash(seed^unsigned(c)*0x9e3779b9u,a,b);}
    float frac(int a,int b=0,int c=0)const{return float(hash(a,b,c)%10000u)/10000.f;}
    // ---- the floor's palette (FloorDesign.h) ----
    Rgb main()const{return rgb(D->main);}
    Rgb second()const{return rgb(D->second);}
    Rgb accent()const{return rgb(D->accent);}
    Rgb shine()const{return rgb(D->shine);}
    Rgb dark()const{return rgb(D->dark);}
    // c, varied a little per voxel (Alpha's speckle): amount +-
    Rgb vary(Rgb c,int u,int v,int h,int amount=4)const{
        const int k=int(hash(u*7+h,v*13-h,0x7a)%unsigned(2*amount+1))-amount;return shade(c,k);
    }
    // ---- ground ----
    void level(int u,int v,int h)const{
        Cell *c=cell(u,v);if(!c || !(c->flags&Open))return;
        c->ground=static_cast<signed char>(std::clamp(h,-120,int(c->roof)-4));
        if(c->water!=-128 && c->water<=c->ground){c->water=-128;c->flags&=static_cast<unsigned char>(~(Wet|Shore));}
        c->under=-128;
    }
    // Level a disc of radius `rad` to h, easing back to the old ground over `blend` blocks (never a step of more
    // than one a block), dry cells only, so it stands on solid foundations without a cliff at its rim.
    void flatten(int rad,int h,int blend=6,int u0=0,int v0=0)const{
        const int R=rad+blend;
        for(int v=-R;v<=R;++v)for(int u=-R;u<=R;++u) {
            Cell *c=cell(u0+u,v0+v);if(!c || !(c->flags&Open) || (c->flags&Wet) || c->under!=-128)continue;
            const float d=std::sqrt(float(u*u+v*v));if(d>float(R))continue;
            const float t=d<=float(rad)?1.f:1.f-ease((d-float(rad))/float(std::max(1,blend)));
            const int was=c->ground;
            level(u0+u,v0+v,int(std::lround(float(was)+float(h-was)*t)));
        }
    }
    // The middle of the ground under a disc (dry open cells), or g0 when none.
    int middle(int rad,int u0=0,int v0=0)const{
        std::vector<int> hs;
        for(int v=-rad;v<=rad;++v)for(int u=-rad;u<=rad;++u)if(u*u+v*v<=rad*rad && open(u0+u,v0+v) && !wet(u0+u,v0+v))hs.push_back(ground(u0+u,v0+v));
        if(hs.empty())return g0;
        std::nth_element(hs.begin(),hs.begin()+hs.size()/2,hs.end());return hs[hs.size()/2];
    }
    // Open a cell of rock (a nook, a niche's floor): ground and roof in the floor's units; it takes the site's habitat.
    // An open cell keeps its own roof (only its ground changes); a rock cell's roof never rises over the highest open
    // roof within four blocks (the rock between floors is the land's).
    void dig(int u,int v,int h,int top)const{
        Cell *c=cell(u,v);if(!c)return;
        const Cell &mid=G.at(cx,cy);
        top=std::max(top,h+4);
        if(!(c->flags&Open)) {
            int cap=-999;
            for(int dy=-4;dy<=4;++dy)for(int dx=-4;dx<=4;++dx){const Cell *n=cell(u+dx,v+dy);if(n && (n->flags&Open))cap=std::max(cap,int(n->roof));}
            if(cap==-999)cap=int(mid.roof);
            top=std::min(top,cap);
            c->flags=Open;c->biome=mid.biome;c->more=0;c->deco=0;c->water=-128;
            c->roof=static_cast<signed char>(std::clamp(top,-116,124));
        }
        c->under=-128;
        c->ground=static_cast<signed char>(std::clamp(h,-120,int(c->roof)-4));
        if(c->water!=-128 && c->water<=c->ground){c->water=-128;c->flags&=static_cast<unsigned char>(~(Wet|Shore));}
    }
    // Lower the roof over a cell (never raise it: the rock between floors is the land's).
    void ceiling(int u,int v,int top)const{Cell *c=cell(u,v);if(c && (c->flags&Open))c->roof=static_cast<signed char>(std::clamp(std::min(int(c->roof),top),int(c->ground)+4,124));}
    // A pool: the ground sunk `depth` under `surface`, the floor's water at `surface`.
    void pool(int u,int v,int surface,int depth)const{
        Cell *c=cell(u,v);if(!c || !(c->flags&Open))return;
        c->ground=static_cast<signed char>(std::min(int(c->ground),surface-depth));
        c->water=static_cast<signed char>(surface);c->flags|=Wet;c->under=-128;
    }
    // The floor's bomb-only crumbling seam across a cell (an existing hidden-room seal: a bomb opens it for good).
    // On an open cell the roof comes down to five over the ground, so a bomb opens a doorway, not a column to the roof.
    void seam(int u,int v)const{
        if(G.art.empty() || !has(u,v))return;
        G.art[std::size_t(index(u,v))]|=ArtSeal;
        Cell *c=cell(u,v);if(c && (c->flags&Open))c->roof=static_cast<signed char>(std::min(int(c->roof),int(c->ground)+5));
    }
    // ---- voxels (absolute heights) ----
    void put(int u,int v,int h,Rgb c,unsigned char type=Built)const;
    void glow(int u,int v,int h,Rgb c)const{put(u,v,h,c,Glow);}
    void hollow(int u,int v,int h)const{put(u,v,h,{},Air);}     // dig one voxel out (a niche in a wall)
    void door(int u,int v,int h,Rgb c)const;                     // removed for good when the site's puzzle is solved
    void stack(int u,int v,int h0,int h1,Rgb c,unsigned char type=Built)const{for(int h=h0;h<=h1;++h)put(u,v,h,c,type);}
    // relative to the cell's own ground (dz 0 replaces the top block: an inlay)
    void up(int u,int v,int dz,Rgb c,unsigned char type=Built)const{const int g=ground(u,v);if(g>-999)put(u,v,g+dz,c,type);}
    // a solid ellipsoid about (u,v,h), radii a,b,c; `fn` picks each voxel's colour (or skips it: return false)
    template<class F> void blob(float u0,float v0,float h0,float a,float b,float c,F fn)const{
        for(int h=int(std::floor(h0-c));h<=int(std::ceil(h0+c));++h)for(int v=int(std::floor(v0-b));v<=int(std::ceil(v0+b));++v)
            for(int u=int(std::floor(u0-a));u<=int(std::ceil(u0+a));++u){
                const float x=(float(u)-u0)/a,y=(float(v)-v0)/b,z=(float(h)-h0)/c;
                if(x*x+y*y+z*z>1.f)continue;
                Rgb col;unsigned char type=Built;
                if(fn(u,v,h,col,type))put(u,v,h,col,type);
            }
    }
    // a round column of radius rad from h0 to h1
    void pillar(int u0,int v0,int h0,int h1,float rad,Rgb c,unsigned char type=Built,int speckle=4)const{
        const int R=int(std::ceil(rad));
        for(int v=-R;v<=R;++v)for(int u=-R;u<=R;++u)if(float(u*u+v*v)<=rad*rad+.3f)
            for(int h=h0;h<=h1;++h)put(u0+u,v0+v,h,speckle?vary(c,u0+u,v0+v,h,speckle):c,type);
    }
    // ---- fixtures, guards, marks ----
    void chest(int u,int v,int tier,unsigned char flags=0,int z=-999)const;
    void part(int u,int v,int slot,int object,int text,int z=-999,int turn=0)const;      // a puzzle part; texts[text] its label
    void read(int u,int v,int object,int text,int z=-999,int turn=0)const;               // texts[text] label, texts[text+1] line
    void scenery(int u,int v,int object,int z=-999,int turn=0)const;                     // patch 747: a prop with nothing to read or use
    void key(int u,int v,int slot,int object,int text,int z=-999)const;                  // texts[text] label, texts[text+1] line
    void plate(int u,int v,int slot,int z=-999)const;                                    // patch 712: a tread plate (a part woken by standing on it)
    // A guard: 0 a pack of the biome's beasts, 1 one of its elites with an escort, 2 its mini-boss (the champion of
    // the biome's roster) with two escorts, all well above the floor's level (TownDepths addPopulation).
    void guard(int u,int v,int role)const;
    void mark(Mark m,int u,int v)const{int x,y;at(u,v,x,y);m.x=short(x);m.y=short(y);m.lx=short(x);m.ly=short(y);G.marks.push_back(m);}
};
inline void Build::put(int u,int v,int h,Rgb c,unsigned char type)const {
    if(!has(u,v) || h<-127 || h>126)return;
    G.poiVoxels.push_back({index(u,v),static_cast<signed char>(h),type,c.r,c.g,c.b,static_cast<unsigned char>(site)});
}
inline void Build::door(int u,int v,int h,Rgb c)const {
    if(!has(u,v) || h<-127 || h>126)return;
    G.poiVoxels.push_back({index(u,v),static_cast<signed char>(h),static_cast<unsigned char>(Built|DoorBit),c.r,c.g,c.b,static_cast<unsigned char>(site)});
}
inline void Build::chest(int u,int v,int tier,unsigned char flags,int z)const {
    int x,y;at(u,v,x,y);if(!has(u,v))return;
    PoiFixture f;f.x=short(x);f.y=short(y);f.z=static_cast<signed char>(z>-999?z:(ground(u,v)>-999?ground(u,v):g0)+1);f.site=static_cast<unsigned char>(site);
    f.kind=FixChest;f.slot=flags;f.object=10;f.rot=static_cast<unsigned char>(rot&3);f.arg=static_cast<unsigned char>(std::clamp(tier,0,2));
    G.poiFixtures.push_back(f);
}
inline void Build::part(int u,int v,int slot,int object,int text,int z,int turn)const {
    int x,y;at(u,v,x,y);if(!has(u,v))return;
    PoiFixture f;f.x=short(x);f.y=short(y);f.z=static_cast<signed char>(z>-999?z:(ground(u,v)>-999?ground(u,v):g0)+1);f.site=static_cast<unsigned char>(site);
    f.kind=FixPart;f.slot=static_cast<unsigned char>(slot);f.object=static_cast<unsigned char>(object);f.rot=static_cast<unsigned char>((rot+turn)&3);
    f.arg=static_cast<unsigned char>(text);G.poiFixtures.push_back(f);
}
inline void Build::read(int u,int v,int object,int text,int z,int turn)const {
    int x,y;at(u,v,x,y);if(!has(u,v))return;
    PoiFixture f;f.x=short(x);f.y=short(y);f.z=static_cast<signed char>(z>-999?z:(ground(u,v)>-999?ground(u,v):g0)+1);f.site=static_cast<unsigned char>(site);
    f.kind=FixRead;f.object=static_cast<unsigned char>(object);f.rot=static_cast<unsigned char>((rot+turn)&3);f.arg=static_cast<unsigned char>(text);
    G.poiFixtures.push_back(f);
}
inline void Build::scenery(int u,int v,int object,int z,int turn)const {
    int x,y;at(u,v,x,y);if(!has(u,v))return;
    PoiFixture f;f.x=short(x);f.y=short(y);f.z=static_cast<signed char>(z>-999?z:(ground(u,v)>-999?ground(u,v):g0)+1);f.site=static_cast<unsigned char>(site);
    f.kind=FixScenery;f.object=static_cast<unsigned char>(object);f.rot=static_cast<unsigned char>((rot+turn)&3);f.arg=0;
    G.poiFixtures.push_back(f);
}
inline void Build::key(int u,int v,int slot,int object,int text,int z)const {
    int x,y;at(u,v,x,y);if(!has(u,v))return;
    PoiFixture f;f.x=short(x);f.y=short(y);f.z=static_cast<signed char>(z>-999?z:(ground(u,v)>-999?ground(u,v):g0)+1);f.site=static_cast<unsigned char>(site);
    f.kind=FixKey;f.slot=static_cast<unsigned char>(slot);f.object=static_cast<unsigned char>(object);f.rot=static_cast<unsigned char>(rot&3);
    f.arg=static_cast<unsigned char>(text);G.poiFixtures.push_back(f);
}
inline void Build::plate(int u,int v,int slot,int z)const {
    int x,y;at(u,v,x,y);if(!has(u,v))return;
    PoiFixture f;f.x=short(x);f.y=short(y);f.z=static_cast<signed char>(z>-999?z:(ground(u,v)>-999?ground(u,v):g0)+1);f.site=static_cast<unsigned char>(site);
    f.kind=FixPlate;f.slot=static_cast<unsigned char>(slot);f.object=static_cast<unsigned char>(PlateObject);f.rot=static_cast<unsigned char>(rot&3);
    f.arg=0;G.poiFixtures.push_back(f);
}
inline void Build::guard(int u,int v,int role)const {
    int x,y;at(u,v,x,y);if(!has(u,v))return;
    Spot q;q.x=short(x);q.y=short(y);q.kind=PoiGuard;q.owner=static_cast<unsigned char>((role&3)|(site<<2));G.spots.push_back(q);
}
// The content (one file each, inside caverns::landscape::poi; each defines its own set function, an empty Set for a
// biome it does not hold).
#include "cube/poi/PoiFramework.inl"
#ifndef NOVA_POI_ONLY_FRAMEWORK   // a probe of one engineer's biomes may leave the others' work in progress out
#include "cube/poi/PoiContentA.inl"
#include "cube/poi/PoiContentB.inl"
#include "cube/poi/PoiContentC.inl"
#include "cube/poi/PoiContentD.inl"
#else
inline Set setA(int){return {};}
inline Set setB(int){return {};}
inline Set setC(int){return {};}
inline Set setD(int){return {};}
#endif
#include "cube/poi/PoiCommon.inl"   // patch 712: the places every designed floor may hold
// A biome's own defs, then the common ones (appended, so a biome's def indexes never move). Built once.
inline Set setFor(int look) {
    static const std::vector<std::vector<Def>> merged=[]{
        std::vector<std::vector<Def>> all(128);
        const Set shared=setCommon();
        for(int l=0;l<128;++l) {
            Set own{};
            for(Set (*get)(int):{&setFramework,&setA,&setB,&setC,&setD}){const Set s=get(l);if(s.count>0){own=s;break;}}
            auto &v=all[std::size_t(l)];
            if(own.count>0)v.assign(own.defs,own.defs+own.count);
            v.insert(v.end(),shared.defs,shared.defs+shared.count);
        }
        return all;
    }();
    if(look<0 || look>=128)return {};
    return {merged[std::size_t(look)].data(),int(merged[std::size_t(look)].size())};
}
inline const Def *def(int look,int index){const Set s=setFor(look);return index>=0 && index<s.count?&s.defs[index]:nullptr;}
// The site at (x, y) (its radius, or `margin` more), -1 none.
inline int siteAt(const Grid &G,int x,int y,int margin=0) {
    for(std::size_t k=0;k<G.pois.size();++k){const auto &s=G.pois[k];const int r=s.r+margin;if(districts::square(x-s.x,y-s.y)<=r*r)return int(k);}
    return -1;
}
// ---------------------------------------------------------------------------------------------------- stamping
// Where a traveler can stand on each cell (as clearCuts: a piece or voxel at the step raises it, one at the head blocks
// it; -999 none).
struct Walk {
    int W=0,H=0;std::vector<short> foot;
};
inline short footAt(const Grid &G,int i,const PoiVoxel *lo=nullptr,const PoiVoxel *hi=nullptr) {
    const auto &c=G.cells[std::size_t(i)];
    if(!(c.flags&Open) || c.roof-c.ground<3 || (!G.art.empty() && (G.art[std::size_t(i)]&ArtSeal)))return -999;
    const int x=G.x0+i%G.w,y=G.y0+i/G.w;
    int h=c.ground;
    if(c.water!=-128 && c.water>c.ground)h=c.water;
    // +1 a solid voxel at z, 0 one dug out, -1 none (the column as painted)
    auto voxel=[&](int z)->int{
        int r=-1;
        for(const PoiVoxel *q=lo;q && q!=hi;++q)if(q->h==z){const int t=q->type&0x7f;r=(t==Air || t==Water)?0:1;}
        return r;
    };
    while(h>c.ground-4 && voxel(h)==0)--h;              // a pit dug into the ground
    while(h<c.roof-3 && voxel(h+1)==1)++h;              // standing on what was built
    auto solidAt=[&](int z){const int v=voxel(z);if(v>=0)return v==1;const Part q=piece(G,x,y,z);return q!=Part::None && q!=Part::FallWater;};
    if(solidAt(h+2) || h+2>=c.roof)return -999;
    if(solidAt(h+1)){if(solidAt(h+3) || c.roof-h<4)return -999;++h;}
    return static_cast<short>(h);
}
inline void flood(const Grid &G,const std::vector<short> &foot,int start,std::vector<unsigned char> &seen) {
    const int W=G.w,H=G.h;
    seen.assign(std::size_t(W*H),0);
    std::vector<int> q;
    const int sx=start%W,sy=start/W;
    for(int dy=-3;dy<=3;++dy)for(int dx=-3;dx<=3;++dx){
        const int x=sx+dx,y=sy+dy;if(x<0||y<0||x>=W||y>=H)continue;
        const int i=y*W+x;if(foot[std::size_t(i)]!=-999 && !seen[std::size_t(i)]){seen[std::size_t(i)]=1;q.push_back(i);}
    }
    for(std::size_t k=0;k<q.size();++k) {
        const int i=q[k],x=i%W,y=i/W;
        for(const auto &d:{std::array<int,2>{1,0},std::array<int,2>{-1,0},std::array<int,2>{0,1},std::array<int,2>{0,-1}}) {
            const int nx=x+d[0],ny=y+d[1];
            if(nx<0 || ny<0 || nx>=W || ny>=H)continue;
            const int j=ny*W+nx;
            if(seen[std::size_t(j)] || foot[std::size_t(j)]==-999 || std::abs(foot[std::size_t(j)]-foot[std::size_t(i)])>1)continue;
            seen[std::size_t(j)]=1;q.push_back(j);
        }
    }
}
// The cells a site may use (and must not): the floor's own places stay as they are.
inline bool reserved(const Grid &G,int x,int y) {
    const auto &c=G.at(x,y);
    if(c.flags&(Kept|Pad|Lair|Tunnel))return true;
    if(c.more&(Town|Street|Camp|Haven|Rail|Ferry|Landing))return true;
    if(!G.art.empty() && G.inside(x,y) && (G.art[std::size_t((y-G.y0)*G.w+(x-G.x0))]&(ArtSeal|ArtHidden|ArtLow|ArtWaymark)))return true;
    return false;
}
inline bool lane(const Grid &G,int x,int y) {
    if(!G.inside(x,y))return false;
    const std::size_t i=std::size_t((y-G.y0)*G.w+(x-G.x0));
    if(!G.lanes.empty() && G.lanes[i])return true;
    return !G.art.empty() && (G.art[i]&(ArtRoute|ArtSide));
}
// The marks' tile index (piece() reads marks through it): rebuilt whenever the marks change.
inline void retile(Grid &G) {
    G.tiles.assign(std::size_t(G.tw*G.th),{});
    for(std::size_t n=0;n<G.marks.size() && n<65535;++n) {
        const auto &m=G.marks[n];
        const int r=std::max(m.radius,m.stalk)+2;
        const int bx0=std::max(0,(m.x-r-G.x0)/16),bx1=std::min(G.tw-1,(m.x+r-G.x0)/16);
        const int by0=std::max(0,(m.y-r-G.y0)/16),by1=std::min(G.th-1,(m.y+r-G.y0)/16);
        for(int ty=by0;ty<=by1;++ty)for(int tx=bx0;tx<=bx1;++tx)G.tiles[std::size_t(ty*G.tw+tx)].push_back(static_cast<unsigned short>(n));
    }
}
inline void stamp(Grid &G,const Plan &p) {
    if(G.look<0 || G.scar || !G.valid || p.wide<=0 || G.regions.empty() || G.art.empty())return;
    const floor_design::Design *D=floor_design::of(G.look);
    if(!D)return;
    const Set set=setFor(G.look);
    if(set.count<=0)return;
    const int W=G.w,H=G.h,N=W*H;
    const unsigned s=caverns::hash(p.seed^0x5017a5u,G.look,p.depth);
    // ---- the deal: about one large, two or three medium, three or four small ----
    int want[4]={(s%10u)<8u?1:0,2+int((s>>4)&1u),3+int((s>>5)&1u),caverns::hash(s,0x754,0x5ec)%100u<30u?1:0};
    std::size_t most=8;
    if(G.linked) {
        // Patch 712 (the player: "There needs to be way more pre-made points of interest in these dungeons. Nothing feels
        // planned out still"): a linked floor is dealt far more, and more again as the floors grow.
        const Reach r0=reach(4,false);
        const float base=float(2*r0.wide)*float(r0.ahead+r0.behind);
        const float area=float(2*p.wide)*float(p.ahead+p.behind);
        const float k=std::clamp(area/std::max(1.f,base),1.f,6.f)-1.f;
        want[0]=2+int(std::lround(k*.6f));want[1]=7+int(std::lround(k*1.4f));want[2]=11+int(std::lround(k*2.f));
        most=std::size_t(std::min(30,20+int(std::lround(k*2.f))));
    }
    struct Pick {int def;unsigned key;};
    std::vector<Pick> picks[4];
    for(int k=0;k<set.count;++k) {
        const Def &d=set.defs[k];
        if(d.size>Secret || !d.build)continue;
        const bool forced=G.poiForce==k;
        if(!forced && (d.weight==0 || p.depth<d.minFloor))continue;
        // A weighted shuffle: the smallest key first; a heavier weight draws a smaller key.
        const unsigned h=caverns::hash(s,k,0x51)%100000u+1u;
        const unsigned key=forced?0u:unsigned(float(h)/float(std::max<int>(1,d.weight)));
        picks[d.size].push_back({k,key});
    }
    for(auto &list:picks)std::sort(list.begin(),list.end(),[](const Pick &a,const Pick &b){return a.key<b.key;});
    if(G.poiForce>=0 && G.poiForce<set.count)want[set.defs[G.poiForce].size]=std::max(want[set.defs[G.poiForce].size],1);
    // ---- the walk before ----
    const bool grand=(p.top || G.linked) && p.landscape;
    const int ax=grand?0:p.top?18:-49,ay=grand?rowAt(G,grand_stair::Foot+4):p.top?0:36;
    if(!G.inside(ax,ay))return;
    const int start=(ay-G.y0)*W+(ax-G.x0);
    std::vector<short> foot(static_cast<std::size_t>(N),short(-999));
    for(int i=0;i<N;++i)foot[std::size_t(i)]=footAt(G,i);
    std::vector<unsigned char> before,after;
    flood(G,foot,start,before);
    const int lairCell=(G.lairY-G.y0)*W+(G.lairX-G.x0);
    // ---- the sites ----
    auto clearOf=[&](int x,int y,int r)->bool {
        for(const auto &q:G.pois)if(districts::square(x-q.x,y-q.y)<(r+q.r+8)*(r+q.r+8))return false;
        for(int c=0;c<G.camps;++c)if(districts::square(x-G.camp[c].x,y-G.camp[c].y)<(r+28)*(r+28))return false;
        if(districts::square(x-G.lairX,y-G.lairY)<(r+G.lairR+18)*(r+G.lairR+18))return false;
        if(districts::square(x-ax,y-ay)<(r+40)*(r+40))return false;
        for(const auto &q:G.spots)if((q.kind==ReturnGate || q.kind==Lift) && districts::square(x-q.x,y-q.y)<(r+14)*(r+14))return false;
        return true;
    };
    auto regionOf=[&](int x,int y)->int{
        int best=-1;float bd=1e9f;
        for(std::size_t k=0;k<G.regions.size();++k){const auto &rg=G.regions[k];const float d=std::hypot(float(x-rg.x),float(y-rg.y))/std::max(1.f,float(rg.r));
            if(d<bd){bd=d;best=int(k);}}
        return bd<1.f?best:-1;
    };
    // The front: toward the region the way comes from (a side region's parent, the chain's previous region, else the
    // arrival); a quarter turn (rot) so +v faces it.
    auto facing=[&](int x,int y,int regionIndex)->int{
        float fx=float(ax),fy=float(ay);
        if(regionIndex>=0) {
            const auto &rg=G.regions[std::size_t(regionIndex)];
            const int from=rg.parent>=0?rg.parent:regionIndex>0?regionIndex-1:-1;
            if(from>=0 && from!=regionIndex){fx=float(G.regions[std::size_t(from)].x);fy=float(G.regions[std::size_t(from)].y);}
        }
        const float dx=fx-float(x),dy=fy-float(y);
        if(std::fabs(dx)>std::fabs(dy))return dx>0.f?3:1;   // +v -> +x is rot 3 ((u,v)->(v,-u)); -x is rot 1
        return dy>0.f?0:2;
    };
    // A patch is usable: open, dry (or water allowed), level enough, high enough, off the lanes and the floor's places.
    auto patch=[&](int x,int y,int r,int headroom,bool water,bool lanes)->bool{
        int lo=999,hi=-999;
        for(int dy=-r;dy<=r;++dy)for(int dx=-r;dx<=r;++dx) {
            if(dx*dx+dy*dy>r*r)continue;
            const int X=x+dx,Y=y+dy;
            if(!G.inside(X,Y) || X<=G.x0+3 || Y<=G.y0+3 || X>=G.x0+W-4 || Y>=G.y0+H-4)return false;
            const auto &c=G.at(X,Y);
            if(!(c.flags&Open) || c.under!=-128 || reserved(G,X,Y))return false;
            if(!water && (c.flags&Wet))return false;
            if(!lanes && lane(G,X,Y))return false;
            if(!before[std::size_t((Y-G.y0)*W+(X-G.x0))] && !(c.flags&Wet))return false;
            if(c.roof-c.ground<headroom)return false;
            if(!(c.flags&Wet)){lo=std::min(lo,int(c.ground));hi=std::max(hi,int(c.ground));}
        }
        return hi-lo<=6;
    };
    // The direction (rot) whose back (-v) meets rock within reach of (x,y); -1 none.
    auto wallBehind=[&](int x,int y,int reach)->int{
        int best=-1,bestD=999;
        for(int rot=0;rot<4;++rot) {
            const int bx=rot==0?0:rot==1?1:rot==2?0:-1,by=rot==0?-1:rot==1?0:rot==2?1:0;   // -v in the floor's frame
            for(int d=1;d<=reach;++d){const auto &c=G.at(x+bx*d,y+by*d);if(!(c.flags&Open)){if(d<bestD){bestD=d;best=rot;}break;}}
        }
        return best;
    };
    struct Undo {std::vector<std::pair<int,Cell>> cells;std::vector<std::pair<int,unsigned char>> art;std::size_t marks,spots,voxels,fixtures;};
    auto snapshot=[&](int x,int y,int r,Undo &u){
        u.cells.clear();u.art.clear();
        const int R=r+8;
        for(int dy=-R;dy<=R;++dy)for(int dx=-R;dx<=R;++dx){const int X=x+dx,Y=y+dy;if(!G.inside(X,Y))continue;
            const int i=(Y-G.y0)*W+(X-G.x0);u.cells.push_back({i,G.cells[std::size_t(i)]});u.art.push_back({i,G.art[std::size_t(i)]});}
        u.marks=G.marks.size();u.spots=G.spots.size();u.voxels=G.poiVoxels.size();u.fixtures=G.poiFixtures.size();
    };
    auto restore=[&](const Undo &u,const std::vector<Mark> &marks,const std::vector<Spot> &spots,bool marksMoved){
        for(const auto &c:u.cells)G.cells[std::size_t(c.first)]=c.second;
        for(const auto &a:u.art)G.art[std::size_t(a.first)]=a.second;
        G.marks=marks;G.spots=spots;G.poiVoxels.resize(u.voxels);G.poiFixtures.resize(u.fixtures);
        if(marksMoved)retile(G);
    };
    auto tryAt=[&](const Def &d,int defIndex,int x,int y,int r,int rot,int regionIndex,bool whole,int groundHint=-999)->bool{
        Undo u;snapshot(x,y,r,u);
        const std::vector<Mark> oldMarks=G.marks;const std::vector<Spot> oldSpots=G.spots;
        bool cut=false;
        // The site's own ground: what stood there goes (a whole region also loses its hoard, nest and posts).
        {
            std::vector<Mark> kept;kept.reserve(G.marks.size());
            for(const auto &m:G.marks){const int rr=r+2+m.radius;
                if(districts::square(m.x-x,m.y-y)<=rr*rr && m.kind!=Fire && m.kind!=Stall && m.kind!=LampPost && m.kind!=Tent)continue;
                kept.push_back(m);}
            if(kept.size()!=G.marks.size()){G.marks.swap(kept);cut=true;}
            std::vector<Spot> spots;spots.reserve(G.spots.size());
            for(const auto &q:G.spots){
                const bool in=districts::square(q.x-x,q.y-y)<=(r+2)*(r+2);
                if(in && (q.kind==Cache || q.kind==Nest || q.kind==Lode || (whole && q.kind==Post)))continue;
                spots.push_back(q);}
            G.spots.swap(spots);
        }
        PoiSite site;site.x=short(x);site.y=short(y);site.r=short(r);site.def=static_cast<unsigned char>(defIndex);site.size=d.size;
        site.region=short(regionIndex);site.angle=float(rot)*1.5708f;
        Build b{G,p,D};
        b.site=int(G.pois.size());b.cx=x;b.cy=y;b.rot=rot;b.r=r;b.floor=p.depth;b.look=G.look;b.region=whole;
        b.seed=caverns::hash(p.seed^0x9017u,x,y)^unsigned(defIndex)*0x85ebca6bu;
        b.g0=groundHint>-999?groundHint:b.middle(std::min(r,whole?r/3:r));
        b.wall=-(r+6);
        for(int d=1;d<=r+6;++d)if(!b.open(0,-d)){b.wall=-d;break;}
        site.ground=static_cast<signed char>(b.g0);
        G.pois.push_back(site);
        const std::size_t marksBefore=G.marks.size();
        d.build(b);
        // 2.2.225 (the player: a chest stood on a single one-block pillar in a pool, wider than its footing): each chest
        // the site placed stands on footing at least as wide as itself. Under its 3x3 the block below it is the
        // site's own (a table, a step, a clam) or the floor's; when fewer than six of those nine are solid, every
        // open cell that lacks one (and holds no built voxel there) is brought up to it and dried, a plinth of the
        // floor's own rock.
        for(std::size_t k=u.fixtures;k<G.poiFixtures.size();++k) {
            const auto f=G.poiFixtures[k];
            if(f.kind!=FixChest)continue;
            const int top=int(f.z)-1;
            auto built=[&](int i)->int{   // the site's last voxel at (i,top): 1 solid, 0 dug or water, -1 none
                int s=-1;
                for(std::size_t v=u.voxels;v<G.poiVoxels.size();++v){const auto &q=G.poiVoxels[v];
                    if(q.cell==i && q.h==top){const int t=q.type&0x7f;s=(t==Air || t==Water)?0:1;}}
                return s;
            };
            int solid=0,lift[9],lifts=0;
            for(int dy=-1;dy<=1;++dy)for(int dx=-1;dx<=1;++dx) {
                const int X=f.x+dx,Y=f.y+dy;
                if(!G.inside(X,Y))continue;
                const int i=(Y-G.y0)*W+(X-G.x0);
                const int s=built(i);
                const auto &c=G.cells[std::size_t(i)];
                if(s==1 || (s<0 && (!(c.flags&Open) || c.ground>=top))){++solid;continue;}
                if(s<0 && (c.flags&Open) && !(c.flags&Kept) && c.under==-128 && top-c.ground<=6 && c.roof-top>=4)lift[lifts++]=i;
            }
            if(solid>=6)continue;
            for(int j=0;j<lifts;++j) {
                auto &c=G.cells[std::size_t(lift[j])];
                c.ground=static_cast<signed char>(top);
                if(c.water!=-128 && c.water<=c.ground+1){c.water=-128;c.flags&=static_cast<unsigned char>(~(Wet|Shore));}
            }
        }
        const bool marksMoved=cut || G.marks.size()!=marksBefore;
        if(marksMoved)retile(G);   // piece() (the walk proof's footAt) reads the marks through the tiles
        // Prove the floor: every cell reachable before outside the site still is; the arena too; its open chests too.
        std::vector<PoiVoxel> own(G.poiVoxels.begin()+std::ptrdiff_t(u.voxels),G.poiVoxels.end());
        std::stable_sort(own.begin(),own.end(),[](const PoiVoxel &a,const PoiVoxel &b){return a.cell<b.cell;});
        std::vector<short> trial(foot);
        const int R=r+8;
        for(int dy=-R;dy<=R;++dy)for(int dx=-R;dx<=R;++dx){const int X=x+dx,Y=y+dy;if(!G.inside(X,Y))continue;
            const int i=(Y-G.y0)*W+(X-G.x0);
            const auto lo=std::lower_bound(own.begin(),own.end(),i,[](const PoiVoxel &q,int c){return q.cell<c;});
            auto hi=lo;while(hi!=own.end() && hi->cell==i)++hi;
            trial[std::size_t(i)]=lo==hi?footAt(G,i):footAt(G,i,&*lo,&*lo+(hi-lo));}
        flood(G,trial,start,after);
        bool ok=!b.refused && (after[std::size_t(lairCell)] || !before[std::size_t(lairCell)]);
        for(int i=0;i<N && ok;++i) {
            if(!before[std::size_t(i)] || after[std::size_t(i)])continue;
            const int X=G.x0+i%W,Y=G.y0+i/W;
            if(districts::square(X-x,Y-y)>(r+3)*(r+3))ok=false;   // a cut outside the site
        }
        for(std::size_t f=u.fixtures;f<G.poiFixtures.size() && ok;++f) {
            const auto &q=G.poiFixtures[f];
            if(q.kind==FixChest && (q.slot&(Locked|KeyLocked|Climb)))continue;
            bool reached=false;
            for(int dy=-2;dy<=2 && !reached;++dy)for(int dx=-2;dx<=2 && !reached;++dx){const int X=q.x+dx,Y=q.y+dy;
                if(G.inside(X,Y) && after[std::size_t((Y-G.y0)*W+(X-G.x0))])reached=true;}
            // a fixture behind a seam (a bomb opens the way) counts as reachable once that seam is gone
            if(!reached){
                for(int dy=-12;dy<=12 && !reached;++dy)for(int dx=-12;dx<=12 && !reached;++dx){const int X=q.x+dx,Y=q.y+dy;
                    if(G.inside(X,Y) && (G.art[std::size_t((Y-G.y0)*W+(X-G.x0))]&ArtSeal))reached=true;}
            }
            if(!reached)ok=false;
        }
        if(!ok){POI_WHY(3);restore(u,oldMarks,oldSpots,marksMoved);G.pois.pop_back();return false;}
        for(int dy=-R;dy<=R;++dy)for(int dx=-R;dx<=R;++dx){const int X=x+dx,Y=y+dy;if(!G.inside(X,Y))continue;
            const int i=(Y-G.y0)*W+(X-G.x0);foot[std::size_t(i)]=trial[std::size_t(i)];}
        before.swap(after);
        return true;
    };
    for(int size=Large;size<=Secret;++size) {
        int made=0;
        // Patch 712: a linked floor that wants more than its set holds deals its plain scenes a second time (never a
        // puzzle, a whole region or one of the common places twice), each at a new spot.
        const int rounds=G.linked && size!=Large?2:1;
        for(int round=0;round<rounds;++round)
        for(const auto &pick:picks[size]) {
            if(made>=want[size] || G.pois.size()>=(size==Secret?std::size_t(32):most))break;   // 32: DungeonPoi's sites
            const Def &d=set.defs[pick.def];
            if(round>0 && (d.puzzle.kind!=PuzzleNone || d.fit==FitRegion || std::strncmp(d.key,"common.",7)==0))continue;
            bool placed=false;
            if(d.fit==FitRegion) {
                // Side regions first (never one holding a camp), then the territories on the way (not the entry, the
                // rest stops, the landmark or the arena).
                std::vector<std::pair<unsigned,int>> order;
                for(std::size_t k=0;k<G.regions.size();++k) {
                    const auto &rg=G.regions[k];
                    if(rg.r<d.radius)continue;
                    const bool side=rg.parent>=0;
                    if(!side && rg.role!=0)continue;   // RoleTerritory
                    bool camp=false;for(int c=0;c<G.camps;++c)if(districts::square(G.camp[c].x-rg.x,G.camp[c].y-rg.y)<(rg.r+20)*(rg.r+20))camp=true;
                    if(camp || !clearOf(rg.x,rg.y,rg.r-8))continue;
                    order.push_back({(side?0u:1u<<30)+caverns::hash(s,int(k),pick.def)%100000u,int(k)});
                }
                std::sort(order.begin(),order.end());
                for(const auto &o:order) {
                    const auto &rg=G.regions[std::size_t(o.second)];
                    int x=rg.x,y=rg.y;
                    if(!(G.at(x,y).flags&Open)) {
                        bool found=false;
                        for(int rad=1;rad<rg.r/2 && !found;++rad)for(int a=0;a<16 && !found;++a){
                            const int X=x+int(std::lround(std::cos(a*.3927f)*rad)),Y=y+int(std::lround(std::sin(a*.3927f)*rad));
                            if(G.at(X,Y).flags&Open){x=X;y=Y;found=true;}}
                        if(!found)continue;
                    }
                    if(tryAt(d,pick.def,x,y,int(rg.r),facing(x,y,o.second),o.second,true)){placed=true;break;}
                }
            } else {
                const int r=std::max<int>(3,d.radius);
                for(int t=0;t<160 && !placed;++t) {
                    const unsigned h=caverns::hash(s^0x3311u^unsigned(round)*0x7f4a7c15u,pick.def*131+t,G.look);
                    const int k=int(h%unsigned(G.regions.size()));
                    const auto &rg=G.regions[std::size_t(k)];
                    if(rg.role==4)continue;   // RoleArena
                    const float a=float((h>>8)%628u)*.01f;
                    float reach=float(rg.r)-float(r)-2.f;
                    if(d.fit==FitNook)reach=float(rg.r)*1.2f+float(r)+6.f;   // from out in the rock
                    if(reach<0.f)continue;
                    const float dist=d.fit==FitNook?reach:reach*std::sqrt(float((h>>18)%1000u)/1000.f);
                    int x=rg.x+int(std::lround(std::cos(a)*dist)),y=rg.y+int(std::lround(std::sin(a)*dist));
                    if(d.fit!=FitNook && !clearOf(x,y,r)){POI_WHY(0);continue;}
                    int rot=facing(x,y,k);
                    if(d.fit==FitNook) {
                        // Walk in from the rock toward the region's middle to its floor's edge: the room lies behind it.
                        if(!G.inside(x,y) || (G.at(x,y).flags&Open)){POI_WHY(1);continue;}
                        const float ux=float(rg.x-x),uy=float(rg.y-y),len=std::max(1.f,std::hypot(ux,uy));
                        int mx=x,my=y;bool edge=false;
                        for(int step=0;step<int(len) && !edge;++step){mx=x+int(std::lround(ux/len*step));my=y+int(std::lround(uy/len*step));
                            if(G.at(mx,my).flags&Open)edge=true;}
                        if(!edge)continue;
                        // the room's middle r+1 back from that edge, all rock round it but the band at its mouth (the
                        // floor's own edge runs there)
                        x=mx-int(std::lround(ux/len*float(r+1)));y=my-int(std::lround(uy/len*float(r+1)));
                        if(!clearOf(x,y,r)){POI_WHY(0);continue;}
                        rot=std::fabs(ux)>std::fabs(uy)?(ux>0.f?3:1):(uy>0.f?0:2);
                        bool rock=true;
                        for(int dy=-r-2;dy<=r+2 && rock;++dy)for(int dx=-r-2;dx<=r+2 && rock;++dx){
                            const int X=x+dx,Y=y+dy;if(!G.inside(X,Y) || X<=G.x0+4 || Y<=G.y0+4 || X>=G.x0+W-5 || Y>=G.y0+H-5){rock=false;break;}
                            if(dx*dx+dy*dy>(r+2)*(r+2))continue;
                            if((float(dx)*ux+float(dy)*uy)/len>=float(r))continue;   // the mouth's band
                            if((G.at(X,Y).flags&Open) || reserved(G,X,Y))rock=false;
                        }
                        if(!rock)POI_WHY(2);
                        const auto &mouth=G.at(mx,my);
                        if(!rock || (mouth.flags&Wet) || reserved(G,mx,my) || !before[std::size_t((my-G.y0)*W+(mx-G.x0))] ||
                           mouth.roof-mouth.ground<d.headroom)continue;
                        if(d.size==Secret) {
                            // Patch 754: a hidden pocket takes nothing that already stands on the floor by its mouth
                            // (tryAt clears a site's own ground), so every mark and spot of a floor keeps its place.
                            bool stands=false;
                            for(const auto &m:G.marks){const int rr=r+2+m.radius;if(districts::square(m.x-x,m.y-y)<=rr*rr){stands=true;break;}}
                            for(const auto &q:G.spots)if(districts::square(q.x-x,q.y-y)<=(r+2)*(r+2)){stands=true;break;}
                            if(stands)continue;
                        }
                        // the builder digs from the mouth's ground
                        if(tryAt(d,pick.def,x,y,r,rot,k,false,mouth.ground))placed=true;
                        continue;
                    }
                    const bool water=d.fit==FitWater;
                    if(!patch(x,y,r,d.headroom,false,false)){POI_WHY(1);continue;}
                    if(d.fit==FitWall) {
                        const int w=wallBehind(x,y,r+4);
                        if(w<0){POI_WHY(2);continue;}
                        rot=w;
                    } else if(water) {
                        // the nearest water within r+8: the front faces it
                        int best=-1,bd=1<<30;
                        for(int dy=-r-8;dy<=r+8;++dy)for(int dx=-r-8;dx<=r+8;++dx){
                            if(!(G.at(x+dx,y+dy).flags&Wet))continue;const int dd=dx*dx+dy*dy;if(dd<bd){bd=dd;best=(std::abs(dx)>std::abs(dy))?(dx>0?3:1):(dy>0?0:2);}}
                        if(best>=0)rot=best;
                    }
                    if(tryAt(d,pick.def,x,y,r,rot,regionOf(x,y),false))placed=true;
                }
            }
            if(placed)++made;
        }
    }
    if(G.pois.empty())return;
    std::stable_sort(G.poiVoxels.begin(),G.poiVoxels.end(),[](const PoiVoxel &a,const PoiVoxel &b){return a.cell<b.cell || (a.cell==b.cell && a.h<b.h);});
    // the last word on a voxel wins (a builder may overwrite its own)
    {
        std::vector<PoiVoxel> unique;unique.reserve(G.poiVoxels.size());
        for(const auto &q:G.poiVoxels){if(!unique.empty() && unique.back().cell==q.cell && unique.back().h==q.h)unique.back()=q;else unique.push_back(q);}
        G.poiVoxels.swap(unique);
    }
}
// The voxels the painter draws over a column: [first, last) of G.poiVoxels for the cell.
inline std::pair<const PoiVoxel*,const PoiVoxel*> voxelsAt(const Grid &G,int x,int y) {
    if(G.poiVoxels.empty() || !G.inside(x,y))return {nullptr,nullptr};
    const int cell=(y-G.y0)*G.w+(x-G.x0);
    const auto lo=std::lower_bound(G.poiVoxels.begin(),G.poiVoxels.end(),cell,[](const PoiVoxel &q,int c){return q.cell<c;});
    auto hi=lo;while(hi!=G.poiVoxels.end() && hi->cell==cell)++hi;
    if(lo==hi)return {nullptr,nullptr};
    return {&*lo,&*lo+(hi-lo)};
}
}   // namespace poi
#include "cube/CavernCracks.inl"   // patch 754: cracked walls (a shortcut through thin rock, the chips at a wall's foot)
inline void stampPois(Grid &G,const Plan &p){G.poiForce=poiForced();poi::stamp(G,p);crackShortcut(G,p);crackSpalls(G);}
