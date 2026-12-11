// 2.2.224 points of interest, CONTENT A (notes2222x\poi-a.md). Included by CavernPoi.inl inside
// caverns::landscape::poi. Return the biome's Set for each look this file holds, an empty Set otherwise.
// See notes2222x\poi-framework.md (INTERFACE READY) and poi/PoiFramework.inl for worked examples.
// Nine sets of twenty, one file each (PoiA_<biome>.inl), over a shared kit (PoiA_Kit.inl).
#include "cube/poi/PoiA_Kit.inl"
#include "cube/poi/PoiA_Limestone.inl"
#include "cube/poi/PoiA_Glowworm.inl"
#include "cube/poi/PoiA_Mudroot.inl"
#include "cube/poi/PoiA_Amberstone.inl"
#include "cube/poi/PoiA_Brass.inl"
#include "cube/poi/PoiA_Stillwater.inl"
#include "cube/poi/PoiA_Goblin.inl"
#include "cube/poi/PoiA_BatRoost.inl"
#include "cube/poi/PoiA_Beetle.inl"
inline Set setA(int look) {
    switch(look) {
    case 10:return {limestoneSet,int(sizeof(limestoneSet)/sizeof(*limestoneSet))};
    case 11:return {glowwormSet,int(sizeof(glowwormSet)/sizeof(*glowwormSet))};
    case 12:return {mudrootSet,int(sizeof(mudrootSet)/sizeof(*mudrootSet))};
    case 13:return {amberstoneSet,int(sizeof(amberstoneSet)/sizeof(*amberstoneSet))};
    case 17:return {brassSet,int(sizeof(brassSet)/sizeof(*brassSet))};
    case 18:return {stillwaterSet,int(sizeof(stillwaterSet)/sizeof(*stillwaterSet))};
    case 24:return {goblinSet,int(sizeof(goblinSet)/sizeof(*goblinSet))};
    case 25:return {batRoostSet,int(sizeof(batRoostSet)/sizeof(*batRoostSet))};
    case 26:return {beetleSet,int(sizeof(beetleSet)/sizeof(*beetleSet))};
    default:return {};
    }
}
