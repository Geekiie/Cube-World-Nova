#pragma once
// 2.2.16: the drawn size of Alpha's furniture models (data1.db, read with
// nova-wave\notes2216\tools\dump_models.py). GameControllerRender draws a static object at one
// uniform scale, size[0] / the model's width, so its drawn depth and height follow the model, not
// size[1] and size[2] (which only collide). The player: "Some things still spawn in walls like the big pot
// at the bakery merged into the wall" and "Display objects still float above tables in shops": a
// piece is placed by what it draws, and a ware is laid on the surface the model draws.
#include "cube/Zone.h"

namespace cube::furniture {
// Model box (voxels), the occupied part of it, and the height of the surface a thing is set on at
// the middle of the piece (its top board, a crate's bottom inside the rim, a stand's counter).
struct Model { int w,d,h; int x0,y0,x1,y1; int surface; };
inline const Model *model(int type) {
    static const Model table={9,9,3,0,0,8,8,3},counter={26,7,7,0,0,25,6,7},barrel={13,13,14,0,0,12,12,14},
        crate={10,10,10,0,0,9,9,10},open={10,10,5,0,0,9,9,1},sack={13,13,11,1,1,12,12,11},stool={5,5,5,0,0,4,4,3},
        bench={13,5,4,0,0,12,4,2},bed={10,14,9,0,0,9,13,9},bedtable={7,7,10,0,0,6,6,10},cupboard={14,7,21,0,0,13,6,19},
        desk={19,8,7,0,0,18,7,7},shelf={14,7,21,0,2,13,6,19},shelfLow={14,7,16,0,0,13,6,15},stand={20,10,18,0,0,19,9,9},
        furnace={10,10,17,0,0,9,9,17},anvil={7,14,8,0,0,6,13,8},saw={9,20,16,0,2,7,19,10},workbench={9,12,7,0,0,8,11,6},
        wheel={9,12,16,0,0,8,11,14},loom={9,5,15,0,0,8,4,15},chest={23,16,10,0,0,22,15,10},box={20,10,10,0,0,19,9,10},
        vase={5,5,7,0,0,4,4,7},urn={14,16,26,0,0,13,15,24},jar={12,12,30,0,0,11,11,30},fire={35,35,12,1,3,33,31,9},
        bench2={9,14,9,1,1,7,13,8},door={6,3,9,0,0,5,2,9};
    switch(type) {
    case StaticObjectTable: return &table;
    case StaticObjectCounter: return &counter;
    case StaticObjectBarrel: return &barrel;
    case StaticObjectCrate: return &crate;
    case StaticObjectOpenCrate: return &open;
    case StaticObjectSack: return &sack;
    case StaticObjectStool: return &stool;
    case StaticObjectBench: return &bench;
    case StaticObjectBed: return &bed;
    case StaticObjectBedTable: return &bedtable;
    case StaticObjectCupboard: return &cupboard;
    case StaticObjectDesktop: return &desk;
    case StaticObjectShelf1: case StaticObjectCastleShelf1: case StaticObjectStoneShelf1: case StaticObjectSandstoneShelf1: return &shelf;
    case StaticObjectShelf2: case StaticObjectShelf3: case StaticObjectCastleShelf2: case StaticObjectCastleShelf3:
    case StaticObjectStoneShelf2: case StaticObjectStoneShelf3: case StaticObjectSandstoneShelf2: case StaticObjectSandstoneShelf3: return &shelfLow;
    case StaticObjectMarketStand1: case StaticObjectMarketStand2: case StaticObjectMarketStand3: return &stand;
    case StaticObjectFurnace: return &furnace;
    case StaticObjectAnvil: return &anvil;
    case StaticObjectSaw: return &saw;
    case StaticObjectWorkbench: return &workbench;
    case StaticObjectSpinningWheel: return &wheel;
    case StaticObjectLoom: return &loom;
    case StaticObjectChest: return &chest;
    case StaticObjectFlowerBox1: case StaticObjectFlowerBox2: case StaticObjectFlowerBox3: return &box;
    case StaticObjectVase1: case StaticObjectVase2: case StaticObjectVase3: case StaticObjectVase4: return &vase;
    case StaticObjectVase5: case StaticObjectVase6: return &urn;
    case StaticObjectVase7: case StaticObjectVase8: case StaticObjectVase9: return &jar;
    case StaticObjectCampfire: return &fire;
    case StaticObjectCustomizationBench: return &bench2;
    case StaticObjectDoor: return &door;
    default: return nullptr;
    }
}
// The surface a ware is set on, in blocks above the piece's base, for a piece drawn size0 wide.
inline float top(int type,float size0) {
    const Model *m=model(type);
    return m ? float(m->surface)*size0/float(m->w) : 1.f;
}
// The drawn half extents (blocks) across the piece's width and its depth, about its centre.
inline float halfWidth(int type,float size0) { const Model *m=model(type); return m ? .5f*size0*float(m->x1-m->x0+1)/float(m->w) : .5f*size0; }
inline float halfDepth(int type,float size0) { const Model *m=model(type); return m ? .5f*size0*float(m->y1-m->y0+1)/float(m->w) : .5f*size0; }
// The largest size0 at which the piece draws within w x d blocks (its width across w).
inline float fit(int type,float size0,float w,float d) {
    const Model *m=model(type);
    if(!m) return size0;
    const float sx=float(m->x1-m->x0+1)/float(m->w),sy=float(m->y1-m->y0+1)/float(m->w);
    float s=size0;
    if(s*sx>w) s=w/sx;
    if(s*sy>d) s=d/sy;
    return s;
}
}
