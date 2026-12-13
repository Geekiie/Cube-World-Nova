#pragma once
#include "cube/Inventory.h"
#include "cube/Interaction.h"
#include "cube/ItemIds.h"
#include <algorithm>

namespace cube::coin_drop {
constexpr int Payment=0x434f494e;
constexpr int metals[]={ItemMaterialCopper,ItemMaterialSilver,ItemMaterialGold};
constexpr int units[]={1,CopperPerSilver,CopperPerGold};
struct Selection {
    bool open=false;
    int metal=0,count=1;
    int available(int balance) const {
        return std::clamp(balance/units[metal],0,32767);
    }
    void adjust(int balance,int delta) {
        count=std::clamp(count+delta,1,(std::max)(1,available(balance)));
    }
    bool payable(int balance) const {
        return open && count>0 && count<=available(balance);
    }
};
inline Selection &panel() {static Selection s;return s;}

// The character save owns the purse, just like a carried stack. Queue and
// debit it once on confirmation. A remote host has no copy of the bag.
template<class Queue>
inline bool pay(Selection &s,int &balance,Queue &queue) {
    if(!s.payable(balance))return false;
    Interaction drop;
    drop.type=InteractionDrop;
    drop.homeRevision=Payment;
    drop.item.category=ItemCategoryCoin;
    drop.item.id=CoinCoin;
    drop.item.level=short(s.count);
    drop.item.material=static_cast<unsigned char>(metals[s.metal]);
    queue.push_back(drop);
    balance-=s.count*units[s.metal];
    s={};
    return true;
}
inline bool decode(const Interaction &drop,Item &out) {
    if(drop.type!=InteractionDrop || drop.homeRevision!=Payment ||
       drop.item.category!=ItemCategoryCoin || drop.item.id!=CoinCoin ||
       drop.item.level<=0 || !Inventory::currencyUnit(drop.item))return false;
    out=Item();
    out.category=ItemCategoryCoin;
    out.id=CoinCoin;
    out.material=drop.item.material;
    out.level=drop.item.level;
    return true;
}
}
