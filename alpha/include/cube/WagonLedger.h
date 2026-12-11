#pragma once
#include "cube/BytesIO.h"
#include <utility>
#include <vector>
namespace cube::wagon_ledger {
using Towns=std::vector<std::pair<int,int>>;
constexpr int Capacity=256;
inline bool read(BytesIO &bytes,Towns &out) {
    if(bytes.size()<int(sizeof(int))) return false;
    int count=0; bytes.read(&count,sizeof(count));
    if(count<0 || count>Capacity || bytes.size()!=int(sizeof(int))*(1+2*count)) return false;
    Towns towns;
    for(int i=0;i<count;++i) {
        int xy[2]={}; bytes.read(xy,sizeof(xy));
        if(xy[0]<0 || xy[1]<0 || xy[0]>=0x1000000 || xy[1]>=0x1000000) return false;
        towns.emplace_back(xy[0],xy[1]);
    }
    out.swap(towns);
    return true;
}
inline void write(const Towns &towns,BytesIO &bytes) {
    const int count=int(towns.size()); bytes.write(&count,sizeof(count));
    for(const auto &t:towns){const int xy[2]={t.first,t.second};bytes.write(xy,sizeof(xy));}
}
enum class Charge { Paid, Short, Unavailable };
template<class Money,class Save>
Charge board(Money &purse,int &fare,Save save) {
    if(fare==0) return Charge::Paid;
    if(fare<0 || purse<fare) return Charge::Short;
    purse-=fare;
    if(!save()) { purse+=fare;return Charge::Unavailable; }
    fare=0;
    return Charge::Paid;
}
}
