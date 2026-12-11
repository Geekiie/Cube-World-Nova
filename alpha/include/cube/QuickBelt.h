#pragma once
#include "cube/Inventory.h"
#include "cube/BytesIO.h"
#include "cube/TravelBottles.h"
#include <limits>
#include <unordered_map>

namespace cube { namespace belt {
using Slot=plasma::Vector<2,int>;
// Patch 752 (the player: "You should be able to eat any food or potion at any level"): a provision's level no longer
// has to be within the traveler's; the level is still passed so the callers stay as they were.
inline bool usable(const ItemStack &stack,int level) {
    (void)level;
    return stack.quantity>0 && stack.item.category==ItemCategoryConsumable;
}
inline bool same(const Item &a,const Item &b) {
    return a.category==ItemCategoryConsumable && a==b;
}
// A type of provision stays selected across stacks. Before a traveler chooses, show the first usable stack.
inline Slot find(const Inventory &bag,int level,const Item &choice,int *total=nullptr) {
    Slot first(-1,-1);
    const Item *kind=choice.category==ItemCategoryConsumable?&choice:nullptr;
    if(total)*total=0;
    for(int t=0;t<int(bag.m_inventoryTabs.size());++t)
        for(int i=0;i<int(bag.m_inventoryTabs[t].size());++i) {
            const auto &stack=bag.m_inventoryTabs[t][i];
            if(!usable(stack,level) || (kind && !same(stack.item,*kind)))continue;
            if(first[0]<0) {
                first={t,i};
                if(!total)return first;
                kind=&stack.item;
            }
            const int room=(std::numeric_limits<int>::max)()-*total;
            *total+=stack.quantity<room?stack.quantity:room;
        }
    return first;
}
inline std::vector<Slot> choices(const Inventory &bag,int level) {
    std::vector<Slot> result;
    std::unordered_multimap<unsigned,Slot> seen;
    for(int tab=0;tab<int(bag.m_inventoryTabs.size());++tab)for(int slot=0;slot<int(bag.m_inventoryTabs[tab].size());++slot) {
        const auto &stack=bag.m_inventoryTabs[tab][slot];
        if(!usable(stack,level))continue;
        const auto &item=stack.item;
        const unsigned key=item.modifier^(unsigned(item.id)<<24)^(unsigned(item.rarity)<<16)^unsigned(static_cast<unsigned short>(item.level));
        const auto range=seen.equal_range(key);
        bool known=false;
        for(auto i=range.first;i!=range.second;++i) {
            const auto &at=i->second;
            if(same(bag.m_inventoryTabs[at[0]][at[1]].item,item)){known=true;break;}
        }
        if(!known){Slot at(tab,slot);seen.emplace(key,at);result.push_back(at);}
    }
    return result;
}
inline int ring(int n,int count) {
    if(count<=0)return -1;
    const int r=n%count;return r<0?r+count:r;
}
inline unsigned bottle(const Inventory &bag,int level,const Item &choice) {
    const auto slot=find(bag,level,choice);
    return slot[0]<0?0:unsigned(travel::glass(bag.m_inventoryTabs[slot[0]][slot[1]].item));
}
// Optional tagged block before the lifeway record. Older readers skip it by length.
constexpr unsigned Tag=0x31544c42;
inline void write(BytesIO &stream,const Item &choice) {
    if(choice.category!=ItemCategoryConsumable || choice.spiritCount<0 || choice.spiritCount>Item::SpiritCapacity)return;
    const unsigned length=16+8*unsigned(choice.spiritCount);
    stream.write(&Tag,4);stream.write(&length,4);
    stream.write(&choice.id,1);stream.write(&choice.rarity,1);stream.write(&choice.material,1);
    const unsigned char version=2,count=static_cast<unsigned char>(choice.spiritCount);
    stream.write(&version,1);stream.write(&choice.level,2);
    stream.write(&choice.modifier,4);stream.write(&choice.formulaCategory,4);stream.write(&choice.flags,1);stream.write(&count,1);
    for(int i=0;i<choice.spiritCount;++i) {
        const auto &s=choice.spirits[i];
        for(int k=0;k<3;++k)stream.write(&s.position[k],1);
        stream.write(&s.material,1);stream.write(&s.level,4);
    }
}
inline void read(BytesIO &stream,Item &choice,const Inventory *bag=nullptr) {
    if(stream.size()-stream.m_offset<8)return;
    const int begin=stream.m_offset;unsigned tag=0,length=0;
    stream.read(&tag,4);stream.read(&length,4);
    if(tag!=Tag){stream.m_offset=begin;return;}
    if(length>unsigned(stream.size()-stream.m_offset)){stream.m_offset=stream.size();return;}
    const int end=stream.m_offset+int(length);
    if(length<6){stream.m_offset=end;return;}
    Item item;unsigned char version=0;
    stream.read(&item.id,1);stream.read(&item.rarity,1);stream.read(&item.material,1);
    stream.read(&version,1);stream.read(&item.level,2);
    item.category=ItemCategoryConsumable;
    if(version==1 && length==6) {
        if(bag)for(const auto &tab:bag->m_inventoryTabs)for(const auto &s:tab) {
            const auto &a=s.item;
            if(s.quantity>0 && a.category==item.category && a.id==item.id && a.rarity==item.rarity &&
               a.material==item.material && a.level==item.level){choice=a;return;}
        }
        choice=item;return;
    }
    if(version!=2 || length<16){stream.m_offset=end;return;}
    unsigned char count=0;
    stream.read(&item.modifier,4);stream.read(&item.formulaCategory,4);stream.read(&item.flags,1);stream.read(&count,1);
    if(count>Item::SpiritCapacity || length!=16+8u*count){stream.m_offset=end;return;}
    item.spiritCount=count;
    for(int i=0;i<count;++i) {
        auto &s=item.spirits[i];
        for(int k=0;k<3;++k)stream.read(&s.position[k],1);
        stream.read(&s.material,1);stream.read(&s.level,4);
    }
    choice=item;
}
} }
