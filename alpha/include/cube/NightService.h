#pragma once
// 2.2.17 (the player: "some npcs run stalls but I cant shop from them", "I dont have money to get a room ...
// I cant sell anything because all of the shops are asleep", "if I talk to a sleeping npc, they get out
// of bed"). Night service and sleeper waking, shared by the host and the client.
//
// - A *seller* is anyone presented as selling: a household counter, bakery or stable keeper; the ward
//   smith (when the forge keeps stock), merchant and baker; a port counter; the road's glass trader and
//   wagon inn. sellerClass() names the trade window they open.
// - Host: serve() opens a closed seller's counter for one customer (InteractionBrowseShop): a sleeper
//   is woken and gets out of bed beside it, turns to the customer and stands; the vendor class is set
//   for the visit (m_shopServiceMs holds the behaviour, so no routine resets it) and put back when the
//   visit ends (WorldUpdate, m_serveRestore). wake() does the getting up for any sleeper spoken to
//   (InteractionTalk); m_awakeMs keeps them up for a while, then their routine takes them back to bed.
// - Client: expect()/pending() open the trade window as soon as the host's answer (the vendor class)
//   arrives; stockIfBare() gives a seller without shelf stock (stall cooks, travelling traders) their
//   own goods at the moment the window opens, as legacy::stockCounter does.
#include "cube/Creature.h"
#include "cube/CreatureIds.h"
#include "cube/HouseholdOrders.h"
#include "cube/Item.h"
#include "cube/ItemIds.h"
#include "cube/MerchantBrowse.h"
#include "cube/PilgrimHours.h"
#include "cube/ServerUpdates.h"
#include "cube/SettlementTier.h"
#include "cube/SoundIds.h"
#include "cube/World.h"
#include "cube/WollayPilgrims.h"
#include "cube/WollayResidents.h"
#include "cube/WorldDimensions.h"
#include "cube/Zone.h"
#include <algorithm>
#include <cmath>

