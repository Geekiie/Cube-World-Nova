#pragma once
#include "cube/Database.h"
#include "cube/WollayMarket.h"
#include <string>

namespace cube::market_sale {
// A delivery opens with six units and can only be sold down until a later cart.
// Save a compact balance in the same DB transaction as the customer's purse,
// serving and merchant ledger. The regular zone snapshot keeps the physical
// shutters, cart and trays; it may land before or after this balance.
inline std::string key(int x,int y) {
    return "nova/market/sold/"+std::to_string(x)+"_"+std::to_string(y);
}
inline bool store(Database &db,int x,int y,long long delivery,int remaining) {
    if(delivery<0 || remaining<0 || remaining>=wollay::MarketBatch)return false;
    BytesIO data;
    data.write(&delivery,sizeof(delivery));
    data.write(&remaining,sizeof(remaining));
    return db.write(key(x,y),data);
}
inline void apply(wollay::MarketStock &stock,long long delivery,int remaining) {
    if(delivery==stock.delivery && remaining>=0 && remaining<stock.units)
        stock.units=remaining;
}
inline void restore(Database &db,int x,int y,wollay::MarketStock &stock) {
    if(stock.delivery<0 || stock.units<=0)return;
    BytesIO data;
    long long delivery=-1;
    int remaining=-1;
    if(!db.read(key(x,y),data) || data.size()!=sizeof(delivery)+sizeof(remaining))return;
    data.read(&delivery,sizeof(delivery));
    data.read(&remaining,sizeof(remaining));
    apply(stock,delivery,remaining);
}
}
