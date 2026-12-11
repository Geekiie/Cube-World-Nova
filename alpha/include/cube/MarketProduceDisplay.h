#pragma once
#include "cube/World.h"
#include "cube/FarmPlots.h"
#include "cube/FurnitureModels.h"
#include "cube/ShopWares.h"

namespace cube::wollay::farm {
using MarketPoint=plasma::Vector<3,Fixed>;
inline bool atProduceStand(const Zone::ZoneItem &d) {
    return d.flags==(1<<ZoneItemFlagFixed) && d.dropDay>=0 && d.item.category==ItemCategoryMaterial &&
           (newProduce(d.item.id) || d.item.id==MaterialItemPumpkin || d.item.id==MaterialItemPineapple);
}
// The player, 2026-12-06: "I was able to pick up the pineapple after he dropped it off ... make it so I
// can pay for them right there. Like it'll show purchase instead of pick-up and show the cost."
// Produce the hauler lays on a stand is the stall's stock: taking it costs its shop price (at
// least one copper). Nothing else that lies on the ground has a price.
inline int standPrice(const Zone::ZoneItem &d) {
    return atProduceStand(d) ? (std::max)(1,d.item.price()) : 0;
}
inline bool occupied(World &w,const MarketPoint &at) {
    const int x=int(at[0]),y=int(at[1]);
    for(int zx=(std::max)(0,x-2)/256;zx<=(x+2)/256;++zx)for(int zy=(std::max)(0,y-2)/256;zy<=(y+2)/256;++zy) {
        const auto *z=w.zone(zx,zy);if(!z)continue;
        for(const auto &d:z->m_items)
            if(d.hiddenTimeRemaining<=0 && plasma::Vector<3,float>(d.position-at).squaredLength()<.8f*.8f)return true;
        // Patch 733: a stall board already laid with its own goods (WardRefit.inl market) has no room.
        for(const auto &d:z->m_guildDisplays)
            if(wares::is(d.unused38) && plasma::Vector<3,float>(d.position-at).squaredLength()<.8f*.8f)return true;
    }
    return false;
}
inline Zone *displaySlot(World &w,const MarketPoint &aisle,MarketPoint &spot) {
    const int x=int(aisle[0]),y=int(aisle[1]);float best=11.f*11.f;Zone *dest=nullptr;
    for(int zx=(std::max)(0,x-11)/256;zx<=(x+11)/256;++zx)for(int zy=(std::max)(0,y-11)/256;zy<=(y+11)/256;++zy) {
        const auto *z=w.zone(zx,zy);if(!z)continue;
        for(const auto &o:z->m_objects) {
            const bool stand=o.type==StaticObjectMarketStand1 || o.type==StaticObjectMarketStand2 || o.type==StaticObjectMarketStand3;
            if((o.type!=StaticObjectCounter && !stand) || o.unused38 || o.size[0]<=0 ||
               std::abs(float(o.position[2]-aisle[2]))>2.75f)continue;
            const float width=furniture::halfWidth(o.type,o.size[0]),top=furniture::top(o.type,o.size[0]);
            for(float factor:{0.f,-.63f,.63f}) {
                auto at=o.position;at[(o.rotation&1)?1:0]+=Fixed(width*factor);at[2]+=Fixed(top+.04f);
                const float d=plasma::Vector<3,float>(at-aisle).squaredLength();
                if(d>=best || at[0]<Fixed(0) || at[1]<Fixed(0))continue;
                auto *slot=w.zone(int(at[0])/256,int(at[1])/256);
                if(!slot || w.getBlock(int(at[0]),int(at[1]),int(at[2]+.2f),slot).isSolid() ||
                   !w.interactionLine(aisle+MarketPoint(0,0,1.5f),at+MarketPoint(0,0,.35f),11.f,&o) || occupied(w,at))continue;
                spot=at;dest=slot;best=d;
            }
        }
    }
    return dest;
}
}
