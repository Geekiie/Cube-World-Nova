#pragma once
#include "cube/CivilianPatrol.h"
#include "cube/SequentialBehavior.h"
#include "cube/WalkPathBehavior.h"
#include "cube/ServerUpdates.h"
#include "cube/RedWatch.h"
#include "cube/World.h"
#include "cube/Spawn.h"
#include "cube/WollayGrovePortal.h"
#include "cube/WollayCrown.h"
#include "cube/WollayFishing.h"
#include "cube/FishingIce.h"
#include "cube/WollayFishSites.h"
#include "cube/FoldedGorges.h"
#include "cube/CreatureIds.h"
#include "cube/WorldDimensions.h"
#include "cube/ItemIds.h"
#include "cube/WollayLegendRoute.h"
#include "cube/WollayLegends.h"
#include "cube/TownGuild.h"
#include "cube/WollayResidents.h"
#include "cube/WalkPathBehavior.h"
#include "cube/RegionalFreight.h"
#include "cube/TownDepths.h"
#include <algorithm>
#include <cmath>
#include <vector>
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>
#include <string>

// Offline inspection of bounded QA coordinates in a separately installed host.
// Report existing, generated actors and terrain before the server opens a socket.
namespace expedition_survey {
using namespace cube;
struct Location {int x=0,y=0,z=0;};
inline bool insideRange(int point,int zone) {return point>=zone*256 && point<zone*256+256;}
inline bool inside(const Zone &zone,int x,int y) {
    return x/256==zone.m_position[0] && y/256==zone.m_position[1];
}
inline bool standing(World &w,Zone &zone,Location p) {
    if(!inside(zone,p.x,p.y))return false;
    auto ground=w.getBlock(p.x,p.y,p.z-1,&zone);
    if(!ground.isSolid() || ground.blockType()==BlockTree || ground.blockType()==BlockLeaves)return false;
    for(int i=0;i<4;++i)if(w.getBlock(p.x,p.y,p.z+i,&zone).blockType()!=BlockAir)return false;
    return true;
}
inline bool dryArrival(World &w,Zone &zone,Location preferred,int radius,int climb,Location &arrival) {
    for(int r=0;r<=radius;++r)for(int dy=-r;dy<=r;++dy)for(int dx=-r;dx<=r;++dx) {
        if((std::max)(std::abs(dx),std::abs(dy))!=r)continue;
        for(int n=0;n<=climb*2;++n) {
            int dz=n%2?(n+1)/2:-n/2;
            Location p={preferred.x+dx,preferred.y+dy,preferred.z+dz};
            if(!standing(w,zone,p))continue;
            int exits=0;
            for(Location off: {Location{-1,0,0},{1,0,0},{0,-1,0},{0,1,0}}) {
                for(int h=-1;h<=1;++h)if(standing(w,zone,{p.x+off.x,p.y+off.y,p.z+h})) {++exits;break;}
            }
            if(exits>=3) {arrival=p;return true;}
        }
    }
    return false;
}
template<class T> inline Location blockPoint(const T &p) {return {int(p[0]),int(p[1]),int(p[2])};}
#include "AnglingSurvey.inl"
#include "SettlementSurvey.inl"
// A prospective sighting is reported only after a normal host generated the
// actor or event and a traveler of ordinary height can stand nearby.
struct FieldStop { const char *name; int tag; };
constexpr FieldStop ecologyStops[]={{"canvas-maw",ecology::CampJaw},{"lintel-maw",ecology::DoorJaw},
    {"hollow-pollard",ecology::TreeJaw},{"toll-collector",ecology::PeddlerJaw},{"walking-croft",ecology::HouseJaw},
    {"giltjaw-coffer",ecology::HoardJaw},{"grazing-meadow",ecology::Hare},{"border-fight",ecology::Ranger},
    {"grove-nursery",ecology::Fawn},{"listening-rook",ecology::Rook}};
constexpr FieldStop legendaryStops[]={{"sky-whale",legends::Whale},{"castle-turtle",legends::Castle},
    {"night-fox",legends::Fox},{"sleeping-dragon",legends::Dragon}};
constexpr FieldStop omenStops[]={{"veil-crossing",omen::Veil},{"fracture-stair",omen::Fracture},
    {"phantom-ship",omen::Phantom},{"flower-migration",omen::Flowers},{"hollow-moon",omen::Hollow},
    {"world-tree",omen::Bloom}};
constexpr FieldStop weatherStops[]={{"lightning-field",int(sky::Site::Thunderglass)},
    {"aurora-vault",int(sky::Site::StarVault)},{"winter-ford",int(sky::Site::Ford)},
    {"migrant-roost",int(sky::Site::Migrants)},{"desert-seedbed",int(sky::Site::Seedbed)}};
template<size_t N> int stopTag(const std::string &name,const FieldStop (&stops)[N]) {
    for(const auto &stop:stops)if(name==stop.name)return stop.tag;
    return -1;
}
inline bool naturalLanding(World &w,Zone &z,int x,int y,Location &arrival) {
    for(int r=0;r<=32;++r) for(int j=-r;j<=r;++j) for(int i=-r;i<=r;++i) {
        if((std::max)(std::abs(i),std::abs(j))!=r || !inside(z,x+i,y+j))continue;
        auto &f=z.m_fields[((y+j)%256)*256+(x+i)%256];
        // Search from the open sky, so a cave roof cannot be selected as
        // an entrance beneath a woodland sighting.
        for(int h=f.m_baseZ+f.m_size-1;h>=f.m_baseZ;--h) {
            auto block=f.m_blocks[h-f.m_baseZ];
            if(block.blockType()==BlockAir)continue;
            if(block.isSolid() && block.blockType()!=BlockTree && block.blockType()!=BlockLeaves) {
                Location candidate{x+i,y+j,h+1};
                if(dryArrival(w,z,candidate,0,0,arrival))return true;
            }
            break;
        }
    }
    return false;
}
inline bool wildlifeApproach(World &w,Zone &zone,Location subject,Location &arrival) {
    const int bearings[][2]={{0,-1},{1,0},{0,1},{-1,0},{1,-1},{1,1},{-1,1},{-1,-1}};
    for(int reach:{14,11,8})for(const auto &dir:bearings) {
        Location walk=subject;
        bool clear=true;
        for(int step=1;step<=reach;++step) {
            Location next{subject.x+step*dir[0],subject.y+step*dir[1],walk.z};
            bool supported=false;
            for(int dz:{0,-1,1}) {
                next.z=walk.z+dz;
                if(standing(w,zone,next)) {supported=true;break;}
            }
            if(!supported || std::abs(next.z-subject.z)>5) {clear=false;break;}
            walk=next;
        }
        if(clear && dryArrival(w,zone,walk,0,0,arrival))return true;
    }
    return false;
}
inline bool inspect(World &w,Zone &zone,const std::string &kind,Location hint,Location &arrival,Location &subject) {
    auto actor=[&](int tag)->Spawn * {
        for(auto *s:zone.m_spawns)if(s && s->spawnRadius>0 && s->questZone[2]==tag)return s;
        return nullptr;
    };
    if(kind=="red-watch") {
        const auto &a=zone.m_redWatch;
        if(!a.count)return false;
        subject={a.x,a.y,a.z};
        auto *pike=zone.m_spawns[a.first];
        auto p=blockPoint(pike->position);
        return dryArrival(w,zone,{p.x,p.y+12,p.z},15,10,arrival);
    }
    const int resident=stopTag(kind,ecologyStops);
    if(resident>=0) {
        auto *spawn=actor(ecology::tag(ecology::Role(resident),ecology::Quiet));
        if(!spawn)return false;
        subject=blockPoint(spawn->position);
        if(resident==ecology::DoorJaw || resident==ecology::HoardJaw)
            return dryArrival(w,zone,{subject.x-11,subject.y,subject.z},3,4,arrival);
        return wildlifeApproach(w,zone,subject,arrival);
    }
    if(kind=="fracture-current") {
        const auto &f=zone.m_omen;
        if(f.kind!=omen::Fracture)return false;
        subject={f.x+15,f.y+f.windLane,f.z};
        return naturalLanding(w,zone,subject.x,subject.y,arrival);
    }
    const int animal=stopTag(kind,legendaryStops);
    if(animal>=0) {
        auto *spawn=actor(legends::Tag|animal);
        if(!spawn)return false;
        subject=blockPoint(spawn->position);
        int x=zone.m_position[0]*256+128,y=zone.m_position[1]*256+128;
        if(animal==legends::Whale) {
            // At the low arc the whale crosses into the next zone. Measure that bank
            // on the fully generated map; the middle of the home zone is far away.
            const int bx=x-180,by=y+5;
            w.generateZone(bx/256,by/256);
            auto *bank=w.zone(bx/256,by/256);
            if(!bank)return false;
            const bool ok=naturalLanding(w,*bank,bx,by,arrival);
            w.removeZone(bx/256,by/256);
            return ok;
        }
        if(animal==legends::Dragon && !legends::night(w.m_time)) {
            int rx,ry,rz;
            if(!legends::roostLookout(zone,subject.x,subject.y,subject.z,rx,ry,rz))return false;
            return dryArrival(w,zone,{rx,ry,rz},1,2,arrival);
        }
        if(animal!=legends::Whale) {
            x=std::clamp(subject.x,zone.m_position[0]*256+26,zone.m_position[0]*256+230);
            y=std::clamp(subject.y,zone.m_position[1]*256+26,zone.m_position[1]*256+230);
        }
        return naturalLanding(w,zone,x,y-22,arrival);
    }
    const int sign=stopTag(kind,omenStops),weather=stopTag(kind,weatherStops);
    if(sign>=0 || weather>=0) {
        if(sign>=0) {
            const auto &site=zone.m_omen;
            if(site.kind!=sign)return false;
            subject={site.x,site.y,site.z};
            if(sign==omen::Flowers) {
                if(site.cells.empty())return false;
                const auto &bed=*std::min_element(site.cells.begin(),site.cells.end(),[&](const sky::Cell &a,const sky::Cell &b){
                    return std::abs(a.x-site.x)<std::abs(b.x-site.x);
                });
                subject={bed.x,bed.y,bed.z};
                return naturalLanding(w,zone,bed.x,bed.y-7,arrival);
            }
            if(sign==omen::Hollow) {
                return naturalLanding(w,zone,site.x-12*site.stepX,site.y-12*site.stepY,arrival);
            }
            if(sign==omen::Phantom) {
                subject={site.x+5*site.stepX,site.y+5*site.stepY,2};
                return naturalLanding(w,zone,site.x-5*site.stepX,site.y-5*site.stepY,arrival);
            }
        } else {
            const auto &site=zone.m_skyFeature;
            if(int(site.kind)!=weather)return false;
            subject={site.x,site.y,site.z};
        }
        return naturalLanding(w,zone,subject.x,subject.y-12,arrival);
    }
    if(kind=="hill") {
        const auto &site=zone.m_sleepingHill;
        if(site.phase!=hill::Sleeping || site.heart<0 || site.heart>=int(zone.m_objects.size()))return false;
        subject=blockPoint(zone.m_objects[site.heart].position);
        hint={site.x-25,site.y+3,site.ground+1};
        return dryArrival(w,zone,hint,4,10,arrival);
    }
    if(kind=="grove") {
        auto *gate=actor(wollay::runePortalNode),*thorn=actor(wollay::runePortalNode-3);
        if(!gate || !thorn)return false;
        subject=blockPoint(gate->position);hint=blockPoint(thorn->position);
        hint.y-=5;
        return dryArrival(w,zone,hint,5,5,arrival);
    }
    if(kind=="meteor") {
        auto &site=zone.m_skyFeature;
        if(site.kind!=sky::Site::FallVault)return false;
        subject={site.x,site.y,site.z};hint={site.x,site.y-9,site.z+1};
        return dryArrival(w,zone,hint,4,8,arrival);
    }
    if(kind=="sea") {
        auto *creature=actor(legends::Tag|legends::Serpent);
        if(!creature)return false;
        subject=blockPoint(creature->position);
        const int x=zone.m_position[0]*256+128,y=zone.m_position[1]*256+151;
        for(int h=-8;h<=0;++h)if(w.getBlock(x,y,h,&zone).blockType()!=BlockWater)return false;
        if(w.getBlock(x,y,1,&zone).blockType()!=BlockAir)return false;
        arrival={x,y,1};return true;
    }
    if(kind=="lake") {
        for(auto *s:zone.m_spawns) {
            if(!s || s->questZone[0]!=angling::CaveLake || s->questZone[2]!=(angling::FishTag|angling::Abyss))continue;
            subject=blockPoint(s->position);
            if(w.getBlock(subject.x,subject.y,subject.z,&zone).blockType()!=BlockWater)continue;
            if(dryArrival(w,zone,{subject.x,subject.y,subject.z+3},30,3,arrival))return true;
        }
        return false;
    }
    subject=hint;
    return dryArrival(w,zone,hint,3,2,arrival);
}
inline int run(World &w,const wchar_t *path) {
    namespace fs=std::filesystem;
    fs::path file(path);
    std::ifstream input(file);
    if(!input || !w.m_livingGeography)return 2;
    std::ofstream result(fs::path(file.wstring()+L".results.tsv")),checks(fs::path(file.wstring()+L".checks.tsv"));
    if(!result || !checks)return 2;
    result<<"kind\tseed\tgeneration\tzx\tzy\tx\ty\tz\ttarget_x\ttarget_y\ttarget_z\n";
    checks<<"kind\tzx\tzy\tfound\n";
    std::set<std::string> found,suppliers;
    std::ofstream waters,stock,towns,people,markets,patrols,geology,transects;
    int patrolZones=0;
    std::string row,kind;
    int count=0,zx,zy;
    int cachedX=-1,cachedY=-1;
    int probes=0,prospectZones=0;
    auto surveyWater=[&](int zx,int zy) {
        // The same bounded 512-row request can mix existing expedition destinations and water observations.
        if(!waters.is_open()) {
            waters.open(fs::path(file.wstring()+L".waters.tsv"));
            stock.open(fs::path(file.wstring()+L".stock.tsv"));
            if(!waters || !stock) return false;
            waters<<"family\tseed\tzone_x\tzone_y\tspawn_id\tactor\thome\taccess\tx\ty\tz\tfish_x\tfish_y\tfish_z\twater_bottom\twater_top\tcap_type\ttemperature\tthermal\tthermal_x\tthermal_y\tthermal_z\tlamp_type\tlamp_x\tlamp_y\tlamp_z\tday\tworld_ms\tadmitted_now\n";
            stock<<"seed\tzone_x\tzone_y\tmerchant_id\tmerchant\titem\tcategory\titem_id\tquantity\tcopper\tx\ty\tz\tapproach_x\tapproach_y\tapproach_z\n";
        }
        if(cachedX!=zx || cachedY!=zy) {
            if(cachedX>=0) w.removeZone(cachedX,cachedY);
            w.generateZone(zx,zy); cachedX=zx; cachedY=zy;
        }
        auto *z=w.zone(zx,zy);
        if(!z)return false;
        anglerSuppliers(w,*z,stock,suppliers);
        for(const auto &family:anglerFamilies) {
            if(found.count(family.query)) continue;
            AnglerSite site;
            const bool present=fishSite(w,*z,family,site);
            checks<<family.query<<'\t'<<zx<<'\t'<<zy<<'\t'<<int(present)<<std::endl;
            if(!present) continue;
            const auto &a=site.bank,&p=site.fish,&t=site.current,&l=site.lamp;
            const auto &field=z->m_fields[p.x%256+(p.y%256)*256];
            found.insert(family.query);
            result<<family.query<<'\t'<<w.getSeed()<<'\t'<<w.m_generationSeed<<'\t'<<zx<<'\t'<<zy
                  <<'\t'<<a.x<<'\t'<<a.y<<'\t'<<a.z<<'\t'<<p.x<<'\t'<<p.y<<'\t'<<p.z<<std::endl;
            waters<<family.query<<'\t'<<w.getSeed()<<'\t'<<zx<<'\t'<<zy<<'\t'<<site.spawn->creatureId<<'\t'
                  <<std::string(site.spawn->name,std::find(site.spawn->name,site.spawn->name+sizeof(site.spawn->name),'\0'))<<'\t'
                  <<int(family.home)<<'\t'<<site.access<<'\t'<<a.x<<'\t'<<a.y<<'\t'<<a.z<<'\t'
                  <<p.x<<'\t'<<p.y<<'\t'<<p.z<<'\t'<<site.bottom<<'\t'<<site.surface<<'\t'<<site.cap<<'\t'
                  <<field.temperature<<'\t'<<site.thermal<<'\t'<<t.x<<'\t'<<t.y<<'\t'<<t.z<<'\t'
                  <<site.lit<<'\t'<<l.x<<'\t'<<l.y<<'\t'<<l.z<<'\t'<<w.m_day<<'\t'<<w.m_time<<'\t'
                  <<int(angling::admit(w,*site.spawn))<<std::endl;
        }
        return true;
    };
    while(std::getline(input,row)) {
        if(row.empty() || row[0]=='#')continue;
        std::istringstream fields(row);
        Location hint,arrival,target;
        if(++count>512 || !(fields>>kind>>zx>>zy>>hint.x>>hint.y>>hint.z) || zx<64 || zy<64 || zx>=65472 || zy>=65472)return 3;
        if (cachedX>=0 && ((kind!="road-profile" && kind!="basin-passage" && kind!="gorge-floor" && kind!="angler-zone") || cachedX!=zx || cachedY!=zy)) {
            w.removeZone(cachedX,cachedY);
            cachedX=cachedY=-1;
        }
        if(kind=="gorge-province") {
            const int rx=zx/ZonesPerRegion,ry=zy/ZonesPerRegion;auto *reg=w.generateRegion(rx,ry);if(!reg)return 4;
            if(!geology.is_open()){
                geology.open(fs::path(file.wstring()+L".geology.tsv"));
                geology<<"seed\tversion\trx\try\tcx\tcy\tkind\tgrade\tbelt\treach\twidth\tdepth\trib\tturns\treverse\tsalt\n";
            }
            for(int i=0;i<8;++i)for(int j=0;j<8;++j) {
                const auto &s=reg->m_records[i*8+j];auto f=wollay::gorge::plan(w.m_generationSeed,int(s.center[0]),int(s.center[1]));
                if(s.kind!=Region::Record::SceneryCanyon && s.kind!=Region::Record::SceneryValley)continue;
                geology<<w.getSeed()<<'\t'<<int(w.m_marketTerritories)<<'\t'<<rx*8+i<<'\t'<<ry*8+j<<'\t'<<f.cx<<'\t'<<f.cy<<'\t'<<int(s.kind)<<'\t'<<s.height<<'\t'<<wollay::gorge::foldedCountry(w.m_generationSeed,rx*8+i,ry*8+j)<<'\t'<<f.reach<<'\t'<<f.width<<'\t'<<f.deep<<'\t'<<f.rib<<'\t'<<f.turns<<'\t'<<f.reverse<<'\t'<<f.salt<<'\n';
            }
            if(!geology)return 3;
            continue;
        }
        if(kind=="gorge-floor") {
            if(!insideRange(hint.x,zx) || !insideRange(hint.y,zy))return 3;
            if(cachedX<0){w.generateZone(zx,zy);cachedX=zx;cachedY=zy;}
            auto *zone=w.zone(zx,zy);auto *f=zone?w.getField(hint.x,hint.y,zone):nullptr;if(!f)return 4;
            if(!transects.is_open()){
                transects.open(fs::path(file.wstring()+L".transect.tsv"));
                transects<<"seed\tversion\tx\ty\tfirst_floor\tupper_floor\topen_rock_gap\troad\tcreek\tsurvey_height\n";
            }
            // Exclude vegetation and count actual air cells bounded by a terrain floor and rock ceiling.
            int first=0,high=0,gap=0,air=0;bool foundFloor=false;
            for(int h=f->m_baseZ;h<f->m_baseZ+f->m_size;++h) {
                const auto block=w.getBlock(hint.x,hint.y,h,zone);
                if(block.blockType()==BlockAir) {if(foundFloor)++air;continue;}
                if(block.blockType()==BlockWater || block.blockType()==BlockTree || block.blockType()==BlockLeaves) {air=0;continue;}
                if(block.blockType()==BlockRock || block.blockType()==BlockBuilding)gap=(std::max)(gap,air);
                air=0;
                if(w.getBlock(hint.x,hint.y,h+1,zone).isSolid())continue;
                if(!foundFloor) {first=h;foundFloor=true;}
                high=h;
            }
            transects<<w.getSeed()<<'\t'<<int(w.m_marketTerritories)<<'\t'<<hint.x<<'\t'<<hint.y<<'\t'<<first<<'\t'<<high<<'\t'<<gap
                     <<'\t'<<w.roadDistance(hint.x,hint.y,zone)<<'\t'<<w.riverDistance(hint.x,hint.y,zone)
                     <<'\t'<<w.terrainHeight(hint.x,hint.y,zone)<<'\n';
            if(!transects)return 3;
            continue;
        }
        if(kind=="market-region") {
            const int rx=zx/ZonesPerRegion,ry=zy/ZonesPerRegion;
            if(!markets.is_open()) {
                markets.open(fs::path(file.wstring()+L".markets.tsv"));
                if(!markets)return 2;
                markets<<"seed\tterritories\tregion_x\tregion_y\tslot_x\tslot_y\tx\ty\tradius\trecord_seed\tscenery_kind\n";
            }
            auto *region=w.generateRegion(rx,ry);
            if(!region)return 4;
            for(int x=0;x<SceneryRecordsPerRegionAxis;++x) for(int y=0;y<SceneryRecordsPerRegionAxis;++y) {
                auto &r=region->m_records[x*SceneryRecordsPerRegionAxis+y];
                const bool town=r.kind==Region::Record::SceneryCity;
                markets<<w.getSeed()<<'\t'<<int(w.m_marketTerritories)<<'\t'<<rx<<'\t'<<ry<<'\t'<<x<<'\t'<<y
                       <<'\t'<<(town?int(r.center[0]):-1)<<'\t'<<(town?int(r.center[1]):-1)
                       <<'\t'<<(town?int(r.radius):0)<<'\t'<<r.seed<<'\t'<<int(r.kind)<<'\n';
            }
            if(!markets)return 4;
            continue;
        }
        if(kind=="tide-cycle") {
            w.generateZone(zx,zy);
            auto *zone=w.zone(zx,zy);
            if(!zone || zone->m_omen.kind!=omen::Hollow || zone->m_omen.cells.empty())return 4;
            omen::Window low;low.kind=omen::Hollow;low.strength=1.f;
            omen::Window high;
            std::ofstream states(fs::path(file.wstring()+L".tides.tsv"));
            if(!states)return 2;
            states<<"stage\tcells\twater\tdry_air\tphysical_matches\tsnapshot_cells\n";
            auto measure=[&](const char *stage,const omen::Window &moon,bool occupied,int exposedLayers) {
                omen::tick(w,*zone,moon,occupied,nullptr);
                ServerUpdates snapshot;omen::snapshot(w,*zone,snapshot);
                int water=0,dry=0,correct=0;
                for(const auto &cell:zone->m_omen.cells) {
                    const auto &b=w.getBlock(cell.x,cell.y,cell.z,zone);
                    const bool wet=b.blockType()==BlockWater,exposed=b.blockType()==BlockAir && b.isInterior();
                    water+=wet;dry+=exposed;correct+=(cell.z > -exposedLayers ? exposed : wet);
                }
                states<<stage<<'\t'<<zone->m_omen.cells.size()<<'\t'<<water<<'\t'<<dry
                      <<'\t'<<correct<<'\t'<<snapshot.blocks.size()<<std::endl;
                return correct==int(zone->m_omen.cells.size()) && snapshot.blocks.size()==zone->m_omen.cells.size();
            };
            if(!measure("before-moonrise",high,false,0) || !measure("ordinary-swimmer",high,true,0))return 4;
            for(int layer=1;layer<=4;++layer) {
                low.strength=layer*.25f;
                if(!measure("falling-water",low,false,layer))return 4;
            }
            if(!measure("occupied-after-moonset",high,true,4))return 4;
            for(int layer=3;layer>=0;--layer) {
                low.strength=layer*.25f;
                if(!measure("returning-water",low,false,layer))return 4;
            }
            w.removeZone(zx,zy);
            continue;
        }
        if(kind=="omen-course") {
            w.generateZone(zx,zy);
            auto *zone=w.zone(zx,zy);
            if(!zone)return 4;
            const auto &site=zone->m_omen;
            result<<kind<<'\t'<<w.getSeed()<<'\t'<<w.m_generationSeed<<'\t'<<zx<<'\t'<<zy
                  <<'\t'<<site.x<<'\t'<<site.y<<'\t'<<site.z<<'\t'<<site.stepX<<'\t'<<site.stepY<<'\t'<<site.span<<std::endl;
            w.removeZone(zx,zy);
            continue;
        }
        if(kind=="freight-channel" || kind=="freight-mouth") {
            for(int i=-1;i<=1;++i)for(int j=-1;j<=1;++j)w.generateRegion(zx/64+i,zy/64+j);
            const auto *r=w.getRecord(zx/8,zy/8);if(!r)return 4;
            const auto port=freight::site(w,*r).port;
            int checked=0,boat=0,air=0,board=0;
            std::set<std::pair<int,int>> zones;
            if(port.ux || port.uy) {
                auto block=[&](int u,int v,int height) {
                    const int x=port.x+port.ux*u-port.uy*v,y=port.y+port.uy*u+port.ux*v;
                    const auto pos=std::make_pair(x/256,y/256);
                    if(zones.insert(pos).second)w.generateZone(pos.first,pos.second);
                    return w.getBlock(x,y,height,w.zone(pos.first,pos.second)).blockType();
                };
                if(kind=="freight-mouth") {
                    // Follow an actual three-block-wide hull to at least 24
                    // untouched, connected deep-water centers beyond the berth.
                    std::set<std::pair<int,int>> seen;
                    std::vector<std::pair<int,int>> queue{{7,7}};
                    seen.emplace(7,7);
                    auto clear=[&](int u,int v) {
                        return block(u,v,port.water)==BlockWater && block(u,v,port.water-1)==BlockWater &&
                            block(u,v,port.water+1)==BlockAir && block(u,v,port.water+2)==BlockAir;
                    };
                    for(size_t i=0;i<queue.size() && air<24;++i) {
                        const auto [u,v]=queue[i];++checked;
                        if(!clear(u,v) || !clear(u+1,v) || !clear(u-1,v) || !clear(u,v+1) || !clear(u,v-1))continue;
                        ++boat;
                        if(u>1 && !freight::dredgedDepth(port,u,v) && !freight::dredgedDepth(port,u+1,v) &&
                            !freight::dredgedDepth(port,u-1,v) && !freight::dredgedDepth(port,u,v+1) &&
                            !freight::dredgedDepth(port,u,v-1) && (u>port.span || v>5))++air;
                        for(auto d:{std::pair<int,int>{1,0},{-1,0},{0,1},{0,-1}}) {
                            const int a=u+d.first,b=v+d.second;
                            if(a>=-18 && a<=freight::quayMouth(port)+36 && b>=-32 && b<=48 && seen.emplace(a,b).second)
                                queue.emplace_back(a,b);
                        }
                    }
                    board=air==24;
                } else {
                for(int u=2;u<=14;++u)for(int v=6;v<=8;++v) {
                    ++checked;
                    if(block(u,v,port.water)==BlockWater && block(u,v,port.water-1)==BlockWater)++boat;
                    if(block(u,v,port.water+1)==BlockAir && block(u,v,port.water+2)==BlockAir)++air;
                }
                for(int u=port.span-2;u<=port.span;++u)
                    if(block(u,5,port.water+1)==BlockBuilding && block(u,5,port.water+2)==BlockAir)++board;
                }
            }
            result<<kind<<'\t'<<w.getSeed()<<'\t'<<w.m_generationSeed<<'\t'<<zx<<'\t'<<zy
                  <<'\t'<<port.water<<'\t'<<port.span<<'\t'<<checked<<'\t'<<boat<<'\t'<<air<<'\t'<<board<<std::endl;
            for(auto pos:zones)w.removeZone(pos.first,pos.second);
            continue;
        }
        if(kind=="freight-office" || kind=="freight-quay" || kind=="freight-route") {
            for(int i=-1;i<=1;++i)for(int j=-1;j<=1;++j)w.generateRegion(zx/64+i,zy/64+j);
            auto *record=w.getRecord(zx/8,zy/8);
            if(!record) return 4;
            const auto site=freight::site(w,*record);
            if(kind=="freight-route") {
                const auto road=site.active&&!site.city?freight::itinerary(w,zx/8,zy/8):freight::Itinerary{};
                result<<kind<<'\t'<<w.getSeed()<<'\t'<<w.m_generationSeed<<'\t'<<zx<<'\t'<<zy<<'\t'<<road.nextX<<'\t'<<road.nextY<<'\t'<<road.blocks<<'\t'<<road.dx<<'\t'<<road.dy<<'\t'<<int(site.active)<<std::endl;
                continue;
            }
            const bool shore=kind=="freight-quay";int x=site.tableX,y=site.tableY;
            if(shore){const auto &p=site.port;x=p.x+6*p.ux+2*p.uy;y=p.y+6*p.uy-2*p.ux;}
            Location surface{},target{};int countDesk=0;
            if(site.active && (!shore || site.port.ux || site.port.uy)) {
                w.generateZone(x/256,y/256);auto *z=w.zone(x/256,y/256);if(!z)return 4;
                for(const auto &o:z->m_objects)if(o.unused38==(shore?freight::WaterDesk:site.city?freight::CityDesk:freight::Outlet)) {
                    ++countDesk;target=blockPoint(o.position);auto stand=target;stand.x+=site.turn?3:0;stand.y+=site.turn?0:3;
                    if(!dryArrival(w,*z,stand,4,3,surface))return 4;
                }
                w.removeZone(x/256,y/256);
            }
            result<<kind<<'\t'<<w.getSeed()<<'\t'<<w.m_generationSeed<<'\t'<<zx<<'\t'<<zy<<'\t'<<surface.x<<'\t'<<surface.y<<'\t'<<surface.z<<'\t'<<target.x<<'\t'<<target.y<<'\t'<<target.z<<std::endl;
            if(countDesk>1)return 4;
            continue;
        }
        if(kind=="civic-patrol") {
            if(++patrolZones>96)return 3;
            w.generateZone(zx,zy);auto *z=w.zone(zx,zy);if(!z)return 4;
            if(!patrols.is_open()) {
                patrols.open(fs::path(file.wstring()+L".patrol.tsv"));if(!patrols)return 2;
                patrols<<"seed\tzx\tzy\tslot\tid\tperiodic\trace\tlevel\thostility\tradius\tx\ty\tz\tcivic\twaypoints\tcrossings\n";
            }
            auto *r=w.getRecord(zx/ZonesPerSceneryRecord,zy/ZonesPerSceneryRecord);
            wollay::TownPlan town{};freight::Site yard;
            if(r && r->kind==Region::Record::SceneryCity) {
                town=wollay::townPlan(r->seed,int(r->center[0]),int(r->center[1]),r->radius);
                yard=freight::site(w,*r);
            }
            for(size_t i=0;i<z->m_spawns.size();++i) {
                const Spawn &spawn=*z->m_spawns[i];const auto p=spawn.position;
                const auto *sequence=dynamic_cast<const SequentialBehavior*>(spawn.m_behavior);
                int points=0,crossings=0;
                if(sequence)for(auto *part:sequence->m_behaviors) {
                    const auto *walk=dynamic_cast<const WalkPathBehavior*>(part);
                    if(!walk || walk->m_path.empty())continue;
                    int x=int(p[0]),y=int(p[1]);
                    for(const auto &stop:walk->m_path) {
                        const int endX=int(stop[0]),endY=int(stop[1]);
                        if(!wollay::outsideTownRoute(town,yard,x,y,endX,endY))++crossings;
                        ++points;x=endX;y=endY;
                    }
                    const auto &first=walk->m_path.front();
                    if(!wollay::outsideTownRoute(town,yard,x,y,int(first[0]),int(first[1])))++crossings;
                }
                patrols<<w.getSeed()<<'\t'<<zx<<'\t'<<zy<<'\t'<<i<<'\t'<<spawn.creatureId<<'\t'
                    <<(i>=size_t(z->m_baseSpawnCount))<<'\t'<<spawn.race<<'\t'<<spawn.level<<'\t'
                    <<spawn.hostilityType<<'\t'<<spawn.spawnRadius<<'\t'<<int(p[0])<<'\t'<<int(p[1])<<'\t'<<int(p[2])<<'\t'
                    <<wollay::inhabitedApproach(town,yard,int(p[0]),int(p[1]))<<'\t'<<points<<'\t'<<crossings<<'\n';
            }
            patrols.flush();continue;
        }
        if(kind=="town-census") {
            if(!towns.is_open()) {
                towns.open(fs::path(file.wstring()+L".towns.tsv"));
                people.open(fs::path(file.wstring()+L".people.tsv"));
                if(!towns || !people)return 2;
                towns<<"seed\tgeneration\tx\ty\tradius\textent\tgrade\tdepth\tfloor_biomes\tzones\tresidents\twith_class\tguild\twith_schedule\tsettlement_class\tfreight_factors\tfreight_carriers\twholesale_materials\tcarrier_stops\n";
                people<<"seed\ttown_x\ttown_y\tactor_id\tname\tclass\trace\tguild\tschedule_stops\tx\ty\tz\n";
            }
            if(!settlement(w,zx,zy,hint,towns,people))return 4;
            continue;
        }
        if(kind=="angler-zone") {
            if(!surveyWater(zx,zy)) return 3;
            continue;
        }
        if(kind=="prospect-ice" || kind=="prospect-storm" || kind=="prospect-sea" || kind=="prospect-sky") {
            const int radius=hint.x,stride=hint.y,limit=hint.z;
            if(radius<1 || radius>192 || stride<1 || stride>16 || limit<1 || limit>64) return 3;
            const int side=radius*2/stride+1;
            if(side*side>48000-probes || limit>320-prospectZones) return 3;
            probes+=side*side;
            const char *wanted=kind=="prospect-ice"?"ice-perch":kind=="prospect-storm"?"storm-fish":
                               kind=="prospect-sea"?"tide-leviathan":"sky-fish";
            int attempts=0;
            auto candidates=anglerProspects(w,kind,zx,zy,radius,stride);
            for(const auto &candidate:candidates) {
                if(found.count(wanted) || attempts>=limit) break;
                if(!surveyWater(candidate.zx,candidate.zy)) return 3;
                ++attempts; ++prospectZones;
            }
            continue;
        }
        if (kind=="road-profile" || kind=="basin-passage") {
            if (!insideRange(hint.x,zx) || !insideRange(hint.y,zy)) return 3;
            if (cachedX<0) {
                w.generateZone(zx,zy);
                cachedX=zx; cachedY=zy;
            }
            auto *zone=w.zone(zx,zy);
            if (!zone) return 4;
            const auto *field=w.getField(hint.x,hint.y,zone);
            if (!field) return 4;
            const int upper=field->m_baseZ+field->m_size-1;
            int road=upper;
            while (road>=field->m_baseZ && w.getBlock(hint.x,hint.y,road,zone).blockType()!=BlockRoad) --road;
            const bool usable=road>=field->m_baseZ && standing(w,*zone,{hint.x,hint.y,road+1});
            if (kind=="basin-passage") {
                // Keep the existing eleven-column survey record. For these queries the three
                // endpoint fields are the water top, its depth and the air beneath the deck.
                int top=upper;
                while(top>=field->m_baseZ && w.getBlock(hint.x,hint.y,top,zone).blockType()!=BlockWater)--top;
                int depth=0,clear=0;
                if(top>=field->m_baseZ) {
                    while(top-depth>=field->m_baseZ && w.getBlock(hint.x,hint.y,top-depth,zone).blockType()==BlockWater)++depth;
                    while(clear<32 && w.getBlock(hint.x,hint.y,top+clear+1,zone).blockType()==BlockAir)++clear;
                }
                result<<kind<<'\t'<<w.getSeed()<<'\t'<<w.m_generationSeed<<'\t'<<zx<<'\t'<<zy
                      <<'\t'<<hint.x<<'\t'<<hint.y<<'\t'<<(usable?road:-1)
                      <<'\t'<<(depth?top:-1)<<'\t'<<depth<<'\t'<<clear<<'\n';
                continue;
            }
            const auto plan=wollay::crownPlan(w.m_generationSeed,w.m_livingGeography);
            const int crown=wollay::crownTravelGrade(w,plan,hint.x,hint.y);
            result<<kind<<'\t'<<w.getSeed()<<'\t'<<w.m_generationSeed<<'\t'<<zx<<'\t'<<zy
                  <<'\t'<<hint.x<<'\t'<<hint.y<<'\t'<<(usable?road:-1)
                  <<'\t'<<int(wollay::crownColumn(plan,hint.x,hint.y).ground)<<'\t'<<upper<<'\t'<<crown<<'\n';
            continue;
        }
        if(found.count(kind))continue;
        if(stopTag(kind,ecologyStops)<0 && stopTag(kind,legendaryStops)<0 && stopTag(kind,omenStops)<0 && stopTag(kind,weatherStops)<0 &&
           kind!="hill" && kind!="grove" && kind!="meteor" && kind!="sea" && kind!="lake" &&
           (!insideRange(hint.x,zx) || !insideRange(hint.y,zy)))return 3;
        const int savedTime=w.m_time;
        // Measure a sleeping dragon on its resting shelf even if the captured
        // world was saved during its flight. Other observations use their own clock.
        if(kind=="sleeping-dragon")w.m_time=1135*60000;
        if(kind=="sky-whale") {
            const double phase=double(wollay::landHash(w.m_generationSeed,zx,zy)%997)/997.;
            const double low=720.+std::fmod(1.5-phase,1.)*360.;
            w.m_time=int((low-6.)*60000.);
        }
        w.generateZone(zx,zy);
        auto *zone=w.zone(zx,zy);
        const bool present=zone && inspect(w,*zone,kind,hint,arrival,target);
        w.m_time=savedTime;
        if(present) {
            found.insert(kind);
            result<<kind<<'\t'<<w.getSeed()<<'\t'<<w.m_generationSeed<<'\t'<<zx<<'\t'<<zy
                  <<'\t'<<arrival.x<<'\t'<<arrival.y<<'\t'<<arrival.z<<'\t'<<target.x<<'\t'<<target.y<<'\t'<<target.z<<std::endl;
        }
        checks<<kind<<'\t'<<zx<<'\t'<<zy<<'\t'<<int(present)<<std::endl;
        if(zone)w.removeZone(zx,zy);
    }
    if (cachedX>=0) w.removeZone(cachedX,cachedY);
    return result.good() && checks.good()?0:3;
}
}
