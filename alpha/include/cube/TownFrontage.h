#pragma once
#include "cube/WollayWard.h"
#include "cube/SettlementTier.h"
#include <algorithm>

namespace cube::wollay {
enum class Frontage { Longhouse, CrossGable, Dormer, Bakehouse, Hayloft, Saltbox, ClippedHip, CountingHouse, LowWorkshop };
inline Frontage frontage(const WardHouse &h,unsigned lot) {
    if(h.kind==WardBuilding::Bakery) return Frontage::Bakehouse;
    if(h.kind==WardBuilding::Stable) return Frontage::Hayloft;
    if(h.kind==WardBuilding::Inn) return Frontage::Dormer;
    if(h.kind==WardBuilding::Forge) return Frontage::Longhouse;
    // A tiered counter: an open stall front for goods that are handed over the board, a
    // glazed counting-house front for cloth, rings and remedies.
    if(h.shop>=0) return h.shop==settlement::Tailor || h.shop==settlement::Jeweller || h.shop==settlement::Apothecary ||
        h.shop==settlement::Identifier ?
        Frontage::CountingHouse : Frontage::LowWorkshop;
    constexpr Frontage houses[]={Frontage::Longhouse,Frontage::CrossGable,Frontage::Dormer,
                                 Frontage::Saltbox,Frontage::ClippedHip,Frontage::CountingHouse,Frontage::LowWorkshop};
    return houses[(lot>>7)%7];
}
inline WardMaterial frontageVoxel(const WardHouse &h,Frontage form,WardPoint at,int z) {
    using M=WardMaterial;
    const int x=at.u-h.u,y=(at.v-h.v)*h.front,ax=magnitude(x),ay=magnitude(y);
    const int w=h.halfU,d=h.halfV,e=h.eaves;
    if(ax>w+1 || ay>d+1) return M::Air;
    M core=wardHouseVoxel(h,at,z);
    if(z==0 || core==M::Chimney || core==M::Ember || core==M::Ash) return core;
    // Changing the wall plane and ridge together makes the silhouette legible from behind.
    if(form==Frontage::Saltbox || form==Frontage::LowWorkshop || form==Frontage::ClippedHip ||
       form==Frontage::CountingHouse || form==Frontage::Bakehouse || form==Frontage::Hayloft) {
        const bool shop=form==Frontage::LowWorkshop || form==Frontage::Bakehouse;
        const bool upper=form==Frontage::CountingHouse || form==Frontage::Hayloft;
        const int skirt=shop?e-1:upper?e+1:e;
        const int ridge=form==Frontage::Saltbox?d/3:shop?-d/3:0;
        const int rise=d+1-magnitude(y-ridge);
        int top=skirt+1+(rise>0?(rise+1)/2:0);
        if(form==Frontage::ClippedHip || upper) {
            const int across=w+1-ax;
            int run=d+1-ay;
            if(form==Frontage::ClippedHip)run=(std::min)(run,across+2);
            if(form==Frontage::Hayloft)run=(std::min)(run,across+1);
            if(form==Frontage::CountingHouse)run=(std::min)(run,across);
            top=skirt+1+((upper?3:2)*run+1)/4;
        }
        if(z>top)return M::Air;
        if(z==top)return ax==w+1 || ay==d+1 || y==ridge?M::TileEdge:M::Roof;
        if(ax>w || ay>d)return M::Air;
        if(z>skirt) {
            if(ax!=w && ay!=d)return M::Air;
            return z==skirt+1 || (ax==w && y==ridge)?M::DarkWood:upper?M::Board:M::Plaster;
        }
        if(upper && y>=d-2 && ax<w-1 && x>=3) {
            if(z==skirt-1)return M::Board;
            if(z>=2 && z<skirt-1)return M::Air;
        }
        if(form==Frontage::Hayloft && y==d && ax>=3 && ax<w) {
            if(z==1 || z==3)return M::Wood;
            return z==skirt || ax==w-1?M::DarkWood:M::Air;
        }
        if(shop && y==d && x>=3 && x<w-1 && z>=1 && z<skirt) {
            if(z==2)return M::Board;
            if(z==1)return M::Stone;
            return M::Air;
        }
        if(form==Frontage::CountingHouse && y==d && ax<=w-2 && z>=2 && z<skirt) {
            if(ax<=2)return z<=5?M::Air:M::Wood;
            if(z==3 || z==skirt-1)return M::Wood;
            return ax==w-2?M::DarkWood:M::Air;
        }
        if(z==skirt && (ax==w || ay==d))return M::DarkWood;
        if(z>e && (ax==w || ay==d))return upper?M::Board:M::Plaster;
        return core;
    }
    const bool crossed=form==Frontage::CrossGable;
    const int slope=crossed?w+1-ax:d+1-ay;
    const int roof=e+1+(form==Frontage::CrossGable?(slope*2+1)/3:slope/2);
    const bool gable=crossed?ay==d:ax==w;
    const int rel=crossed?x:y;
    // Projecting loft dormer interrupts a broad roof with a cross-ridge,
    // shutters, oak sill and two cheek walls. A small passage is left inside.
    if(form==Frontage::Dormer && y>=1 && y<=d && ax<=3 && z>=e+1) {
        int cap=e+4+(3-ax)/2;
        if(z==cap) return ax==0 || y==d?M::TileEdge:M::Roof;
        // 2.2.8: on a shallow house the dormer stands above the main ridge; its back cheek closes
        // it there, so the loft is not open to the sky behind the dormer.
        if(z<cap && y==1 && ax<3 && z>e+1+(d+1)/2) return M::Plaster;
        if(z<cap && (ax==3 || y==d)) {
            if(y==d && ax<=1 && z==e+3) return M::Air;
            return ax==3 || z==e+2 ? M::DarkWood:M::Plaster;
        }
        if(z<cap) return M::Air;
    }
    if(z==roof) return slope==0 || rel==0 ? M::TileEdge:M::Roof;
    if(z>roof) return M::Air;
    if(z>e) {
        // 2.2.8: a cross-gabled house's long side walls rise to meet the eave course, closing the
        // one-block slit that ran open under its eaves into the loft.
        if(crossed && ax==w && ay<=d && z<roof) return M::DarkWood;
        if(!gable || ax>w || ay>d) return M::Air;
        if(form==Frontage::Hayloft && y==d && ax<=2 && z<=e+3) return M::Air;
        return rel==0 || z==e+1 || (roof-z==1 && (rel&1)==0) ? M::DarkWood:M::Plaster;
    }
    if(y==d+1) {
        if(form==Frontage::Hayloft && ax<=3 && z==e) return M::Wood;
        // Hinged shutters sit outside the wall, with a lower iron strap.
        if(ax==w/2+2 && z>=3 && z<=5) return z==3?M::DarkWood:M::Patina;
        if(ax>=w/2-1 && ax<=w/2+1 && z==2 && ax>=3) return M::Board;
        if(form==Frontage::Bakehouse && x>=3 && x<w && z==e-1) return M::Canvas;
        return M::Air;
    }
    if(form==Frontage::Hayloft && y==d && ax>2 && ax<w && z>=2 && z<=e-1)
        return z==2 || z==4 || ax==w-2?M::Wood:M::Air;
    // Whitewash between the old beams, with a colored pin at the brace joints.
    if(core==M::Wood && y==d && ax==w && z==e-1) return M::Bronze;
    return core;
}

// 2.2.17 (the player: "Windows dont have complete frames on some houses, like one side is just open
// making it a chunk taken out of the wall"): the ward cottage's and bakery's front windows
// (wardHouseVoxel: three wide about the middle of each half, courses 3-5) and the frontage forms'
// counters and glazed fronts (x from 3) ran into the five-wide door, so the door and the window
// beside it were one ragged hole. In a revision-7 ward (layColumn and wardMaterialAt call this
// there only) a jamb stands each side of the door and a lintel over it, framing each apart.
inline WardMaterial wardFrontJamb(const WardHouse &h,WardPoint at,int z,WardMaterial m) {
    using M=WardMaterial;
    if(h.kind!=WardBuilding::Cottage && h.kind!=WardBuilding::Bakery) return m;
    const int x=at.u-h.u,y=(at.v-h.v)*h.front,ax=magnitude(x);
    if(y!=h.halfV || z<1 || z>6 || ax>3 || m!=M::Air) return m;
    if(ax==3) return M::DarkWood;                // the jambs
    if(z==6) return M::Wood;                     // the lintel
    return m;
}

// Each family cottage reads as its own house from the street and from behind.
// The occupant's trade, the region's building habits and the lot choose a
// lifted loft end, the window rhythm, the entrance and the foundation course.
// The seat, its center door, rear door, workroom bay and table stay exactly
// where the household and its saved identity expect them.
struct Elevation { bool loft=false; int windows=0,porch=0,plinth=0; };
inline Elevation elevation(const WardHouse &h,Frontage form,unsigned lot,unsigned household,Biome land) {
    Elevation e;
    if(h.kind!=WardBuilding::Cottage || !lot || h.shop>=0)return e;
    const int trade=int(household%3); // 0 gardener, 1 linen weaver, 2 cooper
    const bool shop=form==Frontage::LowWorkshop || form==Frontage::Bakehouse;
    const bool upper=form==Frontage::CountingHouse || form==Frontage::Hayloft;
    // Coopers store staves under a raised end; weavers dry linen in a loft.
    const unsigned loftOdds=trade==2?2u:trade==1?3u:4u;
    e.loft=!shop && !upper && !h.lowEaves && ((lot>>19)%loftOdds)==0;
    e.windows=shop||upper?0:int((unsigned(trade)+(lot>>22))%4);
    // Ash country shelters its doors under a hood; marsh houses keep a posted porch.
    e.porch=shop?0:land==DeadLands?1:land==Swamp?2:int((lot>>24)%3);
    e.plinth=land==DeadLands || land==Savanna?2:land==Swamp?1:int((lot>>26)%3);
    // Open shop and loft fronts keep their counters and jambs; only the sill changes.
    if((shop || upper) && e.plinth==2)e.plinth=0;
    return e;
}
inline WardMaterial dressFrontage(const WardHouse &h,Frontage form,const Elevation &el,WardPoint at,int z,WardMaterial m) {
    using M=WardMaterial;
    const int x=at.u-h.u,y=(at.v-h.v)*h.front,ax=magnitude(x),ay=magnitude(y);
    const int w=h.halfU,d=h.halfV,e=h.eaves;
    if(ax>w+1 || ay>d+1 || z<=0)return m;
    // A raised end bay on the side away from the workroom. Its knee walls carry
    // the same roof three courses higher, with a gable where it meets the house.
    constexpr int Lift=3,LoftStart=4;
    if(el.loft && x>=LoftStart && z>e) {
        int mainTop=-1;
        for(int up=e+1;up<=e+14;++up) {
            const auto r=frontageVoxel(h,form,at,up);
            if(r==M::Roof || r==M::TileEdge)mainTop=up;
        }
        if(x==LoftStart && mainTop>=0 && z>mainTop && z<mainTop+Lift && ay<=d+1)
            return ay==d+1 || z==mainTop+Lift-1?M::DarkWood:M::Plaster;
        if(z<=e+Lift) {
            if(ax<=w && ay<=d && (x==w || ay==d)) {
                if(z==e+Lift)return M::DarkWood;
                // A small loft window in each long wall and the gable end.
                if(z==e+2 && ((ay==d && x==(w+LoftStart)/2) || (x==w && y==0)))return M::Air;
                return M::Plaster;
            }
            return M::Air;
        }
        return frontageVoxel(h,form,at,z-Lift);
    }
    // An entrance hood on oak brackets, or a posted porch over a flagged step.
    if(el.porch && y==d+1 && ax<=3) {
        if(z==6 && m==M::Air)return ax==3?M::TileEdge:M::Roof;
        if(ax==3 && m==M::Air) {
            if(el.porch==2 && z<=5)return z==1?M::Stone:M::DarkWood;
            if(el.porch==1 && z==5)return M::DarkWood;
        }
        return m;
    }
    // The shutters and window box belong to the original pair of windows.
    if(el.windows && y==d+1 && ax>3 && z>=2 && z<=5 && (m==M::Patina || m==M::DarkWood || m==M::Board))
        return M::Air;
    const bool sideWall=ax==w && ay<d && x>-w+3;
    const bool longWall=ay==d && ax<w && x>-w+3 && ax>2;
    if(!sideWall && !longWall)return m;
    const int along=sideWall?ay:ax,span=sideWall?d:w;
    // Foundation course: a timber sill on stone, or a taller dressed plinth.
    if(z==1 && el.plinth==1 && m==M::Stone)return M::DarkWood;
    if(z<2 || z>5)return m;
    if(!el.windows)return z==2 && el.plinth==2 && (m==M::Plaster || m==M::Wood || m==M::DarkWood)?M::Stone:m;
    const bool native=z>=3 && magnitude(along-span/2)<=1;
    bool window=native;
    switch(el.windows) {
        case 1: window=z>=3 && z<=4 && (along==1 || along==span-2); break;          // paired small lights
        case 2: window=z>=3 && z<=4 && along<=span/2+1; break; // one broad window
        case 3: window=z==5 && along>=1 && along<=span-1 && (along&1)==0; break;   // a row of high slits
        default: break;
    }
    if(window)return M::Air;
    if(z==2 && el.windows==2 && along<=span/2+1)return M::Wood; // sill
    if(z==2 && el.plinth==2 && (m==M::Plaster || m==M::Wood || m==M::DarkWood))return M::Stone;
    if(m==M::Air && native)return el.plinth==2 && z==2?M::Stone:M::Plaster;
    return m;
}
// Tiered houses only. A second storey (h.lowEaves>0) gets a boarded upper floor at the
// ground storey's plate and a row of upper windows on every wall; an open counter or
// counting-house front is closed above its lintel. A stall-front shop carries a striped
// awning over its counter, one column out from the wall; its outer row lies outside the
// house loop and is laid by the builder (shopAwning).
inline int shopAwningZ(const WardHouse &h) { return h.lowEaves ? h.lowEaves : h.eaves-1; }
inline WardMaterial dressStorey(const WardHouse &h,Frontage form,WardPoint at,int z,WardMaterial m) {
    using M=WardMaterial;
    const int x=at.u-h.u,y=(at.v-h.v)*h.front,ax=magnitude(x),ay=magnitude(y);
    const int w=h.halfU,d=h.halfV,low=h.lowEaves;
    if(ax>w+1 || ay>d+1 || z<=0)return m;
    if(h.shop>=0 && form==Frontage::LowWorkshop && y==d+1 && x>=3 && x<=w-1 && z==shopAwningZ(h) && m==M::Air)
        return (x&1)?M::Canvas:M::CanvasLight;
    if(!low || z<low)return m;
    if(ax<w && ay<d)return z==low && m==M::Air ? M::Board : m;
    const int plate=form==Frontage::CountingHouse ? h.eaves+1 : form==Frontage::LowWorkshop ? h.eaves-1 : h.eaves;
    if(h.shop>=0 && y==d && ax<w && m==M::Air && z<plate) {
        if(z==low)return M::DarkWood;
        m=M::Plaster;
    }
    const bool sideWall=ax==w && ay<d, longWall=ay==d && ax<w;
    if((sideWall || longWall) && (z==low+2 || z==low+3) && (m==M::Plaster || m==M::Board || m==M::Wood)) {
        const int along=sideWall?ay:ax,span=sideWall?d:w;
        if(magnitude(along-span/2)<=1 && along>0)return M::Air;
    }
    return m;
}
#include "HouseWorkrooms.inl"

// Small working yards live alongside the doorstep, never on the household's
// five-wide path. Each profile includes its own footing and load-bearing wood.
inline WardMaterial yardVoxel(Frontage form,int x,int y,int z,unsigned lot) {
    using M=WardMaterial;
    const int ax=magnitude(x);
    if(ax>2 || y<0 || y>3 || z<0) return M::Air;
    if(z==0) return form==Frontage::CrossGable || form==Frontage::Dormer ? M::Soil:M::Flagstone;
    if(form==Frontage::Bakehouse) {
        if(y>=1 && ax<=1 && z==1) return M::Stone;
        if(y>=1 && ax<=1 && z==2) return y==1 && !x?M::Ash:M::Chimney;
        if(y>=1 && ax<=1 && z==3) return M::TileEdge;
        if(y==3 && !x && z==4) return M::Chimney;
    } else if(form==Frontage::Hayloft) {
        if(ax==2 && (y==0 || y==3) && z<=2) return M::DarkWood;
        if(y>0 && ax<2 && z<3) return z==2 && x==0?M::CanvasLight:M::Brass;
        if((y==0 || y==3) && z==2) return M::Board;
    } else if(form==Frontage::Longhouse) {
        if(y<=2 && ax<=1 && z==1) return y&1?M::DarkWood:M::Wood;
        if(y<=1 && ax<=1 && z==2) return y&1?M::Wood:M::DarkWood;
        if(ax==2 && y<3 && z<=2) return M::Stone;
    } else {
        if((y==0 || y==3 || ax==2) && z==1) return M::Board;
        if(ax<=1 && y>=1 && y<=2 && z<=2) return M::Patina;
        if(!x && y==2 && z==3) return (lot&1)?M::CanvasLight:M::Stew;
        if(form==Frontage::Dormer && y==3 && ax==2 && z<=4) return M::Wood;
        if(form==Frontage::Dormer && y==3 && z==4) return M::DarkWood;
    }
    return M::Air;
}
}
