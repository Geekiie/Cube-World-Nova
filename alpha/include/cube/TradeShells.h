#pragma once
// 2.2.8 (revision 7, the player: "a blacksmith building is just another generic building. An inn is
// just another generic building ... Each building should be entirely unique depending on its
// purpose so it looks like intentional design"). Every trade has its own architectural family:
// footprint use, massing, storeys, roof form, wall materials, openings, chimneys and porches,
// varied within the family by town tier, regional building habit and the lot's seed.
//
//   Smithy      open-fronted workshop under a heavy timber (stone in cities) frame, low sooted
//               roof, big stone stack over the hearth, quench trough, coal bin, flagged apron
//   Inn         two-three storey hall, stone or timber ground floor, half-timbered upper floors
//               with rows of warm amber windows, hipped or mansard roof with dormers, long
//               covered porch across the front, tall chimneys, stable yard behind
//   Alchemist   crooked jettied house leaning off a round stone corner tower with a conical
//               copper cap, coloured-glass windows, bottles on the sill, slate roof, tall stack
//               (coloured smoke, WollayResidents), herb garden behind
//   Herbalist   low thatched cottage, gable to the street, ivy and moss, drying racks, attic
//               beams hung with bundles, cold frame and beds behind
//   Store       broad shopfront with display windows and a striped awning, living floor above;
//               gabled with a front pediment in towns, flat roof behind a stepped false front
//               in cities, seats and dry country
//   Barn        farm stall: painted plank barn with a gambrel roof, big doors and a hay loft
//               door with hoist, hooped silo with a copper dome, paddock behind
//   Tailor      tall narrow core over a wide shop floor with pentice roofs, steep gable to the
//               street, upper bay window, long dyed banners, drying line behind
//   Jeweller    coursed-stone townhouse, columned portico, barred windows, flat roof behind a
//               balustrade with corner finials and a small copper cupola
//   TimberYard  open lean-to shed falling to the street, slatted plank walls, log stacks
//   Stable      long low building with stall half-doors, front cross gable, end hay lofts,
//               paddock behind (the trading stable lot and the ward stable)
//   Townhouse   city and seat homes: dressed stone ground storey, framed upper storey, stack
//   Farmhouse   farmland homes: thatch, plank walls on a stone sill, gable stack
// The ward quarter's own inn, forge and stable take the Inn, Smithy and Stable families.
//
// Shared interior layout (agreed with the shops/interiors pass, TradeFronts.h counterRow): every
// ground floor keeps its whole room clear, x -w+1..w-1, y -d+1..d-1 (house frame: x along the
// front, y toward the street, front wall y==d), from z1 to its ceiling (6 or more), with the
// door ax<=2 z1..4 or 5 open in the front wall, the counter across the room at y==d-3 and the
// keeper at y==d-4. The only solid things a shell puts in the room are: the smithy hearth (2x2,
// back-left corner) and its quench trough (x w-3..w-1, y d-1, z1), the barn silo (round, back-left
// corner, radius 2 about (-w+2,-d+2)) and its loft floor (z7 over y<=0), and the inn's upper floor
// boards. Display walls are the back wall (y==-d+1) and the side walls.
#include "cube/TradeFronts.h"
#include <algorithm>
#include <cmath>

