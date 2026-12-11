// 2.2.224 points of interest (FRAMEWORK engineer, notes2222x\poi-framework.md): Overgrown Caverns (0), Dripstone
// Cave (4), Firefly Hollow (8), Mushroom Meadow (9), one file each. Included by CavernPoi.inl inside
// caverns::landscape::poi.
// NOVA_POI_ONLY_LOOK (probes): one biome's file only, so work in progress on another never stops a probe build.
#if !defined(NOVA_POI_ONLY_LOOK) || NOVA_POI_ONLY_LOOK==0
#include "cube/poi/PoiOvergrown.inl"
#else
inline Set setOvergrown(){return {};}
#endif
#if !defined(NOVA_POI_ONLY_LOOK) || NOVA_POI_ONLY_LOOK==4
#include "cube/poi/PoiDripstone.inl"
#else
inline Set setDripstone(){return {};}
#endif
#if !defined(NOVA_POI_ONLY_LOOK) || NOVA_POI_ONLY_LOOK==8
#include "cube/poi/PoiFirefly.inl"
#else
inline Set setFirefly(){return {};}
#endif
#if !defined(NOVA_POI_ONLY_LOOK) || NOVA_POI_ONLY_LOOK==9
#include "cube/poi/PoiMushroom.inl"
#else
inline Set setMushroom(){return {};}
#endif
inline Set setFramework(int look) {
    switch(look) {
    case 0:return setOvergrown();
    case 4:return setDripstone();
    case 8:return setFirefly();
    case 9:return setMushroom();
    default:return {};
    }
}
