#include "cube/RegionalFreight.h"
#include "cube/SeaShips.h"
#include <cmath>
#include "cube/RiverTerrace.h"
#include "cube/RiverChannel.h"
#include "cube/BytesIO.h"
#include "cube/Serializer.h"
#include "cube/ServerUpdates.h"
#include "cube/Interaction.h"
#include "cube/SoundIds.h"
#include "cube/World.h"
#include "cube/WorldBlocks.h"
#include <climits>
#include <cwchar>
#include <mutex>

namespace cube::freight {
namespace {
using Point=plasma::Vector<3,Fixed>;
using Color=plasma::Vector<3,unsigned char>;
using Cell=wollay::WardPoint;
struct DepotBook {
    int version=1,dx=-1,dy=-1,nextX=0,nextY=0,seed=0,length=0;
    int issued=0,day=-1,today=0;
};
struct Waybill {int version=1,dx=-1,dy=-1,seed=0,biome=0,units=0,pay=0,issued=0;};
struct CityBook {int version=1,lots=0,biome=0,sourceSeed=0;};
template<class T> bool read(World &w,const std::string &key,T &row,bool &present) {
    BytesIO raw;if(!w.m_database.readOptional(key,raw,present))return false;
    if(!present)return true;
    if(raw.size()!=sizeof(row))return false;raw.read(&row,sizeof(row));return row.version==1;
}
template<class T> bool write(World &w,const std::string &key,const T &row) {
    return w.m_database.write(key,reinterpret_cast<const char*>(&row),sizeof(row));
}
std::string depotKey(int x,int y){return "nova/regional-freight/v1/dispatch/"+std::to_string(x)+"_"+std::to_string(y);}
std::string cityKey(int x,int y){return "nova/regional-freight/v1/arrivals/"+std::to_string(x)+"_"+std::to_string(y);}
std::string ticketKey(const Item &i){return "nova/regional-freight/v1/waybill/"+std::to_string(i.modifier)+"_"+std::to_string(i.formulaCategory);}
bool withinReach(const Point &a,const Point &b,float radius){return plasma::Vector<3,float>(a-b).squaredLength()<=radius*radius;}
int bearing(int x,int y){return int(std::round(std::atan2(double(x),double(-y))*4./3.14159265359)+8)&7;}
void respond(World &w,Creature &player,const Zone::Object &table,ServerUpdates &out,int message,int biome,int seed,int dir,int distance,int count,int pay) {
    ServerUpdates::ScarPassage note{};note.player=player.m_id;note.worldSeed=w.getSeed();note.position=table.position;
    note.reply=ShippingReply;note.move=message;note.layer=biome;note.deepest=seed;note.archiveDone=dir;note.depth=distance;note.discoveries=count;note.anchor=pay;
    out.scarPassages.push_back(note);
}
// Resolve only at the player's first real dispatch. Neighboring save containers may
// be cold. Load their record tables once, so market ownership cannot change with
// the direction from which the player approaches a boundary.
Itinerary traceRoad(World &w,int sx,int sy,int targetX,int targetY) {
    for(int span:{4,7}) {
        const int left=std::max(0,sx-span-1),right=std::min(8191,sx+span+1),front=std::max(0,sy-span-1),back=std::min(8191,sy+span+1);
        // A generated zone already owns its neighboring 3 x 3 region tables.
        // Read those immutable records on the simulation thread; the streaming
        // worker alone allocates a missing region and advances its terrain RNG.
        for(int x=left/8;x<=right/8;++x)for(int y=front/8;y<=back/8;++y)
            if(!w.getRegion(x,y))return {};
        std::vector<roads::Town> towns;
        for(int x=left;x<=right;++x)for(int y=front;y<=back;++y) {
            auto *r=w.getRecord(x,y);if(!r || r->kind!=Region::Record::SceneryCity)continue;
            auto plan=wollay::townPlan(r->seed,int(r->center[0]),int(r->center[1]),r->radius);
            if(plan.compact && !wollay::crownCivicGround(plan.cx,plan.cy))towns.push_back({plan,wollay::townPublicFloor(plan,int(r->height)),x,y});
        }
        const auto route=seatRoad(towns,sx,sy,targetX,targetY,span);
        if(route.dx>=0)return route;
    }
    return {};
}
bool routeBook(World &w,int sx,int sy,DepotBook &ledger) {
    if(ledger.dx>=0)return ledger.dx<8192 && ledger.dy>=0 && ledger.dy<8192 && ledger.length>0;
    const auto route=traceRoad(w,sx,sy,-1,-1);if(route.dx<0)return false;
    auto *dest=w.getRecord(route.dx,route.dy);if(!dest)return false;
    ledger.dx=route.dx;ledger.dy=route.dy;ledger.nextX=route.nextX;ledger.nextY=route.nextY;
    ledger.seed=dest->seed;ledger.length=route.blocks;return true;
}
int destinationFlags(World &w,int dx,int dy,int direction) {
    auto *r=w.getRecord(dx,dy);if(!r)return direction;
    const auto target=site(w,*r);
    return direction|(target.port.ux||target.port.uy?8:0)|(target.turn?16:0);
}
int32_t cargoTicket(World &w,const Creature &p,const DepotBook &book,int sx,int sy,int biome) {
    // Bills from independent holders of the same display seed have distinct stamps.
    unsigned salt=wollay::landHash(unsigned(w.m_clock)^unsigned(p.m_id)^unsigned(w.m_time),sx,sy);
    return int(wollay::landHash(salt,book.issued,w.m_day)&0x7ffffff8u )|(biome+1);
}
Zone::ZoneItem parcelOnFloor(const Item &i,const Creature &player,const Point &position,int day) {
    Zone::ZoneItem box;box.item=i;box.position=position;box.rotation=24.f;box.dropDay=day;
    box.reservedId=player.m_id;box.reservationMs=30000;strncpy_s(box.reservedName,player.m_entityData.name,_TRUNCATE);return box;
}
template<class Commit>
bool post(World &w,Zone &z,const Creature &player,ServerUpdates &out,std::vector<Zone::ZoneItem> replacement,Commit commit) {
    const auto key="zone"+std::to_string(z.m_position[0])+"_"+std::to_string(z.m_position[1]);
    const bool previouslyModified=z.m_modified;z.m_items.swap(replacement);z.m_modified=true;bool ok=false;
    try {BytesIO raw;Serializer(&raw).saveZone(&z);ok=w.m_database.writeAtomically([&]{return commit() && w.m_database.write(key,raw);});}
    catch(...) {z.m_items.swap(replacement);z.m_modified=previouslyModified;throw;}
    if(!ok) {z.m_items.swap(replacement);z.m_modified=previouslyModified;return false;}
    z.m_modified=true;out.items.emplace_back(z);ServerUpdates::SoundPacket tap;tap.sound=SoundCraft;tap.position=player.m_entityData.position;tap.pitch=1.06f;tap.volume=.43f;out.sounds.push_back(tap);return true;
}
bool available(const Zone::ZoneItem &item,const Creature &p,const Zone::Object &table) {
    return !item.flags && item.dropDay>=0 && item.availableTo(p.m_id,p.m_entityData.name) && withinReach(item.position,p.m_entityData.position,4.5f) && withinReach(item.position,table.position,5.0f);
}
void despatch(World &w,Zone &z,Creature &p,const Zone::Object &table,ServerUpdates &out,Region::Record &r) {
    const int sx=int(r.center[0])/2048,sy=int(r.center[1])/2048;
    const auto key=depotKey(sx,sy);DepotBook book;bool has=false;
    if(!read(w,key,book,has) || book.issued<0 || book.issued==INT_MAX || book.today<0 || book.today>12)return;
    for(const auto &drop:z.m_items) {
        if(!available(drop,p,table) || !parcel(drop.item))continue;
        Waybill bill;bool open=false;
        if(!read(w,ticketKey(drop.item),bill,open) || !open || bill.biome<0 || bill.biome>4)continue;
        const auto next=traceRoad(w,sx,sy,bill.dx,bill.dy);
        if(next.dx>=0) {
            const int dir=destinationFlags(w,bill.dx,bill.dy,bearing(next.nextX-sx,next.nextY-sy));
            respond(w,p,table,out,Backhaul,bill.biome,bill.seed,dir,next.blocks,bill.units,bill.pay);return;
        }
        respond(w,p,table,out,WrongTown,bill.biome,bill.seed,bearing(bill.dx-sx,bill.dy-sy),0,0,0);return;
    }
    if(!routeBook(w,sx,sy,book)){respond(w,p,table,out,NoSeat,0,0,0,0,0,0);return;}
    if(!has && !write(w,key,book))return;
    const auto land=wollay::landAt(w.m_generationSeed,int(r.center[0]),int(r.center[1]),true,true);
    const auto lot=wollay::tradingCargo(land.biome)[2];const int units=std::min(3,lot.count);
    const int dir=destinationFlags(w,book.dx,book.dy,bearing(book.nextX-sx,book.nextY-sy));
    if(book.day!=w.m_day){book.day=w.m_day;book.today=0;}
    Item raw;raw.category=ItemCategoryMaterial;raw.id=static_cast<unsigned char>(lot.item);raw.material=static_cast<unsigned char>(lot.material);raw.level=1;
    const int fee=units*std::max(1,raw.price())+std::clamp(book.length/450,4,28);
    if(book.today>=6) {respond(w,p,table,out,FullToday,land.biome,book.seed,dir,book.length,units,fee);return;}
    auto items=z.m_items;int need=units;
    for(auto it=items.begin();it!=items.end() && need;) {
        auto &i=it->item;
        if(!available(*it,p,table) || !rawUnits(i,lot)) {++it;continue;}
        const int take=std::min(need,int(i.level));need-=take;i.level=static_cast<short>(i.level-take);
        if(!i.level)it=items.erase(it);else ++it;
    }
    if(need) {respond(w,p,table,out,Order,land.biome,book.seed,dir,book.length,units,fee);return;}
    ++book.issued;++book.today;Item packed=raw;packed.modifier=stamp(sx,sy);packed.formulaCategory=cargoTicket(w,p,book,sx,sy,land.biome);
    const auto ticket=ticketKey(packed);Waybill bill{1,book.dx,book.dy,book.seed,int(land.biome),units,fee,book.issued};
    items.push_back(parcelOnFloor(packed,p,p.m_entityData.position,w.m_day));
    if(post(w,z,p,out,std::move(items),[&]{Waybill previous;bool exists=false;return read(w,ticket,previous,exists) && !exists && write(w,ticket,bill) && write(w,key,book);}))
        respond(w,p,table,out,Packed,land.biome,book.seed,dir,book.length,units,fee);
}
void receive(World &w,Zone &z,Creature &p,Zone::Object &table,const Interaction &use,ServerUpdates &out,Region::Record &r) {
    const int rx=int(r.center[0])/2048,ry=int(r.center[1])/2048;
    const auto key=cityKey(rx,ry);CityBook city;bool present=false;
    if(!read(w,key,city,present) || city.lots<0 || city.lots==INT_MAX)return;
    auto items=z.m_items;
    for(auto it=items.begin();it!=items.end();++it) {
        if(!available(*it,p,table) || !parcel(it->item))continue;
        const auto ticket=ticketKey(it->item);Waybill bill;bool open=false;
        if(!read(w,ticket,bill,open) || !open || bill.biome<0 || bill.biome>4 || bill.pay<1 || bill.pay>10000 || bill.units<1 || bill.units>10)continue;
        const auto lot=wollay::tradingCargo(wollay::Biome(bill.biome))[2];
        if(it->item.id!=lot.item || it->item.material!=lot.material || family(it->item)!=bill.biome)continue;
        if(rx!=bill.dx || ry!=bill.dy) {respond(w,p,table,out,WrongTown,bill.biome,bill.seed,bearing(bill.dx-rx,bill.dy-ry),0,0,0);return;}
        const int sx=originX(it->item),sy=originY(it->item);items.erase(it);
        Item coin;coin.category=ItemCategoryCoin;coin.material=ItemMaterialCopper;coin.level=static_cast<short>(bill.pay);
        items.push_back(parcelOnFloor(coin,p,p.m_entityData.position,w.m_day));
        // The warehouse sends a small sample of its own goods on the return cart.
        const auto host=wollay::landAt(w.m_generationSeed,int(r.center[0]),int(r.center[1]),true,true);
        const auto local=wollay::tradingCargo(host.biome)[3];Item sample;sample.category=ItemCategoryMaterial;sample.id=static_cast<unsigned char>(local.item);
        sample.material=static_cast<unsigned char>(local.material);sample.level=2;
        auto extra=parcelOnFloor(sample,p,p.m_entityData.position,w.m_day);extra.position[0]+=Fixed(int(extra.position[0])%256>=255?-.65f:.65f);items.push_back(extra);
        ++city.lots;city.biome=bill.biome;auto *origin=w.getRecord(sx,sy);city.sourceSeed=origin?origin->seed:0;
        if(post(w,z,p,out,std::move(items),[&]{
            Waybill current;bool exists=false;
            return read(w,ticket,current,exists) && exists && current.issued==bill.issued &&
                current.dx==rx && current.dy==ry && w.m_database.erase(ticket) && write(w,key,city);
        })) {
            for(int x=rx*8;x<rx*8+8;++x)for(int y=ry*8;y<ry*8+8;++y)if(auto *loaded=w.zone(x,y)) {
                for(size_t i=0;i<loaded->m_objects.size();++i) {
                    auto &desk=loaded->m_objects[i];if(desk.unused38!=CityDesk && desk.unused38!=WaterDesk)continue;
                    desk.occupantId=1+city.biome+8ll*std::min(127,city.lots);
                    out.objects.emplace_back(plasma::Vector<3,int>(x,y,int(i)),desk);
                }
            }
            respond(w,p,table,out,Delivered,bill.biome,r.seed,0,0,bill.units,bill.pay);
        }
        return;
    }
    respond(w,p,table,out,Arrival,city.biome,r.seed,0,0,city.lots,0);
}
} // namespace
void operate(World &w,Zone &z,Creature &p,const Interaction &use,ServerUpdates &out) {
    if(w.m_client || w.m_marketTerritories<3 || retired(w.m_livingGeography,w.m_marketTerritories) || p.m_entityData.hostilityType!=HostilityPlayer || p.m_entityData.hp<=0 || use.position[2]<0 || size_t(use.position[2])>=z.m_objects.size())return;
    auto &table=z.m_objects[use.position[2]];if(!fixture(table.unused38) || !withinReach(table.position,p.m_entityData.position,5.5f))return;
    auto *r=w.getRecord(int(table.position[0])/2048,int(table.position[1])/2048);if(!r || r->kind!=Region::Record::SceneryCity)return;
    auto *ground=w.zone(int(p.m_entityData.position[0])/256,int(p.m_entityData.position[1])/256);
    if(!ground)return;
    if(table.unused38==Outlet)despatch(w,*ground,p,table,out,*r);else receive(w,*ground,p,table,use,out,*r);
}
std::wstring words(World &w,int msg,int biome,int seed,int dir,int distance,int count,int pay) {
    static const wchar_t *const compass[]={L"south",L"south-east",L"east",L"north-east",L"north",L"north-west",L"west",L"south-west"};
    if(msg<0 || msg>Backhaul || biome<0 || biome>4 || dir<0 || dir>31 || count<0 || pay<0)return {};
    const auto name=w.randomName(unsigned(seed),-1);const auto number=std::to_wstring(count),fee=std::to_wstring(pay);
    const std::wstring scales=(dir&16)?L"south gate scales":L"west gate scales";
    const auto destination=scales+((dir&8)?L" or the waterfront scales":L"");
    dir&=7;
    switch(msg) {
    case Order:return L"For "+name+L" City: set "+number+L" "+rawName(biome)+L" by these scales. The first road runs "+compass[dir]+L". The city pays "+fee+L" copper.";
    case Packed:return L"Your load is bound for "+name+L" City. Take the "+compass[dir]+L" road and hand the sealed load in at the "+destination+L".";
    case Backhaul:return L"Your bill names "+name+L" City. Take the "+compass[dir]+L" road out of this market; it's "+
        (distance<1500?L"not far":distance<4000?L"a fair way":L"a long way")+L" by cart. The "+destination+L" will take the load.";
    case WrongTown:return L"This bill names "+name+L" City, "+compass[dir]+L" of here. Take your parcel there; we can't clear another town's cargo.";
    case Delivered:return L"The weight is right. Your "+fee+L" copper and two return samples are at your feet. We'll put the new stock on the rack.";
    case FullToday:return L"Today's six loads have gone. Tomorrow's wagons call at these same scales.";
    case NoSeat:return L"There is no through wagon on this stretch. The local depot still takes its ordinary trade.";
    case Arrival:return receivingNotice(count,rawName(biome));
    default:return {};
    }
}
namespace {
Landing surveyLanding(World &w,const wollay::TownPlan &town,int grade,bool seaOnly) {
    Landing best;best.surveyed=true;int shortest=INT_MAX;
    // 2.2.12: a sea port's pier reaches 30 blocks out, room for a ship to lie alongside.
    const bool seaPorts=seas(w.m_livingGeography,w.m_marketTerritories,w.shownWorld());
    const int pier=seaPorts?30:18;
    // Search the receiving city's own landscape; a quay must reach water that
    // already exists. Walk the bank stone by stone after finding a wet sample.
    constexpr Cell ways[]={{1,0},{0,1},{-1,0},{0,-1}};
    for(auto way:ways)for(int side:{-1,1}) {
        int dx=way.u,dy=way.v;
        int gx=town.cx+dx*(town.extent+20)-dy*side*15,gy=town.cy+dy*(town.extent+20)+dx*side*15;
        const int gz=grade+wollay::terraceAt(town,town.turn?gy-town.cy:gx-town.cx,town.turn?gx-town.cx:gy-town.cy);
        int prior=0;
        for(int distance=24;distance<=600 && distance<shortest;distance+=16) {
            const int x=gx+dx*distance,y=gy+dy*distance;
            if(x/2048!=town.cx/2048 || y/2048!=town.cy/2048)break;
            if(w.terrainHeight(x,y,nullptr)>-2.f) {prior=distance;continue;}
            if(!prior || int64_t(gz-2)*100>int64_t(distance)*28)break;
            int bank=prior;
            while(bank<distance && w.terrainHeight(gx+dx*bank,gy+dy*bank,nullptr)>1.f)++bank;
            if(bank<20)break;
            bool open=true;
            for(int width:{-3,0,3})for(int offshore:{5,11,18,pier-4}) {
                int cx=gx+dx*(bank+offshore)-dy*width,cy=gy+dy*(bank+offshore)+dx*width;
                if(cx/2048!=town.cx/2048 || cy/2048!=town.cy/2048 || w.terrainHeight(cx,cy,nullptr)>-.65f)open=false;
            }
            if(open && bank<shortest) {best={gx+dx*bank,gy+dy*bank,dx,dy,gx,gy,gz,side*15,true,0,pier};shortest=bank;}
            break;
        }
    }
    if(best.ux || best.uy || seaOnly)return best;
    // Inland rivers occupy a series of natural five-block terraces. Hold the
    // dock alongside a single pool; the road need not descend to the sea.
    // Revision 7 surfaces step a single block, so a reach within one block counts as one pool.
    const bool continuous=river::continuous(w);
    auto same=[&](int a,int b){return continuous?(a>=1 && std::abs(a-b)<=1):a==b;};
    auto wet=[&](int x,int y,int layers) {
        if(x/2048!=town.cx/2048 || y/2048!=town.cy/2048 || w.recordInfluence(x,y)>.95f)return -1;
        if(continuous) {
            // Revision 7 rivers fall a block at a time (RiverChannel.h): the generator's own surface.
            float edge=0.f;
            const auto section=river::channelAt(w,x,y,edge);
            if(edge<0.0f)return -1;
            return section.water>0 && section.wetLayers()>=layers?section.water:-1;
        }
        const float edge=1.0f-w.riverDistance(x,y,nullptr)*50.0f;
        if(edge<0.0f)return -1;
        const auto section=river::column(w.terrainHeight(x,y,nullptr));
        const int depth=w.m_livingGeography?river::poolDepth(section,edge):section.wetLayers();
        return section.water>0 && depth>=layers?section.water:-1;
    };
    for(auto way:ways)for(int side:{-1,1}) {
        const int dx=way.u,dy=way.v;
        const int gx=town.cx+dx*(town.extent+20)-dy*side*15,gy=town.cy+dy*(town.extent+20)+dx*side*15;
        const int gradeAtGate=grade+wollay::terraceAt(town,town.turn?gy-town.cy:gx-town.cx,town.turn?gx-town.cx:gy-town.cy);
        auto point=[&](int u,int v){return Cell{gx+dx*u-dy*v,gy+dy*u+dx*v};};
        auto level=[&](int u,int v,int layers){auto q=point(u,v);return wet(q.u,q.v,layers);};
        for(int d=30;d<shortest && d<=930;d+=6) {
            const auto here=point(d,0);
            if(here.u/2048!=town.cx/2048 || here.v/2048!=town.cy/2048)break;
            const int water=level(d,0,2);if(water<1)continue;
            int lip=d;
            while(lip>d-18 && same(level(lip-1,0,1),water))--lip;
            if(lip==d-18 || 100*std::abs(gradeAtGate-water-2)>27*lip)continue;
            // The open side has a twelve-block dry mooring and room to turn the
            // boat. Require a continuous navigable lane down one bank.
            bool deep=true;
            for(int u=2;u<=14 && deep;++u)for(int v=6;v<=8;++v)if(!same(level(lip+u,v,2),water)){deep=false;break;}
            if(!deep)continue;
            for(int v:{-3,0,3})for(int u:{3,7,11})if(!same(level(lip+u,v,1),water))deep=false;
            if(!deep)continue;
            const auto bank=point(lip,0);
            best={bank.u,bank.v,dx,dy,gx,gy,gradeAtGate,side*15,true,water,12};shortest=lip;
            break;
        }
    }
    return best;
}
std::mutex &landingLock() {static std::mutex lock;return lock;}
Landing landing(World &w,const wollay::TownPlan &town,int grade,bool seaOnly=false) {
    auto &surveyCache=landingLock();
    // 2.2.17 (freezes): the survey (hundreds of ground samples) runs outside the lock. Before, the
    // frame's callers (sea ships, the rumour and freight lookups) waited for the zone thread's whole
    // survey of a town whenever they met it mid-way. Both threads find the same landing; the first
    // stored stays.
    {
        std::lock_guard<std::mutex> hold(surveyCache);
        auto it=w.m_marketLandings.find({town.cx,town.cy});
        if(it!=w.m_marketLandings.end() && it->second.surveyed)return it->second;
    }
    const Landing surveyed=surveyLanding(w,town,grade,seaOnly);
    std::lock_guard<std::mutex> hold(surveyCache);
    auto &p=w.m_marketLandings[{town.cx,town.cy}];if(!p.surveyed)p=surveyed;return p;
}
void officeTable(Zone &z,int x,int y,int floor,int tag,int rotation) {
    if(x/256!=z.m_position[0] || y/256!=z.m_position[1])return;
    Zone::Object o;o.position={Fixed(x)+.5f,Fixed(y)+.5f,Fixed(floor+1)};o.type=StaticObjectCounter;
    o.size={2.3f,1.25f,1.2f};o.rotation=rotation;o.unused38=tag;o.occupantId=0;z.m_objects.push_back(o);
}
struct Yard {
    World &w;Zone &z;int x,y,dx,dy;
    bool owns(int u,int v)const {return (x+dx*u-dy*v)/256==z.m_position[0] && (y+dy*u+dx*v)/256==z.m_position[1];}
    Cell at(int u,int v)const {return {x+dx*u-dy*v,y+dy*u+dx*v};}
    void voxel(int u,int v,int h,Color c,int type=BlockBuilding) {
        auto q=at(u,v);if(owns(u,v))w.setBlock(q.u,q.v,h,Block(c,static_cast<unsigned char>(type)),&z);
    }
    void floor(int u,int v,int h,Color c,bool timber=false) {
        if(!owns(u,v))return;auto q=at(u,v);auto *field=w.getField(q.u,q.v,&z);if(!field)return;
        const int top=field->m_baseZ+field->m_size-1;
        for(int k=h+1;k<=top;++k)voxel(u,v,k,{0,0,0},BlockAir);
        if(!timber)for(int k=top+1;k<h;++k)voxel(u,v,k,{119,108,84},BlockRock);
        voxel(u,v,h,c,timber?BlockBuilding:BlockRoad);
    }
    void lamp(int u,int v,int h) {
        if(!owns(u,v))return;auto q=at(u,v);voxel(u,v,h,{202,155,79});
        wollay::addTownLantern(z,q.u,q.v,h+1,.18f,true);
    }
    void dredge(int u,int v,int water,int depth) {
        if(!owns(u,v))return;
        const auto q=at(u,v);auto *field=w.getField(q.u,q.v,&z);if(!field)return;
        // Cutting the deepest layer first keeps all higher imported fill in
        // this same column. Preserve naturally deeper beds and their colors.
        for(int h=water-depth+1;h<=water;++h)
            if(w.getBlock(q.u,q.v,h,&z).blockType()!=BlockWater)
                voxel(u,v,h,{0,0,static_cast<unsigned char>(water?63:0)},BlockWater);
        // Above the surface, even a flagged block left by an earlier river
        // pass must become daylight air. Below this cut caverns stay intact.
        const int top=field->m_baseZ+field->m_size;
        for(int h=(std::max)(water+1,field->m_baseZ);h<top;++h) {
            auto &cell=field->getMutableBlock(h-field->m_baseZ);
            if(cell.blockType()!=BlockAir)cell=Block({255,255,255},BlockAir);
        }
    }
    void table(int u,int v,int h,int tag) {auto q=at(u,v);officeTable(z,q.u,q.v,h,tag,dx==0?1:0);}
};
void receivingShed(World &w,Zone &z,const wollay::TownPlan &town,int grade,bool big) {
    if(town.size==wollay::TradingVillage) {
        // The original weigh-house, its sample display, processing tools and
        // two clerks remain in place. Pack the load at its open loading door.
        const auto p=Cell{-58,-13};officeTable(z,wollay::wardX(town,p),wollay::wardY(town,p),grade,Outlet,town.turn?1:0);return;
    }
    const Cell q{-town.extent-15,-13};
    Yard yard{w,z,wollay::wardX(town,q),wollay::wardY(town,q),town.turn?0:1,town.turn?1:0};
    // v progresses into the street in both orientations.
    const int face=town.turn?-1:1,half=big?7:4;
    const int cx=yard.x/256,cy=yard.y/256;if(std::abs(cx-z.m_position[0])+std::abs(cy-z.m_position[1])>2)return;
    const Color wood{107,76,51},edge{147,110,72},stone{166,152,128},iron{77,82,78};const auto roof=wollay::civicRoof(town.key);
    for(int u=-half-2;u<=half+2;++u)for(int v=-4;v<=12;++v) {
        if(!yard.owns(u,v*face))continue;
        const int base=grade+wollay::terraceAt(town,q.u,q.v+v);yard.floor(u,v*face,base,(u+v)%6?stone:Color{150,138,117});
        if(v>3 || std::abs(u)>half)continue;
        if((v==-3 || v==3) && std::abs(u)==half)for(int h=1;h<=7;++h)yard.voxel(u,v*face,base+h,h==1?stone:wood);
        const int peak=9-std::abs(v)/2;yard.voxel(u,v*face,base+peak,roof);
        if(v==-3 || v==3)yard.voxel(u,v*face,base+6,edge);
        if(v==-3 && std::abs(u)<half) {
            yard.voxel(u,v*face,base+2,wood);yard.voxel(u,v*face,base+3,edge);
            if((u+half)%3==0)yard.voxel(u,v*face,base+4,iron);
        }
    }
    const int h=grade+wollay::terraceAt(town,q.u,q.v);yard.lamp(-half,2*face,h+5);yard.table(0,0,h,big?CityDesk:Outlet);
    if(big)yard.lamp(half,2*face,h+5);
}
void receivingQuay(World &w,Zone &z,const Landing &p) {
    if(!p.ux && !p.uy)return;
    Yard yard{w,z,p.gateX,p.gateY,p.ux,p.uy};
    const int reach=(p.x-p.gateX)*p.ux+(p.y-p.gateY)*p.uy;
    const int ox=z.m_position[0]*256,oy=z.m_position[1]*256;
    const int endX=p.x+p.ux*quayMouth(p),endY=p.y+p.uy*quayMouth(p);
    const int margin=seaHarbour(p)?HarbourOuter+4:16;
    if(ox>std::max(endX,p.gateX)+margin || ox+256<std::min(endX,p.gateX)-margin || oy>std::max(endY,p.gateY)+margin || oy+256<std::min(endY,p.gateY)-margin)return;
    const int nearSide=seaHarbour(p)?-HarbourOuter:-3,farSide=seaHarbour(p)?HarbourOuter:12;
    for(int u=-1;u<=quayMouth(p);++u)for(int v=nearSide;v<=farSide;++v) {
        const int depth=dredgedDepth(p,u,v);
        if(!depth || !yard.owns(reach+u,v))continue;
        // 2.2.12: the harbour basin is cut only through the beach and the sea bed, never a hill.
        if(seaHarbour(p) && std::abs(v)>=HarbourInner) {
            const auto q=yard.at(reach+u,v);
            if(w.terrainHeight(q.u,q.v,nullptr)>=6.f)continue;
        }
        yard.dredge(reach+u,v,p.water,depth);
    }
    // Revision 7 (2.2.8): the waterfront road is a surveyed cart road from a real town gate
    // to the deck (RoadEngineer.inl quayRoad, laid in generateZone). The old straight ramp
    // cut one grade from beside the wall to the water through hills and houses, and its
    // turning yard and sign stood at the wall, so only the deck is built here.
    const bool surveyedRoad=w.m_livingGeography && w.m_marketTerritories>=7 && w.shownWorld();
    if(!surveyedRoad) {
        // A wagon can turn off the middle of the existing public avenue. Keep the
        // warehouse canopy and the sign outside this turning space.
        for(int u=-2;u<=3;++u)for(int v=std::min(-p.side,0)-2;v<=std::max(-p.side,0)+2;++v)
            yard.floor(u,v,p.gateZ,{153,141,114});
        const int postV=p.side>0?3:-3;
        for(int zed=1;zed<=5;++zed)yard.voxel(-1,postV,p.gateZ+zed,{108,81,54});
        for(int u=-2;u<=1;++u)yard.voxel(u,postV,p.gateZ+4,{148,166,156});
    }
    const int deck=p.water+2,roofEnd=p.span-4,crates=p.span>14?11:9;
    for(int u=surveyedRoad?reach-2:-2;u<=reach+p.span;++u) {
        const int ramp=std::clamp(u,0,reach);
        const int height=int(std::round(p.gateZ+(p.water+2.-p.gateZ)*ramp/(std::max)(1,reach)));
        const bool dock=u>=reach-2;
        for(int v=(dock?-4:-7);v<=(dock?4:7);++v) {
            if(!yard.owns(u,v))continue;
            if(!dock) {
                if(std::abs(v)<=2)yard.floor(u,v,height,u%6==0?Color{143,133,110}:Color{157,146,121});
                else {
                    auto q=yard.at(u,v);auto *f=w.getField(q.u,q.v,&z);if(!f)continue;
                    const int old=f->m_baseZ+f->m_size-1;
                    const int slope=height+std::clamp(old-height,-2*(std::abs(v)-2),2*(std::abs(v)-2));
                    if(slope!=old)yard.floor(u,v,slope,{131,132,95});
                }
                continue;
            }
            yard.floor(u,v,deck,(u%3)?Color{155,116,76}:Color{136,97,65},true);
            if(std::abs(v)==4 && (u-reach+2)%5==0) {
                // The piles meet the riverbed. Water on each side remains boatable.
                auto at=yard.at(u,v);
                auto *field=w.getField(at.u,at.v,&z);
                int bottom=p.water;
                if(field)while(bottom>field->m_baseZ && !w.getBlock(at.u,at.v,bottom,&z).isSolid())--bottom;
                for(int h=bottom;h<=deck+1;++h)yard.voxel(u,v,h,h==deck+1?Color{88,88,81}:Color{98,76,54});
            }
            if((u==reach+4 || u==reach+roofEnd-1) && v==-3)for(int h=deck+1;h<=deck+6;++h)yard.voxel(u,v,h,{105,81,55});
            if(u>=reach+3 && u<=reach+roofEnd && v<=0 && v>=-4)yard.voxel(u,v,deck+6+(v+4)/3,{89,127,123});
            if(u>=reach+crates && u<=reach+crates+2 && (v==-2 || v==-3))
                for(int h=deck+1;h<=deck+2;++h)yard.voxel(u,v,h,u==reach+crates+1?Color{85,88,79}:Color{155,111,70});
        }
    }
    // A tread can belong to the neighboring streamed zone at the deck edge.
    for(int u=reach+p.span-2;u<=reach+p.span;++u)yard.floor(u,5,p.water+1,{116,91,64},true);
    if(!retired(w.m_livingGeography,w.m_marketTerritories))yard.table(reach+6,-2,deck,WaterDesk);
    // Both lamps hang on the inside of their posts, with air around each wick.
    yard.voxel(reach+4,-2,deck+5,{75,80,73});
    yard.lamp(reach+4,-2,deck+3);
    const int beacon=reach+p.span-3;
    for(int h=1;h<=5;++h)yard.voxel(beacon,4,deck+h,{105,82,58});
    yard.voxel(beacon,3,deck+5,{100,108,99});
    yard.lamp(beacon,3,deck+3);
}
}
Itinerary itinerary(World &w,int x,int y,int targetX,int targetY) {return traceRoad(w,x,y,targetX,targetY);}
bool knownPier(World &w,int x,int y,Landing &out) {
    std::lock_guard<std::mutex> hold(landingLock());
    const int rx=x/BlocksPerSceneryRecord,ry=y/BlocksPerSceneryRecord;
    for(int cy=ry-1;cy<=ry+1;++cy)for(int cx=rx-1;cx<=rx+1;++cx) {
        if(cx<0 || cy<0)continue;
        const auto *r=w.getRecord(cx,cy);
        if(!r || r->kind!=Region::Record::SceneryCity)continue;
        const auto it=w.m_marketLandings.find({int(r->center[0]),int(r->center[1])});
        if(it==w.m_marketLandings.end())continue;
        const auto &p=it->second;
        if(p.surveyed && p.water==0 && (p.ux || p.uy) && p.x==x && p.y==y){out=p;return true;}
    }
    return false;
}
Site site(World &w,const Region::Record &r) {
    Site result;
    if(!w.m_hasMarketWard || w.m_marketTerritories<3 || r.kind!=Region::Record::SceneryCity)return result;
    const auto t=wollay::townPlan(r.seed,int(r.center[0]),int(r.center[1]),r.radius);
    if(!t.compact || (t.cx==int(w.m_spawnPoint[0]) && t.cy==int(w.m_spawnPoint[1])) || wollay::crownCivicGround(t.cx,t.cy))return result;
    result.active=true;result.city=t.size==wollay::Capital;result.turn=t.turn;
    const Cell q{t.size==wollay::TradingVillage?-58:-t.extent-15,-13};
    result.tableX=wollay::wardX(t,q);result.tableY=wollay::wardY(t,q);
    result.grade=wollay::townPublicFloor(t,int(r.height));
    const bool seaPorts=seas(w.m_livingGeography,w.m_marketTerritories,w.shownWorld());
    if(result.city)result.port=landing(w,t,result.grade);
    else if(seaPorts)result.port=landing(w,t,result.grade,true);
    result.seaPort=seaPorts && result.port.water==0 && (result.port.ux || result.port.uy);
    result.tier=t.size==wollay::Capital?3:t.size==wollay::City?2:t.size==wollay::TradingVillage?1:0;
    return result;
}
void furnish(World &w,Zone &z,const Region::Record &r) {
    const auto place=site(w,r);if(!place.active)return;
    const auto t=wollay::townPlan(r.seed,int(r.center[0]),int(r.center[1]),r.radius);
    // No rand() draws here: leaving the shed and its desk out moves nothing else.
    if(!retired(w.m_livingGeography,w.m_marketTerritories))receivingShed(w,z,t,place.grade,place.city);
    if(place.city || place.seaPort) {
        receivingQuay(w,z,place.port);
        crewQuay(w,z,r,place.port);
    }
    // 2.2.12: a ship for show lies at the far side of a sea port's pier (no rand() draws; the
    // zone's airship list is generated, not saved).
    if(place.seaPort) {
        const auto &p=place.port;
        const int kind=place.tier>=3?2:place.tier>=2?1:0;
        const auto &s=sea_ships::spec(kind);
        const int v=-(4+2+s.beam+1),u=(std::max)(p.span/2,s.L/2+1);
        sea_ships::moorShown(w,z,kind,p.x+p.ux*u-p.uy*v,p.y+p.uy*u+p.ux*v,float(std::atan2(double(p.uy),double(p.ux))*57.29577951308232));
    }
}
void restore(World &w,Zone &z) {
    if(w.m_client || w.m_marketTerritories<3)return;
    for(auto &table:z.m_objects) {
        if(table.unused38!=CityDesk && table.unused38!=WaterDesk)continue;
        const auto key=cityKey(int(table.position[0])/2048,int(table.position[1])/2048);CityBook city;bool has=false;
        if(read(w,key,city,has) && has && city.lots>0 && city.biome>=0 && city.biome<=4)
            table.occupantId=1+city.biome+8ll*std::min(127,city.lots);
    }
}
} // namespace cube::freight
