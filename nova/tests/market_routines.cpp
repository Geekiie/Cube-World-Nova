// Link just this file, with the composed engine's include path. No game window
// or server is opened. The calendar, eligibility rules and byte codec below
// are the actual functions used by the authoritative neighborhood.
#include "cube/WollayMarket.h"
#include <cassert>
#include <cstdio>

using namespace cube;
using namespace cube::wollay;

static void stockPersistence()
{
    BytesIO legacy;
    MarketStock stock;
    assert(!loadMarketStock(legacy,stock));
    saveMarketStock(legacy,stock);
    assert(legacy.size()==0 && stock.delivery==-1 && stock.units==0);
    const auto watch=marketWatch(3,12*MarketHour);
    assert(needsDelivery(stock,watch));
    for (int units=MarketBatch;units>=0;--units) {
        // Alpha's zone payload is followed by the optional stock trailer.
        BytesIO stream;
        const int prefix=0;
        stream.write(&prefix,sizeof(prefix));
        saveMarketStock(stream,{watch,units});
        stream.m_offset=sizeof(prefix);
        assert(loadMarketStock(stream,stock) && stream.atEnd());
        assert(stock.delivery==watch && stock.units==units);
        assert(!needsDelivery(stock,watch));
        assert(!needsDelivery(stock,watch-1));
        assert(!needsDelivery(stock,watch+1));
        assert(needsDelivery(stock,marketWatch(3,13*MarketHour))==(units<MarketBatch));
    }
    assert(marketWatch(3,24*MarketHour)==marketWatch(4,0));
    MarketStock old{watch-1,3};
    BytesIO whole;
    saveMarketStock(whole,{watch,0});
    for(int end=0;end<whole.size();++end) {
        BytesIO shortRead;
        shortRead.m_data.assign(whole.m_data.begin(),whole.m_data.begin()+end);
        shortRead.m_offset=0;
        assert(!loadMarketStock(shortRead,old));
        assert(old.delivery==watch-1 && old.units==3);
    }
    BytesIO bad;
    saveMarketStock(bad,{watch,MarketBatch+1});
    bad.m_offset=0;
    assert(!loadMarketStock(bad,old) && old.units==3);
    bad.m_data[0]=0;
    bad.m_offset=0;
    assert(!loadMarketStock(bad,old) && old.units==3);
}

static MarketStock restart(const MarketStock &stock)
{
    BytesIO bytes;
    saveMarketStock(bytes,stock);
    bytes.m_offset=0;
    MarketStock loaded;
    assert(loadMarketStock(bytes,loaded) && bytes.atEnd());
    return loaded;
}

static void shelteredStock()
{
    // A closed, empty market can acquire its first delivery while covered.
    const auto morning=marketWatch(3,6*MarketHour),afternoon=marketWatch(3,13*MarketHour);
    const auto nextMorning=marketWatch(4,6*MarketHour);
    MarketStock covered=restart({-1,0,UnderCover});
    assert(nextMarketStop(covered.place,true)==MarketStop::Inn);
    assert(deliveryStop(covered.place,true)==MarketStop::Awning);
    assert(!unloadMarketDelivery(covered,morning,MarketStop::Counter,true));
    assert(unloadMarketDelivery(covered,morning,MarketStop::Awning,true));
    covered=restart(covered);
    assert(covered.place==UnderCover && covered.units==MarketBatch);
    --covered.units;
    assert(!unloadMarketDelivery(covered,morning,MarketStop::Awning,true));
    assert(unloadMarketDelivery(covered,afternoon,MarketStop::Awning,true) && covered.place==UnderCover);
    MarketStock exposed{afternoon,3,OnDisplay};
    assert(!unloadMarketDelivery(exposed,nextMorning,MarketStop::Counter,true));
    assert(!unloadMarketDelivery(exposed,nextMorning,MarketStop::Awning,true));
    assert(exposed.units==3 && exposed.delivery==afternoon);
    assert(unloadMarketDelivery(exposed,nextMorning,MarketStop::Counter,false));

    for (StockPlace direction : {RollingIn,RollingOut}) {
        MarketStock moving{afternoon,3,direction};
        assert(checkpointCart(moving,-3.25f,2.125f));
        assert(!checkpointCart(moving,-3.25f,2.125f));
        assert(!checkpointCart(moving,50000.f,0.f));
        moving=restart(moving);
        assert(onCart(moving.place) && moving.place==direction);
        assert(moving.cartX==-52 && moving.cartY==34);
        assert(!unloadMarketDelivery(moving,nextMorning,MarketStop::Counter,false));
        assert(!unloadMarketDelivery(moving,nextMorning,MarketStop::Awning,true));
        assert(moving.delivery==afternoon && moving.units==3);
        assert(moving.place==direction && moving.cartX==-52 && moving.cartY==34);
        // Rain or night during an outward trip sends the cart back before unloading it.
        MarketStop wetStop=nextMarketStop(moving.place,true);
        assert(wetStop==MarketStop::Awning);
        moving.place=arriveAtMarketStop(moving.place,wetStop);
        checkpointCart(moving,-6.f,-3.f);
        moving=restart(moving);
        assert(moving.place==UnderCover && moving.cartX==0 && moving.cartY==0);
        assert(unloadMarketDelivery(moving,nextMorning,MarketStop::Awning,true));
    }
    BytesIO old;
    const int tag=0x31524157, units=4;
    const long long watch=7;
    old.write(&tag,sizeof(tag));
    old.write(&watch,sizeof(watch));
    old.write(&units,sizeof(units));
    for (int length=0;length<int(old.m_data.size());++length) {
        BytesIO partial;
        partial.m_data.assign(old.m_data.begin(),old.m_data.begin()+length);
        assert(!loadMarketStock(partial,covered));
    }
    old.m_offset=0;
    assert(loadMarketStock(old,covered) && old.atEnd());
    assert(covered.delivery==watch && covered.units==units && restart(covered).place==LegacyPlacement);
    assert(legacyStockPlace(true,false,units,false)==UnderCover);
    assert(legacyStockPlace(false,true,units,true)==OnDisplay);
    assert(legacyStockPlace(false,false,units,true)==UnderCover);

    for (auto invalid : {MarketStock{watch,units,static_cast<StockPlace>(20)},
                         MarketStock{watch,units,RollingIn,{},MaxCartOffset+1,0},
                         MarketStock{-1,units,UnderCover}}) {
        BytesIO bad;
        saveMarketStock(bad,invalid);
        bad.m_offset=0;
        assert(!loadMarketStock(bad,covered) && covered.units==units && covered.place==LegacyPlacement);
    }
}

