#include "cube/WollayCrown.h"
#include "TowerArchitecture.h"
#include "cube/TravelerIdentity.h"
#include "cube/WollayPilgrims.h"
#include "cube/WollayLandGeneration.h"
#include "cube/World.h"
#include "cube/WorldBlocks.h"
#include "cube/ServerUpdates.h"
#include "cube/BytesIO.h"
#include <array>
#include "cube/SoundIds.h"
#include "cube/Creature.h"
#include "cube/CreatureIds.h"
#include "cube/RaceIds.h"
#include "cube/Spawn.h"
#include "cube/WalkPathBehavior.h"
#include "cube/WollayResidents.h"
#include "cube/SettlementTier.h"
#include "cube/WardFamilies.h"
#include "cube/RoadSurface.h"
#include "cube/CustomizationBench.h"   // patch 744: the road smithy's bench
#include <string>
#include <cstring>
#include <algorithm>
#include <cmath>

namespace cube {
namespace wollay {
namespace {
using Color=plasma::Vector<3,unsigned char>;
using Position=plasma::Vector<3,Fixed>;

#include "CrownBanks.inl"
#include "CrownHouses.inl"
#include "CrownStreets.inl"

// Return true for parcels that completely replace the old single-storey
// street. The original gates and wharf persist under their new trim.
bool buildBorough(World &w,Zone &zone,const CrownPlan &p,const CrownColumn &c,
                  int x,int y,int floor,int shade) {
    const auto q=crownLocal(p,x,y);
    int u=q.u,v=q.v,gx=floorLand(u,64),gy=floorLand(v,64);
    int r=largest(magnitude(u),magnitude(v));
    auto place=[&](int h,unsigned rgb,int kind=-1){
        const bool light=rgb==0xfbe4aa;
        int tint=light?0:shade/2;
        Color color(int(rgb>>16)+tint,int((rgb>>8)&255)+tint,int(rgb&255)+tint);
        const int type=kind>=0?kind:h?(light?13:BlockBuilding):BlockRoad;
        w.setBlock(x,y,floor+h,Block(color,type),&zone);
    };
    auto draw=[&](const auto &parcel) {
        for(int h=parcel.height;h>0;--h)
            if(const auto rgb=parcel.voxel(h))place(h,rgb);
        if(auto rgb=parcel.surface())place(0,rgb);
    };
    const int bank=magnitude(v-canalBank(u));
    if(r>=408 || bank<=16) {
        const citybanks::Plan works(p,u,v,c);
        draw(works);
        if(!works.surface() && !c.canal)place(0,bank<=16?0xbeb39d:0xb3a894);
        if(c.borough==4 || c.coveredBerth)return false;
        if(bank<=13 || r>=408)return true;
    }
    const auto lot=royalLot(p,gx,gy);
    const int rank=largest(magnitude(lot.x),magnitude(lot.y));
    bool verge=(gx< -6 || gy< -6 || gx>5 || gy>5);
    const bool garden=lot.garden || magnitude(lot.y-canalBank(lot.x))<31;
    if(!verge && rank>=90 && !garden) {
        const cityhouses::Plan house(p,lot,u,v);
        if(house.height || house.surface()){
            draw(house);
            if(!house.surface())place(0,0xb1a589);
            return true;
        }
    }
    const citystreets::Plan street(p,lot,u,v,garden && rank>=90 && !verge,verge);
    for(int h=street.height;h>0;--h) {
        unsigned rgb=street.voxel(h);
        if(!rgb)continue;
        using Streets=citystreets::Plan;
        const int type=street.feature==Streets::Grove?(street.wood(rgb)?BlockTree:BlockLeaves):
            street.feature==Streets::Hedge || street.feature==Streets::Heath?BlockLeaves:
            street.feature==Streets::Outcrop?BlockRock:-1;
        place(h,rgb,type);
    }
    place(0,street.surface(),street.sod?BlockGrass:BlockRoad);
    return true;
}

void buildColumn(World &w,Zone &zone,const CrownPlan &plan,int x,int y,const CrownColumn &c)
{
    if (c.ground==RoadSurface::Wild || c.ground==RoadSurface::Shoulder) return;
    if(c.borough<0 && !c.spireCourt && !c.house && !c.ruin && !c.outerWall && !c.awning && !c.coveredBerth && !c.rearCourt && zone.roadParcel(x,y))return;
    const int floor=crownTravelGrade(w,plan,x,y);
    Field *field=w.getField(x,y,&zone);
    if (!field) return;
    int top=field->m_baseZ+field->m_size-1;
    // Revision 7 (2.2.8): tracks, the forgotten trail and the stop yards take the country's own
    // ground (RoadSurface.h): no green turf laid over snow or sand. Read before the column is cut.
    const bool country=c.borough<0 && w.m_livingGeography && w.m_marketTerritories>=7 && !c.spireCourt &&
        (c.ground==RoadSurface::Track || c.ground==RoadSurface::Moss || c.ground==RoadSurface::Soil);
    Block natural;bool hasNatural=false;
    if (country) for (int z=top;z>=field->m_baseZ && z>=top-3;--z) {
        const auto &b=w.getBlock(x,y,z,&zone);
        if (!b.isSolid()) continue;
        const int t=b.blockType();
        if (!b.isInterior() && (t==BlockGrass || t==BlockSnow || t==BlockSand || t==BlockRock || t==BlockGround)) {
            natural=b;hasNatural=true;
        }
        break;
    }
    if (c.canal && !c.bridge) {
        // The towpath follows the stone coping. Water sits two blocks below
        // the crossing decks, leaving an actual water column under each bridge.
        for (int z=top;z>floor-6;--z) w.setBlock(x,y,z,Block(Color(0,0,0),BlockAir),&zone);
        w.setBlock(x,y,floor-6,Block(Color(87,105,100),BlockRock),&zone);
        for (int z=floor-5;z<=floor-2;++z)
            w.setBlock(x,y,z,Block(Color(50,106,127),BlockWater),&zone);
        return;
    }
    for (int z=top;z>floor;--z) w.setBlock(x,y,z,Block(Color(0,0,0),BlockAir),&zone);
    if (c.bridge && c.canal) {
        w.setBlock(x,y,floor-6,Block(Color(87,105,100),BlockRock),&zone);
        for (int z=floor-5;z<floor;++z)
            w.setBlock(x,y,z,z<=floor-2?Block(Color(50,106,127),BlockWater):Block(Color(0,0,0),BlockAir),&zone);
    } else for (int z=top+1;z<floor;++z) w.setBlock(x,y,z,Block(Color(125,118,107),BlockRock),&zone);

    // Reface only rock exposed by the city grading. A vertical cut may
    // straddle a zone seam, so use the same world survey on both sides.
    // Write the bottom block first to extend the backing column just once.
    if(c.borough>=0 && w.m_livingGeography) {
        const auto q=crownLocal(plan,x,y);
        const int u=q.u,v=q.v,alt=crownland::rise(plan,u,v);
        if(alt>1) {
            const int foot=nearer(nearer(crownland::rise(plan,u-1,v),crownland::rise(plan,u+1,v)),
                                  nearer(crownland::rise(plan,u,v-1),crownland::rise(plan,u,v+1)));
            if(foot<alt-1) {
                const int grain=int(landHash(plan.key^0x455343u,floorLand(u,7),floorLand(v,7))%9);
                const int graining=floorLand(u+2*v,29);
                for(int depth=alt-foot-1;depth>0;--depth) {
                    const int layer=(floor-depth+graining+1024)%13;
                    const int tone=grain-4+(layer==0?-16:layer<4?7:layer<8?-4:0);
                    const Color c=depth<=2 && depth<=grain/3?Color(98+tone,114+tone,71+tone):
                        depth<=3?Color(120+tone,97+tone,74+tone):
                        layer<=4?Color(139+tone,129+tone,108+tone):Color(119+tone,117+tone,107+tone);
                    w.setBlock(x,y,floor-depth,Block(c,BlockRock),&zone);
                }
            }
        }
    }

    static const Color paving[]={{0,0,0},{0,0,0},{147,124,87},{105,129,83},{168,157,127},
        {164,165,153},{183,176,153},{120,147,94},{139,103,71}};
    Color floorColor=paving[int(c.ground)];
    if(c.spireCourt) {
        const auto q=crownLocal(plan,x,y);
        if(courtApproach(q.u,q.v)) {
            const bool drain=magnitude(magnitude(q.u)-36)==4 && magnitude(q.v)>=10;
            const bool joint=(q.v+80)%4==0 || (q.u+80+((q.v+80)/4%2)*3)%7==0;
            floorColor=drain?Color(116,117,118):joint?Color(157,143,126):Color(183,167,146);
        }else if(!c.house && c.ground==RoadSurface::Court) {
            int band=(magnitude(q.u)+magnitude(q.v)/4)/9;
            floorColor=(band%5==1)?Color(163,146,128):Color(159,153,145);
        }
    }
    unsigned grain=landHash(plan.key,x/2,y/2);
    if (c.ground==RoadSurface::Moss && grain%4==0) floorColor=Color(147,144,123);
    int shade=int(grain%11)-5;
    if (c.ground==RoadSurface::Setts && ((x+(y/3%2)*3)%7==0 || y%3==0)) shade-=12;
    for (int k=0;k<3;++k) floorColor[k]=static_cast<unsigned char>(int(floorColor[k])+shade);
    unsigned char floorType=c.ground==RoadSurface::Soil?BlockGrass:BlockRoad;
    if (country) {
        const int biome=landAt(w.m_generationSeed,x,y,w.m_compactSettlements,true).biome;
        const auto ground=roadsurf::classify(hasNatural?natural.blockType():-1,field->temperature,field->humidity,field->firelands,biome);
        const Color local=hasNatural?natural.color:roadsurf::soil(ground);
        const unsigned salt=plan.key^0x524f4144u;
        if (c.ground==RoadSurface::Soil) {
            // A stop yard is the country's own ground, lightly trodden.
            floorColor=roadsurf::verge(ground,0,.55f,x,y,salt,local);
            if (hasNatural) floorType=natural.type;
        } else if (c.ground==RoadSurface::Moss) {
            floorColor=roadsurf::tread(ground,0,true,false,.3f,2.f,x,y,salt,local);
        } else {
            floorColor=roadsurf::tread(ground,1,false,false,.15f,4.f,x,y,salt,local);
        }
    }
    w.setBlock(x,y,floor,Block(floorColor,floorType),&zone);

    // One continuous monument at the intersection of the four centre zones.
    // Sample in court coordinates, never in zone or neighbouring house space.
    // Descend from the highest block to extend the column at most once.
    if((c.spireCourt || c.borough>=0) && w.m_livingGeography) {
        const auto q=crownLocal(plan,x,y);
        const int across=largest(magnitude(q.u),magnitude(q.v));
        const bool inner=across<=17 && !c.house;
        if(across<=architecture::CrownRadius) {
            for(int h=architecture::spindle::ceiling(across);h>=1;--h) {
                auto m=architecture::crownVoxel(q.u,q.v,h);
                if(m==architecture::Material::Air)continue;
                unsigned rgb=architecture::rgb(m);
                Color color((rgb>>16)&255,(rgb>>8)&255,rgb&255);
                if(m==architecture::Material::Pale || m==architecture::Material::Stone)
                    for(int k=0;k<3;++k)color[k]=static_cast<unsigned char>(int(color[k])+shade);
                w.setBlock(x,y,floor+h,Block(color,m==architecture::Material::Glow?13:BlockBuilding),&zone);
            }
            // The ribbons sweep over shops without replacing the buildings.
            if(inner)return;
        }
    }
    // End of winding tower.
    // Four sheltered gardens in the gaps between the last shop gables
    // and the old inner wall. Both public lanes, the cracked street and
    // the sheltered exchange walk are outside this footprint.
    if(c.spireCourt && !c.house && !courtApproach(c.du,c.dv)) {
        const int a=magnitude(c.du),b=magnitude(c.dv);
        if(a>=12 && a<=30 && b>=38 && b<=57) {
            const unsigned k=landHash(plan.key^0x47524f56u,c.du<0,c.dv<0);
            const int i=a-21-int(k%3)+1,j=b-47-int((k>>4)%3)+1;
            const int radius=largest(magnitude(i),magnitude(j))+nearer(magnitude(i),magnitude(j))/2;
            const int step=radius<=4?2:radius<=8?1:0;
            citystreets::Plan plant;
            plant.tree(i,j,6+int((k>>12)%2),k);
            for(int h=plant.height;h>0;--h)if(const unsigned rgb=plant.voxel(h)) {
                const Color color((rgb>>16)&255,(rgb>>8)&255,rgb&255);
                w.setBlock(x,y,floor+2+h,Block(color,plant.wood(rgb)?BlockTree:BlockLeaves),&zone);
            }
            if(step) {
                const bool edge=radius==4 || radius==8;
                const Color green=step==2?Color(108,138,74):Color(129,152,86);
                w.setBlock(x,y,floor+step,Block(edge?Color(166,149,122):green,edge?BlockRock:BlockGrass),&zone);
                if(step>1)w.setBlock(x,y,floor+1,Block(Color(126,103,83),BlockRock),&zone);
            }
        }
    }
    if(c.borough>=0 && w.m_livingGeography && buildBorough(w,zone,plan,c,x,y,floor,shade))return;
    static const Color masonry[]={{0,0,0},{97,69,48},{196,185,151},{69,81,98},{87,144,127},
        {219,172,72},{102,132,87},{154,100,73},{218,182,136},{84,126,83},{167,91,68},{222,207,166},{76,118,149}};
    // Native country paths reaching the encircling wall also acquire a walk-through gate.
    const int rim=largest(magnitude(c.du),magnitude(c.dv));
    const bool countryGate=w.m_compactSettlements && !c.house && c.tier==4 &&
        rim>=59 && rim<=65 && w.roadNetworkDistance(x,y)<.025f;
    int height=c.house||c.ruin ? 17 : c.tier==4 ? 51 : c.post ? 6 : c.fern ? 1 : 0;
    if (c.borough>=0)
        height=c.borough==4 ? 20 : c.house ? c.eaves+8 : c.tree ? 14 : c.coveredBerth ? 8 : c.awning ? 7 : c.rearCourt ? 4 : 0;
    for (int dz=1;dz<=height;++dz) {
        if (countryGate && dz<=7) continue;
        if (c.borough==4 && (c.outerWall==crownentry::Rear || c.outerWall==crownentry::Front) && dz<=crownentry::Lift) {
            const int face=crownentry::edge(c.du,c.dv);
            const int along=crownentry::lateral(c.du,c.dv,face),lane=crownentry::wicket(along);
            if(lane>=0) {
                zone.m_crownGateFace=face;
                zone.m_crownSlats.push_back({x,y,floor+dz,int8_t(lane),
                    int8_t(c.outerWall==crownentry::Front?crownentry::Street:crownentry::City),int8_t(along),int8_t(dz)});
            }
        }
        // Place existing slat records even where the new gatehouse covers
        // the old parapet. Never overwrite a course of the new masonry.
        if(c.borough>=0 && w.m_livingGeography && w.getBlock(x,y,floor+dz,&zone).isSolid())continue;
        CrownStone stone=crownVoxel(c,dz);
        if (stone==CrownStone::Air) continue;
        Color color=masonry[int(stone)];
        for (int k=0;k<3;++k) color[k]=static_cast<unsigned char>(int(color[k])+shade);
        w.setBlock(x,y,floor+dz,Block(color,BlockBuilding),&zone);
    }
}

Spawn *addResident(World &w,Zone &zone,const CrownPlan &plan,WardPoint here,WardPoint next,
                 int role,int race,int occupation,const char *name)
{
    if (here.u/256!=zone.m_position[0] || here.v/256!=zone.m_position[1]) return nullptr;
    auto position=[&](WardPoint q) {
        return Position(Fixed(q.u)+.5f,Fixed(q.v)+.5f,Fixed(crownTravelGrade(w,plan,q.u,q.v)+1));
    };
    auto *spawn=new Spawn;
    spawn->position=position(here);
    spawn->race=race;
    spawn->classType=static_cast<unsigned char>(occupation);
    spawn->hostilityType=HostilityFriendlyNpc;
    spawn->level=w.m_livingGeography ? 1+4*(magnitude(here.u-StarterX)/BlocksPerSceneryRecord) : 1;
    spawn->spawnRadius=100;
    spawn->questZone={plan.cx/2048,plan.cy/2048,CrownTravelerTag|role};
    spawn->setName(name);
    auto *walk=new WalkPathBehavior(1.f);
    walk->m_timer=0;
    walk->m_path.push_back(spawn->position);
    if (here.u!=next.u || here.v!=next.v) walk->m_path.push_back(position(next));
    spawn->m_behavior=walk;
    if (role==22) w.fillGeneralShop(spawn,zone.m_position[0],zone.m_position[1]);
    if (occupation==ClassWeaponVendor) w.fillWeaponShop(spawn,spawn->level,4);
    zone.m_spawns.push_back(spawn);
    return spawn;
}

#include "SpireShift.inl"

void populateStop(World &w,Zone &zone,const CrownPlan &p,int u,int v,int tier)
{
    auto local=[&](int a,int b) { return crownWorld(p,u+a,v+b); };
    const int hostRole=tier==2 && u==-2*CrownRing ? 5 : tier;
    addResident(w,zone,p,local(-22,-22),local(-22,-13),hostRole,RaceHumanFemale,ClassInnkeeper,
        tier==4?"Crown Host":tier==3?"Stonegate Host":tier==2?"Relay Host":"Wayside Host");
    if (tier>=2)
        addResident(w,zone,p,local(22,-22),local(22,-22),tier,RaceDwarfMale,ClassWeaponVendor,"Road Smith");
    if (tier>=3)
        addResident(w,zone,p,local(18,7),local(-9,7),tier,RaceElfMale,ClassRanger,"Road Warden");
    if (tier==4) {
        auto *porter=addResident(w,zone,p,local(-45,24),local(-45,15),w.m_livingGeography?CourtPorter:tier,
            RaceHumanMale,ClassWarrior,"Court Porter");
        if(porter && w.m_livingGeography) {
            delete porter->m_behavior;
            porter->m_behavior=new SpireShift(p,false);
        }
    }
}
}

#include "CrownGatehouse.inl"

int crownTravelGrade(World &w,const CrownPlan &p,int x,int y)
{
    w.publishCrownGround();
    const int grade=crownGrade(p,x,y);
    if (p.span!=CrownApproach || largest(magnitude(x-p.cx),magnitude(y-p.cy))<=CrownWallRadius+CrownShoulder)
        return grade;
    // The last builder dresses a royal lane even where the village cart road
    // shares its bed. Join the public terrace before grading away from town.
    constexpr int reach=1100;
    int nearest=reach, result=grade;
    for (int i=(x-reach)/BlocksPerSceneryRecord;i<=(x+reach)/BlocksPerSceneryRecord;++i) {
        for (int j=(y-reach)/BlocksPerSceneryRecord;j<=(y+reach)/BlocksPerSceneryRecord;++j) {
            const auto *record=w.getRecord(i,j);
            if (!record || record->kind!=Region::Record::SceneryCity) continue;
            const auto town=townPlan(record->seed,int(record->center[0]),int(record->center[1]),record->radius);
            if (!town.compact) continue;
            const int dx=x-town.cx,dy=y-town.cy;
            const int distance=largest(magnitude(dx),magnitude(dy));
            if (distance>=nearest) continue;
            const int gateV=std::clamp(town.turn?dx:dy,-town.extent,town.extent);
            const int gateU=std::clamp(town.turn?dy:dx,-town.extent,town.extent);
            const int terraceHeight=townPublicFloor(town,int(record->height))+terraceAt(town,gateU,gateV);
            const int approach=(std::max)(0,distance-town.extent-24);
            const int tolerance=approach/4;
            nearest=distance;
            result=std::clamp(grade,terraceHeight-tolerance,terraceHeight+tolerance);
        }
    }
    const int edge=pilgrimEdge(p,crownLocal(p,x,y));
    return int(std::lround(pilgrimApproach(p,x,y,edge,float(result))));
}

void buildCrownRoads(World &w,Zone &zone)
{
    if (!w.m_hasMarketWard || !w.shownWorld()) return;
    auto p=crownPlan(w.m_generationSeed,w.m_livingGeography);
    int x0=zone.m_position[0]*256,y0=zone.m_position[1]*256;
    if (!crownZone(p,x0,y0)) return;
    zone.m_plants.remove_if([&](const Zone::Plant &plant) {
        auto ground=crownColumn(p,int(plant.position[0]),int(plant.position[1])).ground;
        return ground!=RoadSurface::Wild && ground!=RoadSurface::Shoulder;
    });
    for (int y=y0;y<y0+256;++y)
        for (int x=x0;x<x0+256;++x)
            buildColumn(w,zone,p,x,y,crownColumn(p,x,y));

    WardPoint guide=w.m_livingGeography ? WardPoint{StarterX,StarterY-166} : WardPoint{CrownOrigin+122,CrownOrigin+126};
    addResident(w,zone,p,guide,{guide.u-2,guide.v-10},
        0,RaceElfFemale,ClassRanger,"Iria Wayfarer");
    for (int ring=1;ring<=3;++ring) {
        int d=ring*CrownRing;
        for (auto stop : {WardPoint{-d,0},WardPoint{d,0},WardPoint{0,-d},WardPoint{0,d}})
            populateStop(w,zone,p,stop.u,stop.v,4-ring);
    }
    populateStop(w,zone,p,0,0,4);
    if (w.m_livingGeography) {
        auto *fenn=addResident(w,zone,p,crownWorld(p,-46,27),crownWorld(p,-45,20),CourtClerk,
            RaceElfFemale,ClassRanger,"Fenn Surveyor");
        if(fenn) {
            delete fenn->m_behavior;
            fenn->m_behavior=new SpireShift(p,true);
        }
        addResident(w,zone,p,crownWorld(p,-43,30),crownWorld(p,-43,22),22,
            RaceDwarfMale,ClassItemVendor,"Orin Delver");
    }
    if (w.m_livingGeography) {
        for(int face=0;face<4;++face) {
            const int sign=(face&1)?-1:1;
            auto at=[&](int radial,int across) {
                const int distance=sign*(CrownWallRadius+radial);
                return crownWorld(p,face<2?distance:across,face<2?across:distance);
            };
            // A short iron shelf projects directly from the fixed divider.
            // Its lamp remains outside the footprint of either moving grille.
            const auto sill=at(crownentry::Front+1,crownentry::Divider);
            if(sill.u/256==zone.m_position[0] && sill.v/256==zone.m_position[1]) {
                const int floor=crownTravelGrade(w,p,sill.u,sill.v);
                w.setBlock(sill.u,sill.v,floor+6,Block(Color(89,78,65),BlockBuilding),&zone);
                addTownLantern(zone,sill.u,sill.v,floor+7,.12f);
            }
            // Keep both the wide cartway and the narrow foot wicket clear.
            const int shoulder=face==0 || face==3?10:-10;
            addResident(w,zone,p,at(5,shoulder),at(11,shoulder),20,
                        RaceHumanFemale,ClassWarrior,"Crown Warden");
        }
    }
    if (w.m_livingGeography && w.m_marketTerritories>=7) {
        // Revision 7: the ring stops' later houses (beyond the original tier*2 lots) are lived
        // in. Each householder keeps to the house and its doorstep on the stop's road. Appended
        // after every older Crown spawn, so no saved ordinal moves.
        static const int races[]={RaceHumanMale,RaceElfFemale,RaceDwarfMale,RaceFrogmanMale,RaceHumanFemale,RaceGoblinMale};
        for (int ring=1;ring<=3;++ring) {
            const int d=ring*CrownRing,tier=4-ring,houses=tier*2+4;
            for (auto stop : {WardPoint{-d,0},WardPoint{d,0},WardPoint{0,-d},WardPoint{0,d}})
                for (int i=tier*2;i<houses;++i) {
                    const auto house=houseAt(i);
                    const int sign=house.v<0?-1:1;
                    // 2.2.39: the householder keeps to the trade station inside (furnishRingHouses),
                    // not the bare middle of the floor, and walks out to the doorstep and back.
                    // A house across a zone edge keeps its old spot, so no zone's roster changes.
                    const auto centre=crownWorld(p,stop.u+house.u,stop.v+house.v);
                    const auto work=ringHouseLocal(i,ringWorkSpot.u,ringWorkSpot.v);
                    auto home=crownWorld(p,stop.u+work.u,stop.v+work.v);
                    if(home.u/256!=centre.u/256 || home.v/256!=centre.v/256) home=centre;
                    const auto step=crownWorld(p,stop.u+house.u,stop.v+house.v-sign*12);
                    const unsigned key=landHash(p.key^0x52494e47u,stop.u/64+i,stop.v/64);
                    const std::string name=wardKinName(key,unsigned(400+ring*40+i));
                    // Role 70+purpose: what the house is for (ringPurpose), said when spoken to.
                    addResident(w,zone,p,home,step,70+ringPurpose(p.key,stop.u,stop.v,i,tier),races[key%6u],ClassNone,name.c_str());
                }
        }
    }
}

namespace {
struct RoyalTrade { int job, station; const char *name; };
constexpr RoyalTrade royalTrades[]={
    {ClassWeaponVendor,StaticObjectAnvil,"Bladesmith"},{ClassSmith,StaticObjectFurnace,"Smelter"},
    {ClassArmorVendor,StaticObjectCustomizationBench,"Armorer"},{ClassItemVendor,StaticObjectCounter,"Ironmonger"},
    {ClassCarpenter,StaticObjectWorkbench,"Cartwright"},{ClassInnkeeper,StaticObjectBed,"Innkeeper"},
    {ClassItemVendor,StaticObjectCounter,"Herbalist"},{ClassTailor,StaticObjectLoom,"Dyer"},
    {ClassItemVendor,StaticObjectMarketStand1,"Baker"},{ClassCarpenter,StaticObjectSaw,"Wheelwright"},
    {ClassItemVendor,StaticObjectBarrel,"Chandler"},{ClassCarpenter,StaticObjectWorkbench,"Shipwright"},
    {ClassTailor,StaticObjectSpinningWheel,"Sailmaker"},{ClassWeaponVendor,StaticObjectOpenCrate,"Outfitter"},
    {ClassInnkeeper,StaticObjectBed,"Ferryman"},{ClassArchaeologist,StaticObjectStoneTable,"Archivist"},
    {ClassAnalyzer,StaticObjectDesktop,"Assayer"},{ClassArmorVendor,StaticObjectCounter,"Quartermaster"},
    {ClassAdapter,StaticObjectCustomizationBench,"Artificer"},{ClassTailor,StaticObjectLoom,"Embroiderer"}
};
void furnishRoyal(World &w,Zone &zone,const CrownPlan &p,WardPoint q,int type,float width,float height,int rotation=0)
{
    auto at=crownWorld(p,q.u,q.v);
    if (at.u/256!=zone.m_position[0] || at.v/256!=zone.m_position[1]) return;
    Zone::Object obj;
    obj.type=type; obj.rotation=rotation;
    obj.position={Fixed(at.u)+.5f,Fixed(at.v)+.5f,Fixed(crownGrade(p,at.u,at.v)+1)};
    obj.size={width,width,height};
    zone.m_objects.push_back(obj);
}
class WharfShift final:public Behavior {
public:
    WharfShift(const CrownPlan &p,int x,int berth):plan(p),bankX(x),berth(berth) {}
    Behavior *clone() override { return new WharfShift(plan,bankX,berth); }
    bool Update(Creature *actor,World *w,int elapsed,ServerUpdates *out) override {
        if(w->m_client)return true;
        interval+=elapsed;
        if(interval<240)return true;
        const int delta=interval;interval=0;
        const int hour=w->m_time/3600000;
        const bool wet=wardRaining(w->m_generationSeed,w->m_day,w->m_time,plan.cx,plan.cy);
        PortDuty next=(hour<6 || hour>=20)?OffWatch:wet?CoverSacks:FetchCase;
        if(next==FetchCase && (task==FetchCase || task==CarryCase || task==WeighCase))next=task;
        if(next!=task){task=next;rest=0;actor->clearPath();}
        auto &body=actor->m_entityData;
        body.questZone[2]=CrownTravelerTag|53|(int(task)<<8);
        // Walk alongside the coping with the crate and barrel on the water side.
        // Each destination has open headroom. The western end is the receiving station.
        int dx=task==FetchCase?2:task==OffWatch?-9:task==CoverSacks?(berth%2==0?11:2):-12;
        int dy=task==CoverSacks && berth%2==0?-12:-13;
        const int u=bankX+dx;
        WardPoint q=crownWorld(plan,u,canalBank(u)+dy);
        Position target(Fixed(q.u)+.5f,Fixed(q.v)+.5f,Fixed(crownGrade(plan,q.u,q.v)+1));
        const auto foot=body.position-Position(0,0,body.appearance.size[2]*.5f);
        if(plasma::Vector<3,float>(foot-target).squaredLength()>1.7f) {
            if(body.currentAbility==AbilitySit)body.currentAbility=AbilityNone;
            WalkPathBehavior step(1.25f);step.m_timer=0;step.m_path.push_back(target);
            step.Update(actor,w,delta,out);return true;
        }
        actor->clearPath();body.acceleration={0,0,0};
        if(task==OffWatch) {
            if(body.currentAbility!=AbilitySit){body.currentAbility=AbilitySit;body.timeSinceAbility=0;}
            return true;
        }
        if(body.currentAbility==AbilitySit)body.currentAbility=AbilityNone;
        if(task==CoverSacks)return true;
        rest+=(std::min)(delta,800);
        if(task==FetchCase && rest>=1600) {task=CarryCase;rest=0;}
        else if(task==CarryCase) {task=WeighCase;rest=0;}
        else if(task==WeighCase && rest>=11500) {task=FetchCase;rest=0;}
        return true;
    }
private:
    CrownPlan plan;int bankX,berth,interval=0,rest=0;PortDuty task=WaitAtBerth;
};
class ShopkeeperShift final:public Behavior {
public:
    ShopkeeperShift(const CrownPlan &plan,const RoyalLot &lot,const WalkPathBehavior &walk):
        plan(plan),lot(lot) {
        for(const auto &p:walk.m_path)if(routeCount<int(route.size()))route[routeCount++]=p;
    }
    Behavior *clone() override {return new ShopkeeperShift(*this);}
    bool Update(Creature *owner,World *w,int elapsed,ServerUpdates *out) override {
        if(w->m_client)return true;
        elapsedMs+=elapsed;if(elapsedMs<250)return true;
        int dt=elapsedMs;elapsedMs=0;
        auto &body=owner->m_entityData;
        const auto duty=houseDuty(lot.job,lot.index,w->m_day,w->m_time/60000,
            wardRaining(w->m_generationSeed,w->m_day,w->m_time,plan.cx,plan.cy));
        if(duty!=previous) {
            owner->clearPath();previous=duty;localIndex=localWait=0;
            if(body.currentAbility==AbilitySit)body.currentAbility=AbilityNone;
        }
        const int mark=CrownTravelerTag|((lot.job+30)&255);
        if(duty==HouseDuty::Errand) {
            body.questZone[2]=mark|(int(duty)<<8);
            WalkPathBehavior::advance(owner,w,dt,route.data(),routeCount,routeIndex,routeWait,1.f);return true;
        }
        const bool home=duty==HouseDuty::Supper || duty==HouseDuty::BankedHearth;
        auto q=crownLocal(plan,int(body.position[0]),int(body.position[1]));
        const int v=(q.v-lot.y)*lot.front;
        if(largest(magnitude(q.u-lot.x),magnitude(q.v-lot.y))>27) {
            // Someone already across the street finishes the paired door route
            // until the home entrance comes back into reach.
            body.questZone[2]=mark|(int(HouseDuty::Returning)<<8);
            WalkPathBehavior::advance(owner,w,dt,route.data(),routeCount,routeIndex,routeWait,1.f);return true;
        }
        // Approach from the facing street, across the threshold and only
        // then to the shelf. This is also the way back from a paired shop visit.
        WardPoint goal{lot.x+(home?3:-2),lot.y+(home?-3:1)*lot.front};
        if(v>lot.depth+3 || magnitude(q.u-lot.x)>lot.width+1) {
            if(magnitude(q.u-lot.x)>lot.width+1)goal={lot.x,q.v};
            else goal={lot.x,lot.y+(lot.depth+1)*lot.front};
        }
        goal=crownWorld(plan,goal.u,goal.v);
        Position target(Fixed(goal.u)+.5f,Fixed(goal.v)+.5f,Fixed(crownGrade(plan,goal.u,goal.v)+1));
        const auto foot=body.position-Position(0,0,body.appearance.size[2]*.5f);
        const bool at=plasma::Vector<3,float>(foot-target).squaredLength()<1.6f;
        const bool nearCounter=v>=-lot.depth && v<=lot.depth &&
            magnitude(q.u-lot.x)<=lot.width-1 && magnitude(q.u-lot.x+2)<5;
        auto shown=(!home && !nearCounter && lot.job!=5 && lot.job!=14)?HouseDuty::Returning:duty;
        body.questZone[2]=mark|(int(shown)<<8);
        if(!at) {
            if(body.currentAbility==AbilitySit)body.currentAbility=AbilityNone;
            WalkPathBehavior::advance(owner,w,dt,&target,1,localIndex,localWait,1.2f);
        } else {
            owner->clearPath();body.acceleration={0,0,0};
            if(home && body.currentAbility!=AbilitySit){body.currentAbility=AbilitySit;body.timeSinceAbility=0;}
            if(!home)body.rotation[2]=lot.front>0?0.f:180.f;
        }
        return true;
    }
private:
    CrownPlan plan;RoyalLot lot;
    // The longer, paired shop visit takes eleven stops incl. both thresholds.
    std::array<Position,16> route{};
    int routeCount=0,routeIndex=0,routeWait=0;
    int elapsedMs=0,localIndex=0,localWait=0;
    HouseDuty previous=HouseDuty::Unobserved;
};
#include "CrownMarket.inl"
void populateBoroughs(World &w,Zone &zone,const CrownPlan &p)
{
    constexpr const char *given[]={"Oren","Etta","Nils","Ari","Isla","Tavi","Esme","Ivo","Runa","Suri","Fen","Ren","Otto","Nell","Quin","Mara"};
    constexpr int races[]={RaceDwarfMale,RaceHumanFemale,RaceElfMale,RaceDwarfFemale,RaceHumanMale,RaceElfFemale};
    for (int gy=-6;gy<=5;++gy) for (int gx=-6;gx<=5;++gx) {
        auto lot=royalLot(p,gx,gy);
        if (largest(magnitude(lot.x),magnitude(lot.y))<90) continue;
        unsigned roll=landHash(p.key^0x43495459u,gx,gy);
        int routeY=lot.front>0 ? (gy+1)*64 : gy*64;
        if (magnitude(routeY-canalBank(lot.x))<14) routeY=canalBank(lot.x)+(lot.y<canalBank(lot.x)?-12:12);
        if (lot.garden || magnitude(lot.y-canalBank(lot.x))<31) {
            WardPoint bank{lot.x,canalBank(lot.x)-11};
            if (magnitude(lot.y-bank.v)<30) {
                furnishRoyal(w,zone,p,bank,StaticObjectBarrel,1.2f,1.4f);
                furnishRoyal(w,zone,p,{bank.u+4,bank.v-1},StaticObjectCrate,1.6f,1.4f);
                if(lot.index%2==0) {
                    // A low lantern hangs from the inland rail of the tally shed.
                    auto lamp=crownWorld(p,lot.x+10,canalBank(lot.x+10)-11);
                    if(lamp.u/256==zone.m_position[0] && lamp.v/256==zone.m_position[1])
                        addTownLantern(zone,lamp.u,lamp.v,crownGrade(p,lamp.u,lamp.v)+4,.45f,true);
                }
                auto q=crownWorld(p,bank.u-4,bank.v);
                auto t=crownWorld(p,bank.u-13,bank.v);
                auto *dock=addResident(w,zone,p,q,t,53,RaceHumanMale,ClassCarpenter,"Wharf Porter");
                if (dock) {
                    dock->creatureId=0x435240000000LL+lot.index;
                    delete static_cast<WalkPathBehavior *>(dock->m_behavior);
                    dock->m_behavior=new WharfShift(p,lot.x,lot.index);
                    fillAppearance(dock->race,dock->appearance,nullptr); w.equip(dock,false);
                }
            } else if (magnitude(lot.y-canalBank(lot.x))>36) {
                const auto bench=magnitude(lot.y-canalBank(lot.x))>=50
                    ?WardPoint{gx*64+40,gy*64+32}:WardPoint{lot.x+8,lot.y};
                furnishRoyal(w,zone,p,bench,StaticObjectBench,2.f,1.1f);
            }
            continue;
        }
        const auto &trade=royalTrades[lot.job];
        // 2.2.6: the station and the shelf face the lot's door (local +v times lot.front; the
        // door is at lot.y+(depth+1)*front), whichever side of the street the lot stands and
        // however the Crown plan is turned. Alpha furniture faces -y at rotation 0, +x 1, +y 2,
        // -x 3. Was rotation 0 for every lot, so half the workshops faced their back wall.
        const int fx=-p.uy*lot.front,fy=p.ux*lot.front;
        const int toDoor=magnitude(fx)>magnitude(fy)?(fx>0?1:3):(fy>0?2:0);
        furnishRoyal(w,zone,p,{lot.x-5,lot.y},trade.station,1.6f,1.6f,toDoor);
        furnishRoyal(w,zone,p,{lot.x+6,lot.y-3*lot.front},lot.job%5==2?StaticObjectShelf1:StaticObjectBed,1.5f,1.3f,toDoor);
        furnishRoyal(w,zone,p,{lot.x+6,lot.y+(lot.depth+7)*lot.front},StaticObjectStreetLight,1.f,4.f);
        auto doorway=crownWorld(p,lot.x+3,lot.y+(lot.depth+1)*lot.front);
        if (doorway.u/256==zone.m_position[0] && doorway.v/256==zone.m_position[1])
            addTownLantern(zone,doorway.u,doorway.v,crownGrade(p,doorway.u,doorway.v)+5,.55f,true);
        WardPoint home=crownWorld(p,lot.x,lot.y+lot.front*2);
        auto doorstep=crownWorld(p,lot.x,lot.y+(lot.depth+5)*lot.front);
        std::string name=std::string(given[roll%16])+" "+trade.name;
        if (name.size()>=16) name=name.substr(0,1)+" "+trade.name;
        auto *s=addResident(w,zone,p,home,doorstep,30+lot.job,races[(roll>>9)%6],trade.job,name.c_str());
        if (!s) continue;
        s->creatureId=0x435240000000LL+lot.index;
        auto *walk=static_cast<WalkPathBehavior *>(s->m_behavior);
        auto along=[&](int u,int v) {
            auto q=crownWorld(p,u,v);
            walk->m_path.emplace_back(Fixed(q.u)+.5f,Fixed(q.v)+.5f,Fixed(crownGrade(p,q.u,q.v)+1));
        };
        along(lot.x,routeY);
        // Where two shops face the same street, workers can visit the other counter.
        // Follow both doors and the actual paved cross street on the way home.
        const int otherRow=gy+lot.front;
        auto other=royalLot(p,gx,otherRow);
        const int corner=largest(magnitude(other.x),magnitude(other.y));
        const bool errand=(roll>>15)%3==0 && otherRow>=-6 && otherRow<=5 &&
            other.front==-lot.front && !other.garden && corner>=90 && corner<=CrownWallRadius-25 &&
            magnitude(other.y-canalBank(other.x))>=31 && magnitude(routeY-canalBank(other.x))>15;
        if (errand) {
            int threshold=other.y+(other.depth+3)*other.front;
            along(other.x,routeY); along(other.x,threshold);
            along(other.x,other.y+2*other.front); along(other.x,threshold);
            along(other.x,routeY);
        } else along(lot.x+(gx%2 ? 8:-8),routeY);
        along(lot.x,routeY);
        along(lot.x,lot.y+(lot.depth+5)*lot.front);
        if(w.m_livingGeography) {
            auto *shift=new ShopkeeperShift(p,lot,*walk);
            delete walk;s->m_behavior=shift;
            auto initial=houseDuty(lot.job,lot.index,w.m_day,w.m_time/60000,
                wardRaining(w.m_generationSeed,w.m_day,w.m_time,p.cx,p.cy));
            s->questZone[2]=CrownTravelerTag|(30+lot.job)|(int(initial)<<8);
        }
        fillAppearance(s->race,s->appearance,nullptr); w.equip(s,false);
        if (trade.job==ClassItemVendor) {
            // 2.2.5: each borough counter sells its own trade. Only the chandler keeps the
            // general store; the ironmonger sells metals, the herbalist herbs (her Crown shelf
            // adds the bottled remedies), the baker prepared food.
            const int kind=lot.job==3?int(settlement::Materials):lot.job==6?int(settlement::Herbalist):
                           lot.job==8?StockBakery:-1;
            if (kind<0) w.fillGeneralShop(s,zone.m_position[0],zone.m_position[1]);
            else {
                const int land=int(landAt(w.m_generationSeed,p.cx,p.cy,w.m_compactSettlements,w.m_livingGeography).biome);
                stockShop(w,*s,kind,int(settlement::SeatTier),land,w.blendedTemperature(p.cx,p.cy)<.3f,(std::max)(1,int(s->level)),
                          landHash(p.key^0x53544bu,lot.index,lot.job));
            }
        }
        if (trade.job==ClassArmorVendor) w.fillArmorShop(s,zone.m_position[0],zone.m_position[1]);
    }
}
}
void populateCrownHomes(World &w,Zone &zone)
{
    if (!w.m_hasMarketWard || !w.shownWorld()) return;
    const auto p=crownPlan(w.m_generationSeed,w.m_livingGeography);
    int dx=p.cx/256-zone.m_position[0],dy=p.cy/256-zone.m_position[1];
    int low=w.m_livingGeography?-1:0,high=w.m_livingGeography?2:1;
    if (dx<low || dx>high || dy<low || dy>high) return;
    struct Trade { int race,occupation,object; const char *name; float width,height; };
    static const Trade trades[]={
        {RaceHumanFemale,ClassItemVendor,StaticObjectCounter,"Sela Grocer",1.8f,1.1f},
        {RaceElfFemale,ClassTailor,StaticObjectLoom,"Osa Weaver",1.5f,3.f},
        {RaceHumanMale,ClassCarpenter,StaticObjectWorkbench,"Bram Joiner",1.8f,1.2f},
        {RaceDwarfFemale,ClassArmorVendor,StaticObjectAnvil,"Kesa Armorer",1.3f,1.f},
        {RaceElfMale,ClassRogue,StaticObjectCrate,"Neri Courier",1.3f,1.3f}};
    const int oldSize=int(zone.m_spawns.size());
    if (w.m_livingGeography) populateBoroughs(w,zone,p);
    for (auto h : crownHouseholds) {
        const auto &trade=trades[h.role-Provisioner];
        auto stop=[&](int i) {
            auto pt=crownRouteStop(h,i);
            return crownWorld(p,pt.u,pt.v);
        };
        Spawn *s=addResident(w,zone,p,stop(0),stop(1),h.role,trade.race,trade.occupation,trade.name);
        if (!s) continue;
        // One Crown per world. Its five new IDs sit outside Alpha's generated 40-bit range.
        s->creatureId=0x435200000000LL+h.role;
        auto *walk=static_cast<WalkPathBehavior*>(s->m_behavior);
        for (int i=2;i<crownRouteLength(h);++i) {
            auto pt=stop(i);
            walk->m_path.emplace_back(Fixed(pt.u)+.5f,Fixed(pt.v)+.5f,Fixed(crownGrade(p,pt.u,pt.v)+1));
        }
        fillAppearance(s->race,s->appearance,nullptr);
        w.equip(s,false);
        if (h.role==Provisioner) w.fillGeneralShop(s,1,4);
        if (h.role==Armorer) w.fillArmorShop(s,1,4);
        auto local=crownFurnishing(h);
        auto at=crownWorld(p,local.u,local.v);
        Zone::Object furnishing;
        furnishing.type=trade.object;
        furnishing.position={Fixed(at.u)+.5f,Fixed(at.v)+.5f,Fixed(crownGrade(p,at.u,at.v)+1)};
        furnishing.size={trade.width,trade.width,trade.height};
        furnishing.rotation=p.ux>0 ? 0 : p.uy>0 ? 1 : p.ux<0 ? 2 : 3;
        zone.m_objects.push_back(furnishing);
    }
    // Keep permanent residents ahead of the refreshable patrol. Its previously assigned IDs,
    // startup random rolls and base residents have already been generated.
    if(w.m_livingGeography)populateMarket(w,zone,p);
    zone.m_crownHomeCount=int(zone.m_spawns.size())-oldSize;
    std::rotate(zone.m_spawns.begin()+zone.m_baseSpawnCount,zone.m_spawns.begin()+oldSize,zone.m_spawns.end());
    zone.m_baseSpawnCount+=zone.m_crownHomeCount;
}

const wchar_t *houseDutyLine(int tag) {
    if(!crownHouseTag(tag))return nullptr;
    const int job=(tag&255)-30;
    switch(HouseDuty((tag>>8)&255)) {
    case HouseDuty::Errand:return L"I've left the till at home. I'm taking the short way round to the next shop.";
    case HouseDuty::Returning:return L"Coming back now. I'll have the counter ready when we get through my door.";
    case HouseDuty::Supper:return L"The shutters are drawn. There's just time to eat before I bank the hearth.";
    case HouseDuty::BankedHearth:
        if(job==8)return L"The dough is under its cloth. Come back at five and there'll be fresh bread.";
        if(job==0 || job==1)return L"The coals will hold till six. My tools are laid out for the morning.";
        return L"I open at seven. You'll find a bed at the inn if you're staying the night.";
    case HouseDuty::DryCounter:return L"Step in out of the wet. I've brought the goods under the lintel.";
    default:return nullptr;
    }
}
const wchar_t *portDutyLine(int tag) {
    const int role=tag&0xffff00ff,state=(tag>>8)&7;
    if(role==(CrownTravelerTag|CourtPorter)) {
        if(state==4)return L"I've set the sack down. The next load goes out at six.";
        return state==1?L"This sack goes to the lift. Follow me there.":L"I'm collecting a sack at the exchange.";
    }
    if(role==(CrownTravelerTag|CourtClerk)) {
        if(state==4)return L"The register stays open. Read it beneath the slate roof.";
        if(state==2)switch((tag>>11)&3) {
            case 1:return L"The red seal is Alder Fold's. Glass Reach hasn't signed.";
            case 2:return L"Glass Reach sent the blue seal. We're waiting on Alder Fold.";
            case 3:return L"Alder Fold and Glass Reach both signed. Both seals hang here.";
            default:return L"The book lists the deepest return. It's under this roof.";
        }
        return L"I take the survey rolls from the exchange to the lift.";
    }
    if ((tag&0xffff00ff)!=(CrownTravelerTag|53))return nullptr;
    switch((tag>>8)&255) {
    case FetchCase:return L"That case beside the barrel goes to the scales. Give me a moment to get it on my shoulder.";
    case CarryCase:return L"Mind the edge behind you. I need the stone path clear as far as the weighing place.";
    case WeighCase:return L"Short by a handful. I'll weigh the next against it before I send the tally on.";
    case CoverSacks:return L"The seams take up water. I'll keep the last of the load dry until this passes.";
    case OffWatch:return L"I've set my load down. The lamp on the towpath belongs to the night watch now.";
    default:return nullptr;
    }
}
const wchar_t *crownTravelLine(int seed,int role,bool living)
{
    // 2.2.39: the ring stops' householders (ringPurpose), at their own work.
    switch (role-70) {
    case RingWeaver: return L"Relay wool, mostly. The drovers trade fleeces for a night's bed and I weave them by the window.";
    case RingJoiner: return L"Cart axles and pegs for the relay. Every wagon that comes through here leaves something loose.";
    case RingCooper: return L"Water casks for the road. You can tell how far a carter's going by how many he takes.";
    case RingHerbs: return L"Those sacks are road herbs. Dried properly, they keep through the cold months.";
    case RingChandler: return L"Lamp oil, wicks and rope. The night carts need light, and I'm the last chandler before the next ring.";
    case RingNetMender: return L"River folk bring me their torn nets by the armful. I mend them and they come back for more.";
    default: break;
    }
    if (role==20) return L"The wardens open the Crown to travelers of level 22 and up. The narrow wicket's beside the cartway.";
    if (role==0) {
        auto p=crownPlan(seed,living);
        if (p.ux>0) return L"I've just come from the Crown. Take this lane to the east road; the brass fingerposts all point there.";
        if (p.ux<0) return L"I've just come from the Crown. Take this lane to the west road; the brass fingerposts all point there.";
        if (p.uy>0) return L"I've just come from the Crown. Take this lane to the north road; the brass fingerposts all point there.";
        return L"I've just come from the Crown. Take this lane to the south road; the brass fingerposts all point there.";
    }
    if (role==21) return L"I keep the tally for the Scar. Chart a layer, bring up a lost case, clear a lift or check a return chain, then bring your seals to me.";
    if (role==22) return L"Fenn sends the surveyors down the lift. The timber quay keeps their lamps and ropes coming. Each crew signs its own work back in.";
    if (role==53) return L"Downriver barges unload on the stone quay. The sailmakers share the towpath with us.";
    if(living) {
        switch(role) {
        case 33:return L"I count the iron into small lots each morning. Ask for the metal as you need it, or take a finished tool.";
        case 36:return L"Heartflowers are on the left. Bring water if you're brewing your own, or take a bottled dose from the shelf.";
        case 38:return L"The first batch is pumpkin muffins. There's a covered pot for the late shift when the loaves are gone.";
        case 40:return L"Twist your linen into a wick. I've thread for the little lamps and an iron one ready to hang.";
        }
    }
    if (role>=30 && role<50) {
        constexpr const wchar_t *lines[]={
            L"Ore dust in my lungs, ore dust in my bread. That's city life.",
            L"The court baker's up before anyone. I hear the ovens through my wall.",
            L"Canal folk keep odd hours. Barges at all times of night.",
            L"They write down every party that comes back from the Scar. And the ones that don't."};
        return lines[(role-30)/5];
    }
    switch (role) {
        case Provisioner: return L"Flasks and road supplies. Neri's late with the next crate again.";
        case Weaver: return L"Morning light's best for weaving. Use the loom if you like.";
        case Joiner: return L"Planing crate boards all day. The bench is yours if you need it.";
        case Armorer: return L"Try anything for size. The anvil's free if you've your own iron.";
        case Courier: return L"Freight house to Sela's counter and back. All day, every day.";
    }
    if (role==1) return L"I carried wool to the Crown. The ring road runs on to the other hamlets; the brass fingerposts will see you to the stone relays.";
    if (role==5) return L"Just past this relay, toward the Crown, a mossy track leaves the paving. There's still an old sign hanging at the Ash Inn.";
    if (role==2) return L"The Ash Inn was on the old approach from Iria's waystation. Our ring road reaches that relay.";
    if (role==3) return L"I saw the four Crown spires over the last toll gate. Stay on the wide setts and follow the brass.";
    return L"Welcome to the Crown. Four spires and one open court between them. Every ring road ends up here sooner or later.";
}

// 2.2.39 (the player: the extra Crown ring houses "are empty shells"): every ring-stop house is furnished
// for what it is (ringPurpose): a table and stool by the hearth, a bed at the back, a shelf on the
// back wall, the trade's own station by the front window and a lamp under the roof. The stations
// are ordinary Alpha furniture (a weaver's loom, a joiner's bench, an anvil), so a traveler can use
// them. Appended after the zone's saved changes and never saved (Zone::m_townLifeFirst); a pure
// function of the plan, so host and guests hold the same objects. Living revision-7 worlds only.
void furnishRingHouses(World &w,Zone &zone)
{
    if (!w.m_hasMarketWard || !w.shownWorld() || !w.m_livingGeography || w.m_marketTerritories<7) return;
    const auto p=crownPlan(w.m_generationSeed,w.m_livingGeography);
    if (!crownZone(p,zone.m_position[0]*256,zone.m_position[1]*256)) return;
    struct Piece { int type,du,dv; float w,d,h; };
    auto place=[&](const WardPoint &stop,int house,const Piece &f,int rotation) {
        const auto l=ringHouseLocal(house,f.du,f.dv);
        const auto at=crownWorld(p,stop.u+l.u,stop.v+l.v);
        if (at.u/256!=zone.m_position[0] || at.v/256!=zone.m_position[1]) return;
        Zone::Object o;
        o.type=f.type;o.size={f.w,f.d,f.h};o.rotation=rotation;
        if (f.type==StaticObjectCustomizationBench) o.unused38=::cube::bench::Tag;
        o.position={Fixed(at.u)+.5f,Fixed(at.v)+.5f,Fixed(crownTravelGrade(w,p,at.u,at.v)+1)};
        if (zone.m_townLifeFirst<0) zone.m_townLifeFirst=int(zone.m_objects.size());
        zone.m_objects.push_back(o);
    };
    // The household's own corner: hearth side table and stool, the bed and a shelf at the back.
    static const Piece home[]={
        {StaticObjectTable,0,3,2.4f,2.f,1.2f},{StaticObjectStool,0,1,1.f,1.f,.8f},
        {StaticObjectBed,4,4,2.f,3.f,1.f},{StaticObjectShelf1,-1,6,2.4f,.8f,2.2f}};
    // The trade's station by the front window (-4,-3) and its second piece across the room (4,-3).
    static const Piece trades[RingPurposes][2]={
        {{StaticObjectCounter,-4,-3,3.f,1.f,1.f},{StaticObjectBarrel,4,-4,1.4f,1.4f,1.7f}},          // inn
        {{StaticObjectAnvil,-4,-3,1.f,1.f,1.f},{StaticObjectFurnace,4,-3,2.4f,2.f,2.f}},             // smithy (patch 700: Alpha's anvil size)
        {{StaticObjectLoom,-4,-3,1.6f,1.6f,1.6f},{StaticObjectSpinningWheel,4,-3,1.6f,1.6f,1.6f}},   // weaver
        {{StaticObjectWorkbench,-4,-3,2.5f,1.4f,1.f},{StaticObjectSaw,4,-3,2.4f,1.7f,1.2f}},         // joiner
        {{StaticObjectWorkbench,-4,-3,2.5f,1.4f,1.f},{StaticObjectBarrel,4,-4,1.4f,1.4f,1.7f}},      // cooper
        {{StaticObjectTable,-4,-3,2.4f,2.f,1.2f},{StaticObjectSack,4,-4,1.4f,1.2f,1.2f}},            // herbs
        {{StaticObjectShelf1,-4,-3,2.4f,.8f,2.2f},{StaticObjectBarrel,4,-4,1.4f,1.4f,1.7f}},         // chandler
        {{StaticObjectSack,-4,-3,1.4f,1.2f,1.2f},{StaticObjectOpenCrate,4,-3,1.6f,1.6f,1.3f}}};      // net mender
    for (int ring=1;ring<=3;++ring) {
        const int d=ring*CrownRing,tier=4-ring,houses=tier*2+4;
        for (auto stop : {WardPoint{-d,0},WardPoint{d,0},WardPoint{0,-d},WardPoint{0,d}}) {
            // Quick reject: the stop's houses lie within 50 blocks of it.
            const auto mid=crownWorld(p,stop.u,stop.v);
            if (mid.u+64<zone.m_position[0]*256 || mid.u-64>zone.m_position[0]*256+255 ||
                mid.v+64<zone.m_position[1]*256 || mid.v-64>zone.m_position[1]*256+255) continue;
            for (int i=0;i<houses;++i) {
                const int purpose=ringPurpose(p.key,stop.u,stop.v,i,tier);
                // The back wall is +dv; rotation 0 faces +v in the plan, so a house whose back is -v turns.
                // The plan itself is turned (crownWorld), as the Crown homes' furnishings allow for.
                const int planTurn=p.ux>0 ? 0 : p.uy>0 ? 1 : p.ux<0 ? 2 : 3;
                const int rotation=((houseAt(i).v<0?2:0)+planTurn)&3;
                for (const auto &f:trades[purpose]) place(stop,i,f,rotation);
                // Patch 744 (the player, 2026-12-11: "All blacksmiths should have that station"): the road smithy keeps a
                // customization bench (CustomizationBench.h) against its side wall, between the furnace (dv -3.7..-1.3)
                // and the bed (dv 3.1..5.9): du 4.8..6.2, dv -0.8..1.8 as drawn. Cubes and spirits only; adapting is
                // a town forge's work.
                if (purpose==RingSmithy) place(stop,i,{StaticObjectCustomizationBench,5,0,1.8f,1.8f,1.2f},rotation);
                for (const auto &f:home) {
                    // The inn's host keeps a common room: a second table instead of a private bed.
                    if (purpose==RingInn && f.type==StaticObjectBed) { place(stop,i,{StaticObjectTable,4,3,2.4f,2.f,1.2f},rotation); continue; }
                    place(stop,i,f,rotation);
                }
                const auto lamp=ringHouseLocal(i,0,0);
                const auto at=crownWorld(p,stop.u+lamp.u,stop.v+lamp.v);
                if (at.u/256==zone.m_position[0] && at.v/256==zone.m_position[1])
                    addTownLantern(zone,at.u,at.v,crownTravelGrade(w,p,at.u,at.v)+5+tier,.08f,true);
            }
        }
    }
}
}
}

#include "CrownShop.inl"
#include "SmithWorks.inl"
