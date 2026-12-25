#pragma once
#include "cube/VigilRuntime.h"
#include <algorithm>
#include <string>
namespace cube::vigil {
struct Quote {
    Item base,cost;
    int price=0,owned=0,cubes=0,paint[2]={};
    bool allowed=false;
    std::wstring title,effect,reason;
};
constexpr int Recipes=goods::Recipes;
Quote quote(GameController &,const Item &original,int recipe);
bool temper(GameController &,const Item &original,const Item &draft,int recipe);
namespace smith {
inline Work identity(const Item &item) {
    Work result;
    if(item.category!=ItemCategoryWeapon||item.spiritCount<0||item.spiritCount>Item::SpiritCapacity)return result;
    // Stable under equipping, bag movement, reconnect and the removal of overlays.
    unsigned a=2166136261u,b=0x9034f615u;
    auto mix=[&](unsigned x){a=(a^x)*16777619u;b=(b+x+0x9e3779b9u)*65599u;};
    mix(item.id);mix(item.modifier);mix(item.material);mix(item.level);mix(item.flags);
    mix(item.rarity);mix(item.formulaCategory);
    for(int j=0;j<item.spiritCount;++j) {
        const auto &p=item.spirits[j];
        if(goods::overlay(p))continue;
        for(int axis=0;axis<3;++axis)mix(p.position[axis]);
        mix(p.material);mix(p.level);
    }
    result.lo=a|1;result.hi=b;
    result.tier=item.rarity>=ItemRarityYellow?2:item.rarity==ItemRarityPurple?1:0;
    return result;
}
inline int find(const Supplies &bag,const Work &key,bool create=false) {
    if(!key.lo)return -1;
    int vacant=-1;
    for(int j=0;j<32;++j) {
        auto &w=bag.work[j];
        if(w.lo==key.lo&&w.hi==key.hi)return j;
        if(!w.lo&&vacant<0)vacant=j;
    }
    return create?vacant:-1;
}
inline int pigment(int id,int index) {
    const unsigned rgb=goods::book[id].color;
    return int(0x4a000000u|(index?((rgb>>1)&0x7f7f7fu)+0x686868u:rgb));
}
inline int stone(const Work &w,int rank) {
    if(rank>=(w.tier?5:10))return goods::Slab;
    return w.tier?(w.tier==1?goods::Twinkle:goods::Scale):goods::Small+(rank-1)/3;
}
inline void apply(Item &item,const Work &w,bool gem=true) {
    goods::unwork(item);
    const int size=(std::min)(int(w.count),int(w.rank)*2+(gem&&w.gem?2:0));
    for(int j=0;j<size&&j<22&&item.spiritCount<Item::SpiritCapacity;++j) {
        const int id=j>=w.rank*2?w.gem:stone(w,1+j/2);
        if(id<goods::Small||id>=goods::Shrink)break;
        auto &s=item.spirits[item.spiritCount++];
        s.material=ItemMaterialIron;s.level=pigment(id,j%2);
        for(int d=0;d<3;++d)s.position[d]=w.xyz[j][d];
    }
}
inline int reagent(int recipe,const Work &w) {
    return recipe?goods::Refined+recipe-1:stone(w,w.rank+1);
}
inline int charge(int recipe,const Work &w) {
    if(recipe||w.rank>=(w.tier?4:9))return 1;
    return w.tier?1<<w.rank:2+2*(w.rank%3);
}
inline bool available(unsigned gifts,int recipe) {
    if(recipe<4||recipe==16)return true;
    constexpr int seals[]={goods::Reedwatch,goods::Sage,goods::Starwell,goods::Glasskiln};
    return recipe<=15&&(gifts&goods::giftBit(seals[(recipe-4)/3]));
}
inline std::wstring lockedBy(int recipe) {
    constexpr int seals[]={goods::Reedwatch,goods::Sage,goods::Starwell,goods::Glasskiln};
    return std::wstring(L"Requires ")+goods::book[seals[(recipe-4)/3]].name;
}
inline Quote plan(const Passport &b,const Record &r,const Item &original,int recipe) {
    Quote q;
    if(unsigned(recipe)>=Recipes)return q;
    auto key=identity(original);
    int at=find(b.bag,key,true);
    if(at<0){q.reason=key.lo?L"No more space at this forge.":L"Choose a weapon.";return q;}
    auto w=b.bag.work[at];if(!w.lo)w=key;
    q.base=original;apply(q.base,w,recipe==0);
    int id=reagent(recipe,w),limit=w.tier?5:10;
    q.cost=goods::stack(id);q.price=charge(recipe,w);q.owned=b.bag.quantity[id];
    q.cubes=recipe==16?0:2;
    for(int j=0;j<2;++j)q.paint[j]=pigment(id,j);
    q.title=recipe?goods::book[id].name:L"Reinforce  +"+std::to_wstring(w.rank)+
        (w.rank<limit?L"  >  +"+std::to_wstring(w.rank+1):L"");
    q.effect=recipe?goods::book[id].tip:(w.tier?L"+10% attack per rank":L"+5% attack per rank");
    if(!recipe&&w.rank>=limit)q.reason=L"Fully reinforced.";
    else if(recipe==16&&!w.gem)q.reason=L"No infusion to remove.";
    else if(recipe&&id==w.gem)q.reason=L"Already infused.";
    else if(!available(r.gifts,recipe))q.reason=lockedBy(recipe);
    else if(q.base.spiritCount+q.cubes>Item::SpiritCapacity)q.reason=L"Not enough empty cube slots.";
    else if(q.owned<q.price)q.reason=std::wstring(L"Need ")+std::to_wstring(q.price)+(q.price>1?L" x ":L" ")+goods::book[id].name;
    else q.allowed=true;
    return q;
}
inline bool forge(Passport &b,const Record &r,const Interaction &order) {
    const int recipe=order.homeRevision-Forge;
    auto draft=order.item;
    const int count=recipe==16?0:2;
    if(unsigned(recipe)>=Recipes||draft.spiritCount<count||draft.spiritCount>Item::SpiritCapacity)return false;
    Item original=draft;original.spiritCount-=count;
    const auto q=plan(b,r,original,recipe);
    if(!q.allowed||q.base!=original)return false;
    auto key=identity(original);int at=find(b.bag,key,true);if(at<0)return false;
    auto &w=b.bag.work[at];
    if(!w.lo)w=key;
    if(order.pickupKey!=w.order)return false;
    const int id=reagent(recipe,w);
    const int start=w.rank*2;
    if(start+count>22)return false;
    if(!recipe&&w.gem) {
        if(start+4>22)return false;
        std::memmove(w.xyz+start+2,w.xyz+start,sizeof(w.xyz[0])*2);
    }
    for(int j=0;j<count;++j) {
        auto &p=draft.spirits[original.spiritCount+j];
        if(p.level!=q.paint[j]||p.material!=ItemMaterialIron)return false;
        for(int h=0;h<original.spiritCount+j;++h)if(!(draft.spirits[h].position!=p.position))return false;
        for(int d=0;d<3;++d) {
            int x=p.position[d];if(x<-120||x>120)return false;
            w.xyz[start+j][d]=static_cast<signed char>(x);
        }
    }
    if(recipe)w.gem=static_cast<unsigned char>(recipe==16?0:id);else ++w.rank;
    w.count=static_cast<unsigned char>(w.rank*2+(w.gem?2:0));
    ++w.order;b.bag.quantity[id]-=q.price;return true;
}
}
}
