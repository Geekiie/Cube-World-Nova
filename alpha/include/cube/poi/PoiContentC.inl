// 2.2.224 points of interest, CONTENT C (notes2222x\poi-c.md). Included by CavernPoi.inl inside
// caverns::landscape::poi. Haunted Mineshaft (52), Glass Desert Hollow (53), Coral Grotto (64), Witchlight Bog (65),
// Troll Kingdom (67), Minotaur Labyrinth (68), Silkweb Hollows (71), Void Gardens (72), Crystal Cathedral (76):
// twenty each, one file a biome, sharing the shapes in PoiCKit.inl.
#include "cube/poi/PoiCKit.inl"
#include "cube/poi/PoiCMineshaft.inl"
#include "cube/poi/PoiCDesert.inl"
#include "cube/poi/PoiCCoral.inl"
#include "cube/poi/PoiCBog.inl"
#include "cube/poi/PoiCTroll.inl"
#include "cube/poi/PoiCMaze.inl"
#include "cube/poi/PoiCSilk.inl"
#include "cube/poi/PoiCVoid.inl"
#include "cube/poi/PoiCCathedral.inl"
inline Set setC(int look) {
    switch(look) {
    case 52:return {mineshaft::set,int(sizeof(mineshaft::set)/sizeof(*mineshaft::set))};
    case 53:return {desert::set,int(sizeof(desert::set)/sizeof(*desert::set))};
    case 64:return {coral::set,int(sizeof(coral::set)/sizeof(*coral::set))};
    case 65:return {bog::set,int(sizeof(bog::set)/sizeof(*bog::set))};
    case 67:return {troll::set,int(sizeof(troll::set)/sizeof(*troll::set))};
    case 68:return {maze::set,int(sizeof(maze::set)/sizeof(*maze::set))};
    case 71:return {silk::set,int(sizeof(silk::set)/sizeof(*silk::set))};
    case 72:return {voidg::set,int(sizeof(voidg::set)/sizeof(*voidg::set))};
    case 76:return {cathedral::set,int(sizeof(cathedral::set)/sizeof(*cathedral::set))};
    default:return {};
    }
}
