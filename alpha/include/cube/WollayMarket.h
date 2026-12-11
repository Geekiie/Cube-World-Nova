#pragma once

#include "cube/BytesIO.h"
#include "cube/WollayLands.h"
#include "cube/WollaySky.h"

namespace cube {
namespace wollay {

constexpr int MarketHour = 3600000;
constexpr int MarketBatch = 6;
constexpr int LegacyMarketTag = 0x31524157; // WAR1: delivery and units only
constexpr int MarketTag = 0x32524157;       // WAR2: location and handcart position
constexpr int CartStepsPerBlock = 16;
constexpr int MarketSpawnRadius = 140;
constexpr int MaxCartOffset = MarketSpawnRadius * CartStepsPerBlock;

enum StockPlace : int { OnDisplay, RollingIn, UnderCover, RollingOut, LegacyPlacement };

// The display cart moved by the merchant and Orrin's freight barrow are distinct.
enum class CartLeg : int { Parked, Fetch, Load, Deliver, Unload, Return, Restock, Home };
struct FreightBarrow {
    CartLeg leg=CartLeg::Parked;
    long long watch=-1;
    int farmBins=3,marketBins=0,returnBins=3,cargo=0;
    int waypoint=-1,produce=0;
    int east=0,north=0,height=0; // sixteenths relative to the town centre and its surveyed base
    bool positioned=false;
};
constexpr int FreightMarketTag=0x33524157;
constexpr int ParkedBarrow=0x42525257;
constexpr int CartSurfaceR=91,CartSurfaceG=84,CartSurfaceB=69;
inline bool freightLoad(CartLeg leg) { return leg==CartLeg::Deliver || leg==CartLeg::Unload; }
inline bool returningLoad(CartLeg leg) { return leg==CartLeg::Return || leg==CartLeg::Restock; }

struct MarketStock {
    long long delivery = -1;
    int units = 0;
    StockPlace place = OnDisplay;
    FreightBarrow barrow;
    int cartX = 0, cartY = 0; // relative to the counter, in sixteenths of a block
};

inline bool onCart(StockPlace place) { return place == RollingIn || place == RollingOut; }

inline bool checkpointCart(MarketStock &stock,float x,float y)
{
    if (!onCart(stock.place)) {
        stock.cartX=stock.cartY=0;
        return false;
    }
    if (!(x>=-MarketSpawnRadius && x<=MarketSpawnRadius && y>=-MarketSpawnRadius && y<=MarketSpawnRadius)) return false;
    const int stepX=int(x*CartStepsPerBlock), stepY=int(y*CartStepsPerBlock);
    if (stepX==stock.cartX && stepY==stock.cartY) return false;
    stock.cartX=stepX;
    stock.cartY=stepY;
    return true;
}

// WAR1 recorded the physical trays and curtain among the normal Alpha block changes.
// A missing load has no saved cart position. Recover it at shelter if the market is closed.
inline StockPlace legacyStockPlace(bool curtainDown, bool traysFull, int units, bool closed)
{
    return curtainDown || (units > 0 && !traysFull && closed) ? UnderCover : OnDisplay;
}

enum class MarketStop { DisplayHandle, Awning, Counter, Inn };

inline MarketStop nextMarketStop(StockPlace place,bool close)
{
    if (place==RollingIn || (place==RollingOut && close) || (place==UnderCover && !close)) return MarketStop::Awning;
    if (place==RollingOut || (place==OnDisplay && close)) return MarketStop::DisplayHandle;
    return close ? MarketStop::Inn : MarketStop::Counter;
}

inline StockPlace arriveAtMarketStop(StockPlace place,MarketStop stop)
{
    if (stop==MarketStop::DisplayHandle) return place==RollingOut ? OnDisplay : RollingIn;
    if (stop==MarketStop::Awning) return onCart(place) ? UnderCover : RollingOut;
    return place;
}

inline bool marketHours(int time) { return time >= 6*MarketHour && time < 20*MarketHour; }
inline long long marketWatch(int day,int time) { return 48LL*day + time/(MarketHour/2); }
// The hauler's cart runs twice a day: the morning load due at 06:00 and the
// afternoon load due at 13:00. Trays sold out after a run stay bare until the
// next one arrives, and a cart held back by rain is visibly late.
inline long long scheduledDelivery(long long watch)
{
    const long long day=watch>=0?watch/48:-1-((-1-watch)/48);
    const int slot=int(watch-day*48);
    if (slot>=26) return day*48+26;
    if (slot>=12) return day*48+12;
    return (day-1)*48+26;
}
inline bool needsDelivery(const MarketStock &stock,long long watch)
{
    return stock.delivery<scheduledDelivery(watch) && stock.units<MarketBatch;
}

inline MarketStop deliveryStop(StockPlace place,bool closed)
{
    return closed || place==UnderCover ? MarketStop::Awning : MarketStop::Counter;
}

inline bool unloadMarketDelivery(MarketStock &stock,long long watch,MarketStop stop,bool closed)
{
    if (!needsDelivery(stock,watch)) return false;
    const bool atDisplay=stock.place==OnDisplay && !closed && stop==MarketStop::Counter;
    const bool atShelter=stock.place==UnderCover && stop==MarketStop::Awning;
    if (!atDisplay && !atShelter) return false;
    stock.delivery=watch;
    stock.units=MarketBatch;
    return true;
}

inline bool wardRaining(int seed,int day,int time,int x,int y)
{
    return sky::rainfall(sky::at(seed,day,time),seed,x,y)>=.22f;
}

inline void saveMarketStock(BytesIO &stream,const MarketStock &stock)
{
    if (stock.delivery<0 && stock.place==OnDisplay && stock.barrow.watch<0) return;
    const int tag=stock.barrow.watch>=0 ? FreightMarketTag : stock.place==LegacyPlacement ? LegacyMarketTag : MarketTag;
    stream.write(&tag,sizeof(tag));
    stream.write(&stock.delivery,sizeof(stock.delivery));
    stream.write(&stock.units,sizeof(stock.units));
    if (tag!=LegacyMarketTag) {
        int location=stock.place;
        stream.write(&location,sizeof(location));
        stream.write(&stock.cartX,sizeof(stock.cartX));
        stream.write(&stock.cartY,sizeof(stock.cartY));
    }
    if(tag==FreightMarketTag) {
        const auto &b=stock.barrow;
        const int fields[]={int(b.leg),b.farmBins,b.marketBins,b.returnBins,b.cargo,b.waypoint,b.produce,b.east,b.north,b.height,int(b.positioned)};
        stream.write(&b.watch,sizeof(b.watch));stream.write(fields,sizeof(fields));
    }
}

inline bool loadMarketStock(BytesIO &stream,MarketStock &stock)
{
    if (stream.size()-stream.m_offset < int(sizeof(MarketTag)+sizeof(stock.delivery)+sizeof(stock.units))) return false;
    int tag=0;
    stream.read(&tag,sizeof(tag));
    if (tag!=LegacyMarketTag && tag!=MarketTag && tag!=FreightMarketTag) return false;
    MarketStock read;
    stream.read(&read.delivery,sizeof(read.delivery));
    stream.read(&read.units,sizeof(read.units));
    if (read.units<0 || read.units>MarketBatch) return false;
    if (tag==LegacyMarketTag) {
        if (read.delivery<0) return false;
        read.place=LegacyPlacement;
    } else {
        if (read.delivery < -1 || (read.delivery==-1 && read.units!=0) ||
            stream.size()-stream.m_offset < 3*int(sizeof(int))) return false;
        int location=0;
        stream.read(&location,sizeof(location));
        stream.read(&read.cartX,sizeof(read.cartX));
        stream.read(&read.cartY,sizeof(read.cartY));
        if (location<OnDisplay || location>RollingOut ||
            read.cartX < -MaxCartOffset || read.cartX > MaxCartOffset ||
            read.cartY < -MaxCartOffset || read.cartY > MaxCartOffset) return false;
        read.place=static_cast<StockPlace>(location);
    }
    if(tag==FreightMarketTag) {
        auto &b=read.barrow;int f[11]{};
        if(stream.size()-stream.m_offset < int(sizeof(b.watch)+sizeof(f)))return false;
        stream.read(&b.watch,sizeof(b.watch));stream.read(f,sizeof(f));
        if(b.watch<0 || f[0]<0 || f[0]>int(CartLeg::Home) || f[1]<0 || f[1]>3 ||
           f[2]<0 || f[2]>3 || f[3]<0 || f[3]>3 || f[4]<0 || f[4]>3 || f[5]<-1 || f[5]>4096 ||
           f[6]<0 || f[6]>7 || f[7]<-32768 || f[7]>32767 || f[8]<-32768 || f[8]>32767 ||
           f[9]<-32768 || f[9]>32767 || (f[10]!=0 && f[10]!=1) ||
           f[1]+f[2]+f[3]+f[4]!=6)return false;
        b.leg=CartLeg(f[0]);b.farmBins=f[1];b.marketBins=f[2];b.returnBins=f[3];b.cargo=f[4];b.waypoint=f[5];
        b.produce=f[6];b.east=f[7];b.north=f[8];b.height=f[9];b.positioned=f[10]!=0;
    }
    stock=read;
    return true;
}

} // namespace wollay
} // namespace cube