static void weather(int seed)
{
    constexpr int x=8397824,y=8397824;
    int showers=0, first=-1, end=-1;
    bool wasWet=false;
    for(int minute=0;minute<1440;++minute) {
        const int time=minute*60000;
        const bool wet=wardRaining(seed,0,time,x,y);
        assert(wet==wardRaining(seed,0,time,x+74,y+20));
        assert(wet==wardRaining(seed,0,time,x+44,y+44));
        if(wet && !wasWet) {
            ++showers;
            if(minute>=12*60 && first<0) first=minute;
        }
        if(!wet && wasWet && first>=0 && end<0) end=minute;
        wasWet=wet;
    }
    assert(showers>0 && first>=0 && end-first>=8 && end-first<=15);
    std::printf("seed %d, day 0, first shower after noon %02d:%02d until %02d:%02d, %d showers that day\n",
        seed,first/60,first%60,end/60,end%60,showers);
}

#if __has_include("cube/HouseholdOrders.h")
#include "cube/HouseholdOrders.h"

static void householdOrders() {
    using namespace cube::wollay::orders;
    House diner;Counter scales;
    assert(diner.sound() && scales.sound());
    assert(!exchange(diner,scales,43,Supper,2,100,4));
    assert(packForWork(diner,2) && diner.purse==1 && !packForWork(diner,2));
    assert(!exchange(diner,scales,43,Supper,2,100,0));
    assert(exchange(diner,scales,43,Supper,2,100,1));
    assert(diner.purse==0 && diner.carrying() && scales.copper==1 && !scales.repeated);
    assert(!exchange(diner,scales,43,Supper,2,101,5));
    auto afterUnloading=diner;
    assert(!packForWork(afterUnloading,3) && bringHome(afterUnloading));
    assert(!bringHome(afterUnloading) && afterUnloading.shelf==1);
    assert(serveSupper(afterUnloading,3) && !serveSupper(afterUnloading,3));
    assert(packForWork(afterUnloading,3) && exchange(afterUnloading,scales,43,Supper,3,148,6));
    const int mark=rememberedTag(scales.last,scales.repeated!=0);
    assert(remembers(mark) && regular(mark) && lastCustomer(mark)==43 && scales.copper==2);
    House first,second;Counter forge;
    assert(packForWork(first,5) && packForWork(second,5));
    assert(exchange(first,forge,22,CooperHoop,5,258,0));
    assert(!exchange(second,forge,27,CooperHoop,5,258,0));
    assert(exchange(second,forge,27,CooperHoop,5,259,0) && forge.copper==2);
    assert(bringHome(first) && first.shelf==1);
    assert(carried(FamilyTag|(TakingOrder<<8)|2)==2 && carried(FamilyTag|(CarryingGoods<<8)|2)==4);
    assert(carried(FamilyTag|(EatingSupper<<8))==3 && !carried(FamilyTag|(Unpacked<<8)|2));
    auto bad=first;bad.delivered+=2;assert(!bad.sound());
    bad=first;bad.shelf=4;assert(!bad.sound());
    auto rejected=forge;rejected.last=512;assert(!rejected.sound());
    House broke;assert(packForWork(broke,6));broke.purse=0;
    assert(!exchange(broke,forge,7,CooperHoop,6,300,4));
}
#endif

int main()
{
#if __has_include("cube/HouseholdOrders.h")
    householdOrders();
#endif
    assert(!marketHours(6*MarketHour-1));
    assert(marketHours(6*MarketHour));
    assert(marketHours(20*MarketHour-1));
    assert(!marketHours(20*MarketHour));
    StockPlace place=OnDisplay;
    assert(nextMarketStop(place,false)==MarketStop::Counter);
    assert(nextMarketStop(place,true)==MarketStop::DisplayHandle);
    place=arriveAtMarketStop(place,MarketStop::DisplayHandle);
    assert(place==RollingIn && nextMarketStop(place,true)==MarketStop::Awning);
    assert(nextMarketStop(place,false)==MarketStop::Awning);
    place=arriveAtMarketStop(place,MarketStop::Awning);
    assert(place==UnderCover && nextMarketStop(place,true)==MarketStop::Inn);
    assert(nextMarketStop(place,false)==MarketStop::Awning);
    place=arriveAtMarketStop(place,MarketStop::Awning);
    assert(place==RollingOut && nextMarketStop(place,false)==MarketStop::DisplayHandle);
    assert(nextMarketStop(place,true)==MarketStop::Awning);
    place=arriveAtMarketStop(place,MarketStop::DisplayHandle);
    assert(place==OnDisplay && nextMarketStop(place,false)==MarketStop::Counter);
    stockPersistence();
    shelteredStock();
    for(int seed:{2015,2017,763429}) weather(seed);
    std::puts("PASS market hours, stock caps, shelter, cart resumption and reversal, overlapping deliveries, legacy/truncated records and synchronized shower windows");
}
