#pragma once
#include "cube/Fieldcraft.h"
#include "cube/TownDepths.h"

namespace cube::mine_counter {
constexpr int Mark=0x4d430020;
enum Sample { Herb,Specimen,Meal,Flask,Samples };
inline int theme(int tag) {
    const int result=town_depths::themeOf(tag);
    return town_depths::marked(tag) && town_depths::roleOf(tag)==town_depths::Quartermaster &&
           town_depths::floorOf(tag)<town_depths::MaxFloors && result<town_depths::ThemeCount?result:-1;
}
// Each counter picks the herb, specimen, meal and flask belonging to its own mine.
struct StockLine {int first,stride;};
inline constexpr StockLine goods[Samples]={
    {fieldcraft::Herb,1},
    {5,10},
    {fieldcraft::FirstPattern+5,10},
    {fieldcraft::FirstPattern+7,10}
};
inline constexpr int item(int theme,int sample) {
    return goods[sample].first+theme*goods[sample].stride;
}
inline const wchar_t *greeting(int theme) {
    constexpr const wchar_t *verses[]={
        L"See the little blue seeds in my saltcakes? Crystal roe and lapis horsetail. The crawlers leave the roe in the quarry.",
        L"Tarnish lichen thickens the roux. One bladder from an oilwell slug will fill that whole pan.",
        L"Pearl reed and cray roe for the bisque. I strain the roe before the reed goes into the pot.",
        L"Give twining sorrel a twist to bruise it. The grubs' sweet comb melts into the leaves for the Root Roast.",
        L"Save the soft morel caps. We simmer them with ember morel until the dyer's pot turns the colour of brick.",
        L"Burial starwort goes into the dough. That sweet binding is paper honey from the little parchment mites."};
    return verses[theme];
}
}
