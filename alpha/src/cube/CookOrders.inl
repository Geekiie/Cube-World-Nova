// Village cooks walk to their own station, work at the fire, and hand over the meal.
// A signed order keeps the guest's ingredient and claim together across reconnects.
// The host keeps a finished serving at its kitchen until its owner comes back.
// Older unsigned give requests use the original pickup reply below.
namespace cookorders {
namespace {
enum Phase { ToStation, Working, ToGuest, Offering };
struct Order {
    long long player=0;
    int dish=0,phase=ToStation,since=0,began=0,beat=0;
    std::string receipt;
    KitchenClaim claim;
    traveler::Seal owner{};
    int lastWork=0,workTime=0;
};
}
struct Kitchen {std::map<long long,Order> orders;};
namespace {
std::map<long long,Order> &book(World &w) {
    if(!w.m_kitchen)w.m_kitchen=std::make_shared<Kitchen>();
    return w.m_kitchen->orders;
}
bool kitchenState(World &w,Order &o,int status) {
    auto next=o.claim;next.status=status;
    if(!w.m_database.write(o.receipt,reinterpret_cast<const char*>(&next),sizeof(next)))return false;
    o.claim=next;return true;
}

constexpr int WorkMs=4800, StationMs=25000, ReturnMs=20000, LongestMs=60000, OfferMs=40000;
WardPoint station(int role) {
    switch(role) {
    case Baker: return wardOven;
    case Keeper: return wardPotSide;
    default: return wardMarket;
    }
}
// What the cook faces while working: the oven's mouth, the stew pot, the grill.
WardPoint fire(int role) {
    switch(role) {
    case Baker: return {51,9};
    case Keeper: return {35,49};
    default: return {75,17};
    }
}
Item dishItem(int dish) {
    Item food;food.category=ItemCategoryConsumable;food.id=static_cast<unsigned char>(dish);food.level=1;
    return food;
}
void handOver(World &w,Creature &cook,long long player,int dish,ServerUpdates &out) {
    ServerUpdates::ItemPickupPacket given;
    given.creatureId=player;given.item=dishItem(dish);
    out.pickedUpItems.push_back(given);
    if(w.m_localPlayer && w.m_localPlayer->m_id==player)w.m_localPlayer->m_inventory.add(given.item);
    workSound(out,cook,SoundDrop,.45f);
}
}

bool take(World &w,Creature &player,Creature &cook,const Item &given,ServerUpdates &out) {
    if(w.m_client || player.m_entityData.hostilityType!=HostilityPlayer) return false;
    const int role=wardRole(cook);
    const Dish *d=dishFor(role,given);
    auto &running=book(w);
    const bool ready=d && player.m_entityData.hp>0 && cook.m_entityData.hp>0 && !cook.m_opponentId &&
        cooking(role,wardActions(cook),w.m_time/Hour) && !running.count(cook.m_id) &&
        beside(player.m_entityData.position,cook.m_entityData.position,8.f);
    if(!ready) {
        // Not taken: the ingredient goes back into the traveler's bag.
        ServerUpdates::ItemPickupPacket back;
        back.creatureId=player.m_id;back.item=given;
        out.pickedUpItems.push_back(back);
        if(&player==w.m_localPlayer)player.m_inventory.add(back.item);
        return false;
    }
    Order o;
    o.player=player.m_id;o.dish=d->dish;o.began=o.since=w.getClock();
    running[cook.m_id]=o;
    talkhold::release(cook);
    workSound(out,cook,SoundMenuDropItem,.3f);
    return true;
}

// A character's saved slip is the only source of a dish or a returned ingredient on the client.
void receiveOrder(World &w,Creature &player,const Interaction &a,ServerUpdates &out) {
    if(w.m_client || !dropsRetired(w.m_livingGeography,w.m_marketTerritories) || !w.m_database.isOpen() ||
       player.m_entityData.hostilityType!=HostilityPlayer || player.m_entityData.hp<=0 || a.homeRevision<=0 || !a.pickupKey ||
       a.position[0]<0 || a.position[1]<0 || a.position[2]<0 || !dishFor(a.unused12a,a.item) ||
       std::memcmp(a.homeOwner,player.m_legacySeal.data(),16))return;
    const auto owner=traveler::hex(a.homeOwner);if(owner.empty())return;
    const auto key="nova/cooks/v1/orders/"+owner+"/"+std::to_string(a.pickupKey)+"/"+std::to_string(a.homeRevision);
    KitchenClaim claim;BytesIO b;bool found=false;
    if(!w.m_database.readOptional(key,b,found))return;
    if(found && (b.size()!=sizeof(claim) || !b.take(claim) || !claim.matches(a)))return;
    Creature *cook=nullptr;
    if(w.zone(a.position[0],a.position[1])) {
        for(const auto &entry:w.m_creatures) {
            auto *c=entry.second;
            if(c && c->m_entityData.spawnSlot==a.position && c->m_entityData.hp>0 && wardRole(*c)==a.unused12a) {
                cook=c;break;
            }
        }
    }
    const bool close=cook && w.interactionLine(player.sightPosition(),cook->sightPosition(),8.f);
    auto &active=book(w);
    if(!found) {
        const bool accepts=close && !cook->m_opponentId && cooking(a.unused12a,wardActions(*cook),w.m_time/Hour) &&
                           !active.count(cook->m_id);
        claim={a.position,a.unused12a,a.item.id,accepts?Preparing:Returned,w.m_day};
        if(!w.m_database.write(key,reinterpret_cast<const char*>(&claim),sizeof(claim)))return;
    }
    // An abandoned or changed town must not hold someone's ingredient indefinitely.
    if(found && !cook && claim.status!=Returned && w.m_day>claim.day &&
       int(player.m_entityData.position[0])/256==a.position[0] && int(player.m_entityData.position[1])/256==a.position[1]) {
        claim.status=Returned;
        if(!w.m_database.write(key,reinterpret_cast<const char*>(&claim),sizeof(claim)))return;
    }
    int result=claim.status;
    if(claim.status==Preparing && cook) {
        auto at=active.find(cook->m_id);
        if(at==active.end()) {
            for(auto old=active.begin();old!=active.end();) {
                if(old->second.receipt==key)old=active.erase(old);else ++old;
            }
            Order o;o.player=player.m_id;o.dish=dishFor(a.unused12a,a.item)->dish;o.began=o.since=w.getClock();
            o.receipt=key;o.claim=claim;o.owner=player.m_legacySeal;
            active.emplace(cook->m_id,std::move(o));
            talkhold::release(*cook);workSound(out,*cook,SoundMenuDropItem,.3f);
        } else if(at->second.receipt==key)at->second.player=player.m_id;
    }
    // Patch 733: a finished order waits in the cook's hands until its guest takes it (R on the cook, sent
    // with TakeMark); before, it jumped into the bag the moment the guest stood near.
    if(claim.status==Waiting && close && a.item.modifier==TakeMark) {
        result=Served;
        for(auto old=active.begin();old!=active.end();) {
            if(old->second.receipt==key)old=active.erase(old);else ++old;
        }
    }
    ServerUpdates::ScarPassage e{};e.reply=MealReply;e.player=player.m_id;e.worldSeed=w.getSeed();e.move=result;
    e.position={Fixed(a.position[0]),Fixed(a.position[1]),Fixed(0)};
    e.deepest=a.position[2];e.anchor=a.unused12a;e.layer=a.item.id;e.depth=a.homeRevision;e.discoveries=a.pickupKey;
    out.scarPassages.push_back(e);
}

bool steer(World &w,Creature &cook,const TownPlan &p,int base,int role,WardPoint &target,ServerUpdates &out) {
    if(!w.m_kitchen)return false;
    auto &running=book(w);
    auto it=running.find(cook.m_id);
    if(it==running.end()) return false;
    Order &o=it->second;
    Creature *guest=w.creatureByID(o.player);
    const int now=w.getClock();
    if(!o.receipt.empty()) {
        if(o.claim.spot!=cook.m_entityData.spawnSlot || o.claim.role!=role){running.erase(it);return false;}
        const bool present=guest && guest->m_legacySeal==o.owner && guest->m_entityData.hp>0.f;
        if(cook.m_entityData.hp<=0 || (o.phase==ToStation && unsigned(now)-unsigned(o.since)>StationMs)) {
            if(kitchenState(w,o,Returned))running.erase(it);
            return false;
        }
        if(o.phase==ToGuest || o.phase==Offering) {
            // Patch 733: the cook walks the dish over and stands holding it out. If the guest does not take
            // it in a while, or leaves, the cook goes back to work and keeps it for them.
            if(!present || !beside(guest->m_entityData.position,cook.m_entityData.position,40.f) ||
               unsigned(now)-unsigned(o.since)>unsigned(o.phase==Offering?OfferMs:ReturnMs)) {
                running.erase(it);return false;
            }
            if(o.phase==ToGuest && w.interactionLine(cook.sightPosition(),guest->sightPosition(),2.6f)){o.phase=Offering;o.since=now;}
            else if(o.phase==Offering && !beside(guest->m_entityData.position,cook.m_entityData.position,5.5f))o.phase=ToGuest;
            if(o.phase==Offering)target=wardVirtual(p,int(cook.m_entityData.position[0]),int(cook.m_entityData.position[1]));
            else target=wardVirtual(p,int(guest->m_entityData.position[0]),int(guest->m_entityData.position[1]));
        } else target=station(role);
        return true;
    }
    if(!guest || guest->m_entityData.hp<=0 || cook.m_entityData.hp<=0) {running.erase(it);return false;}
    const bool away=!beside(guest->m_entityData.position,cook.m_entityData.position,40.f);
    if(now-o.began>LongestMs || (o.phase==ToGuest && (away || now-o.since>ReturnMs))) {
        handOver(w,cook,o.player,o.dish,out);
        running.erase(it);
        return false;
    }
    if(o.phase==ToStation && now-o.since>StationMs) {o.phase=Working;o.since=now;}
    if(o.phase==Working && now-o.since>=WorkMs) {o.phase=ToGuest;o.since=now;}
    if(o.phase==ToGuest) target=wardVirtual(p,int(guest->m_entityData.position[0]),int(guest->m_entityData.position[1]));
    else target=station(role);
    (void)base;
    return true;
}

int work(World &w,Creature &cook,const TownPlan &p,int base,int role,bool arrived,int flags,ServerUpdates &out) {
    if(!w.m_kitchen)return flags;
    auto &running=book(w);
    auto it=running.find(cook.m_id);
    if(it==running.end()) return flags;
    Order &o=it->second;
    const int now=w.getClock();
    if(!o.receipt.empty() && o.phase!=ToGuest)
        arrived=arrived && beside(cook.m_entityData.position,place(p,base,station(role)),3.5f);
    if(!o.receipt.empty() && o.phase==Working) {
        if(!arrived){o.phase=ToStation;o.since=now;o.lastWork=0;o.workTime=0;return flags;}
        const unsigned delta=unsigned(now)-unsigned(o.lastWork);
        if(delta<=3000u)o.workTime+=int(delta);
        o.lastWork=now;
        if(o.workTime>=WorkMs && kitchenState(w,o,Waiting)) {
            o.phase=ToGuest;o.since=now;workSound(out,cook,SoundDrop,.32f);return flags;
        }
    }
    if(o.phase==ToStation && arrived) {o.phase=Working;o.since=o.lastWork=now;}
    if(o.phase==Working && arrived) {
        // Turned to the fire, at the work: the baker's oven pose (AtWork), the keeper's ladle
        // (AtInn|AtWork), Mara's skewer over the grill (AtWork|CarryingBowl).
        const Point at=place(p,base,station(role)),heat=place(p,base,fire(role));
        const float dx=float(heat[0]-at[0]),dy=float(heat[1]-at[1]);
        if(dx*dx+dy*dy>.04f) cook.m_entityData.rotation[2]=std::atan2(-dx,dy)*57.29578f;
        flags&=~(HasLoad|Sheltered|AtSupper);
        flags|=AtWork;
        if(role==Keeper) flags|=AtInn;
        if(role==Merchant) flags|=CarryingBowl;
        if(now-o.beat>=1500) {
            o.beat=now;
            puff(out,heat+Point(0,0,role==Baker?3:2),{.80f,.78f,.72f,.45f});
            workSound(out,cook,role==Baker?SoundMenuDropItem:SoundCraft,.2f);
        }
    }
    if(o.phase==Offering) {
        // Turned to the guest, the dish held out (the client draws it: ServedDish.h).
        if(const Creature *guest=w.creatureByID(o.player)) {
            const float dx=float(guest->m_entityData.position[0]-cook.m_entityData.position[0]);
            const float dy=float(guest->m_entityData.position[1]-cook.m_entityData.position[1]);
            if(dx*dx+dy*dy>.04f) cook.m_entityData.rotation[2]=std::atan2(-dx,dy)*57.29578f;
        }
        flags&=~(HasLoad|Sheltered|AtSupper|CarryingBowl);
    }
    if(o.phase==ToGuest && o.receipt.empty()) {
        const Creature *guest=w.creatureByID(o.player);
        if(guest && beside(guest->m_entityData.position,cook.m_entityData.position,2.8f)) {
            const float dx=float(guest->m_entityData.position[0]-cook.m_entityData.position[0]);
            const float dy=float(guest->m_entityData.position[1]-cook.m_entityData.position[1]);
            if(dx*dx+dy*dy>.04f) cook.m_entityData.rotation[2]=std::atan2(-dx,dy)*57.29578f;
            handOver(w,cook,o.player,o.dish,out);
            running.erase(it);
        }
    }
    return flags;
}
}
