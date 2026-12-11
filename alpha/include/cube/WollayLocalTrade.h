#pragma once
#include "cube/Zone.h"
#include "cube/ItemIds.h"
#include <algorithm>

namespace cube {namespace local {
struct Offering {int mushroom=-1,water=-1,fiber=-1;};
template<class Accessible>
Offering ingredients(const std::vector<Zone::ZoneItem> &items,Accessible eligible)
{
    Offering f;
    for(int i=0;i<int(items.size());++i){
        const auto &d=items[i];
        if(d.dropDay<0 || d.flags || d.item.category!=ItemCategoryMaterial || !eligible(d))continue;
        if(d.item.id==MaterialItemMushroom)f.mushroom=i;
        if(d.item.id==MaterialItemWaterFlask)f.water=i;
        if(d.item.id==MaterialItemFiber)f.fiber=i;
    }
    return f;
}
inline bool prepareGoods(std::vector<Zone::ZoneItem> &items,Reply answer,const Offering &f,const Zone::ZoneItem &gift)
{
    if(answer==Dinner){
        int last=(std::max)(f.mushroom,f.water),first=(std::min)(f.mushroom,f.water);
        if(first<0 || last>=int(items.size()) || first==last)return false;
        items.erase(items.begin()+last);items.erase(items.begin()+first);
    }else if(answer==Thread){
        if(f.fiber<0 || f.fiber>=int(items.size()))return false;
        items.erase(items.begin()+f.fiber);
    }else if(answer!=Bathstone && answer!=FullBowl)return false;
    items.push_back(gift);return true;
}
template<class Write>
bool commitGoods(std::vector<Zone::ZoneItem> &live,std::vector<Zone::ZoneItem> &next,Write write)
{
    next.swap(live);
    if(write())return true;
    next.swap(live);return false;
}
} }
