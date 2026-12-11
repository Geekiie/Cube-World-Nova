#pragma once
#include <algorithm>
#include <cstdlib>
#include <cstdint>
#include <memory>
#include <mutex>
#include <queue>
#include "cube/NovaPerf.h" // 2.2.14: the land grid build is timed (cavern_grid)
#include "cube/StillwaterFerry.h"
#include "cube/CavernTraps.h"
#include "cube/StairfootCove.h"
#include "cube/BasinCraft.h"
#include "cube/UnderwayCountry.h"
#include "cube/ScarWindingGear.h"
#include "cube/TownMineCountry.h"
#include "cube/MineLamplight.h"
#include "cube/DeepFloors.h"
#include "cube/CaveLife.h"
#include "cube/FloorDesign.h"   // 2.2.17: each themed floor's design language (CavernRoute.inl, the painter)
#include <array>
#include <cmath>
#include <vector>
#define NOVA_BASIN_WORKED_HABITATS 1

// The mine and Scar query the same geology for excavation, water, fixtures,
// enemy placement and area surveys. All coordinates are floor-local blocks.
namespace cube { namespace caverns {
constexpr int pitch=36, toe=36, shaftX=54;
// 2.2.8 underlands (landscape floors, Zone::m_cavernLandscape): floors stand 72 apart and the
// first lies 72 under the town's grade, so a land's vault reaches 45-62 blocks over its ground.
// Older relief worlds keep pitch/toe above.
constexpr int landPitch=72, landToe=72;
inline int floorPitch(bool landscape) {return landscape?landPitch:pitch;}
inline int floorToe(bool landscape) {return landscape?landToe:toe;}
constexpr int halfWidth=63, halfLength=48;
inline bool box(int x,int y,int a,int b,int u,int v) {
    return std::abs(x-a)<=u && std::abs(y-b)<=v;
}
inline bool ellipse(int x,int y,int a,int b,int u,int v) {
    int dx=x-a,dy=y-b;
    return dx*dx*v*v+dy*dy*u*u<=u*u*v*v;
}
inline unsigned hash(unsigned seed,int x,int y) {
    unsigned h=seed^(unsigned(x)*0x9e3779b9u)^(unsigned(y)*0x85ebca6bu);
    h^=h>>16; h*=0x7feb352du; h^=h>>15; h*=0x846ca68bu; return h^(h>>16);
}
inline int wave(int t,int period) {
    int phase=t%period;
    if(phase<0) phase+=period;
    return std::abs(phase-period/2)-period/4;
}
enum Formation { Fault, Colonnade, InlandSea, RootShelf, Kiln, Crypt, Cataract, Sinkholes, HangingGarden, Basin };
// wide/ahead/behind (2.2.6 underlands, landscape floors only): the land's half width, its
// farthest frontier and how far it reaches behind the cup; 0 keeps the 2.2.5 extents.
struct Plan { unsigned seed; int theme, form, bend, offset, span; bool countryNorth=false; bool varied=false; bool landscape=false; bool top=false;
              int wide=0, ahead=0, behind=0; int depth=0;    // depth: the floor's index (2.2.8 wonders)
              int look=-1;      // 2.2.11: the floor's theme (deep_floors::themes index), -1 none
              // Patch 712 (linked floors, KeeperGate.inl): every floor is entered by a grand stair that comes down
              // from the stone doors behind the keeper of the floor above; below, a floor lies under this one.
              // originY: where the floor's origin (the head of its stair) lies, in rows from the town tower. The
              // floor is laid out about its own origin and then set down there (landscape::setDown), so everything
              // that reads a floor's grid goes on using town-relative rows.
              bool linked=false, below=false; int originY=0; };
inline int countryScaleX(const Plan &p) {return p.wide>104?std::max(100,100*(p.wide-30)/74):100;}
inline int countryScaleY(const Plan &p) {
    if(p.ahead<=0)return 100;
    // A northern town's country starts 79 rows out; a short land draws its chambers in.
    return std::max(40,100*(p.ahead-32-(p.countryNorth?79:0))/144);
}
// The keeper's country for this plan, spread over a larger land where there is one.
inline const mine_country::Country &countryOf(const Plan &p) {
    return mine_country::country(p.seed,p.theme,p.countryNorth,countryScaleX(p),countryScaleY(p));
}
inline Plan plan(unsigned key,int theme,int form) {
    return {key,theme,form,int((key>>5)%13)-6,int((key>>13)%15)-7,int((key>>22)%7)};
}
inline bool landing(int x,int y) {
    return box(x,y,49,-36,5,3) || box(x,y,-49,36,5,3);
}
inline bool outpost(int x,int y) { return box(x,y,-30,21,15,10); }
// The marked dry stair and the inhabited workshop are quiet ground. The
// trapped expedition's site at (27,24) and the guardian dais remain outside.
inline bool refuge(int x,int y) {
    return outpost(x,y) || box(x,y,-49,36,5,4);
}
inline bool refugeApproach(int x,int y) {
    return box(x,y,-30,21,21,15) || box(x,y,-49,36,11,9);
}
inline int watchlampDistance(int x,int y) {
    return std::abs(std::abs(x+30)-14)+std::abs(std::abs(y-21)-8);
}
inline bool station(int x,int y) {
    return outpost(x,y) || ellipse(x,y,39,0,10,8) || box(x,y,8,4,7,6) ||
           box(x,y,27,24,3,3) || box(x,y,12,30,4,3);
}
inline int interpolate(int x,int ax,int ay,int bx,int by) {
    return ay+(std::clamp(x,ax,bx)-ax)*(by-ay)/(bx-ax);
}
inline int rimDistance(int x,int y) {
    // Dry strandlines fork at the entrance and reunite at the head of the
    // descent. The higher northern branch passes the north shore and camp.
    if(x < -50 || x>50) return 30;
    int distance=30;
    if(x<=-37) distance=std::abs(y-interpolate(x,-49,36,-37,16));
    else if(x<=12) distance=std::abs(y-interpolate(x,-37,16,12,31));
    else if(x<=27) distance=std::abs(y-interpolate(x,12,31,27,24));
    else if(x<=41) distance=std::abs(y-interpolate(x,27,24,41,0));
    if(x>=-37 && x<=40) {
        int ford=x<=10?interpolate(x,-37,16,10,5):interpolate(x,10,5,40,0);
        distance=std::min(distance,std::abs(y-ford));
    }
    if(y<=1 && y>=-38) distance=std::min(distance,std::abs(x-(40-y/4)));
    return distance;
}
struct Column { bool open; int ground,roof,water; };
inline Column sample(const Plan &p,int x,int y) {
    // Keep side access to the lift sleeve inside its two gated vestibules.
    if (landing(x,y)) return {true,0,9,-99};
    if (std::abs(x)>50 || std::abs(y)>44 || box(x,y,12,42,6,8)) return {};
    const int a=x+p.bend;
    const int meander=wave(a+60+p.offset,72)/2;
    const int b=y-meander;
    const int edge=wave(2*x+y+int(p.seed&31),36)/3;
    const bool cup=ellipse(x,y+edge,0,0,52,31+p.span);
    const bool arm=ellipse(x,y,-34,24,17,18) || ellipse(x,y,34,-26,17,16);
    const bool inlet=ellipse(x,y,p.offset+13,22+p.bend,20,16) ||
                     ellipse(x,y,-p.offset,-28,24,13);
    // Varied floors (confluence worlds) add seeded bays to the basin outline:
    // a north-western alcove, a southern embayment, or both. The fixed landings,
    // stations, rim roads and the sealed niche keep exactly their old ground.
    bool bay=false;
    if(p.varied) {
        const unsigned outline=(p.seed>>27)%4u;
        if(outline&1u)bay=ellipse(x,y,-14+p.bend,36,15,8);
        if(outline&2u)bay=bay || ellipse(x,y,20-p.bend,-36,14+p.span/2,8);
    }
    int rim=rimDistance(x,y);
    if (!cup && !arm && !inlet && !bay && !station(x,y) && rim>4) return {};
    // Side caves and overhangs surround the two fixed rim landings. The archive
    // niche above the north shelf stays unexcavated until its survey is earned.
    const int crest=std::max(0,7-(std::abs(a-5)+std::abs(b+13))/5);
    const int ridge=std::max(0,6-std::abs(b-a/3-11)/3);
    const int trough=std::max(0,7-std::abs(b+a/4+5)/2);
    const int waves=wave(a+2*b,48)/5+wave(2*a-b,60)/6;
    int ground=0,water=-99;
    switch(p.form) {
    case Fault: ground=ridge+waves-2; break;
    case Colonnade: ground=(std::abs(b+7)/7)*2-2+std::min(2,crest); break;
    case InlandSea: ground=(std::abs(a)/2+std::abs(b+3)-30)/3+crest; water=0; break;
    case RootShelf: ground=waves+ridge+crest/2-1; break;
    case Kiln: ground=std::max(crest,ridge)+waves/2-trough/2; break;
    case Crypt: ground=std::abs(b+p.bend/2)/6+crest/2-2; break;
    case Cataract: ground=3-trough+ridge/2; water=0; break;
    case Sinkholes: ground=waves+2*ridge/3-std::max(0,6-(std::abs(a+9)+std::abs(b+4))/3); break;
    case HangingGarden: ground=std::max(crest,ridge)+waves-1; break;
    default: ground=(std::abs(a)/2+std::abs(b)-21)/4+waves; water=-1; break;
    }
    if(p.theme==2 && water==-99) { ground=std::min(ground,3-trough); water=0; }
    // Aprons blend natural rock into level pads. Broad ramps (including both
    // ends of the switchback) make the whole mine navigable on foot.
    int apron=std::max(0,std::max(std::abs(x+30)-15,std::abs(y-21)-10));
    auto flatten=[&](int cx,int cy,int rx,int ry) {
        apron=std::min(apron,std::max(0,std::max(std::abs(x-cx)-rx,std::abs(y-cy)-ry)));
    };
    flatten(40,0,9,6); flatten(8,4,8,6); flatten(27,24,3,3); flatten(12,30,4,3);
    flatten(48,-36,7,5); flatten(-48,36,7,5);
    apron=std::min(apron,std::max(0,rim-2));
    ground=std::clamp(ground,-std::min(7,apron),std::min(8,apron));
    int roof=19+(35-std::abs(b))/6+wave(a+b,44)/4-std::abs(x)/16;
    roof=std::clamp(roof,ground+10,26);
    return {true,ground,roof,water};
}
// The native Lich and Ember Golem need their entire head and shoulders under
// one roof. The shoulder of this vault follows the local cave outside the dais.
inline bool arena(int x,int y) { return ellipse(x,y,38,0,13,13); }
inline Column mineBed(const Plan &p,int x,int y) {
    auto c=sample(p,x,y);
    if(p.theme==2 && c.open) {
        const auto &s=cavern_traps::crossings[2];
        const int edge=std::min(s.radiusX-std::abs(x-s.x),s.radiusY-std::abs(y-s.y));
        if(edge>=0) {
            c.ground=std::min(c.ground,-std::min(3,edge+1));
            c.water=std::max(c.water,0);
        }
    }
    if(!arena(x,y))return c;
    const int vault=25-(std::abs(x-38)+std::abs(y))/8;
    return {true,0,std::max(c.roof,vault),-99};
}
// The northern shelf lies across the five original underground habitats.
// Each new passage opens out of the existing cave and returns to it elsewhere.
#define NOVA_CAVERN_SIDE_CHAMBERS 1
#define NOVA_CAVERN_LANDMARK_LIGHTS 1
inline int wingX(const Plan &p,int x) {return (p.seed&1 ? x:-x)-p.bend/2;}
inline int fromWingX(const Plan &p,int u){return (p.seed&1 ? 1:-1)*(u+p.bend/2);}
struct ChamberLamp {int u,v,h;};
inline ChamberLamp chamberLamp(int theme,int side) {
    constexpr ChamberLamp lights[][2]={
        {{-38,57,6},{28,57,6}}, {{-25,55,16},{25,55,16}}, {{0,0,0},{0,0,0}},
        {{-22,55,14},{21,53,14}}, {{-27,55,9},{17,59,9}}, {{-31,56,11},{25,56,11}}
    };
    return lights[theme][side];
}
inline int wingY(const Plan &p,int y) {return y-p.offset/4;}
// Side galleries fork from the two existing, dry rim roads. Their sloping
// approaches lead to open viewing places at the two lights in each habitat.
inline int galleryWay(const Plan &p,int x,int y) {
    if(p.theme==2 || y<16 || y>68)return 80;
    int nearest=80;
    for(int i=0;i<2;++i) {
        const auto source=chamberLamp(p.theme,i);
        const int endX=fromWingX(p,source.u),endY=source.v+p.offset/4;
        const bool west=endX<0;
        const int y0=west?16:24;
        if(y<y0 || y>endY+1)continue;
        const int begin=west?-37:27;
        const int middle=(west?-1:1)*(27+(p.theme*3+p.span)%10);
        int u=y<=43?interpolate(y,y0,begin,43,middle):interpolate(y,43,middle,endY,endX);
        if(!west) {
            // Follow the outer face of the sealed treasury and turn beyond its north wall.
            const int corner=std::max(33,middle);
            u=y<=38 ? interpolate(y,y0,begin,38,corner) :
              y<=48 ? corner : interpolate(y,48,corner,endY,endX);
        }
        nearest=std::min(nearest,std::abs(u-x));
    }
    return nearest;
}
inline bool sideChamber(const Plan &p,int x,int y) {
    if(p.theme==2 || y<16 || y>69 || std::abs(x)>49 || box(x,y,12,42,7,9))return false;
    if(galleryWay(p,x,y)<=4)return true;
    const int u=wingX(p,x),v=wingY(p,y);
    switch(p.theme) {
    case 0: { // A fault splits around a stone rib before opening into two geodes.
        const int fork=std::max(0,v-29);
        return std::abs(u+13+fork/2)<=4 || (v>=29 && std::abs(u+13-fork)<=5) ||
            ellipse(u,v,-30,57,14,10) || ellipse(u,v,20,57,13,9);
    }
    case 1: // Parallel haul galleries meet beside the suspended flywheels.
        return box(u,v,-30,42,5,23) || box(u,v,31,42,5,23) ||
            box(u,v,0,55,37,6) || ellipse(u,v,-31,56,13,10);
    case 3: { // Curving roots divide the passage into three sheltered glades.
        int root=-23+wave(v*2+p.bend,54)/2;
        return std::abs(u-root)<=7 || std::abs(u-(v-25)/2-10)<=6 ||
            ellipse(u,v,-22,55,16,12) || ellipse(u,v,20,49,17,11) ||
            ellipse(u,v,0,61,19,7);
    }
    case 4: // The cap chambers overlap around an uncut central rock island.
        return ellipse(u,v,-29,35,13,18) || ellipse(u,v,-27,55,15,12) ||
            ellipse(u,v,-5,63,17,7) || ellipse(u,v,17,59,14,9) ||
            ellipse(u,v,29,39,12,21);
    case 5: { // The ossuary ambulatories run around a solid central crypt.
        const bool circuit=ellipse(u,v,-2,52,38,14) && !ellipse(u,v,-2,52,23,6);
        return circuit || box(u,v,-28,35,4,16) || box(u,v,23,35,4,16) ||
            ellipse(u,v,-30,56,10,9) || box(u,v,2,64,11,4);
    }
    default:return false;
    }
}
inline Column sideColumn(const Plan &p,int x,int y,Column native) {
    if(!sideChamber(p,x,y))return native;
    const int u=wingX(p,x),v=wingY(p,y);
    int roof=22,terrace=0;
    switch(p.theme) {
    case 0: roof=26-std::abs(wave(u+v,28))/3;terrace=std::clamp((v-40)/5,-2,4);break;
    case 1: roof=23+(u+60)%8/4;terrace=std::clamp((v-33)/6,0,3);break;
    case 3: roof=24+wave(u-v,38)/4;terrace=std::clamp((v-35)/4,0,7);break;
    case 4: roof=24+wave(u+v,32)/3;terrace=std::clamp((v-34)/6,0,4);break;
    case 5: roof=21+std::abs(wave(u+70,36))/3;terrace=-std::clamp((v-34)/7,0,4);break;
    }
    // Older travelers retain their footing. Feather the new threshold to an
    // adjacent native floor without filling a previously excavated column.
    const int way=galleryWay(p,x,y);
    if(way<=6 && !station(x,y) && rimDistance(x,y)>2) {
        const int foot=x<0?31:27;
        int grade=y<=44 ? -std::min(7,std::max(0,y-foot-2)) : std::min(terrace,y-51);
        grade+=std::max(0,way-3);
        if(native.open)grade=std::min(grade,native.ground);
        return {true,grade,std::max(roof,native.roof),-99};
    }
    if(native.open) {native.roof=std::max(native.roof,roof);return native;}
    for(int step=1;step<=5;++step) {
        const int toward[4][2]={{0,-step},{-step,0},{step,0},{0,step}};
        for(const auto &d:toward) {
            const auto old=mineBed(p,x+d[0],y+d[1]);
            if(old.open && old.ground>=old.water) {
                terrace=std::clamp(terrace,old.ground-step,old.ground+step);
                return {true,terrace,roof,-99};
            }
        }
    }
    return {true,terrace,roof,-99};
}
inline bool treasuryShell(int x,int y) {return x>=17 && x<=28 && y>=38 && y<=47;}
inline Column originalTownColumn(const Plan &p,int x,int y) {
    // The vault is materially carved by the final guardian. Its outer shell
    // ends one column beyond the locked 17..27 by 39..46 treasury.
    if(treasuryShell(x,y))return {};
    auto c=mineBed(p,x,y);
    if(p.theme!=2) {
        c=sideColumn(p,x,y,c);
        if(station(x,y) || landing(x,y) || box(x,y,12,40,7,9))return c;
        const int distance=basin_craft::pathDistance(p.seed,x,y);
        if(distance<=4) {
            // A five-block tread and two shoulders let a walking caravan
            // negotiate an inside bend without squeezing around one voxel.
            const int grade=distance<=2?0:std::clamp(c.ground,-(distance-2),distance-2);
            return {true,grade,std::max(c.roof,15+distance/2),-99};
        }
        const auto bay=basin_craft::site(p.seed,0);
        if(!c.open && basin_craft::within(bay,x,y))return {true,0,17,-99};
        return c;
    }
    if(p.theme==2) {
        const auto bank=stairfoot::shape(p.seed,x,y);
        if(bank.open && !stillwater::protectedSpace(x,y)) {
            const int roof=std::max(c.roof,bank.roof);
            if(station(x,y) || rimDistance(x,y)<=2 || landing(x,y))
                return {true,c.ground,roof,c.water};
            return {true,bank.ground,roof,bank.water};
        }
    }
    if(p.theme!=2 || !stillwater::protectedSpace(x,y))return c;
    // The berth is beyond the north sluice. A loaded boat has four blocks of
    // clear water under its keel even where the original cave wall stood.
    if(stillwater::channel(x,y))return {true,std::min(c.open?c.ground:0,-4),std::max(c.roof,14),0};
    if(stillwater::dock(x,y) || stillwater::approach(x,y))
        return {true,0,std::max(c.roof,12),-99};
    return {true,c.open?c.ground:0,std::max(c.roof,12),c.open?c.water:-99};
}
inline const underway::Survey &countrySurvey(const Plan &p) {
    struct Entry {bool valid=false;Plan plan{};underway::Survey survey{};};
    thread_local Entry cache[32];
    auto &entry=cache[(p.seed^(p.seed>>11)^unsigned(p.theme*11))&31u];
    if(entry.valid && entry.plan.seed==p.seed && entry.plan.theme==p.theme && entry.plan.form==p.form)
        return entry.survey;
    underway::Point mouth[2];
    if(p.theme==2) {
        mouth[0]={-25,stairfoot::banks(p.seed,-25).upper+4};
        mouth[1]={-2,53};
    } else for(int k=0;k<2;++k) {
        const auto light=chamberLamp(p.theme,k);
        mouth[k]={fromWingX(p,light.u+(k?-3:3)),light.v+p.offset/4};
    }
    entry.survey=underway::survey(p.theme,p.seed,mouth[0],originalTownColumn(p,mouth[0].x,mouth[0].y).ground,
        mouth[1],originalTownColumn(p,mouth[1].x,mouth[1].y).ground);
    entry.valid=true;entry.plan=p;
    return entry.survey;
}
inline bool originalShaft(int x,int y) {
    return landing(x,y) || (x>=45 && x<=63 && y>=-42 && y<=-29);
}
inline bool entryRock(const Plan &p,int x,int y) {
    if(y<-20 || y>22 || x< -11 || x>30 || station(x,y) || rimDistance(x,y)<=2)return false;
    const auto &trap=cavern_traps::crossings[p.theme];
    if(std::abs(x-trap.x)<=trap.radiusX+2 && std::abs(y-trap.y)<=trap.radiusY+2)return false;
    if(p.theme==2 && stillwater::protectedSpace(x,y))return false;
    if(p.theme!=2 && basin_craft::pathDistance(p.seed,x,y)<=3)return false;
    const int slip=int((p.seed>>5)%5)-2;
    const int east=25+slip+wave(y+41,20)/5;
    const int west=-8+slip-wave(y+20,17)/4;
    return (std::abs(x-east)<=2 && y<=17 && std::abs(y+10)>3 && std::abs(y-12)>3) ||
           (std::abs(x-west)<=2 && y>=-5 && std::abs(y-8)>3);
}
inline Column undividedTownColumn(const Plan &p,int x,int y) {
    const auto &country=countryOf(p);
    if(originalShaft(x,y))return originalTownColumn(p,x,y);
    if(entryRock(p,x,y))return {};
    const auto deep=mine_country::column(country,x,y);
    if(deep.region!=mine_country::None && country.depthY(y)>31)
        return {true,deep.ground,deep.roof,deep.water};
    auto old=originalTownColumn(p,x,y);
    if(!old.open && y>=50 && y<=underway::north){
        const auto north=underway::shape(countrySurvey(p),x,y);
        if(north.open)old={true,north.grade,north.roof,north.water};
    }
    if(deep.region!=mine_country::None){
        if(old.open){
            const int n=std::clamp(country.depthY(y)-22,0,9);
            int h=(old.ground*(9-n)+deep.ground*n)/9;
            return {true,h,std::max(old.roof,deep.roof),old.water>h && !deep.road?old.water:-99};
        }
        return {true,deep.ground,deep.roof,deep.water};
    }
    return old;
}
#include "cube/CavernDistricts.inl"
#include "cube/GrandStair.inl"
#include "cube/CavernLandscape.inl"
struct WorkedBasin {
    int road,side,datum;
    basin_craft::Site site;
    bool active;
};
inline WorkedBasin workedBasin(const Plan &p,int x,int y) {
    const int side=y>12?0:1;
    const auto site=basin_craft::site(p.seed,side);
    const auto &trap=cavern_traps::crossings[p.theme];
    const bool active=p.theme!=2 && basin_craft::within(site,x,y) &&
        !station(x,y) && !arena(x,y) && !landing(x,y) && !box(x,y,12,40,7,9) &&
        (std::abs(x-trap.x)>trap.radiusX+1 || std::abs(y-trap.y)>trap.radiusY+1);
    return {basin_craft::pathDistance(p.seed,x,y),side,
            active?townColumn(p,site.x,site.y).ground:0,site,active};
}
inline basin_craft::Part workedStone(const Plan &p,const WorkedBasin &site,int x,int y,int ground,int h) {
    if(!site.active || (h<=ground+4 && (site.road<=3 || rimDistance(x,y)<=3 || galleryWay(p,x,y)<=3)))return basin_craft::Empty;
    return basin_craft::material(p.theme,site.side,site.site.variant,x-site.site.x,y-site.site.y,h-site.datum);
}
enum class Fixture { None,Stone,Wood,Leaf,Cap,Metal,Glow };
// Large features use the same palette and material types as their home biome.
// Their positions are outside the original stair, survey opening and camp.
inline Fixture chamberFixture(const Plan &p,int x,int y,int level) {
    using F=Fixture;
    const int u=wingX(p,x),v=wingY(p,y);
    if(v<46 || level<=0 || !sideChamber(p,x,y))return F::None;
    if(level<=3 && galleryWay(p,x,y)<=3)return F::None;
    for(int i=0;i<2;++i) {
        const auto emitter=chamberLamp(p.theme,i);
        if(u==emitter.u && v==emitter.v && level==emitter.h)return F::Glow;
    }
    switch(p.theme) {
    case 0: { // Geode facets spring from the walls and frame the open centre.
        for(int centre:{-30,20}) {
            const int dx=u-centre,dy=v-57;
            int rim=std::abs(dx)*3+std::abs(dy)*4;
            if(rim<25 || rim>39)continue;
            int lobe=std::abs((dx+dy+60)%7-3);
            int height=3+(39-rim)/2+(3-lobe)*2;
            if(lobe<=2 && level<=height)return level>=height-2?F::Glow:F::Stone;
        }
        break;
    }
    case 1: { // Vertical flywheels share an axle over the transverse haul road.
        const int dx=std::abs(u)-25,dy=v-55,dz=level-10;
        if(std::abs(dy)<=1) {
            int r=dx*dx+dz*dz;
            if(r>=32 && r<=53)return (std::abs(dx)+std::abs(dz))%5==0?F::Glow:F::Metal;
            if(r<40 && (!dx || !dz || std::abs(dx)==std::abs(dz)))return F::Metal;
        }
        if(std::abs(dx)<=1 && std::abs(dy)<=5 && !dz)return F::Metal;
        if(std::abs(dx)<=1 && std::abs(dy)==5 && level>=9)return level==14?F::Glow:F::Metal;
        break;
    }
    case 3: { // Forked root arches carry leaves high across the clearings.
        for(int centre:{-22,0,20}) {
            const int dx=u-centre,dy=v-(centre==0?61:centre<0?55:53);
            if(std::abs(dy)>4)continue;
            const int trunk=std::max(1,8-level/2),edge=std::abs(std::abs(dx)-trunk);
            if(level<=17 && edge<=1 && std::abs(dy)<=1)return F::Wood;
            if(level>=14 && level<=18 && dx*dx+dy*dy<=(19-level)*10)
                return level==14 && (dx+dy)%5==0?F::Glow:F::Leaf;
        }
        break;
    }
    case 4: { // Wide gilled caps leave sheltered walks beneath their margins.
        for(int i=0;i<3;++i) {
            const int dx=u-(-27+i*22),dy=v-(i==1?63:i==0?55:59),r=dx*dx+dy*dy;
            const int crown=11+(i%2)*4;
            if(r<=2 && level<crown)return F::Wood;
            if(level>=crown-2 && level<=crown+2 && r<=38-4*(level-crown)*(level-crown))
                return level==crown-2 && (dx==0 || dy==0 || std::abs(dx)==std::abs(dy))?F::Glow:F::Cap;
        }
        break;
    }
    case 5: { // Chains and stone counterweights overlook a fork in the crypt ring.
        int dx=std::min(std::abs(u+31),std::abs(u-25)),dy=std::abs(v-56);
        if(dx<=1 && dy<=1 && level>=10)return level>=15?F::Metal:level==11?F::Glow:F::Stone;
        if(dx<=4 && dy==3 && level==16)return F::Metal;
        break;
    }
    }
    return F::None;
}
struct Growth { int x,y,height,style; bool enabled; };
inline Growth growth(const Plan &p,int x,int y) {
    // Stagger groves along faults. Every cluster shares a root even across
    // streaming boundaries. Clear important outpost/boss/arrival surfaces.
    const int cellX=(x+160)/16,cellY=(y+160)/16;
    const unsigned h=hash(p.seed,cellX,cellY);
    int cx=cellX*16-160+5+int(h%6),cy=cellY*16-160+5+int((h>>5)%6);
    bool clear=rimDistance(cx,cy)<=7 || rimDistance(x,y)<=3 || station(cx,cy) || std::abs(cx)>44 || box(cx,cy,12,38,7,10) ||
               (std::abs(cy)<=4 && std::abs(cx)<17) || (h%7==0);
    return {x-cx,y-cy,5+int((h>>12)%7),int((h>>22)%4),!clear};
}
inline Fixture fixture(int theme,const Growth &g,int h) {
    using F=Fixture;
    if(!g.enabled || h<1 || h>g.height+3) return F::None;
    int dx=g.x,dy=g.y,r=dx*dx+dy*dy;
    switch(theme) {
    case 0: {
        int lean=(h*(g.style-1))/6;
        int a=dx-lean,b=dy+h/6, width=(g.height-h+4)/4;
        if(h<=g.height && a*a+b*b<=width*width) return h>g.height-3?F::Glow:F::Stone;
        if(h<=g.height/2 && std::abs(dx+2+h/4)+std::abs(dy-2)<=1) return F::Glow;
        break;
    }
    case 1: case 5: {
        if(h<=g.height && (r<=2 || (h<=2 && r<=6))) return F::Metal;
        if(h>=g.height-2 && h<=g.height && std::abs(dx)<=1 && std::abs(dy)<=5)
            return h==g.height-1 && std::abs(dy)==5 ? F::Glow : F::Stone;
        break;
    }
    case 2:
        if(h<=g.height/2 && std::abs(dx)+std::abs(dy-h/4)<=1) return h==g.height/2?F::Glow:F::Leaf;
        break;
    case 3:
        if(h<=g.height && std::abs(dx-h/5)+std::abs(dy)<=1) return F::Wood;
        if(h>=g.height-2 && r<=(g.height+3-h)*6) return h==g.height+1 && r<3?F::Glow:F::Leaf;
        break;
    case 4:
        if(h<g.height && r<=1) return F::Wood;
        if(h>=g.height-1 && r<=std::max(0,15-3*(h-g.height+1)*(h-g.height+1)))
            return (g.style==0 && h==g.height-1)?F::Glow:F::Cap;
    }
    return F::None;
}
// The sleeve stair drops one floor pitch over its 72 rows (36: one block per two rows; 72: one per row).
inline int stairHeight(int y,int drop=pitch) { return -(y+36)*drop/72; }
struct ScarBasin { Plan rock; int district,depth; scar_gear::Road northern; };
// landscape: a polish-revision world (Zone::m_scarLandscape) carves the open country.
inline ScarBasin scar(unsigned seed,int depth,bool landscape=false) {
    // Ten historical works intersect ten different landforms in the first hundred.
    // Subsequent strata keep their own morphology and arrangement from the slot key.
    unsigned h=hash(seed,depth,0x5ca7);
    int form=(depth-1)%10, district=((depth-1)/10)%10;
    constexpr int biomes[]={0,1,2,3,4,5,2,0,3,4};
    ScarBasin basin{plan(h,biomes[form],form),district,depth,scar_gear::northern(district,h)};
    basin.rock.landscape=landscape;
    return basin;
}
inline Column originalScarColumn(const ScarBasin &s,int x,int y) {
    if(std::abs(x)>104 || std::abs(y)>88) return {};
    const int u=x>=0?(x+1)/2:(x-1)/2, v=y>=0?(y+1)/2:(y-1)/2;
    auto c=sample(s.rock,u,v);
    if(!c.open) return {};
    // A second scale of relief separates the tributary banks in the larger basins.
    int branch=wave(y+s.rock.offset*3,96)/2;
    int rib=std::max(0,6-std::abs(x-branch-13)/4);
    int taper=std::clamp((31-std::abs(v))/4,0,5);
    c.ground+=std::min(rib,taper);
    c.roof+=4+std::max(0,6-std::abs(x+2*y)/9);
    if(c.water>c.ground) c.water=0;
    return c;
}
inline Column scarColumn(const ScarBasin &s,int x,int y) {
    if(s.rock.landscape) {
        // The open country keeps only the historical winding house on its own grade.
        auto open=landscape::scarFloor(s.rock,x,y);
        if(scar_gear::chamber(x,y)) {
            const auto landing=landscape::scarFloor(s.rock,scar_gear::stationX,0);
            return {true,landing.ground,std::max(open.open?open.roof:0,landing.ground+20),-99};
        }
        return open;
    }
    auto old=originalScarColumn(s,x,y);
    if(scar_gear::chamber(x,y)) {
        const auto landing=originalScarColumn(s,scar_gear::stationX,0);
        // This is the historical lever's exact ground. The guardian on its
        // original west shelf and the run around the cage keep their grades.
        return {true,landing.ground,std::max(old.roof,landing.ground+20),-99};
    }
    if(y>=28) {
        if(box(x,y,-76,42,5,4)||box(x,y,-65,35,4,4)||box(x,y,-54,51,4,4)||box(x,y,54,48,4,4))return old;
        const auto ledge=scar_gear::shelf(s.northern,x,y);
        if(ledge.open){
            int grade=ledge.ground;
            if(old.open){
                const auto &a=s.northern.front().place,&b=s.northern.back().place;
                const int joins=std::min(std::abs(x-a.x)+std::abs(y-a.y),std::abs(x-b.x)+std::abs(y-b.y));
                const int delta=joins/3;
                grade=std::clamp(grade,old.ground-delta,old.ground+delta);
            }
            return {true,grade,std::max(old.roof,ledge.roof),-99};
        }
    }
    if(y> -34)return old;
    const auto south=underway::oldRiver(s.rock.seed,s.district,x,y).ground;
    if(!south.open)return old;
    int grade=south.grade;
    if(old.open && y> -49) {
        int steps=std::max(0,-y-35);
        grade=std::clamp(grade,old.ground-steps,old.ground+steps);
    }
    int water=south.water;
    if(old.open && y> -40 && old.water>grade && south.trail>3)water=old.water;
    return {true,grade,std::max(old.roof,south.roof),water};
}
inline Fixture scarRelic(const ScarBasin &s,int x,int y,int h) {
    using F=Fixture;
    if(h<=0 || h>20) return F::None;
    int u=x-17-s.rock.offset,v=y+13-s.rock.bend;
    int a=std::abs(u),b=std::abs(v);
    if(a>25 || b>18) return F::None;
    switch(s.district) {
    case 0: // Relic of the raising gear: a stepped arch and two chain housings.
        if((a>=12 && a<=15 && b<=3 && h<=16) || (a<=15 && b<=2 && h>=15 && h<=17)) return h==16?F::Glow:F::Metal;
        break;
    case 1: // Silt-choked wharves stand on piles over the floodplain.
        if(a<=20 && b<=3 && h==5) return F::Wood;
        if(a%8<=1 && b==3 && h<=7) return F::Stone;
        break;
    case 2: // A broken aqueduct follows the old waterline across three arches.
        if(a<=23 && b<=2 && (h==12 || ((u+26)%13<3 && h<=12))) return h==12?F::Metal:F::Stone;
        break;
    case 3: // Fluted furnace stacks vent through the ceiling.
        if(b<=3 && a>=6 && a<=12 && (a==6 || a==12 || b==3) && h<=18-a/4) return h%5==0?F::Glow:F::Stone;
        break;
    case 4: // Ruined ribs jut from opposite banks and curve toward each other.
        if((u+30)%9<=1 && h<16 && std::abs(b-15+h/2)<=1) return F::Stone;
        break;
    case 5: // The star lens is a luminous broken ring above a low plinth.
        if(b<=2 && std::abs(a+std::abs(h-10)-8)<=1 && (u<4 || h<11)) return F::Glow;
        if(a<=6 && b<=4 && h<=2) return F::Stone;
        break;
    case 6: // A terraced audience bowl opens onto the pilgrims' trail.
        if(v>0 && a+v<29 && h<=(a+v)/4 && (a+v)%4<=2) return F::Stone;
        break;
    case 7: // Three cracked storm conductors rise from separate pedestals.
        if((a<=2 && b<=2 && h<=19) || (std::abs(a-13)<=2 && b<=2 && h<=11)) return h%6==0?F::Glow:F::Metal;
        break;
    case 8: // A stepped lock and its missing teeth span the old canal.
        if(a<=17 && b<=2 && (h==14 || (a>10 && h<=14) || (a%5==0 && h>=8 && h<=14))) return F::Metal;
        break;
    default: // Four funerary spires frame a hanging vault.
        if(std::abs(a-10)<=2 && std::abs(b-8)<=2 && h<18) return h==15?F::Glow:F::Stone;
        if(a<=10 && b<=8 && h==15+(16-a-b)/4) return F::Stone;
    }
    return F::None;
}
}} // namespace cube::caverns
