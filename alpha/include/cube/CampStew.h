#pragma once
#include "cube/Item.h"
#include "cube/ItemIds.h"

namespace cube { namespace stew {
enum Recipe { Empty, Pumpkin, Onion, Mushroom };
constexpr unsigned BowlMark=0x53544500;
constexpr int SimmerSeconds=90; // nine real seconds at the ordinary world rate
struct Pot {
    long long started=0;
    int recipe=Empty, portions=0, level=1, magic=0x31575453;
    bool valid() const {
        if(magic!=0x31575453 || level<1 || level>32767 || started<0 || started>2147483648LL*86400)return false;
        if(recipe==Empty || recipe==Pumpkin)return !portions && !started;
        return (recipe==Onion || recipe==Mushroom) && portions>=1 && portions<=2;
    }
    long long display() const {return started*16+portions*4+recipe;}
};
inline long long clock(int day,int time){return static_cast<long long>(day)*86400+time/1000;}
inline int portions(long long state){return int((state/4)%4);}
inline bool ready(long long state,long long now){
    const auto start=state/16;
    return portions(state)>0 && (now<start || now-start>=SimmerSeconds);
}
inline const wchar_t *label(const Item &item) {
    if(item.category!=ItemCategoryConsumable || item.id!=ConsumableGinsengSoup)return nullptr;
    if(item.modifier==BowlMark+Onion)return L"Pumpkin and Onion Stew";
    if(item.modifier==BowlMark+Mushroom)return L"Woodland Pumpkin Broth";
    return nullptr;
}
} }
