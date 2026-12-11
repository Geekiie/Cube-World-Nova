#pragma once
#include "cube/BytesIO.h"
#include "cube/CookOrders.h"
#include "cube/Interaction.h"
#include "cube/ServerUpdates.h"
#include <limits>

namespace cube {class GameController;struct ItemStack;}
namespace cube::wollay::cookorders {
constexpr int MealReply=0x4b495401;
enum MealState { Preparing=1,Waiting,Served,Returned };
struct Slip {
    plasma::Vector<3,int> spot{-1,-1,-1};
    int role=0,serial=0;
    Item ingredient;
    bool valid() const {
        return serial>0 && spot[0]>=0 && spot[1]>=0 && spot[2]>=0 && ingredient.level>=0 &&
               ingredient.spiritCount>=0 && ingredient.spiritCount<=Item::SpiritCapacity && dishFor(role,ingredient)!=nullptr;
    }
};
struct OrderList {
    unsigned book=0;
    int serial=0;
    std::vector<Slip> open;
    void write(BytesIO &b) const {
        const unsigned format=1;
        b.write(&format,4);b.write(&book,4);b.write(&serial,4);
        for(const auto &slip:open)b.write(&slip,sizeof(slip));
    }
    bool read(BytesIO &b) {
        unsigned format=0;OrderList loaded;
        if(!b.take(format) || format!=1 || !b.take(loaded.book) || !b.take(loaded.serial) ||
           !loaded.book || loaded.serial<1 || (b.size()-b.m_offset)%sizeof(Slip)!=0)return false;
        int previous=0;
        while(b.available(sizeof(Slip))) {
            Slip slip;if(!b.take(slip) || !slip.valid() || slip.serial<=previous || slip.serial>loaded.serial)return false;
            previous=slip.serial;loaded.open.push_back(slip);
        }
        *this=std::move(loaded);return true;
    }
};
struct KitchenClaim {
    plasma::Vector<3,int> spot{-1,-1,-1};
    int role=0,ingredient=0,status=0,day=0;
    bool matches(const Interaction &a) const {
        return a.position==spot && role==a.unused12a && ingredient==a.item.id &&
               (status==Preparing || status==Waiting || status==Returned);
    }
};
inline bool matchesSlip(const Slip &s,unsigned book,const ServerUpdates::ScarPassage &e) {
    return e.reply==MealReply && e.discoveries==book && e.depth==s.serial && e.anchor==s.role &&
           e.layer==s.ingredient.id && e.position[0].raw==Fixed(s.spot[0]).raw &&
           e.position[1].raw==Fixed(s.spot[1]).raw && e.deepest==s.spot[2];
}
void receiveOrder(World &,Creature &,const Interaction &,ServerUpdates &);
#ifndef CUBE_SERVER
bool placeOrder(GameController &,Creature &,int special); // Patch 733: pays the special's price
// Patch 733: the cook holds a finished order out to its guest; R on the cook takes it.
bool readyWith(GameController &,const Creature &cook);
void takeMeal(GameController &,const Creature &cook);
int priceOf(GameController &,int special);
void pollOrders(GameController &);
void closeOrders();
void serveReply(GameController &,const ServerUpdates::ScarPassage &);
#endif
} // namespace cube::wollay::cookorders
