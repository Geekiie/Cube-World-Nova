#pragma once
#include "cube/BytesIO.h"
#include "cube/Inventory.h"
#include "cube/Interaction.h"
#include <limits>
#include <string>

namespace cube::wollay {
constexpr int CampKit=202;
namespace camp_roll {
constexpr int Pitch=0x43415201, Paid=0x43415202;
using Number=long long;

inline Number number(const Interaction &a) {
    if(a.position[0]<0)return 0;
    return (Number(a.position[0])<<32)|a.pickupKey;
}
inline void stamp(Interaction &a,Number id,int seed) {
    a.position[0]=int(id>>32);
    a.position[1]=seed;
    a.pickupKey=unsigned(id);
}
inline bool kit(const Item &i) {
    return i.category==ItemCategorySpecial && i.id==CampKit &&
           i.spiritCount>=0 && i.spiritCount<=Item::SpiritCapacity;
}
struct Ledger {
    Number last=0;
    int pending=0,version=1;
    bool valid() const {return version==1 && last>0 && (pending==0 || pending==1);}
    bool accepts(Number id) const {return !pending && id>last;}
};
inline std::string orderKey(const std::string &owner,Number id) {
    return owner+"/order/"+std::to_string(id);
}

// One small, durable intent per outstanding pitch. Rapid taps and a change
// of equipment must not overwrite the item description for a previous tap.
// The existing character and camp save layouts are left untouched.
template<class Store>
bool begin(Store &db,const std::string &owner,int seed,const Item &tool,Interaction &a) {
    if(owner.empty() || !kit(tool))return false;
    const auto counter=owner+"/next";
    BytesIO old;bool found=false;Number id=0;
    if(!db.readOptional(counter,old,found) ||
       (found && (!old.take(id) || !old.atEnd() || id<=0 || id==(std::numeric_limits<Number>::max)())))return false;
    ++id;
    BytesIO next,order;
    next.write(&id,sizeof(id));
    order.write(&seed,sizeof(seed));order.write(&tool,sizeof(tool));
    if(!db.writePair(counter,next,orderKey(owner,id),order))return false;
    a.homeRevision=Pitch;a.item=tool;stamp(a,id,seed);
    return true;
}

// Idempotent across reconnects. Replacing the order with a paid marker and
// saving the inventory must be one transaction. Removing the marker is only
// housekeeping. Neither an absent order nor a marker can charge a spare.
template<class Store,class Save>
bool settle(Store &db,const std::string &owner,int seed,Number id,bool success,
            Item &special,Inventory &bag,Save save) {
    if(owner.empty() || id<=0)return false;
    const auto path=orderKey(owner,id);
    BytesIO order;bool found=false;
    if(!db.readOptional(path,order,found))return false;
    if(!found)return true;
    int world=0;
    if(!order.take(world) || world!=seed)return false;
    if(order.atEnd()) { db.erase(path);return true; }
    Item roll;
    if(!order.take(roll) || !order.atEnd() || !kit(roll))return false;
    if(!success)return db.erase(path);
    BytesIO marker;marker.write(&seed,sizeof(seed));
    if(special==roll) {
        special=Item();
        if(!save(path,marker)){special=roll;return false;}
    } else {
        // The special slot may already hold a different tool. A cursor
        // stack is saved by the serializer on its normal inventory page.
        auto matches=[&](const ItemStack &s){return s.quantity>0 && s.item==roll;};
        ItemStack *slot=matches(bag.m_cursor)?&bag.m_cursor:nullptr;
        if(!slot)for(auto &tab:bag.m_inventoryTabs) {
            for(auto &s:tab)if(matches(s)){slot=&s;break;}
            if(slot)break;
        }
        if(!slot)return false;
        const auto original=*slot;
        slot->removeOne();
        if(!save(path,marker)){*slot=original;return false;}
    }
    db.erase(path);
    return true;
}
} }
