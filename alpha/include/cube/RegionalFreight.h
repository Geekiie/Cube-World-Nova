#pragma once
#include "cube/QuayChannel.h"
#include "cube/HarborCrew.h"
#include "cube/Item.h"
#include "cube/OrdinaryRoads.h"
#include "cube/TradingCargo.h"
#include "cube/RegionalFreightState.h"
#include <limits>
#include <string>

namespace cube { class World;class Zone;class Creature;class GameController;struct Interaction;struct ServerUpdates; }
namespace cube::freight {
constexpr int Outlet=0x46524710,CityDesk=0x46524711,WaterDesk=0x46524712;
constexpr int ShippingReply=0x46524730;
constexpr unsigned ParcelMask=0xfc000000u,ParcelMark=0x78000000u;
inline std::wstring receivingNotice(int count,const wchar_t *goods) {
    if (!count) return L"The city weighs through cargo here. Bring a bound load from the dispatch scales at a country market.";
    const auto tally=count==1 ? std::wstring(L"one load") : std::to_wstring(count)+L" loads";
    return L"The tally stands at "+tally+L". The last cart brought "+goods+
        L". Set a bound consignment here to collect the carriage fee.";
}
inline bool fixture(int tag){return tag==Outlet || tag==CityDesk || tag==WaterDesk;}
// 2.2.9: the freight round (dispatch scales, a sealed load, then the city or quay scales) is
// retired in revision-7 living worlds: a long walk for a few copper that nothing in the game
// pointed to. The weigh sheds and the three desks are not built there. The quay deck, its crew
// and the reserved yard ground stay (the waterfront road and the dock crew use them).
inline bool retired(bool living,int territories){return living && territories>=7;}
inline unsigned stamp(int rx,int ry){return ParcelMark|(unsigned(rx)<<13)|unsigned(ry);}
inline int family(const Item &i){return (i.formulaCategory&7)-1;}
inline bool parcel(const Item &i){return i.category==ItemCategoryMaterial && (i.modifier&ParcelMask)==ParcelMark && i.formulaCategory>0 && family(i)>=0 && family(i)<=4;}
inline int originX(const Item &i){return int(i.modifier>>13&8191);}
inline int originY(const Item &i){return int(i.modifier&8191);}
inline const wchar_t *lotName(const Item &i){
    const int id=i.id,material=i.material;
    if(id==MaterialItemNugget && family(i)==wollay::Native)return L"Stamped iron freight chest";
    if(id==MaterialItemCapsule && material==ItemMaterialCotton)return L"Bound cotton bale";
    if(id==MaterialItemGinsengRoot)return L"Waxed ginseng hamper";
    if(id==MaterialItemShimmerMushroom)return L"Shaded shimmer-cap basket";
    if(id==MaterialItemNugget && material==ItemMaterialIron)return L"Banded iron consignment";
    return L"Corded freight chest";
}
inline const char *art(const Item &i){
    if(i.id==MaterialItemCapsule)return "cotton";
    if(i.id==MaterialItemGinsengRoot)return "roots";
    if(i.id==MaterialItemShimmerMushroom)return "caps";
    if(i.id==MaterialItemNugget && family(i)!=wollay::Native)return "iron";
    return "chest";
}
inline const wchar_t* rawName(int biome){return biome==wollay::Savanna?L"cotton capsules":biome==wollay::Swamp?L"ginseng roots":biome==wollay::Mushroom?L"shimmer mushrooms":L"iron nuggets";}
inline bool rawUnits(const Item &item,const wollay::TradeLot &lot) {
    return item.category==ItemCategoryMaterial && item.id==lot.item && item.material==lot.material &&
        !item.modifier && !item.formulaCategory && item.level>=1 && !item.spiritCount && !item.flags && item.rarity==ItemRarityWhite;
}
enum Reply {Order, Packed, Delivered, WrongTown, NoSeat, FullToday, Arrival, WrongGoods, Backhaul};
struct Itinerary {int sx=-1,sy=-1,dx=-1,dy=-1,nextX=0,nextY=0,blocks=0;};
inline Itinerary seatRoad(const std::vector<roads::Town> &towns,int sx,int sy,int targetX=-1,int targetY=-1,int span=8) {
    int start=-1;for(size_t i=0;i<towns.size();++i)if(towns[i].rx==sx && towns[i].ry==sy)start=int(i);
    if(start<0)return {};
    const int count=int(towns.size());
    std::vector<double> length(count,std::numeric_limits<double>::max());
    std::vector<int> first(count,-1);std::vector<bool> visited(count);length[start]=0;
    for(int i=0;i<count;++i) {
        int here=-1;
        for(int j=0;j<count;++j)if(!visited[j] && length[j]<std::numeric_limits<double>::max() && (here<0 || length[j]<length[here]))here=j;
        if(here<0)break;
        visited[here]=true;const auto &a=towns[here];
        if(here!=start && a.plan.size==wollay::Capital && (targetX<0 || (a.rx==targetX && a.ry==targetY))) {
            const auto &stop=towns[first[here]];
            return {sx,sy,a.rx,a.ry,stop.rx,stop.ry,int(std::round(length[here]))};
        }
        for(int j=0;j<count;++j) {
            if(visited[j] || j==here || std::abs(towns[j].rx-sx)>span || std::abs(towns[j].ry-sy)>span || !roads::linked(a,towns[j],towns))continue;
            const auto &b=towns[j];const double cost=length[here]+std::hypot(double(a.plan.cx-b.plan.cx),double(a.plan.cy-b.plan.cy));
            if(cost<length[j]) {length[j]=cost;first[j]=here==start?j:first[here];}
        }
    }
    return {};
}
std::wstring words(World &,int message,int biome,int townSeed,int bearing,int roadBlocks,int count,int pay);
void furnish(World &,Zone &,const Region::Record &);
struct Site {
    bool active=false,city=false;int tableX=0,tableY=0,grade=0,turn=0;
    Landing port;
    // 2.2.12 (seas, revision 7): any town whose sea lies past a gate is a port with a pier, a
    // shipwright and sailors (tier 0 village, 1 trading village, 2 town, 3 city).
    bool seaPort=false;int tier=0;
};
// Revision 7 named living worlds have seas and sea ports (SeaCountry.h).
inline bool seas(bool living,int territories,bool named){return living && territories>=7 && named;}
Site site(World &,const Region::Record &);
bool knownPier(World &,int x,int y,Landing &);
Itinerary itinerary(World &,int,int,int targetX=-1,int targetY=-1);
inline bool quayBed(const Landing &p,int x,int y) {
    if(!p.ux && !p.uy)return false;
    const int u=(x-p.gateX)*p.ux+(y-p.gateY)*p.uy;
    const int v=(y-p.gateY)*p.ux-(x-p.gateX)*p.uy;
    const int reach=(p.x-p.gateX)*p.ux+(p.y-p.gateY)*p.uy;
    if(u>=-2 && u<=3 && v>=std::min(-p.side,0)-2 && v<=std::max(-p.side,0)+2)return true;
    if(v==5 && u>=reach+p.span-2 && u<=reach+p.span)return true;
    return u>=-2 && u<=reach+p.span && std::abs(v)<=(u>=reach-2?4:7);
}
inline bool reserved(const Site &site,int x,int y) {
    if(!site.active)return false;
    const int u=site.turn?y-site.tableY:x-site.tableX,v=site.turn?x-site.tableX:y-site.tableY;
    return (std::abs(u)<=(site.city?9:6) && v>=-4 && v<=12) || quayBed(site.port,x,y) || quayDepthAt(site.port,x,y)>0;
}
void crewQuay(World &,Zone &,const Region::Record &,const Landing &);
std::wstring pierWords(World &,const Creature &,bool addressed);
void restore(World &,Zone &);
void operate(World &,Zone &,Creature &,const Interaction &,ServerUpdates &);
}
