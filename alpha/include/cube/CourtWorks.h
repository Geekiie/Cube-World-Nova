#pragma once
#include "cube/WollayLands.h"
#include "cube/PilgrimBuildings.h"
#include "cube/Item.h"
#include <cstdint>

#define NOVA_COUNCIL_BUILDERS 1

namespace cube::wollay::yard {
enum Craft { Unplanned, SplitOak, Reedwork, IronCramp, FiredGlass };
enum Detail { Eaves=1, PublicScale=2, WatchRail=4, FirstAid=8, Pattern=16 };
struct Works {
    int craft=Unplanned,finished=0,pending=0,duration=0,paid=0;
    int64_t gifts[5]={-1,-1,-1,-1,-1};
};
inline Craft localCraft(int site,Biome land) {
    if(site)return land==DeadLands || land==Savanna?IronCramp:FiredGlass;
    return land==Swamp || land==Mushroom?Reedwork:SplitOak;
}
inline int supplyID(int craft) {
    const int item[]={-1,MaterialItemLog,MaterialItemFiber,MaterialItemNugget,MaterialItemCrystal};
    return craft>=SplitOak && craft<=FiredGlass?item[craft]:-1;
}
inline int supplyMaterial(int craft) {
    const int material[]={0,ItemMaterialWood,ItemMaterialLinen,ItemMaterialIron,ItemMaterialObsidian};
    return craft>=SplitOak && craft<=FiredGlass?material[craft]:0;
}
inline bool rawSupply(int craft,int category,int id,int material,int stamp) {
    // Natural logs/fiber may carry no material. A signed consignment has its own owner and use.
    return craft!=Unplanned && category==ItemCategoryMaterial && id==supplyID(craft) &&
           stamp==0 && (material==supplyMaterial(craft) || (!material && craft!=IronCramp));
}
inline const wchar_t *councilWords(int craft,int response) {
    if(response==1)return L"We have your bundle. The crew will fit your work into the eaves when this new roof goes up.";
    if(response==2)return L"The next crew has its stock. Keep yours. Look for our maker's pattern in the eaves when the job is done.";
    if(response==3)return L"The last crew is already at work. The two councils have everything they need to finish.";
    switch(craft) {
    case SplitOak:return L"We split local oak for the eaves. If you bring a log, lay it by the tally table and call me. The crew can carve the lintel while your timber seasons.";
    case Reedwork:return L"The marsh gives us reed, but a roof takes lashings. Lay a bundle of plant fiber at this table. We can weave the reedwright's pattern under the eaves.";
    case IronCramp:return L"Summer heat opens our quarry joints. Lay an iron nugget by the tally table and we can pin the stone coping and set the smith's mark.";
    case FiredGlass:return L"The quarry fires green glass. Set a raw crystal by the tally table and we can fit the glassmaker's pattern into our new eaves.";
    default:return L"The council meets here when the wagon comes in.";
    }
}
// Works the crews add once they have finished a commission, fitted to the
// court's own country and circumstances. The craft is chosen from the land
// (marsh reed, split oak, dry-country iron cramps, quarry glass); a dangerous
// road raises a palisade; a funded commission opens a covered market. All of
// it stands on the two outer strips of the court (x=-25 and x=69..74), clear
// of every lane, builder's station and older footprint.
inline BuildMat adaptedWork(int view,int craft,int details,int x,int y,int z) {
    using M=BuildMat;
    const int stage=view&7;
    if(z<1)return M::Air;
    if((details&WatchRail) && x==-25 && y>=-12 && y<=44) {
        // Sharpened stakes with a gate gap facing the inner lane; lamps on the gate posts.
        if(y>=21 && y<=27)return M::Air;
        if(y==20 || y==28)return z<=5?M::Beam:z==6?M::Lamp:M::Air;
        return z<=3?M::Beam:z==4 && y%2==0?M::Plank:M::Air;
    }
    if(x<69 || x>74)return M::Air;
    if((details&PublicScale) && stage>=2 && y>=8 && y<=18) {
        const bool post=(x==69 || x==74) && (y==8 || y==18);
        if(post && z<=5)return M::Beam;
        if(z==6)return (y+x)%3==0?M::Stripe:M::Canvas;
        if(x==70 && y>=10 && y<=16 && (z==2 || (z==1 && (y==10 || y==16))))return z==2?M::Plank:M::Beam;
        if(x==71 && y>=11 && y<=15 && z==3 && y%2)return craft==Reedwork?M::Leaf:craft==FiredGlass?M::Glass:M::Crop;
        return M::Air;
    }
    if(stage<3 || y<28 || y>46)return M::Air;
    // The garden gate faces the court; two lamps stand at it.
    if(x==69 && (y==36 || y==38) && z<=4)return z==4?M::Lamp:M::Beam;
    if(x==69 && y==37)return M::Air;
    const bool rim=x==69 || x==74 || y==28 || y==46;
    switch(craft) {
    case SplitOak: // A fenced kitchen garden of split-oak rails.
        if(rim)return z==1?((x+y)%4==0?M::Beam:M::Plank):z==2 && (x+y)%4==0?M::Beam:M::Air;
        if(z==1 && (x==71 || x==72) && y%2==0)return M::Crop;
        if(z==1 && (details&FirstAid) && x==73 && y%3==0)return M::Leaf;
        return M::Air;
    case Reedwork: // Reed beds either side of a plank boardwalk on piles.
        if(x==71)return z==1?M::Plank:M::Air;
        if((x==73) && (y==30 || y==44) && z<=4)return M::Beam;
        if(x==73 && y>30 && y<44 && z==4)return M::Plank;
        if(z<=2 && x!=71 && y%2)return z==1?M::Leaf:(x+y)%3==0?M::Crop:M::Air;
        return M::Air;
    case IronCramp: { // Stone-walled dry terraces pinned with iron, round a covered cistern.
        if(magnitude(x-72)<=1 && magnitude(y-37)<=1)return z<=2 && !(x==72 && y==37)?M::Stone:z==3 && x==72 && y==37?M::Plank:M::Air;
        if(y==28 || y==34 || y==40 || y==46)return z==1?M::Stone:z==2 && x%3==0?M::Iron:M::Air;
        if(z==1 && x>=70 && x<=73 && y%2)return M::Crop;
        return M::Air;
    }
    case FiredGlass: { // Green-glass cold frames over the seed beds.
        const int bed=(y-28)%6;
        if(bed==0)return z==1?M::Beam:M::Air;
        if(x>=70 && x<=73)return z==1?M::Crop:z==2?M::Glass:M::Air;
        return rim && z==1?M::Beam:M::Air;
    }
    default: return M::Air;
    }
}
inline BuildMat fitting(int view,int x,int y,int z) {
    using M=BuildMat;
    const int craft=(view>>11)&7,details=(view>>14)&31;
    if(!(view&7) || !(details&Eaves) || craft<SplitOak || craft>FiredGlass)return M::Air;
    if(const auto work=adaptedWork(view,craft,details,x,y,z);work!=M::Air)return work;
    const int dx=x+11;
    if(y==-4 && dx>=-5 && dx<=5 && z==6) {
        if((details&Pattern) && (dx==-4 || dx==0 || dx==4))return craft>=IronCramp?M::Glass:M::Gold;
        return craft==Reedwork?M::Crop:craft==SplitOak?M::Plank:craft==IronCramp?M::Iron:M::Glass;
    }
    // The market balances hang from a square beam on the side wall, off the public lane.
    if((details&PublicScale) && x==-19 && y>=2 && y<=6) {
        if(y==4 && z<=5 || z==5 && y>=2 && y<=6)return M::Beam;
        if((y==2 || y==6) && (z==3 || z==4))return z==3?M::Gold:M::Iron;
    }
    // The road watch banks its shields here; a friendly expedition sets out a covered aid shelf.
    if((details&WatchRail) && y==-6 && dx<=-5 && dx>=-7 && z<=3) {
        if(z==3 || dx==-7 || dx==-5)return M::Plank;
    }
    if((details&FirstAid) && x==-19 && y>=6 && y<=8 && (z==3 || (z<3 && y!=7)))return M::Plank;
    if((details&FirstAid) && x==-19 && y==7 && z==4)return M::Canvas;
    return M::Air;
}
}
