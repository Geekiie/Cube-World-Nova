#pragma once
#include "cube/Item.h"
namespace cube {namespace guild {
constexpr int FirstGather=150, GatherCount=18, FirstTrophy=168, TrophyCount=24;
constexpr int SurfaceGatherCount=6;
constexpr int GalleryThemeCount=(GatherCount-SurfaceGatherCount)/2;
inline int galleryMaterial(int theme,int variant) { return FirstGather+SurfaceGatherCount+2*theme+variant; }
Item goods(int id);
const wchar_t *goodsName(int id);
const wchar_t *quarryName(int index);
int trophyForRace(int race);
int trophyRace(int index);
} }