namespace cube::wollay::shells {
using M=WardMaterial;
enum class Family { None=-1, Smithy, Inn, Alchemist, Herbal, Store, Barn, Tailor, Jeweller, TimberYard, Stable, Townhouse, Farmhouse, Home };

inline unsigned voxelHash(int x,int y,int z,unsigned seed) {
    unsigned h=seed^(unsigned(x+64)*0x9E3779B1u)^(unsigned(y+64)*0x85EBCA77u)^(unsigned(z+8)*0xC2B2AE3Du);
    h^=h>>15;h*=0x2C1B3C6Du;h^=h>>12;
    return h;
}

inline Family family(const TownPlan &town,const WardHouse &h) {
    using namespace settlement;
    if(!organic::active(town)) return Family::None;
    switch(h.shop) {
    case Weaponsmith: case Armourer: return Family::Smithy;
    case Innhouse: return Family::Inn;
    case Apothecary: return Family::Alchemist;
    case settlement::Herbalist: return Family::Herbal;
    case Grocer: return Family::Store;
    case FarmStall: return Family::Barn;
    case settlement::Tailor: return Family::Tailor;
    case settlement::Jeweller: case settlement::Identifier: return Family::Jeweller; // 2.2.17: the identifier's house too
    case Materials: return Family::TimberYard;
    default: break;
    }
    if(h.shop<0 && h.board==trade::StableBoard) return Family::Stable;
    if(h.shop<0 && h.board<0 && h.kind==WardBuilding::Cottage) {
        const Tier tier=tierOf(town);
        if(tier>=CityTier) return Family::Townhouse;
        // organic::lotDistrict's farmland rule: outer lots of a hamlet or village.
        const int reach=(std::max)(magnitude(h.u),magnitude(h.v));
        if(tier<=VillageTier && reach>town.extent*3/5) return Family::Farmhouse;
    }
    // 2.2.9: every other home (cottages, bakeries, stable-lot homes) is one clean shell too.
    if(h.shop<0 && (h.kind==WardBuilding::Cottage || h.kind==WardBuilding::Bakery || h.kind==WardBuilding::Stable))
        return Family::Home;
    return Family::None;
}
inline Family wardFamily(const TownPlan &town,const WardHouse &h) {
    if(!organic::active(town)) return Family::None;
    switch(h.kind) {
    case WardBuilding::Inn: return Family::Inn;
    case WardBuilding::Forge: return Family::Smithy;
    case WardBuilding::Stable: return Family::Stable;
    default: return Family::None;
    }
}
// Ward cells that are not the building's (sign brackets, the stove and desk cores, the stable's
// fence rail) keep what wardVoxel gave them.
inline bool wardFixture(WardPoint p,int z) {
    if((p.u==49 || p.u==81) && p.v==36 && z==6) return true;
    if(z==1 && p.u==35 && (p.v==44 || p.v==49)) return true;
    if(p.v==38 && p.u>=89 && p.u<=94 && (z==2 || (z==1 && p.u%3==0))) return true;
    return false;
}
// The side the alchemist's upper storey leans toward (its tower stands on the other side and its
// stack on this one; WollayResidents puffs coloured smoke from there).
inline int lean(unsigned lot) { return (lot>>3)&1u ? 1 : -1; }
inline WardPoint alchemistStack(const WardHouse &h,unsigned lot) {
    return {h.u+lean(lot)*(h.halfU-2),h.v-h.front*(h.halfV+1)};
}
constexpr int AlchemistStackTop=20;

// Storeys (lowEaves, eaves) the builder gives each family, which also place the trade's board
// (TradeFronts.h boardTop: lowEaves+3, or eaves-1 for one storey).
inline void storeys(Family f,WardHouse &h) {
    switch(f) {
    // 2.2.9 (the player: "Shop interiors are really small with short ceilings"): every shop room is two
    // blocks taller (ground storeys 8, smithy and timber shed walls 10 and 9, herbalist and stable
    // walls 7), so Alpha's camera sees the whole room from the door.
    case Family::Smithy: h.lowEaves=0;h.eaves=10; break;
    case Family::Inn: h.lowEaves=8;h.eaves=16; break;
    case Family::Alchemist: h.lowEaves=8;h.eaves=13; break;
    case Family::Herbal: h.lowEaves=0;h.eaves=9; break;
    case Family::Store: h.lowEaves=8;h.eaves=13; break;
    case Family::Barn: h.lowEaves=6;h.eaves=12; break;
    case Family::Tailor: h.lowEaves=8;h.eaves=15; break;
    case Family::Jeweller: h.lowEaves=8;h.eaves=13; break;
    case Family::TimberYard: h.lowEaves=0;h.eaves=10; break;
    case Family::Stable: h.lowEaves=0;h.eaves=9; break;
    default: break;
    }
}

// ---- Massing: a box of walls under a roof, in the house frame ---------------------------
enum class Roof { GableX, GableY, Hip, Mansard, GambrelY, Shed, Flat };
struct Box {
    int x0,x1,y0,y1,e; Roof roof; int pitch; M wall,top,edge; int cap=21,thick=0;
};
enum class Part { Pass, Floor, Wall, Inside, RoofTile };
struct Hit { Part part=Part::Pass; M m=M::Air; int bottom=0; bool ridge=false; int dx=0,dy=0; };
inline int runOf(const Box &b,int dx,int dy,int y,int &maxRun) {
    const int mx=(b.x1-b.x0)/2+1,my=(b.y1-b.y0)/2+1;
    switch(b.roof) {
    case Roof::GableX: maxRun=my; return dy;
    case Roof::GableY: case Roof::GambrelY: maxRun=mx; return dx;
    case Roof::Shed: maxRun=b.y1-b.y0+2; return b.y1+1-y;
    case Roof::Flat: maxRun=0; return 0;
    default: maxRun=(std::min)(mx,my); return (std::min)(dx,dy);
    }
}
inline int riseOf(const Box &b,int run,int &thick) {
    const int plain=(std::max)(1,(b.pitch+1)/2);
    thick=b.thick?b.thick:plain;
    if(b.roof==Roof::Mansard || b.roof==Roof::GambrelY) {
        if(run<=2) { if(!b.thick && run>0) thick=3; return run*3; }
        return 6+(run-2)*b.pitch/2;
    }
    return run*b.pitch/2;
}
// The roof surface over a column (inside the box or its one-block overhang), or -1.
inline int roofTop(const Box &b,int x,int y) {
    if(x<b.x0-1 || x>b.x1+1 || y<b.y0-1 || y>b.y1+1) return -1;
    const int dx=(std::min)(x-b.x0,b.x1-x)+1,dy=(std::min)(y-b.y0,b.y1-y)+1;
    int maxRun,thick;
    const int run=(std::min)(runOf(b,dx,dy,y,maxRun),(std::max)(maxRun,0));
    return (std::min)(b.e+1+riseOf(b,run,thick),b.cap);
}
inline Hit hit(const Box &b,int x,int y,int z) {
    Hit r;
    if(x<b.x0-1 || x>b.x1+1 || y<b.y0-1 || y>b.y1+1) return r;
    const int dx=(std::min)(x-b.x0,b.x1-x)+1,dy=(std::min)(y-b.y0,b.y1-y)+1;
    r.dx=dx;r.dy=dy;
    const bool foot=dx>=1 && dy>=1,wall=foot && (dx==1 || dy==1);
    if(z==0) { if(foot) r.part=Part::Floor; return r; }
    int maxRun,thick;
    int run=runOf(b,dx,dy,y,maxRun);
    if(run>maxRun && maxRun>0) run=maxRun;
    const int full=b.e+1+riseOf(b,run,thick),h=(std::min)(full,b.cap);
    if(z>h) return r;
    r.ridge=(maxRun>0 && run>=maxRun) || full>=b.cap;
    if(z>h-thick) {
        r.part=Part::RoofTile;
        // 2.2.9: hips keep their edge course only where the pitch is steep enough for the diagonal to
        // read as a line; on a shallow hip it zig-zagged across the slopes.
        r.m=(run==0 || r.ridge || (b.roof==Roof::Hip && dx==dy && b.pitch>=2) || (b.roof==Roof::Mansard && run==2)) ? b.edge : b.top;
        return r;
    }
    if(!foot) return r;
    r.bottom=h-thick;
    if(wall) { r.part=Part::Wall; r.m=b.wall; return r; }
    r.part=Part::Inside;
    return r;
}

struct C {
    int x,y,ax,ay,w,d,z; unsigned seed; settlement::Tier tier; Biome land; bool ward;
    int quarter=0;      // patch 711: the house's ward of a wide capital (organic::Ward), 0 elsewhere
};
inline bool dryLand(const C &c) { return c.land==Savanna; }
inline bool dampLand(const C &c) { return c.land==Swamp; }
inline bool ashLand(const C &c) { return c.land==DeadLands; }
// 2.2.9: coursed, not speckled. One block in five was a random weathered stone, which read from
// the street as holes and patches knocked out of the walls; now every fourth course is weathered.
inline M rubble(const C &c) { return (c.z%4)==3 ? M::WeatheredStone : M::Stone; }

// ---- Smithy ------------------------------------------------------------------------------
// The solid timber rail is separate from the building wall, so the
// automatic window pass leaves the ventilated bay open.
inline bool smithRail(int ax,int y,int z,int w,int d) {
    return z==2 && ax==w && y>=0 && y<d;
}
inline M smithy(const C &c) {
    const int x=c.x,y=c.y,z=c.z,ax=c.ax,w=c.w,d=c.d;
    const int e=c.ward ? 8 : 10;      // 2.2.9: the street forge's bay stands two blocks taller
    const bool stone=c.tier>=settlement::CityTier || ashLand(c);
    // The hearth and its stack: the street forge's back-left corner (where its keeper's smoke
    // rises, WollayResidents), the ward forge's back-right hearth under its old flue.
    const int hx0=c.ward?5:-w+1,hx1=c.ward?7:-w+2,hy0=c.ward?-9:-d+1,hy1=c.ward?-7:-d+2;
    const int stackTop=c.ward?13:(std::min)(21,16+d/2);
    const Box main{-w,w,-d,d,e,Roof::GableX,!c.ward && ((c.seed>>5)&1u)?2:1,M::Stone,M::Soot,M::Ash};
    const bool inStack=x>=hx0 && x<=hx1 && y>=hy0 && y<=hy1;
    if(inStack && z>=1) {
        if(z>stackTop) return M::Air;
        const int roof=roofTop(main,x,y);
        if(c.ward && x==6 && y==-8 && z>roof) return M::Air;             // the open flue
        if(c.ward) { if(z<=2 && y==hy1) return z==1?M::Ember:M::Ash; }
        else if(z==1) return M::Stone;
        else if(z==2) return x==hx1 && y==hy1 ? M::Ember : M::Ash;
        return z>=stackTop-1 ? M::Soot : z>roof ? M::Stone : M::Chimney;
    }
    const Hit m=hit(main,x,y,z);
    if(m.part==Part::Pass) {
        if(z==0 && y==d+1 && ax<=w+1) return M::Flagstone;               // the apron
        // A coal bin against the side wall.
        if(!c.ward && x==w+1 && y>=-d+1 && y<=-d+3 && (z==1 || (z==2 && y==-d+2))) return y==-d+3 && z==1 ? M::Board : M::Soot;
        return M::Air;
    }
    if(m.part==Part::RoofTile) return m.m;
    if(m.part==Part::Floor) return magnitude(x-(hx0+hx1)/2)<=2 && magnitude(y-(hy0+hy1)/2)<=2 ? M::Ash : M::Flagstone;
    if(m.part==Part::Inside) {
        if(!c.ward && y==d-1 && x>=w-3 && x<=w-1 && z==1) return x==w-2 ? M::GlassBlue : M::Stone; // quench trough
        return M::Air;
    }
    const bool front=y==d,side=ax==w;
    const M pier=stone ? ((z&1)?M::Limestone:M::Stone) : M::DarkWood;
    if(front) {
        // One wide working bay under a doubled lintel between corner piers and one mid post.
        if(z>=e-1 && z<=e) return M::DarkWood;
        if(z>e) return (z==e+1 || x==0) ? M::DarkWood : stone ? M::Stone : M::Board;
        if(ax==w && z>=2) return M::DarkWood;
        if(ax==w || ax==w/2+1) return z==1 && !stone ? M::Stone : pier;
        // 2.2.16 (the player: houses and shop buildings need doors): a door in the middle under an oak
        // lintel between jambs (HouseDoors.h hangs it), and the rest of the bay a low stone wall
        // with the framing open above it for the forge's heat, as the front of each side wall.
        if(ax<=1) return z<=5 ? M::Air : z==6 ? M::DarkWood : stone ? M::Stone : M::Board;
        if(ax==2) return z<=6 ? pier : stone ? M::Stone : M::Board;
        if(z<=2) return M::Stone;
        return M::Air;
    }
    if(side && y>=0) {
        // The working half vents the forge. Frame one broad opening per side,
        // with a single central support on long spans and short knee braces.
        if(z>e) return z==e+1 ? M::DarkWood : stone ? M::Stone : M::Board;
        if(z==1) return M::Stone;
        if(smithRail(ax,y,z,w,d) || z>=e-1 || y==0 || (d>=10 && y==d/2))return M::DarkWood;
        if(d>=7 && z==e-2 && (y==1 || y==d-1))return M::Wood;
        return M::Air;
    }
    // The enclosed back: rubble stone, sooted above the hearth and along the top courses.
    if(side && z>e) return z==e+1 ? M::DarkWood : M::Soot;
    const bool nearHearth=magnitude(x-(hx0+hx1)/2)<=3 && y<=hy1+1;
    // Patch 758 (the player, 2026-12-12: "A side of the blacksmith building doesn't have windows"): the enclosed back
    // half of each side wall was blind rubble. It now has small lights, two columns wide between piers, three
    // courses tall on a stone sill, away from the corner, the front half's pier and the hearth's sooted stack.
    if(side && y<=-2 && y>=-d+2 && ((-y-2)%3)!=2 && z>=3 && z<=5 && z<e-1 && !nearHearth) return M::Air;
    if(z>=e-1 || (nearHearth && z>=3)) return M::Soot;
    if(y==-d && z>=3 && z<=4 && magnitude(ax-w/2)<=0 && !nearHearth) return M::Air;  // two small back lights
    if(stone && ax==w && y==-d) return (z&1)?M::Limestone:M::Stone;
    return rubble(c);
}

// ---- Inn ---------------------------------------------------------------------------------
inline M inn(const C &c) {
    const int x=c.x,y=c.y,z=c.z,ax=c.ax,ay=c.ay,w=c.w,d=c.d;
    const int f1=c.ward?9:8,f2=c.ward?-1:12,e=c.ward?14:16;   // 2.2.9: street inn storeys 8/12/16
    const Roof form=!c.ward && c.tier>=settlement::SeatTier ? Roof::Mansard : Roof::Hip;
    const Box main{-w,w,-d,d,e,form,1,M::Plaster,M::Roof,M::TileEdge};
    const int porchTop=c.ward?7:f1;
    // Chimneys: the ward hall's hearth stack (back right) and gable stack (left); the street
    // inn's stacks against its side walls.
    if(c.ward) {
        if(magnitude(x-9)<=1 && magnitude(y+8)<=1 && z>=1) {
            const int roof=roofTop(main,x,y);
            if(z>19) return M::Air;
            if(z<=2 && y==-7) return z==1?M::Ember:M::Ash;
            if(x==9 && y==-8 && z>roof) return M::Air;
            return z>=18 ? M::Ash : z>roof ? M::Stone : M::Chimney;
        }
        if(x==-(w+1) && (y==0 || y==-1) && z>=1 && z<=20) return z==20 ? M::Ash : (z%5==0 ? M::Limestone : M::Stone);
    } else {
        const int sides=(c.seed>>7)&1u ? 2 : 1;
        if(ax==w+1 && (sides==2 || x>0) && (y==0 || y==-1) && z>=1 && z<=20) return z==20 ? M::Ash : (z%5==0 ? M::Limestone : M::Stone);
    }
    // The long porch across the front: posts, a beam and a tiled roof over a flagged floor.
    if(y==d+1) {
        if(z==0) return ax<=w+1 ? M::Flagstone : M::Air;
        if(ax<=w+1 && z==porchTop) return ax==w+1 ? M::TileEdge : M::Roof;
        const bool post=ax>=4 && ax<=w && ((ax-4)%4==0 || ax==w);
        if(post && z<porchTop) return M::DarkWood;
        if(ax>=3 && ax<=w && z==porchTop-1) return M::DarkWood;
        if(z<porchTop) return M::Air;
    }
    // Dormers on the front slope.
    if(z>e) {
        const int dxo=w/2+1;
        for(int s:{-1,1}) {
            const Box dormer{s*dxo-1,s*dxo+1,d-3,d,e,Roof::GableY,2,M::Plaster,M::Roof,M::TileEdge};
            const Hit h=hit(dormer,x,y,z);
            if(h.part==Part::Pass) continue;
            if(h.part==Part::Wall && y==d && x==s*dxo && z>=e+1 && z<=e+2) return M::GlassAmber;
            if(h.part==Part::Wall) return z==e+1 ? M::DarkWood : M::Plaster;
            return h.part==Part::Inside ? M::Air : h.m;
        }
    }
    const Hit m=hit(main,x,y,z);
    switch(m.part) {
    case Part::Pass: return M::Air;
    case Part::RoofTile: return m.m;
    case Part::Floor: return M::Board;
    case Part::Inside: return z==f1 ? M::Board : M::Air;   // 2.2.9: one upper floor, reached by the stair (OrganicFrontage upperFloor)
    default: break;
    }
    const bool front=y==d,sideWall=ax==w;
    const int along=sideWall?ay:ax,span=sideWall?d:w;
    const bool corner=ax==w && ay==d;
    const bool stoneGround=c.ward ? c.tier>=settlement::TownTier : c.tier>=settlement::CityTier || ashLand(c);
    if(z<f1) {
        // The hall storey: the door, tall ground windows (open, with sills) and a stone or
        // framed wall.
        if(front && ax<=2 && z<=5) return M::Air;
        const int w0=c.ward?3:2,w1=c.ward?6:5;
        const bool bay=along>=3 && along<=span-1 && (along%3)!=0 && !(front && ax<=3);
        if(bay && z>=w0 && z<=w1) return M::Air;
        if(bay && z==w0-1) return M::Wood;
        if(z==1) return M::Stone;
        if(corner) return stoneGround ? M::Limestone : M::DarkWood;
        if(stoneGround) return rubble(c);
        return along%3==0 || z==f1-1 ? M::DarkWood : M::Plaster;
    }
    // Upper storeys: half-timbered, a post every third column, warm amber windows between.
    if(z==f1 || z==f2 || corner || z==e) return M::DarkWood;
    if(along%3==0) return M::DarkWood;
    const int floor=z<f2 || f2<0 ? f1 : f2;
    if((z==floor+2 || z==floor+3) && along<span && !(front && ax<=3 && z<=f1+4)) return M::GlassAmber;
    return M::Plaster;
}

// ---- Alchemist ---------------------------------------------------------------------------
inline M glassAt(int k) {
    static const M glass[]={M::GlassRed,M::GlassBlue,M::GlassGreen,M::GlassAmber};
    return glass[(k%4+4)%4];
}
inline M alchemist(const C &c) {
    const int x=c.x,y=c.y,z=c.z,w=c.w,d=c.d;
    const int f1=8,e=13,L=lean(c.seed),ts=-L;   // 2.2.9: storeys 8/13
    // The upper storey and roof lean one column toward L and jetty one over the street.
    const Box ground{-w,w,-d,d,f1,Roof::Flat,1,M::Stone,M::TileEdge,M::TileEdge};
    const Box upper{-w+(L>0?1:-1),w+(L>0?1:-1),-d,d+1,e,Roof::GableY,2,M::Plaster,M::Ink,M::DarkWood};
    // The stack on the leaning side, through the back of the upper storey.
    if(x==L*(w-2) && (y==-d || y==-d-1) && z>=1 && z<=AlchemistStackTop)
        return z>=AlchemistStackTop-1 ? (z==AlchemistStackTop ? M::GlassGreen : M::Brass) : (z%4==0 ? M::Limestone : M::Stone);
    // The round tower at the front corner on the other side.
    const int tx=ts*(w-1),ty=d-2,ddx=x-tx,ddy=y-ty,r2=ddx*ddx+ddy*ddy;
    constexpr int towerTop=16;
    const auto houseAt=[&](int zz)->Hit {
        if(zz>f1) { const Hit u=hit(upper,x,y,zz); if(u.part!=Part::Pass) return u; }
        return hit(ground,x,y,zz);
    };
    // Above the tower's walls: its cone, and the house's own roof wherever the cone is not
    // (2.2.9: the cone's air used to cut a hole into the jettied roof beside it).
    bool towerCell=r2<=10;
    if(towerCell && z>towerTop) {
        const float r=std::sqrt(float(r2));
        const int top=(std::min)(21,23-int(r*1.6f+.5f));
        if(r2==0 && z==21) return M::Brass;
        if(z<=top) return M::Patina;
        towerCell=false;
    }
    if(towerCell) {
        const Hit h=houseAt(z);
        const bool houseInside=h.part==Part::Inside || (h.part==Part::Floor);
        if(z==0) return M::Flagstone;
        if(r2<=4) {
            // The tower room: open into the house below its eaves, its own floor above.
            if(houseInside) return z==f1 ? M::Board : M::Air;
            if(z==f1 || z==towerTop) return M::Board;
            return M::Air;
        }
        if(houseInside && z<=e) return z==f1 ? M::Board : M::Air;
        if(z==towerTop) return M::Limestone;
        if(z==1) return M::Stone;
        if((ddx==0 || ddy==0) && (z==3 || z==4 || z==10 || z==11 || z==14)) return M::GlassGreen;
        return (z%4==2) ? M::Limestone : rubble(c);
    }
    const Hit h=houseAt(z);
    const bool front=y==d;
    // The jetty's beam and the ledge where the house steps back on the other side.
    if(z==f1 && y==d+1 && x>=upper.x0 && x<=upper.x1) return M::DarkWood;
    if(z==f1 && x==(L>0?upper.x1:upper.x0) && magnitude(x)==w+1 && y>=-d && y<=d+1) return M::DarkWood;
    // A green-and-cream awning over the shop window, under the jetty.
    // 2.2.17 (the player: "Windows dont have complete frames on some houses"): the window starts a column
    // further from the door (x 4), so a stone jamb stands between them; it ran into the door before.
    if(y==d+1 && x*L>=4 && x*L<=w-1 && z==f1-1) return (x&1) ? M::Canvas : M::CanvasLight;
    // Bottles in the shop window's sill.
    if(y==d+1 && x*L>=4 && x*L<=w-1 && z>=1 && z<=2) return z==1 ? M::Wood : glassAt(x);
    switch(h.part) {
    case Part::Pass: return M::Air;
    case Part::RoofTile: return h.m;
    case Part::Floor: return M::Flagstone;
    case Part::Inside: return z==f1 ? M::Board : M::Air;
    default: break;
    }
    if(z<=f1) {
        if(front && c.ax<=2 && z<=5) return M::Air;
        if(front && x*L>=4 && x*L<=w-1 && z>=2 && z<=6) return M::Air;          // shop window
        if(magnitude(x)==w && magnitude(y)<=1 && z>=3 && z<=5) return M::GlassAmber;
        if(z==1) return M::Stone;
        return rubble(c);
    }
    // The upper storey: crooked bracing in dark timber, coloured lights.
    const bool sideWall=x==upper.x0 || x==upper.x1;
    const int along=sideWall?y:x;
    if(z==f1+1 || z==e || (sideWall && (y==-d || y==d+1)) || (!sideWall && (x==upper.x0 || x==upper.x1))) return M::DarkWood;
    if(z>e) return along==0 || z==e+1 ? M::DarkWood : M::Plaster;
    // 2.2.9: paired green lights between upright posts (the diagonal bracing and mixed glass read
    // as a checkerboard of random squares from the street).
    if((z==f1+2 || z==f1+3) && (((along%4)+4)%4==1 || ((along%4)+4)%4==2)) return M::GlassGreen;
    if(((along%4)+4)%4==0 && z<e) return M::DarkWood;
    return M::Plaster;
}

// ---- Herbalist ---------------------------------------------------------------------------
inline M herbal(const C &c) {
    const int x=c.x,y=c.y,z=c.z,ax=c.ax,ay=c.ay,w=c.w,d=c.d;
    const Box main{-w,w,-d,d,7,Roof::GableY,2,M::Plaster,M::Thatch,M::ThatchEdge,21,2};   // 2.2.9: walls 7
    const int rs=(c.seed>>9)&1u ? 1 : -1;                // the rack's side of the door
    const unsigned grow=voxelHash(x,y,z,c.seed);
    // A small stack in the back gable.
    if(x==-rs*(w-3) && (y==-d || y==-d-1) && z>=1) {
        const int top=roofTop(main,x,-d)+2;
        if(z<=top) return z==top ? M::Ash : M::Stone;
        return M::Air;
    }
    if(y==d+1) {
        // A drying rack beside the door, bunches hung from its rail.
        if(x*rs>=4 && x*rs<=w) {
            const bool post=x*rs==4 || x*rs==w;
            if(post && z>=1 && z<=3) return M::DarkWood;
            if(z==3) return M::Wood;
            if(z==2 && !post) return (x&1) ? M::HerbDry : M::Herb;
        }
        // A planted window box under the other front window.
        if(x*rs<=-4 && x*rs>=-5 && z==1) return M::Herb;
        // 2.2.9: a thatched canopy over the shop door, on two posts.
        if(ax<=3 && z==6) return ax==3 ? M::ThatchEdge : M::Thatch;
        if(ax==3 && z>=1 && z<=5 && x*rs<4) return M::DarkWood;
    }
    const Hit m=hit(main,x,y,z);
    switch(m.part) {
    case Part::Pass: return M::Air;
    case Part::RoofTile: return m.m;
    case Part::Floor: return M::Board;
    case Part::Inside: return z==8 && (((y%3)+3)%3)==0 ? M::DarkWood : M::Air;       // tie beams
    default: break;
    }
    const bool front=y==d;
    if(front && ax<=2 && z<=5) return M::Air;      // 2.2.9: five high
    if(front && ax<=2 && z==6) return M::DarkWood;
    if(front && ax>=4 && ax<=5 && z>=2 && z<=4) return M::Air;
    // 2.2.17: the loft light one column wide, so the gable's slope cannot cut it to a T.
    if(ay==d && ax==0 && z>=11 && z<=12 && z<m.bottom) return M::Air;                 // loft light
    if(ax==w && magnitude(ay-d/2)<=0 && z>=2 && z<=3) return M::Air;
    if(z==1) return M::WeatheredStone;
    // Ivy climbing the front corners (2.2.9: no longer random blocks all over the walls).
    if(z<=4 && ay>=d-1 && ax>=w-1 && !(ax==w && ay==d) && z<=2+int(voxelHash(x,y,0,c.seed)%3u)) return M::Herb;
    if((ax==w && ay==d) || (z>5 && y==d && x==0)) return M::DarkWood;
    if(dampLand(c)) return M::Board;
    if(ashLand(c)) return rubble(c);
    return M::Plaster;
}

// ---- Store -------------------------------------------------------------------------------
inline M store(const C &c) {
    const int x=c.x,y=c.y,z=c.z,ax=c.ax,ay=c.ay,w=c.w,d=c.d;
    const int f1=8,e=13;   // 2.2.9: storeys 8/13
    const bool flat=c.tier>=settlement::CityTier || dryLand(c);
    const Box main{-w,w,-d,d,e,flat?Roof::Flat:Roof::GableX,1,M::Plaster,flat?M::Flagstone:M::Roof,flat?M::Limestone:M::TileEdge};
    const int cs=(c.seed>>11)&1u ? 1 : -1;
    // A stack on one side wall.
    if(x==cs*(w+1) && (y==-1 || y==-2) && z>=1) {
        const int top=flat ? e+4 : roofTop(main,cs*w,y)+3;
        if(z<=top) return z==top ? M::Ash : M::Stone;
        return M::Air;
    }
    if(y==d+1) {
        // The striped awning over the whole shopfront, a scalloped valance and a flagged step.
        if(z==0) return ax<=w ? M::Flagstone : M::Air;
        if(z==6 && ax<=w) return (x&1) ? M::Canvas : M::CanvasLight;
        if(z==5 && ax>=3 && ax<=w && (x&1)) return M::Canvas;
        // Shutters beside the living-floor windows.
        if(ax>=4 && (z==f1+2 || z==f1+3) && (ax%3)==0) return M::DarkWood;
        if(z<6) return M::Air;
    }
    // Flat roofs: a parapet, and a stepped false front over the shop.
    if(flat && z>e && (ax==w || ay==d) && ax<=w && ay<=d) {
        const int over=y==d ? e+5-(ax>w-3 ? 3 : ax>2 ? 1 : 0) : e+2;
        if(z<=over) return z==over ? M::Limestone : (y==d ? M::Plaster : M::Stone);
        return M::Air;
    }
    if(!flat && z>e) {
        // A pediment over the door: a short cross gable with a round light.
        const Box gable{-3,3,d-4,d,e,Roof::GableY,2,M::Plaster,M::Roof,M::TileEdge};
        const Hit g=hit(gable,x,y,z);
        if(g.part==Part::Wall && y==d && x==0 && z==e+2) return M::Air;
        if(g.part==Part::Wall) return z==e+1 ? M::DarkWood : M::Plaster;
        if(g.part==Part::RoofTile) return g.m;
        if(g.part==Part::Inside) return M::Air;
    }
    const Hit m=hit(main,x,y,z);
    switch(m.part) {
    case Part::Pass: return M::Air;
    case Part::RoofTile: return m.m;
    case Part::Floor: return M::Board;
    case Part::Inside: return z==f1 ? M::Board : M::Air;
    default: break;
    }
    const bool front=y==d,sideWall=ax==w;
    const int along=sideWall?ay:ax,span=sideWall?d:w;
    if(z<=f1) {
        if(front) {
            if(ax<=2 && z<=5) return M::Air;
            // 2.2.17: an oak lintel over the door (the display windows' course ran open over it, a
            // slot either side of the middle mullion above the closed doors).
            if(ax<=2) return M::DarkWood;
            if(ax==w) return z==1 ? M::Stone : M::Limestone;
            if(z==1) return M::Board;                         // stall riser
            if(z>=2 && z<=6) return (ax%3)==0 ? M::Wood : M::Air;   // display windows and mullions
            return M::DarkWood;                               // lintel and fascia
        }
        if(z==1) return M::Stone;
        if(sideWall && along==span/2 && z>=2 && z<=4) return M::Air;
        if(ax==w && ay==d) return M::DarkWood;
        return c.tier>=settlement::CityTier ? M::Ashlar : M::Plaster;
    }
    // The living floor: washed walls, paired windows.
    if(z==f1+1 || (ax==w && ay==d)) return M::DarkWood;
    if((z==f1+2 || z==f1+3) && along>=1 && along<span && (along%3)!=0 && !(front && ax<=3)) return M::Air;
    return M::Plaster;
}

// ---- Barn (farm stall) -------------------------------------------------------------------
inline M barn(const C &c) {
    const int x=c.x,y=c.y,z=c.z,ax=c.ax,ay=c.ay,w=c.w,d=c.d;
    const bool thatched=dampLand(c) || dryLand(c);
    const M paint=c.tier>=settlement::TownTier ? M::Stew : M::Board;
    const Box main{-w,w,-d,d,6,Roof::GambrelY,1,paint,thatched?M::Thatch:M::Roof,thatched?M::ThatchEdge:M::TileEdge};
    // The silo in the back corner: hooped staves round a solid store, a copper dome.
    const int sx=-w+2,sy=-d+2,sdx=x-sx,sdy=y-sy,s2=sdx*sdx+sdy*sdy;
    if(s2<=6 && z>=1) {
        if(z<=16) return s2<=2 ? M::Hay : (z%4==0 ? M::IronBand : (z&1 ? M::Limestone : M::Board));
        if(z==17) return M::Patina;
        if(z==18 && s2<=2) return M::Patina;
        if(z==19 && s2==0) return M::Brass;
        return M::Air;
    }
    if(y==d+1 && x==0 && z==roofTop(main,0,d)-1) return M::DarkWood;     // the hoist beam
    const Hit m=hit(main,x,y,z);
    switch(m.part) {
    case Part::Pass: return M::Air;
    case Part::RoofTile: return m.m;
    case Part::Floor: return y<=-d+2 ? M::Hay : M::Board;
    case Part::Inside:
        // The hay loft over the back half, bales stacked on it.
        if(y<=0 && z==7) return M::Board;
        if(y<=-2 && ax<=w-2 && (z==8 || (z==9 && y<=-3))) return M::Hay;
        return M::Air;
    default: break;
    }
    const bool front=y==d,gable=ay==d;
    if(front) {
        if(ax<=2 && z<=5) return M::Air;                    // the big doors stand open
        if(ax==3 && z<=6) return M::DarkWood;
        if(ax<=3 && z==6) return M::DarkWood;
        if(ax<=1 && z>=11 && z<=12 && z<m.bottom) return M::Air;   // the loft door
        if(ax<=2 && z>=10 && z<=13 && z<m.bottom) return M::DarkWood;
    }
    if(gable && !front && ax<=1 && z>=8 && z<=9 && z<m.bottom) return M::Air;
    if(z==1) return M::Stone;
    if((ax==w && ay==d) || (ax==w && y==0)) return M::DarkWood;
    // Braces on the long walls and a small window per bay.
    if(ax==w && magnitude(ay-d/2)==0 && z>=3 && z<=4) return M::Air;
    if(z==6 && ax==w) return M::DarkWood;
    return paint;
}

// ---- Tailor ------------------------------------------------------------------------------
inline bool tailorPane(int ax,int width) {return ax>=4 && ax<width && (ax%3)!=0;}
inline M tailor(const C &c) {
    const int x=c.x,y=c.y,z=c.z,ax=c.ax,ay=c.ay,w=c.w,d=c.d;
    const int f1=8,f2=12,e=15;   // 2.2.9: storeys 8/12/15
    const Box ground{-w,w,-d,d,f1,Roof::Flat,1,M::Plaster,M::Roof,M::TileEdge};
    const Box core{-w+2,w-2,-d,d,e,Roof::GableY,2,M::Plaster,M::Roof,M::TileEdge};
    const unsigned k=c.seed>>13;
    const M bannerA=k%3u==0?M::Cloth1:k%3u==1?M::Cloth2:M::Cloth3,bannerB=(k>>2)%2u?M::Cloth1:M::Cloth3;
    if(y==d+1) {
        // Long dyed banners from the corners of the tall core.
        if(ax==w-2 && z>f1 && z<e) return z==e-1 ? M::DarkWood : (x<0 ? bannerA : bannerB);
        // The bay window over the board.
        if(ax<=2 && z>=f2 && z<=f2+3) {
            if(z==f2) return M::DarkWood;
            if(z==f2+3) return M::Roof;
            return ax==2 ? M::Wood : M::GlassAmber;
        }
    }
    if(x==((k>>3)&1u?1:-1)*(w-3) && (y==-d || y==-d-1) && z>=1) {
        const int top=roofTop(core,x,-d)+2;
        if(z<=top) return z==top ? M::Ash : M::Stone;
        return M::Air;
    }
    Hit m;
    if(z>f1) m=hit(core,x,y,z);
    if(m.part==Part::Pass) m=hit(ground,x,y,z);
    switch(m.part) {
    case Part::Pass: return M::Air;
    case Part::RoofTile: return m.m;
    case Part::Floor: return M::Board;
    case Part::Inside: return z==f1 ? M::Board : M::Air;   // 2.2.9: one upper floor, reached by the stair (OrganicFrontage upperFloor)
    default: break;
    }
    const bool front=y==d;
    const bool inCore=z>f1;
    if(!inCore) {
        if(front && ax<=2 && z<=5) return M::Air;
        if(front && ax>=3 && ax<=w-1 && z>=2 && z<=6) return tailorPane(ax,w) ? M::Air : M::Wood;
        if(z==1) return M::Stone;
        if(ax==w && magnitude(ay)<=1 && z>=2 && z<=5) return M::Air;
        if(z==f1 || (ax==w && ay==d)) return M::DarkWood;
        return c.tier>=settlement::CityTier ? M::Ashlar : M::Plaster;
    }
    const bool sideWall=ax==w-2;
    const int along=sideWall?ay:ax;
    if(front && ax<=1 && z>f2 && z<=f2+2) return M::Air;                // into the bay
    if(z==f2 || z==f1+1 || (sideWall && ay==d) || z==e) return M::DarkWood;
    if(sideWall && along<=d-2 && (along%3)==1 && (z==f1+2 || z==f1+3 || z==f2+2)) return M::Air;
    if(front && ax==w-3 && (z==f1+2 || z==f1+3)) return M::Air;
    if(z>e) return M::Plaster;
    return M::Plaster;
}

// ---- Jeweller ----------------------------------------------------------------------------
inline M jeweller(const C &c) {
    const int x=c.x,y=c.y,z=c.z,ax=c.ax,ay=c.ay,w=c.w,d=c.d;
    const int f1=8,e=13;   // 2.2.9: storeys 8/13
    const int r2=x*x+y*y;
    // The cupola on the roof.
    if(z>e+1 && r2<=4) {
        if(z<=e+3) return r2>=2 ? M::Limestone : M::Air;
        if(z==e+4) return M::Patina;
        if(z==e+5 && r2<=1) return r2==0 ? M::Brass : M::Patina;
        return M::Air;
    }
    if(y==d+1) {
        // The portico: four columns, capitals and an entablature over a flagged stoop.
        if(z==0) return ax<=w ? M::Flagstone : M::Air;
        const bool column=ax==3 || ax==w;   // the identifier's sign hangs between, at -(w-1)
        if(column && z<=7) return z==1 ? M::Ashlar : M::Limestone;
        if(ax<=w && z==8) return column ? M::Ashlar : M::Limestone;
        if(ax>3 && ax<=w && z==9) return M::Limestone;
        return M::Air;
    }
    const Box main{-w,w,-d,d,e,Roof::Flat,1,M::Ashlar,M::Limestone,M::Limestone};
    // The balustrade, with a brass finial on each corner.
    if(z>e && ax<=w && ay<=d && (ax==w || ay==d)) {
        const int along=ax==w?ay:ax;
        if(z==e+1 || z==e+3) return M::Limestone;
        // 2.2.17: a solid pier at each corner (an odd side left the corner itself open).
        if(z==e+2) return (along&1) && !(ax==w && ay==d) ? M::Air : M::Limestone;
        if(z==e+4 && ax==w && ay==d) return M::Brass;
        return M::Air;
    }
    const Hit m=hit(main,x,y,z);
    switch(m.part) {
    case Part::Pass: return M::Air;
    case Part::RoofTile: return m.m;
    case Part::Floor: return M::Flagstone;
    case Part::Inside: return z==f1 ? M::Board : M::Air;
    default: break;
    }
    const bool front=y==d,sideWall=ax==w;
    const int along=sideWall?ay:ax;
    if(front && ax<=2 && z<=5) return M::Air;
    if(front && ax<=2 && z==6) return M::Limestone;
    // Barred windows below and above.
    const bool lightBay=sideWall ? along<=1 : along>=4 && along<=w-2;
    if(lightBay && ((z>=2 && z<=5) || (z>=f1+2 && z<=f1+3))) return ((along+(sideWall?0:1))&1) ? M::IronBand : M::Air;
    if(lightBay && (z==1 || z==f1+1)) return M::Limestone;
    if(z==1) return M::Stone;
    if(ax==w && ay==d) return (z&1) ? M::Limestone : M::Ashlar;
    if(z==f1 || z==e || z%3==0) return M::Limestone;
    return M::Ashlar;
}

// ---- Timber yard -------------------------------------------------------------------------
inline M timberYard(const C &c) {
    const int x=c.x,y=c.y,z=c.z,ax=c.ax,ay=c.ay,w=c.w,d=c.d;
    const Box main{-w,w,-d,d,9,Roof::Shed,1,M::Board,M::Roof,M::DarkWood};   // 2.2.9: two blocks taller
    // Log stacks under the side eaves, sawn ends out.
    if(ax==w+1 && y>=-d+1 && y<=0 && z>=1 && z<=3) return (y==-d+1 || y==0) ? M::LogEnd : M::Log;
    const Hit m=hit(main,x,y,z);
    switch(m.part) {
    case Part::Pass: return M::Air;
    case Part::RoofTile: return m.m;
    case Part::Floor: return M::Board;
    case Part::Inside: return M::Air;
    default: break;
    }
    const bool front=y==d;
    const bool post=(ax==w && (ay==d || y==0 || ay==d)) || (front && ax==(w+3)/2);
    if(post) return z==1 ? M::Stone : M::DarkWood;
    if(front) return z>=m.bottom ? M::DarkWood : M::Air;
    if(z==1) return M::Stone;
    if(z==m.bottom) return M::DarkWood;
    // Slatted sides for the drying timber.
    if(ax==w && z>=3 && (z&1) && (y&1)) return M::Air;
    return M::Board;
}

// ---- Stable ------------------------------------------------------------------------------
// Patch 725 (the player, 2026-12-09, of the ward stable: "The stable is just completely empty for some reason.
// No anything"). The shell was a hay floor between four walls. It is fitted out: an aisle five wide runs
// from the door to the back wall, and down each side of it stand loose boxes (one a side in a short stable,
// two in a long one) behind a post-and-rail fence with a pale gate, a hay manger in the back corner of each
// and a water tub at its front, where its horse looks out over the front wall's half door; across the back
// of the aisle a tack shelf carries saddles and harness. City quarters stable two horses in the boxes
// (CityQuarters.inl stableHorses). All in the house frame (front +y); z from the floor.
inline bool stalled(int w,int d) { return w>=6 && d>=5; }
// Patch 735 (the player, 2026-12-10: "the cow is in the middle of the road. You gotta have like a stable to put the
// cow and wagon in at the side of the building"): a town's wagon office (its trading stable, never the ward's)
// keeps its wagon in its own +x side. The loose boxes there give way to a carriage bay floored in flags, with
// a wide carriage door through the front wall from column bayFrom to the side wall (the post beside the great
// doorway stays where the house is wide enough). The wagon stands backed in, centred in the carriage door,
// the ox's nose at the doorway (TravelWays.cpp kerbOf); both horses stable on the -x side
// (SettlementWorks.inl stableHorses), and the ground before the door is flagged out to the street
// (OrganicFrontage.inl carriageWay).
inline int bayFrom(int w) { return w>=7 ? 4 : 3; }
inline bool carriageBay(int x,int w) { return x>=3 && x<=w-1; }
inline double bayMiddle(int w) { return (double(bayFrom(w))+double(w))*.5; }   // across the house frame
inline double bayStand(int d) { return double(d)-4.8; }                         // the wagon's middle, along
inline int stallBoxes(int d) { return 2*d-1>=13 ? 2 : 1; }
// Box n of a side: its rows, inclusive.
inline void stallRows(int d,int n,int &y0,int &y1) {
    const int B=-d+1,F=d-1;
    if(stallBoxes(d)==1) { y0=B;y1=F;return; }
    const int mid=B+(F-B)/2;
    if(n==0) { y0=B;y1=mid-1; } else { y0=mid+1;y1=F; }
}
inline M stallVoxel(int x,int y,int z,int w,int d,bool bay=false) {
    if(!stalled(w,d) || z<1 || z>4) return M::Air;
    if(bay && carriageBay(x,w)) return M::Air;                              // patch 735: the carriage bay
    const int ax=magnitude(x),B=-d+1,F=d-1;
    if(y<B || y>F || ax>w-1) return M::Air;
    if(ax<=2) {
        // The tack shelf on the back wall of the aisle: saddles and a coil of harness.
        if(y!=B) return M::Air;
        if(z==3) return M::DarkWood;
        if(z==4) return x==-2 || x==1 ? M::Leather : x==0 ? M::IronBand : M::Air;
        return M::Air;
    }
    if(z>3) return M::Air;
    const int boxes=stallBoxes(d),mid=B+(F-B)/2;
    const bool cross=boxes==2 && y==mid;
    int y0,y1;
    stallRows(d,boxes==2 && y>mid ? 1 : 0,y0,y1);
    if(ax==3) {
        if(cross || y==B || y==F) return M::DarkWood;                       // posts
        const int gate=(y0+y1)/2;
        if(y==gate || y==gate+1) return z<=2 ? M::Wood : M::Air;           // the gate's pale leaves
        if(y==gate-1 || y==gate+2) return M::DarkWood;                     // its posts
        return z==1 ? M::Board : z==2 ? M::DarkWood : M::Air;
    }
    if(cross) return z==1 ? M::Board : z==2 ? M::DarkWood : M::Air;
    if(ax==w-1 && z==1) {
        if(y==y0) return M::Hay;
        if(y==y1) return M::GlassBlue;
    }
    return M::Air;
}
inline M stable(const C &c) {
    const int x=c.x,y=c.y,z=c.z,ax=c.ax,ay=c.ay,w=c.w,d=c.d;
    const int e=7;   // 2.2.9: walls 7 (were 5)
    const bool thatched=dampLand(c);
    const bool bay=!c.ward;   // patch 735: a town's trading stable is its wagon office
    const Box main{-w,w,-d,d,e,Roof::GableX,1,M::Board,thatched?M::Thatch:M::Roof,thatched?M::ThatchEdge:M::TileEdge};
    if(z>e) {
        const Box gable{-3,3,d-3,d,e,Roof::GableY,2,M::Board,thatched?M::Thatch:M::Roof,thatched?M::ThatchEdge:M::TileEdge};
        const Hit g=hit(gable,x,y,z);
        if(g.part==Part::Wall) return y==d && x==0 && z==g.bottom-1 ? M::Air : (z==e+1 ? M::DarkWood : M::Board);
        if(g.part==Part::RoofTile) return g.m;
        if(g.part==Part::Inside) return M::Air;
    }
    const Hit m=hit(main,x,y,z);
    switch(m.part) {
    case Part::Pass: return M::Air;
    case Part::RoofTile: return m.m;
    case Part::Floor:
        if(bay && carriageBay(x,w)) return M::Flagstone;                    // patch 735
        return ay>=d-1 ? M::Board : M::Hay;                                 // straw down the stalls
    case Part::Inside:
        // Hay lofts over each end.
        if(ax>=w-2 && z==e+1) return M::Board;
        if(ax>=w-2 && ay<=d-2 && z==e+2) return M::Hay;
        return stallVoxel(x,y,z,w,d,bay);
    default: break;
    }
    const bool front=y==d;
    if(front) {
        if(ax<=2 && z<=5) return M::Air;
        if(ax<=2) return M::DarkWood;
        if(bay && x>=bayFrom(w) && x<=w-1) return z<=5 ? M::Air : M::DarkWood;   // patch 735: the carriage door
        // A row of stalls, each with a half door open above.
        if(ax==w || (ax-3)%3==0) return z==1 ? M::Stone : M::DarkWood;
        if(z<=2) return M::Board;
        if(z<=5) return M::Air;
        return M::DarkWood;
    }
    if(ax==w && y==0 && z>=e+1 && z<=e+2 && z<m.bottom) return M::Air;     // loft doors in the gables
    if(z==1) return M::Stone;
    if((ax==w && ay==d) || z==e) return M::DarkWood;
    if(ax==w && magnitude(ay-d/2)==0 && z==3) return M::Air;
    return M::Board;
}

// ---- Homes (2.2.9) -----------------------------------------------------------------------
// The player (2.2.8): "Houses STILL have wonky construction with random messy chunks taken out of
// them." Every home used to be the old frontage chain (wardHouseVoxel, frontageVoxel, the work
// bay cut through the house's front corner from its foundation to the roof, lifted loft ends,
// dormers, cross gables and storey dressing laid over one another), and each later rule carved
// or patched what the one before had built: corner notches in the roof over the work bay, loft
// steps, half walls and stray blocks. A home is now one shell built in one pass from the same
// Box massing as the trade families: four walls with framed windows, one door, an optional
// upper storey on its own floor, one roof (gable to the side or to the street, or hipped), a
// side stack by the stove and, for a bakery, its oven and flue. Region, tier and lot vary the
// walls and roof (farmhouses thatch over plank walls, townhouses dress their ground storey in
// stone). Kind is the lot's: Cottage, Bakery (oven) or Stable (a family home on a stable lot).
// Interior clearances stay where the household furniture expects them (furnishHome): the room
// x -w+1..w-1, y -d+1..d-1 is clear, the stove at (w-1,-(d-1)) has its stack outside the side
// wall at x==w+1, and the door is ax<=1 z1..5 in the front wall.
inline M home(const C &c,const WardHouse &h,Family f) {
    const int x=c.x,y=c.y,z=c.z,ax=c.ax,ay=c.ay,w=c.w,d=c.d;
    const int e=h.eaves,low=h.lowEaves;
    // Patch 711 (the player, 2026-12-07: "It all feels too Victorian right now. The victorian being in the more poor
    // areas, and the stone work being in the nicer districts"): a wide capital builds by ward. The Crown, High
    // and Spire wards build in dressed stone from footing to gable: quoins at the corners, a string course and
    // a cornice, stone sills, lintels and door surrounds, under slate. The Coin Ward keeps the townhouse (a
    // stone ground storey under a washed upper floor). The Forge Ward and the Commons are timber-framed and
    // washed. The Warrens are board and patch under shingle and thatch.
    const bool fine=organic::stoneWard(c.quarter),rough=c.quarter==organic::WardWarrens;
    const bool farm=f==Family::Farmhouse,town=f==Family::Townhouse && (!c.quarter || c.quarter==organic::WardMerchant);
    const bool thatch=farm || dampLand(c) || (dryLand(c) && c.tier<=settlement::VillageTier) || (rough && (c.seed>>9)%3u==0);
    const bool stoneWalls=ashLand(c) && !fine;
    const bool plank=(farm || dampLand(c) || (c.tier==settlement::HamletTier && !stoneWalls) || rough) && !fine;
    // One roof form per lot.
    const unsigned k=(c.seed>>17)%10u;
    Roof form=k<5 ? Roof::GableX : k<8 ? Roof::GableY : Roof::Hip;
    if(form==Roof::Hip && low) form=Roof::GableX;
    const int span=form==Roof::GableY ? w+1 : form==Roof::GableX ? d+1 : (std::min)(w,d)+1;
    const int pitch=e+1+span<=21 ? 2 : 1;
    Box main{-w,w,-d,d,e,form,pitch,M::Plaster,thatch?M::Thatch:M::Roof,thatch?M::ThatchEdge:M::TileEdge};
    main.thick=pitch==2 ? 2 : 1;
    // The oven of a bakery (3x3 behind the right side of the room) and its flue through the roof.
    if(h.kind==WardBuilding::Bakery) {
        const int ox=w-3,oy=-(d-2);
        if(magnitude(x-ox)<=1 && magnitude(y-oy)<=1 && z>=1) {
            // layColumn lays 22 levels: the flue tops out by 21 under the tallest roofs.
            const int roof=(std::min)(roofTop(main,x,y),18),top=roof+3;
            if(z>top) return M::Air;
            if(x==ox && y==oy && z>roof) return z==top ? M::Air : M::Stone;   // the open flue
            if(z<=2 && y==oy+1) return z==1 ? M::Ember : M::Ash;
            if(z==top) return M::Ash;
            return z>roof ? M::Stone : M::Chimney;
        }
    }
    // The stove's stack against the right side wall.
    if(h.kind!=WardBuilding::Bakery && x==w+1 && (y==-(d-1) || y==-(d-2)) && z>=1) {
        const int top=(std::min)(21,roofTop(main,w,y)+2);
        if(z>top) return M::Air;
        if(z==top) return M::Ash;
        return town && z%4==0 ? M::Limestone : M::Stone;
    }
    // 2.2.9: a trading bakery's striped awning over its front windows, where its bread is shown.
    if(y==d+1 && h.board>=0 && ax>=3 && ax<=w-1 && z==5) return (x&1) ? M::Canvas : M::CanvasLight;
    // A door hood on two brackets (not over a trading lot's board).
    if(y==d+1 && h.board<0 && e>=8 && ((c.seed>>21)&3u)!=0 && !fine) {
        if(ax<=2 && z==6) return ax==2 ? M::DarkWood : M::Air;
        if(ax<=2 && z==7) return ax==2 ? (thatch?M::ThatchEdge:M::TileEdge) : (thatch?M::Thatch:M::Roof);
    }
    const Hit m=hit(main,x,y,z);
    switch(m.part) {
    case Part::Pass: return M::Air;
    case Part::RoofTile: return m.m;
    case Part::Floor: return h.kind==WardBuilding::Stable ? M::Hay : M::Board;
    case Part::Inside: return low && z==low ? M::Board : M::Air;
    default: break;
    }
    // Walls.
    const bool front=y==d,sideWall=ax==w;
    const int along=sideWall?ay:ax,spanWall=sideWall?d:w;
    const bool corner=ax==w && ay==d;
    const bool upper=low && z>low;
    const bool gableZone=z>e;
    // The door: three wide, five high (a traveller's height), under an oak lintel.
    if(front && !gableZone && !upper) {
        if(ax<=1 && z<=5) return M::Air;
        if(ax<=2 && z<=6) return fine ? M::Limestone : M::DarkWood;
    }
    // Framed windows, two wide, one pair to each side of every wall; a loft light in the gable.
    // Each window stands clear of the corner post and of the door frame.
    const int wc=(std::max)(front?3:1,(spanWall-1)/2),wide=wc+1<=spanWall-2 ? 1 : 0;
    const bool bay=!corner && along>=wc && along<=wc+wide && along<=spanWall-2;
    const int lite=upper ? low+2 : 3;                   // lowest glazed course
    const bool glazed=z==lite || z==lite+1;
    if(!gableZone && bay && glazed && z<e) return M::Air;
    if(!gableZone && bay && z==lite-1 && !(low && z==low)) return fine ? M::Limestone : M::Wood;
    if(fine && !gableZone && bay && z==lite+2 && z<e) return M::Limestone;
    if(gableZone) {
        if(along==0 && z==e+2 && m.bottom>=e+4) return M::Air;
        if(fine) return z==e+1 || (along<=1 && z==e+3 && m.bottom>=e+4) ? M::Limestone : M::Ashlar;
        if(along==0 || z==e+1) return M::DarkWood;
        return plank ? M::Board : stoneWalls ? M::Stone : M::Plaster;
    }
    if(fine) {
        if(corner) return (z&1) ? M::Limestone : M::Ashlar;
        if(z==e || (low && z==low)) return M::Limestone;
        return z==1 ? M::Stone : M::Ashlar;
    }
    if(corner || z==e || (low && z==low)) return M::DarkWood;
    if(z==1) return M::Stone;
    if(stoneWalls) return z%4==0 ? M::WeatheredStone : M::Stone;
    if(town && !upper) return z%3==0 ? M::Limestone : M::Ashlar;
    if(plank) return M::Board;
    // Plaster between posts every fourth column on the upper storey (a framed front).
    if(upper && along%4==0) return M::DarkWood;
    return M::Plaster;
}

// The family's voxel at frame point p (house frame), height z above the floor.
inline M voxel(const TownPlan &town,const WardHouse &h,Family f,WardPoint p,int z,unsigned lot,bool ward=false) {
    C c;
    c.x=p.u-h.u;c.y=(p.v-h.v)*h.front;c.ax=magnitude(c.x);c.ay=magnitude(c.y);
    c.w=h.halfU;c.d=h.halfV;c.z=z;c.seed=lot;c.tier=settlement::tierOf(town);c.land=town.workshopLand;c.ward=ward;
    if(c.ax>c.w+1 || c.ay>c.d+1 || z<0 || z>21) return M::Air;
    if(!ward && (f==Family::Townhouse || f==Family::Home)) c.quarter=organic::wardAt(town,h.u,h.v);
    switch(f) {
    case Family::Smithy: return smithy(c);
    case Family::Inn: return inn(c);
    case Family::Alchemist: return alchemist(c);
    case Family::Herbal: return herbal(c);
    case Family::Store: return store(c);
    case Family::Barn: return barn(c);
    case Family::Tailor: return tailor(c);
    case Family::Jeweller: return jeweller(c);
    case Family::TimberYard: return timberYard(c);
    case Family::Stable: return stable(c);
    case Family::Townhouse: case Family::Farmhouse: case Family::Home: return home(c,h,f);
    default: return M::Air;
    }
}

// Patch 731 (the player, 2026-12-09, of a grand capital: "the shop buildings ... all look the same as like a basic
// ass level 1 town. They didn't expand at all, they didn't change the aesthetic"): a wide capital's trade
// houses are built as its guildhalls are. Every wall is cut stone from a dark plinth up, with a pale band at
// each floor and pale dressings where the timber frame was; a stone pier stands at each of the four corners
// and rises past the eaves to a little spire with a gilded point, and the two on the street fly the
// city's pennants. The room inside, its door, windows, counter and signboard are the trade's own, untouched.
constexpr int GrandShopTop=27;
inline M grandShop(const WardHouse &h,WardPoint p,int z,M m) {
    const int x=p.u-h.u,y=(p.v-h.v)*h.front,ax=magnitude(x),ay=magnitude(y);
    const int w=h.halfU,d=h.halfV,e=h.eaves;
    if(ax>w+1 || ay>d+1 || z<=0) return m;
    if(ax>=w && ay>=d) {
        // A corner pier, two blocks square, half of it standing out from the wall.
        const int top=e+4;
        if(z<=top) return z==1 ? M::WeatheredStone : z==e || z==top ? M::Limestone : (z%4==0 ? M::Limestone : M::Ashlar);
        if(z==top+1) return M::Roof;
        const bool inner=ax==w && ay==d;
        if(z==top+2) return inner ? M::Roof : M::Air;
        if(z==top+3) return inner ? M::Brass : M::Air;
        if(y>0 && inner && z<=top+7) return M::DarkWood;            // the street side's pennant staff
        return M::Air;
    }
    if(y==d && ax==w-1 && z>=e+9 && z<=e+10) return M::Canvas;      // and its pennant, flying inward along the front
    if(y==d && ax==w-2 && z==e+10) return M::Canvas;
    const bool wall=(ax==w && ay<=d) || (ay==d && ax<=w);
    if(!wall || z>e) return m;
    if(m==M::Plaster || m==M::Board || m==M::Wood || m==M::Stone || m==M::Log || m==M::LogEnd)
        return z==1 ? M::WeatheredStone : (h.lowEaves && z==h.lowEaves) || z==e ? M::Limestone : M::Ashlar;
    if(m==M::DarkWood) return M::Limestone;
    return m;
}

// Homes keep their frontage forms, work bays and loft ends (TownFrontage.h, HouseWorkrooms);
// the townhouse and farmhouse families dress that shell.
inline M dressHome(const TownPlan &town,const WardHouse &h,Family f,WardPoint p,int z,unsigned lot,M m) {
    const int x=p.u-h.u,y=(p.v-h.v)*h.front,ax=magnitude(x),ay=magnitude(y);
    const int w=h.halfU,d=h.halfV;
    if(ax>w+1 || ay>d+1 || z<=0) return m;
    // A stack against the side wall by the stove (furnishHome's back corner).
    const int stackTop=(std::min)(21,h.eaves+(d+1)/2+(f==Family::Townhouse?4:3));
    if(x==w+1 && (y==-(d-1) || y==-(d-2))) {
        if(z<=stackTop) return z==stackTop ? M::Ash : (f==Family::Townhouse && z%4==0 ? M::Limestone : M::Stone);
        return m;
    }
    if(f==Family::Farmhouse) {
        if(m==M::Roof) return M::Thatch;
        if(m==M::TileEdge) return M::ThatchEdge;
        if(m==M::Plaster && town.workshopLand!=Savanna) return z==1 ? M::Stone : M::Board;
        return m;
    }
    // Townhouse: a dressed stone ground storey, its upper storey framed in dark timber.
    const bool sideWall=ax==w && ay<=d,longWall=ay==d && ax<=w;
    if(!sideWall && !longWall) return m;
    const int low=h.lowEaves?h.lowEaves:h.eaves;
    if(z<low && (m==M::Plaster || m==M::Board || m==M::Wood)) return z%3==0 ? M::Limestone : M::Ashlar;
    if(z>=low && m==M::Plaster) {
        const int along=sideWall?ay:ax;
        if(z==low || along%3==0) return M::DarkWood;
    }
    return m;
}
}
