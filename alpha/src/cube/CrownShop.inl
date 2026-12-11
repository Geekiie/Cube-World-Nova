// Text keys isolate stock by physical household and receipts by the game-issued owner seal.
#include "cube/CrownShop.h"
#include "cube/Database.h"
#include "cube/MerchantBrowse.h"
#include "cube/TravelerIdentity.h"
#include "cube/World.h"
#ifndef CUBE_SERVER
#include "cube/GameController.h"
#include "cube/FieldSurvey.h"
#include "cube/widgets/InventoryWidget.h"
#include "cube/SoundIds.h"
#include <random>
#include "cube/WollayHome.h"
#endif

namespace cube { namespace crownshop {
namespace {
struct PaidOrder {
    long long seller=0;
    int serial=0,day=0,job=0,slot=0,price=0;
    unsigned book=0;
};
struct Sale {long long seller=0;int day=0,slot=-1,accepted=0;};
template<class T> bool read(Database &db,const std::string &key,T &value) {
    BytesIO bytes;bool found=false;
    if(!db.readOptional(key,bytes,found))return false;
    if(!found){value=T{};return true;}
    if(bytes.size()!=int(sizeof(T)))return false;
    bytes.read(&value,sizeof(value));return true;
}
template<class T> bool write(Database &db,const std::string &key,const T &value) {
    return db.write(key,reinterpret_cast<const char*>(&value),sizeof(value));
}
std::string house(long long id) {return "nova/crown-shops/v1/house/"+std::to_string(id);}
bool valid(Stock s) {return s.day>=-1 && s.remaining>=0 && s.remaining<=0xffff;}
void quote(World &w,Creature &buyer,long long seller,int job,Stock stock,ServerUpdates &out) {
    ServerUpdates::ScarPassage e{};e.player=buyer.m_id;e.worldSeed=w.getSeed();e.reply=View;
    e.deepest=seller;e.layer=job;e.anchor=stock.day;e.discoveries=unsigned(stock.remaining);
    out.scarPassages.push_back(e);
}
}
void view(World &w,Creature &buyer,Creature &seller,ServerUpdates &out) {
    const int job=jobOf(seller);if(job<0 || !w.m_livingGeography)return;
    Stock stock;if(!read(w.m_database,house(seller.m_id),stock) || !valid(stock))return;
    nextDay(stock,w.m_day,job,seller.m_id);quote(w,buyer,seller.m_id,job,stock,out);
}
void fulfill(World &w,Creature &buyer,const Interaction &request,ServerUpdates &out) {
    if(w.m_client || !w.m_livingGeography || request.homeRevision<=0)return;
    const auto seal=traveler::hex(request.homeOwner);
    if(!request.item.modifier || seal.empty() || std::memcmp(request.homeOwner,buyer.m_legacySeal.data(),16)!=0)return;
    const auto id=shopping::sellerId(request);const int slot=request.position[2];
    if(slot<0 || slot>=Slots || request.pickupKey>0x7fffffffu)return;
    const int day=int(request.pickupKey);
    const std::string ticket="nova/crown-shops/v1/slip/"+seal+"/"+std::to_string(request.item.modifier)+"/"+std::to_string(request.homeRevision);
    Stock stock;Sale receipt;
    Creature *seller=w.creatureByID(id);const int job=seller?jobOf(*seller):-1;
    const bool ok=w.m_database.writeAtomically([&] {
        if(!read(w.m_database,ticket,receipt))return false;
        if(receipt.seller)return receipt.seller==id && receipt.day==day && receipt.slot==slot &&
                                (receipt.accepted==0 || receipt.accepted==1);
        receipt.seller=id;receipt.day=day;receipt.slot=slot;
        if(seller && job>=0 && shopping::canServe(buyer,*seller) && !seller->m_opponentId &&
           w.interactionLine(buyer.sightPosition(),seller->sightPosition(),6.f)) {
            if(!read(w.m_database,house(id),stock) || !valid(stock))return false;
            nextDay(stock,w.m_day,job,id);
            if(allocate(stock,day,slot)) {
                receipt.accepted=1;
                if(!write(w.m_database,house(id),stock))return false;
            }
        }
        return write(w.m_database,ticket,receipt);
    });
    if(!ok)return;
    ServerUpdates::ScarPassage e{};e.player=buyer.m_id;e.worldSeed=w.getSeed();e.reply=Result;
    e.deepest=id;e.depth=request.homeRevision;e.layer=slot;e.anchor=day;e.move=receipt.accepted;e.discoveries=request.item.modifier;
    out.scarPassages.push_back(e);
    if(seller && job>=0 && shopping::canServe(buyer,*seller))view(w,buyer,*seller,out);
}
#ifndef CUBE_SERVER
namespace {
std::string wallet(GameController &g) {
    return "nova/crown-shops/v1/purse/"+traveler::hex(g.m_player->m_legacySeal.data())+"/"+
           std::to_string(g.m_world.getSeed())+"/"+g.m_world.getName();
}
bool valid(const PaidOrder &p) {
    if(p.serial<0)return false;
    return !p.seller || (p.book && p.serial>0 && profession(p.job) && p.slot>=0 && p.slot<Slots && p.day>=0 &&
        p.price==item(shelves(p.job,p.day,p.seller)[p.slot]).price());
}
bool commit(GameController &g,const PaidOrder &p) {
    BytesIO slip;slip.write(&p,sizeof(p));
    return g.persistCharacter(g.m_selectedCharacter,g.m_player,false,wallet(g),&slip);
}
void send(GameController &g,const PaidOrder &p) {
    auto action=shopping::browse(p.seller);action.type=InteractionCrownOrder;
    action.item.modifier=p.book;action.position[2]=p.slot;action.pickupKey=unsigned(p.day);action.homeRevision=p.serial;
    if(wollay::signHomeAction(g,action))g.m_player->m_interactions.push_back(action);
}
}
void resume(GameController &g) {
    if(!g.m_world.m_livingGeography || !g.m_player || !g.m_player->m_playerData ||
       g.m_selectedCharacter<0 || g.m_world.getName().empty())return;
    const auto now=GetTickCount64();
    if(now<g.m_nextCrownSlip)return;
    g.m_nextCrownSlip=now+1800;
    if(g.m_player->m_legacySeal==traveler::Seal{}) {
        Interaction proof;if(!wollay::signHomeAction(g,proof))return;
    }
    const auto key=wallet(g);
    if(g.m_crownWallet==key && !g.m_crownSlipPending)return;
    PaidOrder p;
    if(!read(g.m_charactersDatabase,key,p) || !valid(p))return;
    g.m_crownWallet=key;g.m_crownSlipPending=p.seller!=0;
    if(p.seller)send(g,p);
}
void display(GameController &g,Creature &seller) {
    const int job=jobOf(seller);
    if(job<0 || g.m_crownShelfSeller!=seller.m_id || g.m_crownShelfDay<0)return;
    auto &tabs=g.m_tradeInventory.m_inventoryTabs;
    if(tabs.empty())tabs.resize(InventoryTabCount);
    const Stock stock{g.m_crownShelfDay,g.m_crownShelfCounts};const auto lines=shelves(job,stock.day,seller.m_id);
    auto &shown=tabs[0];
    for(int slot=Slots-1;slot>=0;--slot)if(count(stock,slot)) {
        ItemStack stack;stack.item=item(lines[slot]);stack.quantity=count(stock,slot);
        shown.insert(shown.begin(),stack);
    }
}
bool order(GameController &g,const Item *offer) {
    auto *seller=g.activeMerchant();
    if(!seller || !offer || g.m_crownShelfSeller!=seller->m_id || g.m_crownShelfDay<0)return false;
    const int job=jobOf(*seller);if(job<0 || g.m_tradeInventory.m_inventoryTabs.empty())return false;
    const Stock stock{g.m_crownShelfDay,g.m_crownShelfCounts};auto &shown=g.m_tradeInventory.m_inventoryTabs[0];
    int index=0,slot=0;
    for(;slot<Slots;++slot) {
        if(!count(stock,slot))continue;
        if(index>=int(shown.size()))return false;
        if(&shown[index++].item==offer)break;
    }
    if(slot==Slots)return false;
    Interaction signedOrder;
    if(!wollay::signHomeAction(g,signedOrder))return true;
    PaidOrder old;
    if(!read(g.m_charactersDatabase,wallet(g),old) || !valid(old) || old.seller || old.serial>=0x7fffffff)return true;
    PaidOrder p;p.seller=seller->m_id;p.serial=old.serial+1;p.book=old.book;
    if(!p.book){std::random_device entropy;do {p.book=entropy();} while(!p.book);}p.day=stock.day;p.job=job;p.slot=slot;p.price=offer->price();
    if(!g.m_player->canTakeItem(*offer) || p.price<0 || g.m_player->m_inventory.m_copperBalance<p.price)return true;
    g.m_player->m_inventory.m_copperBalance-=p.price;
    if(!commit(g,p)){g.m_player->m_inventory.m_copperBalance+=p.price;return true;}
    g.m_crownSlipPending=true;send(g,p);
    return true;
}
void receive(GameController &g,const ServerUpdates::ScarPassage &e) {
    if(e.reply==View) {
        auto *seller=g.activeMerchant();
        if(!seller || seller->m_id!=e.deepest || jobOf(*seller)!=e.layer || e.anchor<0 || e.anchor>0x7fffffff ||
           e.discoveries>0xffffu)return;
        if(g.m_crownShelfSeller==e.deepest && g.m_crownShelfDay==e.anchor && g.m_crownShelfCounts==int(e.discoveries))return;
        g.m_crownShelfSeller=e.deepest;g.m_crownShelfDay=int(e.anchor);g.m_crownShelfCounts=int(e.discoveries);
        g.updateVendor();return;
    }
    PaidOrder p;
    if(e.reply!=Result || !read(g.m_charactersDatabase,wallet(g),p) || !valid(p) || !p.seller ||
       p.book!=e.discoveries || p.seller!=e.deepest || p.serial!=e.depth || p.day!=e.anchor || p.slot!=e.layer || (e.move!=0 && e.move!=1))return;
    const auto bought=item(shelves(p.job,p.day,p.seller)[p.slot]);auto &bag=g.m_player->m_inventory;
    if(e.move && !g.m_player->canTakeItem(bought))return;
    Inventory before=bag;
    if(e.move)bag.add(bought);else bag.m_copperBalance+=p.price;
    PaidOrder cleared;cleared.serial=p.serial;cleared.book=p.book;
    if(!commit(g,cleared)){bag=before;return;}
    g.m_crownSlipPending=false;
    if(e.move) {
        playtest::tradeEvent(g,"purchase",bought);
        g.playSound(SoundDrop,g.m_player->m_entityData.position,1.f,1.f);
    } else g.speakNearby(p.seller,L"That lot is no longer on the shelf. Here's your copper back.",true);
    g.m_inventoryWidget->updateRows();g.m_inventoryWidget->updateScrollButton();
}
#endif
}}
