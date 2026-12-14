// Included by CookGiveView.inl at file scope. The pack and the order slip commit to the same character save.
#include "cube/KitchenSlip.h"
#include "cube/ServedDish.h"
#include "cube/DeathToll.h"
#include "cube/GameController.h"
#include "cube/WollayHome.h"
#include "cube/WollayResidents.h"
#include "cube/TravelerIdentity.h"
#include "cube/widgets/InventoryWidget.h"
#include <random>

namespace cube::wollay::cookorders {
namespace {
struct CounterBook {
    std::string key;
    OrderList orders;
    std::map<int,int> notices;
    unsigned long long next=0,heldNext=0;
    size_t cursor=0;
};
CounterBook &counterBook(){static CounterBook value;return value;}
bool loadCounter(GameController &g) {
    if(!g.m_player || !g.m_player->m_playerData || g.m_selectedCharacter<0 ||
       !dropsRetired(g.m_world.m_livingGeography,g.m_world.m_marketTerritories))return false;
    Interaction proof;if(!signHomeAction(g,proof))return false;
    const std::string name=g.m_world.getName();
    if(name.empty() && !g.m_world.m_client)return false;
    const std::string host=g.m_world.m_client?g.m_serverAddress:std::string();
    const std::string key="nova/cooks/v1/pack/"+traveler::hex(proof.homeOwner)+"/"+std::to_string(g.m_world.getSeed())+
                          "/"+std::to_string(host.size())+"-"+host+"/"+name;
    auto &book=counterBook();
    if(book.key==key)return true;
    CounterBook fresh;BytesIO bytes;bool found=false;
    if(!g.m_charactersDatabase.readOptional(key,bytes,found) || (found && !fresh.orders.read(bytes)))return false;
    fresh.key=key;book=std::move(fresh);return true;
}
bool commitCounter(GameController &g,OrderList &next) {
    auto &b=counterBook();BytesIO record;next.write(record);
    if(!g.persistCharacter(g.m_selectedCharacter,g.m_player,false,b.key,&record))return false;
    b.orders=std::move(next);return true;
}
void askCounter(GameController &g,const Slip &slip,unsigned book,bool take=false) {
    Interaction a;a.type=InteractionGiveItem;a.position=slip.spot;a.homeRevision=slip.serial;a.pickupKey=book;
    a.unused12a=static_cast<short>(slip.role);a.item.category=ItemCategoryMaterial;a.item.id=slip.ingredient.id;
    if(take)a.item.modifier=TakeMark;
    if(signHomeAction(g,a))g.m_player->m_interactions.push_back(a);
}
Creature *cookOfSlip(GameController &g,const Slip &slip) {
    for(const auto &entry:g.m_world.m_creatures) {
        auto *cook=entry.second;
        if(cook && cook->m_entityData.hp>0 && cook->m_entityData.spawnSlot==slip.spot && wardRole(*cook)==slip.role)return cook;
    }
    return nullptr;
}
// The dish a slip is served as: a house special at the traveler's level, or the old ingredient's dish.
Item portionOf(GameController &g,const Slip &slip) {
    const Dish *dish=dishFor(slip.role,slip.ingredient);
    if(!dish)return Item{};
    if(dish->special)return cooking::pack(cooking::specialDish(dish->special),g.m_player?int(g.m_player->m_entityData.level):1);
    Item portion;portion.category=ItemCategoryConsumable;portion.id=static_cast<unsigned char>(dish->dish);
    return portion;
}
// Which cooks hold a finished order out just now: the guest is within a few steps of them.
void refreshHeld(GameController &g) {
    auto &b=counterBook();const auto now=GetTickCount64();
    if(now<b.heldNext)return;
    b.heldNext=now+200;
    auto &held=served::held();held.clear();
    if(!g.m_player || g.m_player->m_entityData.hp<=0)return;
    for(const auto &slip:b.orders.open) {
        const auto notice=b.notices.find(slip.serial);
        if(notice==b.notices.end() || notice->second!=Waiting)continue;
        Creature *cook=cookOfSlip(g,slip);
        if(!cook || cook->m_opponentId || cook->m_entityData.currentAbility!=AbilityNone)continue;
        const auto gap=plasma::Vector<3,float>(cook->m_entityData.position-g.m_player->m_entityData.position);
        if(gap.squaredLength()<9.f*9.f)held[cook->m_id]=portionOf(g,slip);
    }
}
}
void closeOrders(){counterBook()=CounterBook{};served::held().clear();}
int priceOf(GameController &g,int special) {
    // The same dish costs a seasoned traveler more: it is cooked to their level and heals to match.
    const int level=g.m_player?(std::max)(1,int(g.m_player->m_entityData.level)):1;
    return cooking::special(special).price+cooking::special(special).price*(std::min)(level,100)/12;
}
bool readyWith(GameController &g,const Creature &cook) {
    if(!g.m_player || served::held().empty())return false;
    return served::heldBy(cook.m_id) &&
           g.m_world.interactionLine(g.m_player->sightPosition(),const_cast<Creature &>(cook).sightPosition(),6.f);
}
void takeMeal(GameController &g,const Creature &cook) {
    if(!loadCounter(g))return;
    auto &b=counterBook();const int role=wardRole(cook);
    for(const auto &slip:b.orders.open) {
        if(!(slip.spot==cook.m_entityData.spawnSlot) || slip.role!=role)continue;
        if(!g.m_player->canTakeItem(portionOf(g,slip))) {
            g.speakNearby(cook.m_id,L"Your bag's full. I'll hold it until you've made room.",true);return;
        }
        askCounter(g,slip,b.orders.book,true);return;
    }
}
bool placeOrder(GameController &g,Creature &cook,int special) {
    if(!loadCounter(g) || !g.m_player)return false;
    auto &b=counterBook();const int role=wardRole(cook);
    const Item token=tokenOf(special);
    if(!dishFor(role,token) || b.orders.serial==std::numeric_limits<int>::max())return false;
    const int price=priceOf(g,special);
    auto &purse=g.m_player->m_inventory.m_copperBalance;
    if(purse<price) {
        g.speakNearby(cook.m_id,L"That one's "+death_toll::coinText(price)+L". Come back when you have the coin.",true);return false;
    }
    const auto spot=cook.m_entityData.spawnSlot;
    for(const auto &open:b.orders.open)if(open.spot==spot && open.role==role) {
        askCounter(g,open,b.orders.book);
        g.speakNearby(cook.m_id,L"One order at a time. Your last one is still here for you.",true);return false;
    }
    OrderList next=b.orders;
    if(!next.book){
        try {std::random_device entropy;next.book=entropy();}catch(...){return false;}
        if(!next.book)next.book=1;
    }
    Slip slip;slip.spot=spot;slip.role=role;slip.serial=++next.serial;slip.ingredient=token;
    if(!slip.valid())return false;
    next.open.push_back(slip);
    const auto before=purse;purse-=price;
    if(!commitCounter(g,next)){purse=before;return false;}
    g.playSound(SoundMenuDropItem,g.m_player->m_entityData.position,.5f,1.f);
    askCounter(g,slip,b.orders.book);return true;
}
void pollOrders(GameController &g) {
    auto &book=counterBook();const auto now=GetTickCount64();
    refreshHeld(g);
    if(now<book.next)return;
    book.next=now+1500;
    if(!loadCounter(g) || book.orders.open.empty())return;
    // 2.2.222 (polish): only ask after the orders left at counters near the traveler. A cook far away can't
    // hand anything over, and asking for every open slip all journey long cost a host read each time.
    const auto &at=g.m_player->m_entityData.position;
    const int zx=int(at[0])/256,zy=int(at[1])/256;
    std::vector<size_t> nearby;
    for(size_t i=0;i<book.orders.open.size();++i) {
        const auto &spot=book.orders.open[i].spot;
        if(std::abs(spot[0]-zx)<=1 && std::abs(spot[1]-zy)<=1)nearby.push_back(i);
    }
    if(nearby.empty())return;
    book.next=now+(nearby.size()>1?600:1500);
    const auto &slip=book.orders.open[nearby[book.cursor++%nearby.size()]];
    askCounter(g,slip,book.orders.book);
}
void serveReply(GameController &g,const ServerUpdates::ScarPassage &e) {
    if(!g.m_player || g.m_player->m_id!=e.player || g.m_world.getSeed()!=e.worldSeed || !loadCounter(g))return;
    auto &b=counterBook();auto &rows=b.orders.open;
    const auto it=std::find_if(rows.begin(),rows.end(),[&](const Slip &s){return matchesSlip(s,b.orders.book,e);});
    if(it==rows.end() || e.move<Preparing || e.move>Returned)return;
    const Dish *dish=dishFor(it->role,it->ingredient);if(!dish)return;
    Creature *cook=cookOfSlip(g,*it);
    const bool heard=cook && plasma::Vector<3,float>(cook->m_entityData.position-g.m_player->m_entityData.position).squaredLength()<40.f*40.f;
    if(e.move==Preparing || e.move==Waiting) {
        const auto known=b.notices.find(it->serial);
        const int before=known==b.notices.end()?0:known->second;
        if(e.move==Preparing && !before && heard)
            g.speakNearby(cook->m_id,L"Coming right up. I'll keep it here if you head out.",true);
        // Patch 733 (the player: "Why would I say that. The keeper should say that the soup is ready"): the cook
        // calls the order when it leaves the fire, and brings it over held out in both hands.
        if(e.move==Waiting && before!=Waiting && heard)
            g.speakNearby(cook->m_id,std::wstring(L"Your ")+dish->to+L" is ready.",true);
        b.notices[it->serial]=e.move;
        if(e.move!=before){b.heldNext=0;refreshHeld(g);}
        return;
    }
    // Served: the dish goes from the cook's hands into the bag. Returned: the cook could not take the order,
    // and the coin (or, for an order from before patch 733, the ingredient) comes back.
    const bool refund=e.move==Returned && dish->special;
    Item portion=e.move==Served?portionOf(g,*it):it->ingredient;
    if(!refund && !g.m_player->canTakeItem(portion))return;
    const int serial=it->serial;
    OrderList next=b.orders;next.open.erase(next.open.begin()+(it-rows.begin()));
    auto &bag=g.m_player->m_inventory;const Inventory before=bag;
    if(refund)bag.m_copperBalance+=priceOf(g,dish->special);else bag.add(portion);
    if(!commitCounter(g,next)){bag=before;return;}
    b.notices.erase(serial);b.heldNext=0;refreshHeld(g);
    if(e.move==Served) {
        g.playSound(SoundDrop,g.m_player->m_entityData.position,.5f,1.f);
        if(heard)g.speakNearby(cook->m_id,L"Enjoy it while it's hot.",true);
    } else if(heard)
        g.speakNearby(cook->m_id,refund?L"The fire's out for now. Here's your coin back.":L"I can't cook that just now. Here, take it back.",true);
    g.m_inventoryWidget->updateRows();g.m_inventoryWidget->updateScrollButton();g.updateFormulas();
}
} // namespace cube::wollay::cookorders
