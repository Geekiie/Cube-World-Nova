#pragma once
// 2.2.17 (the player: "Farming areas feel out of place. There should be designated areas in villages for
// their farmlands, but it feels like crops are just placed randomly right now. Also you removed crops
// from spawning that you can pick up, like the pineapple and pumpkins, you could add more kinds of
// crops too. Make them not all spawn at once though like they used to, there should only ever be a
// few, and after you get them, if you come back later, more spawn again.")
//
// Revision 7 hamlets and villages share a farmstead outside the housing lots. A farm
// lane meets two fenced fields with crop rows, irrigation and a few ripe pickups.
// Pure functions of the plan and the lot, so the house builder (OrganicFrontage.inl field), the
// gardener's walk (WollayResidents.cpp) and every peer agree.
#include "cube/OrganicTown.h"
#include "cube/SettlementTier.h"
#include "cube/ItemIds.h"
#include "cube/Zone.h"
#include <algorithm>

namespace cube::wollay::farm {

// Field produce that Alpha lacked, as material items (ids 220-224 are free; see world-content.md).
enum Produce { FirstProduce=220, Melon=220, Cabbage=221, Carrot=222, CornCob=223, Berries=224, ProduceEnd=225 };
inline bool newProduce(int id) { return id>=FirstProduce && id<ProduceEnd; }
inline const wchar_t *produceName(int id) {
    switch(id) {
    case Melon: return L"Melon";
    case Cabbage: return L"Cabbage";
    case Carrot: return L"Carrot";
    case CornCob: return L"Ear of Corn";
    case Berries: return L"Bramble Berries";
    default: return nullptr;
    }
}
inline const char *produceModel(int id) {
    switch(id) {
    case Melon: return "crop-melon.cub";
    case Cabbage: return "crop-cabbage.cub";
    case Carrot: return "crop-carrot.cub";
    case CornCob: return "crop-corn-cob.cub";
    case Berries: return "crop-berries.cub";
    default: return nullptr;
    }
}

enum Crop { Pumpkin, Pineapple, Wheat, Corn, Beans, Sunflower, MelonPatch, CabbageRows, CarrotRows, BerryCanes, CropCount };
struct Look { int plant; float scale; bool sway; int produce; bool dense; };
inline Look look(int crop) {
    switch(crop) {
    case Pumpkin:     return {PlantPumpkinLeaves,.1f,false,MaterialItemPumpkin,false};
    case Pineapple:   return {PlantPineappleLeaves,.15f,false,MaterialItemPineapple,false};
    case Wheat:       return {PlantWheat,.2f,true,-1,true};
    case Corn:        return {PlantCorn,.2f,true,CornCob,true};
    case Beans:       return {PlantBeanTendril,.2f,false,-1,true};
    case Sunflower:   return {PlantSunflower,.2f,true,-1,false};
    case MelonPatch:  return {PlantPumpkinLeaves,.08f,false,Melon,false};
    case CabbageRows: return {PlantPineappleLeaves,.1f,false,Cabbage,true};
    case CarrotRows:  return {PlantBeanTendril,.1f,false,Carrot,true};
    default:          return {PlantBeanTendril,.16f,false,Berries,true}; // bramble canes
    }
}
// The crops a country sows: warm dry savanna fields melons, pineapples and corn; the fens cabbage,
// beans and berries; the dead lands and mushroom country hardy roots; the green country the rest.
inline int cropFor(Biome land,unsigned key) {
    static const int green[]={Pumpkin,Wheat,Corn,Beans,CabbageRows,CarrotRows,MelonPatch,Sunflower,Pineapple,BerryCanes};
    static const int savanna[]={Pineapple,MelonPatch,Corn,Sunflower,Wheat};
    static const int fen[]={CabbageRows,Beans,BerryCanes,CarrotRows,Pumpkin};
    static const int hardy[]={CarrotRows,CabbageRows,Wheat,BerryCanes,Pumpkin};
    switch(land) {
    case Savanna: return savanna[key%5u];
    case Swamp: return fen[key%5u];
    case DeadLands: case Mushroom: return hardy[key%5u];
    default: return green[key%10u];
    }
}

// Designated farmland: revision 7 organic hamlets and villages.
inline bool designated(const TownPlan &town) {
    return organic::active(town) && settlement::tiered(town) && settlement::tierOf(town)<=settlement::VillageTier;
}
struct Plot {
    bool has=false;
    int depth=0;      // rows behind the house's back wall (plan frame -d-4 .. -d-4-depth)
    int half=0;       // half width across the rows
    int crop=Pumpkin;
    unsigned key=0;
};
// The field a cottage lot works. Before 2.2.17 two cottages in three of every hamlet and village
// (anywhere in town) dug an 8-13 row strip with a crop of their own; old rules kept for older towns.
inline Plot plotFor(const TownPlan &town,const organic::Lot &lot) {
    Plot p;
    const auto &h=lot.house;
    if(h.kind!=WardBuilding::Cottage || h.shop>=0) return p;
    const unsigned seed=lot.seed;
    if(!designated(town)) {
        p.has=settlement::tiered(town) && settlement::tierOf(town)<=settlement::VillageTier && ((seed>>19)%3u)!=0;
        p.depth=8+int((seed>>3)%6);p.half=h.halfU+1;
        static const int old[]={Pumpkin,Wheat,Beans,Corn,Pineapple};
        p.crop=old[(seed>>11)%5u];p.key=seed;
        return p;
    }
    // Revision-7 village crops belong to the shared fields, not a household parcel.
    return p;
}
// The same from a house and its seed (the gardener's walk has these, not the lot).
inline Plot plotFor(const TownPlan &town,const WardHouse &house,unsigned seed) {
    if(organic::active(town)) {
        if(const auto *lot=organic::lotAt(town,house.u,house.v)) {
            organic::Lot copy=*lot;
            copy.house.shop=house.shop;copy.house.kind=house.kind;
            return plotFor(town,copy);
        }
    }
    Plot p;
    p.has=house.kind==WardBuilding::Cottage && house.shop<0 && settlement::tiered(town) &&
          settlement::tierOf(town)<=settlement::VillageTier && ((seed>>19)%3u)!=0;
    p.depth=8+int((seed>>3)%6);p.half=house.halfU+1;p.key=seed;
    return p;
}

// Two adjoining fields share a fenced centre lane in a single agricultural clearing.
// Reserve their entire outline before laying a row, independently of zone boundaries.
struct Fields { int u=0,v=0,half=0,depth=0,front=1,track=0,turn=0; };
inline Fields survey(const TownPlan &town) {
    const auto &roads=organic::net(town);
    const auto &lots=organic::lots(town).lots;
    const auto water=organic::links(town);
    for(int half:{7,5,4}) {
        const int width=2*half+2,depth=half+2;
        Fields best;float bestScore=-1e9f;
        for(int u=-town.extent+width+5;u<=town.extent-width-5;u+=8)
        for(int v=-town.extent+depth+5;v<=town.extent-depth-5;v+=8) {
            if(magnitude(u)>organic::perimeter(town,v)-width-5 || magnitude(u)+magnitude(v)<town.extent/2)continue;
            const int l=u-width,r=u+width,b=v-depth,f=v+depth;
            bool free=true;
            for(const auto &lot:lots) {
                if(l<=lot.hi[0]+8 && r>=lot.lo[0]-8 && b<=lot.hi[1]+8 && f>=lot.lo[1]-8) { free=false;break; }
                if(l<=(std::max)(lot.door.u,lot.street.u)+4 && r>=(std::min)(lot.door.u,lot.street.u)-4 &&
                   b<=(std::max)(lot.door.v,lot.street.v)+4 && f>=(std::min)(lot.door.v,lot.street.v)-4) { free=false;break; }
            }
            if(!free)continue;
            int front=1,track=0,turn=0;
            for(int sign:{1,-1})for(int side:{0,-1,1})for(int d=2;d<=48 && (!track || d<track);++d) {
                const int x=u+side*d,y=v+sign*(depth+(side?2:d));
                if(roads.nearest(x,y)<=1.f) { front=sign;track=d;turn=side;break; }
                bool clear=!organic::civicLot(town,x,y,2) && !water->wet(x,y);
                for(const auto &lot:lots)if(x>=lot.lo[0]-3 && x<=lot.hi[0]+3 &&
                    y>=lot.lo[1]-3 && y<=lot.hi[1]+3) { clear=false;break; }
                if(!clear)break;
            }
            const float score=(track?100.f-track:-100.f)+float(landHash(town.key,u,v)%101u)*.005f;
            if(score<=bestScore)continue;
            // Three blocks to either verge even between samples. Reject the whole plot for
            // a road or watercourse, so it cannot end up as two halves on opposite sides.
            for(int x=l-2;x<=r+2 && free;x+=2)for(int y=b-2;y<=f+2 && free;y+=2)
                if(roads.nearest(x,y)<4.5f || organic::civicLot(town,x,y,3) ||
                   water->wet(x,y) || magnitude(x)>organic::perimeter(town,y)-3)free=false;
            if(free){best={u,v,half,depth,front,track,turn};bestScore=score;}
        }
        if(best.half)return best;
    }
    return {};
}
inline Fields fields(const TownPlan &town) {
    thread_local organic::TownId last{0,0,0,-1,0};
    thread_local Fields cached;
    thread_local bool known=false;
    const auto id=organic::townId(town);
    const bool resolved=organic::net(town).known;
    if(!(id==last) || known!=resolved) { cached=survey(town);last=id;known=resolved; }
    return cached;
}

// Produce lying in a field ripens again after it is picked: this long hidden (ms). One game day is
// an hour of play; a field picked bare shows fresh produce a third of a day later.
constexpr int RegrowMs=20*60*1000;
inline bool produce(const Zone::ZoneItem &d) {
    if(!(d.flags&(1<<ZoneItemFlagGeneratedMaterial)) || d.item.category!=ItemCategoryMaterial) return false;
    const int id=d.item.id;
    return id==MaterialItemPumpkin || id==MaterialItemPineapple || newProduce(id) ||
           id==MaterialItemSnowBerry || id==MaterialItemMushroom;
}

// Wild produce (2.2.17): Alpha left pumpkins and pineapples lying in its fields; living worlds
// also let a few grow wild in open country, a small patch at a time. The kind follows the ground:
// berries on cold ground, pineapples and melons in the heat, mushrooms in deep woods, pumpkins and
// melons in green meadows.
inline int wildProduce(float temperature,float humidity,float woods,unsigned key) {
    if(temperature<.25f) return (key&1u)?MaterialItemSnowBerry:Berries;
    if(temperature>.75f) return humidity<.4f?((key&1u)?MaterialItemPineapple:Melon):MaterialItemPineapple;
    if(woods>.6f) return (key&1u)?MaterialItemMushroom:Berries;
    static const int meadow[]={MaterialItemPumpkin,Melon,MaterialItemPumpkin,Cabbage,Carrot};
    return meadow[key%5u];
}
}
// The works a town keeps beside its houses and fields read the fields above (SettlementWorks.h).
#include "cube/SettlementWorks.h"