namespace cube { namespace night_service {

constexpr int AwakeMs=45000;      // kept up after being woken (then back to bed)
constexpr int CounterWaitMs=9000; // a woken keeper stands at the customer's side this long for the window

inline bool vendorClass(int k) { return k==ClassItemVendor || k==ClassWeaponVendor || k==ClassArmorVendor; }

inline bool hasStock(const Creature &c) {
    for(const auto &tab:c.m_inventory.m_inventoryTabs) for(const auto &stack:tab) if(stack.quantity>0) return true;
    return false;
}

// The trade window this person keeps (ClassNone: not a seller).
inline int sellerClass(const Creature &c) {
    const auto &e=c.m_entityData;
    if(e.hostilityType!=HostilityFriendlyNpc || e.hp<=0) return ClassNone;
    const int tag=e.questZone[2];
    if((tag&0xffff0000)==wollay::orders::FamilyTag) {
        const int trade=tag&255;
        if(trade==wollay::settlement::Weaponsmith) return ClassWeaponVendor;
        if(trade==wollay::settlement::Armourer) return ClassArmorVendor;
        // 2.2.17: the identifier sells nothing; it identifies over its counter in opening hours.
        if(trade==wollay::settlement::Identifier) return ClassNone;
        if(wollay::settlement::isShop(trade) || trade==wollay::orders::OvenTrade || trade==wollay::orders::StableTrade)
            return ClassItemVendor;
        return ClassNone;
    }
    if(wollay::portResident(tag)) return ClassItemVendor; // stocked at the window (wollay::stockPortCounter)
    if(wollay::pilgrim(tag)) {
        const int role=tag&255;
        return role==wollay::GlassTrader || role==wollay::WagonHost ? ClassItemVendor : ClassNone;
    }
    switch(wollay::wardRole(c)) {
    case wollay::Smith: return hasStock(c)?ClassWeaponVendor:ClassNone;
    // The innkeeper sells a meal and buys what a guest brings at any hour: the night desk.
    case wollay::Merchant: case wollay::Baker: case wollay::Keeper: return ClassItemVendor;
    default: return ClassNone;
    }
}
// Patch 727 (the player, 2026-12-09, of the grill keeper selling from her cottage after dark: sellers should stop
// trading from their homes at night). From nine at night to six in the morning, and whenever they are in
// bed, a seller who has gone home does not open up: talking to them only gets the hour the counter opens.
// Three keep trading at night because night is part of their post, not their home: the innkeeper's night
// desk (a room, a meal, buying a guest's goods), the road traders at their carts, and the port wagon,
// whose counter keeps all hours. The other port counters keep their posted hours (six to eight).
inline bool nightHour(int hour) { return hour<6 || hour>=21; }
inline bool shutForNight(const World &w,const Creature &c) {
    const auto &e=c.m_entityData;
    if(vendorClass(e.classType)) return false; // at an open counter
    const int tag=e.questZone[2];
    if(wollay::pilgrim(tag)) return false;
    const int hour=int(w.m_time/World::MillisecondsPerHour);
    if(wollay::portResident(tag)) return !wollay::portCounterHours(tag&255,hour);
    if(wollay::wardRole(c)==wollay::Keeper) return false;
    return nightHour(hour) || e.currentAbility==AbilitySleep;
}
// A seller whose window is not open just now but opens for a customer who asks: at supper, out on a
// short errand, or a stall cook who trades by hand. Not one at home for the night (shutForNight).
inline bool closed(const World &w,const Creature &c) {
    return sellerClass(c)!=ClassNone && !vendorClass(c.m_entityData.classType) && !shopping::takingCover(c) &&
           !shutForNight(w,c);
}

// ---- host ------------------------------------------------------------------------------------------
inline void face(Creature &npc,const Creature &other) {
    const plasma::Vector<3,float> gap(other.m_entityData.position-npc.m_entityData.position);
    if(gap[0]*gap[0]+gap[1]*gap[1]>.04f) npc.m_entityData.rotation[2]=std::atan2(-gap[0],gap[1])*57.29578f;
}
// Lets go of the bed (or mat) the creature lies on and stands it beside it, on the side nearest
// the traveler where there is room. True if it was in one.
inline bool leaveBed(World &w,Creature &npc,const Creature &by,ServerUpdates &out) {
    auto &e=npc.m_entityData;
    const int zx=int(e.position[0])/BlocksPerZone,zy=int(e.position[1])/BlocksPerZone;
    for(int dx=-1;dx<=1;++dx) for(int dy=-1;dy<=1;++dy) {
        Zone *z=w.zone(zx+dx,zy+dy);
        if(!z) continue;
        for(size_t i=0;i<z->m_objects.size();++i) {
            auto &o=z->m_objects[i];
            if(o.occupantId!=npc.m_id) continue;
            if(o.type!=StaticObjectBed && o.type!=StaticObjectSleepingMat && o.type!=StaticObjectBeachTowel) continue;
            o.occupantId=0;
            out.objects.push_back(ServerUpdates::ZoneObjectPacket(plasma::Vector<3,int>(z->m_position[0],z->m_position[1],int(i)),o));
            // Out of bed: the free spot beside it nearest the traveler.
            const float reach=(std::max)(o.size[0],o.size[1])*.5f+.9f;
            plasma::Vector<3,Fixed> best=e.position;float bestGap=1e9f;
            static const float sides[4][2]={{1.f,0.f},{-1.f,0.f},{0.f,1.f},{0.f,-1.f}};
            for(const auto &side:sides) {
                plasma::Vector<3,Fixed> spot=o.position;
                spot[0]+=Fixed(side[0]*reach);spot[1]+=Fixed(side[1]*reach);
                spot[2]=o.position[2]+Fixed(e.appearance.size[2]*.5f+.05f);
                if(w.isBlocked(spot,e.appearance.size,false)) continue;
                const float gap=plasma::Vector<3,float>(by.m_entityData.position-spot).squaredLength();
                if(gap<bestGap){bestGap=gap;best=spot;}
            }
            if(bestGap<1e9f) e.position=best;
            e.velocity={0,0,0};
            return true;
        }
    }
    return false;
}
// A sleeper spoken to gets up, turns to the traveler and stays up a while (AwakeMs).
inline bool wake(World &w,Creature &npc,const Creature &by,ServerUpdates &out) {
    auto &e=npc.m_entityData;
    if(w.m_client || e.hostilityType!=HostilityFriendlyNpc || e.hp<=0 || npc.m_opponentId) return false;
    const bool inBed=leaveBed(w,npc,by,out);
    if(!inBed && e.currentAbility!=AbilitySleep) return false;
    if(e.currentAbility==AbilitySleep || e.currentAbility==AbilitySit) {e.currentAbility=AbilityNone;e.timeSinceAbility=0;}
    e.acceleration={0,0,0};
    face(npc,by);
    npc.m_awakeMs=(std::max)(npc.m_awakeMs,AwakeMs);
    npc.m_awakeWith=by.m_id;
    ServerUpdates::SoundPacket stir;stir.sound=SoundDrop;stir.position=e.position;stir.volume=.18f;stir.pitch=.72f;
    out.sounds.push_back(stir);
    return true;
}
// Opens a closed seller's counter for this customer. False when there is nothing to open (not a
// seller, already open, fighting or fleeing).
inline bool serve(World &w,Creature &seller,const Creature &customer,ServerUpdates &out) {
    if(w.m_client || customer.m_entityData.hostilityType!=HostilityPlayer || seller.m_opponentId || !closed(w,seller)) return false;
    const int open=sellerClass(seller);
    wake(w,seller,customer,out);
    if(seller.m_serveRestore<0) seller.m_serveRestore=seller.m_entityData.classType;
    seller.m_entityData.classType=static_cast<decltype(seller.m_entityData.classType)>(open);
    seller.m_shopServiceMs=(std::max)(seller.m_shopServiceMs,CounterWaitMs);
    seller.m_awakeMs=(std::max)(seller.m_awakeMs,AwakeMs);
    seller.m_awakeWith=customer.m_id;
    seller.m_entityData.acceleration={0,0,0};
    face(seller,customer);
    return true;
}
// Host, after the behaviour ran: someone kept up does not lie down again, and turns to the one who
// woke them while they stand near.
inline void stayAwake(World &w,Creature &npc) {
    auto &e=npc.m_entityData;
    if(e.currentAbility==AbilitySleep){e.currentAbility=AbilityNone;e.timeSinceAbility=0;}
    const Creature *by=w.creatureByID(npc.m_awakeWith);
    if(by && e.velocity[0]*e.velocity[0]+e.velocity[1]*e.velocity[1]<.5f &&
       plasma::Vector<3,float>(by->m_entityData.position-e.position).squaredLength()<8.f*8.f) face(npc,*by);
}

// ---- client ----------------------------------------------------------------------------------------
struct Pending { long long id=0; unsigned long long until=0; };
inline Pending &pendingSlot() { static Pending p; return p; }
// The trade window opens for this seller when the host's answer arrives (within 4 s).
inline void expect(long long id,unsigned long long nowMs) { pendingSlot()={id,nowMs+4000}; }
inline long long pending(unsigned long long nowMs) {
    auto &p=pendingSlot();
    if(p.id && nowMs>p.until) p=Pending{};
    return p.id;
}
inline void clearPending() { pendingSlot()=Pending{}; }
// The spoken answer of a seller roused for a customer.
inline const wchar_t *rousedLine(const Creature &c) {
    if(c.m_entityData.currentAbility==AbilitySleep)
        return L"Mm? A customer, at this hour? ...All right, all right. Let's see what you need.";
    return L"We're closed, strictly. But I'll not turn you away. Have a look.";
}
// A seller with no shelf stock of its own (a stall cook, a travelling trader) shows what it really
// makes or carries.
inline void stockIfBare(Creature &c) {
    if(hasStock(c) || sellerClass(c)==ClassNone || wollay::portResident(c.m_entityData.questZone[2])) return;
    const int level=(std::max)(1,c.m_entityData.level);
    auto put=[&](int category,int id,int count){
        Item item;item.category=static_cast<decltype(item.category)>(category);item.id=id;item.level=level;
        for(int i=0;i<count;++i) c.m_inventory.add(item,0);
    };
    const int tag=c.m_entityData.questZone[2];
    if(wollay::pilgrim(tag) && (tag&255)==wollay::GlassTrader) {
        put(ItemCategoryConsumable,ConsumableLifePotion,4);put(ItemCategoryConsumable,ConsumableCactusPotion,2);
        put(ItemCategoryConsumable,ConsumableCookie,3);
    } else if(wollay::pilgrim(tag)) {
        put(ItemCategoryConsumable,ConsumableMushroomSpit,4);put(ItemCategoryConsumable,ConsumablePineappleSlice,3);
        put(ItemCategoryConsumable,ConsumableSnowBerryMash,2);
    } else if(wollay::wardRole(c)==wollay::Merchant) {
        put(ItemCategoryConsumable,ConsumableMushroomSpit,6);put(ItemCategoryConsumable,ConsumableGinsengSoup,2);
    } else if(wollay::wardRole(c)==wollay::Keeper) {
        put(ItemCategoryConsumable,ConsumableGinsengSoup,4);put(ItemCategoryConsumable,ConsumableMushroomSpit,4);
        put(ItemCategoryConsumable,ConsumableSnowBerryMash,2);
    } else if(wollay::wardRole(c)==wollay::Baker) {
        put(ItemCategoryConsumable,ConsumablePumpkinMuffin,6);put(ItemCategoryConsumable,ConsumableCookie,4);
    } else {
        put(ItemCategoryConsumable,ConsumableCookie,4);put(ItemCategoryConsumable,ConsumablePineappleSlice,2);
    }
}
} }
