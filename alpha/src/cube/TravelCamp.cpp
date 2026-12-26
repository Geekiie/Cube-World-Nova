// Native traveling camp objects share Alpha's object, save and event paths.
#include "cube/TravelCamp.h"
#include "cube/DepthMimicMusic.h"
#include "cube/CavernRefrain.h"
#include "cube/Lifeways.h"
#include "cube/WollayAngling.h"
#include "cube/TravelerIdentity.h"
#include "cube/CelestialFarewell.h"
#include "cube/BankAndHearth.h"
#include "cube/FieldMaterialSound.h"
#include "cube/WollayOmens.h"
#include "cube/Creature.h"
#include "cube/CreatureIds.h"
#include "cube/Field.h"
#include "cube/RaceIds.h"
#include "cube/Serializer.h"
#include "cube/ServerUpdates.h"
#include "cube/SoundIds.h"
#include "cube/World.h"
#include "cube/WollayHome.h"
#include "cube/WollayMarket.h"
#include "cube/WollayResidents.h"
#include <algorithm>
#include <cstring>
#include <memory>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <windows.h>
#include <vector>

namespace cube { namespace wollay {
namespace {
using CampOwnerSeal = std::array<unsigned char, 16>;
constexpr int Slots = 6;
constexpr int Magic = 0x314d4354;
const char *ledgerKey = "nova/travel-camp/v1";

struct Camp {
    CampOwnerSeal owner{};
    int x = -1, y = -1, elevation[CampRoles]{}, revision = 0;
    int count = 0, upgrade = 0, region = 0, souvenirRegion = 0, song = 0, dreamed = 0;
    Item chest[Slots], souvenir;
};
struct LedgerHeader { int magic = Magic, count = 0; };

CampOwnerSeal caller(const Interaction &action) {
    CampOwnerSeal seal;
    std::memcpy(seal.data(), action.homeOwner, seal.size());
    return seal;
}
bool readCamps(World &world, std::vector<Camp> &camps, bool creating,bool *absent=nullptr)
{
    if(absent)*absent=false;
    if (!world.m_database.isOpen()) return false;
    BytesIO data;
    bool found=false;
    if(!world.m_database.readOptional(ledgerKey,data,found))return false;
    if(!found) {
        if (!creating) {if(absent)*absent=true;return false;}
        LedgerHeader empty;
        if (!world.m_database.insertIfMissing(ledgerKey, reinterpret_cast<const char *>(&empty), sizeof(empty)) ||
            !world.m_database.readOptional(ledgerKey,data,found) || !found) return false;
    }
    const int bytes=data.size();
    const auto *raw=data.data();
    LedgerHeader head;
    if (bytes < int(sizeof(head))) return false;
    std::memcpy(&head, raw, sizeof(head));
    if (head.magic != Magic || head.count < 0 || head.count > 4096 ||
        sizeof(head) + size_t(head.count) * sizeof(Camp) != size_t(bytes)) return false;
    camps.resize(head.count);
    if (head.count) std::memcpy(camps.data(), raw + sizeof(head), head.count * sizeof(Camp));
    for (const auto &camp : camps) {
        if (camp.owner == CampOwnerSeal{} || camp.count < 0 || camp.count > Slots || camp.revision < 0 ||
            camp.revision > 0xfffff || camp.region < 0 || camp.region >= TeaCount ||
            camp.souvenirRegion < 0 || camp.souvenirRegion >= TeaCount || camp.upgrade < 0 || camp.upgrade > 1 || camp.song < 0 || camp.song > 4 ||
            (camp.x < 0) != (camp.y < 0) || camp.x >= 0x1000000 || camp.y >= 0x1000000) return false;
        for (const Item &i : camp.chest) if (i.spiritCount < 0 || i.spiritCount > Item::SpiritCapacity) return false;
        if (camp.souvenir.spiritCount < 0 || camp.souvenir.spiritCount > Item::SpiritCapacity) return false;
    }
    return true;
}
bool saveCamps(World &world, Zone &zone, const std::vector<Camp> &camps, bool withDrops = false)
{
    BytesIO ledger, changes;
    LedgerHeader head;
    head.count = int(camps.size());
    ledger.write(&head, sizeof(head));
    if (head.count) ledger.write(camps.data(), head.count * sizeof(Camp));
    if (!withDrops) return world.m_database.write(ledgerKey,ledger);
    Serializer(&changes).saveZone(&zone);
    return world.m_database.writePair(ledgerKey, ledger,
        "zone" + std::to_string(zone.m_position[0]) + "_" + std::to_string(zone.m_position[1]), changes);
}
Camp *placed(std::vector<Camp> &camps, const Zone &zone) {
    for (auto &c : camps)
        if (c.x >= 0 && c.x/256 == zone.m_position[0] && c.y/256 == zone.m_position[1]) return &c;
    return nullptr;
}
struct Prop { int type, x, y; float width, depth, height; };
constexpr Prop props[CampRoles] = {
    {StaticObjectTent,-4,4,4,4,3}, {StaticObjectSleepingMat,-6,0,2,2,.1f},
    {StaticObjectSleepingMat,-3,0,2,2,.1f}, {StaticObjectCampfire,1,0,2.4f,2.4f,.5f},
    {StaticObjectFireStreetLight,-6,7,1,1,3}, {StaticObjectOpenCrate,4,4,2,2,1.5f},
    {StaticObjectSack,7,4,1,1,1}, {StaticObjectVase1,5,7,1.2f,1.2f,1.5f},
    {StaticObjectShelter,-6,-5,3,2,2}, {StaticObjectWorkbench,6,-5,3,2,1.5f},
    {StaticObjectTable,2,-4,2,2,1}
};
Zone::ObjectState station(const Camp &c, int role)
{
    Zone::ObjectState o;
    const auto &p = props[role];
    o.unused38 = CampMark | (c.revision << 4) | role;
    o.type = p.type; o.rotation = 0;
    o.size = plasma::Vector<3,float>(p.width, p.depth, p.height);
    o.position = {Fixed(c.x+p.x)+Fixed(.5f), Fixed(c.y+p.y)+Fixed(.5f), Fixed(c.elevation[role])};
    if (role == Keepsake && c.souvenir.category) {
        const int decorations[] = {StaticObjectFlowerBox1, StaticObjectBeachUmbrella, StaticObjectStoneTable, StaticObjectVase2};
        o.type = decorations[c.souvenirRegion];
    }
    if (role == LaunchRack && c.upgrade) o.type = StaticObjectSaw;
    if (role == Keepsake) o.occupantId=campDisplayState(c.souvenir,c.dreamed!=0);
    if (role == LaunchRack) o.occupantId = c.upgrade;
    if (role == Store || role == Retrieve) o.occupantId = c.count;
    return o;
}
using Point = plasma::Vector<3,Fixed>;
using Size = plasma::Vector<3,float>;
bool overlapsCamper(const Zone::ObjectState &o,const Point &p,const Size &size) {
    Size ext=o.size;
    if(o.rotation%2)std::swap(ext[0],ext[1]);
    const Size delta(p-o.position);
    // A traveler standing on top of a bed or worktop is already clear.
    return std::abs(delta[0]) < (size[0]+ext[0])*.5f &&
           std::abs(delta[1]) < (size[1]+ext[1])*.5f &&
           delta[2]+size[2]*.5f > .03f && delta[2]-size[2]*.5f < ext[2]-.03f;
}
bool standingPlace(World &w,Zone &zone,int x,int y,int floor,const Size &size,Point &point) {
    static const int heights[]={0,1,-1,2,-2,3,-3};
    for(int dh:heights) {
        const int ground=floor+dh;
        const auto &support=w.getBlock(x,y,ground-1,&zone);
        if(!support.isSolid() || w.getBlock(x,y,ground,&zone).blockType()!=BlockAir)continue;
        point={Fixed(x)+Fixed(.5f),Fixed(y)+Fixed(.5f),Fixed(ground)+Fixed(size[2]*.5f+.02f)};
        if(!w.isBlocked(point,size,true))return true;
    }
    return false;
}
using Layout = std::array<Zone::ObjectState,CampRoles>;
bool fits(World &w, Zone &zone, Camp &camp, const Creature &player,int x,int y) {
    const auto &position = player.m_entityData.position;
    if(x/256!=zone.m_position[0] || y/256!=zone.m_position[1] ||
       x%256<11 || x%256>244 || y%256<11 || y%256>244)return false;
    camp.x=x;camp.y=y;
    Layout layout;
    for (int role = 0; role < CampRoles; ++role) {
        camp.elevation[role] = int(position[2]) + 2;
        auto &o=layout[role];o=station(camp,role);
        if (!w.settleObject(o, &zone, true) || std::abs(float(o.position[2]-position[2])) > 3.f) return false;
        camp.elevation[role] = int(o.position[2]);
        for(int ix=int(o.position[0]-Fixed(o.size[0]*.5f));ix<=int(o.position[0]+Fixed(o.size[0]*.5f));++ix)
            for(int iy=int(o.position[1]-Fixed(o.size[1]*.5f));iy<=int(o.position[1]+Fixed(o.size[1]*.5f));++iy)
                for(int iz=0;iz<int(std::ceil(o.size[2]));++iz)
                    if(w.getBlock(ix,iy,camp.elevation[role]+iz,&zone).blockType()!=BlockAir)return false;
        for(const auto &it:w.m_creatures) {
            const auto *guest=it.second;
            if(!guest || guest->m_entityData.hp<=0)continue;
            if(overlapsCamper(o,guest->m_entityData.position,guest->m_entityData.appearance.size))return false;
        }
        for (const auto &other : zone.m_objects) {
            if (isTravelCamp(other)) continue;
            auto d = plasma::Vector<3,float>(other.position-o.position);
            auto otherSize=other.size;
            if(other.rotation%2)std::swap(otherSize[0],otherSize[1]);
            if (std::abs(d[0]) < (otherSize[0]+o.size[0])*.5f+.5f &&
                std::abs(d[1]) < (otherSize[1]+o.size[1])*.5f+.5f && std::abs(d[2])<5.f) return false;
        }
    }
    // Trace a dry walking route from the pitcher to the outside edge of every station.
    // All the coordinates below are local so the far side of the world keeps half-block precision.
    constexpr int edge=21,radius=edge/2;
    int heights[edge][edge];
    const auto &size=player.m_entityData.appearance.size;
    const int floor=int(position[2]-Fixed(size[2]*.5f)+Fixed(.1f));
    const int initialX=int(position[0])-x+radius,initialY=int(position[1])-y+radius;
    if(initialX<0 || initialY<0 || initialX>=edge || initialY>=edge)return false;
    for(int ix=0;ix<edge;++ix)for(int iy=0;iy<edge;++iy) {
        Point possible;heights[ix][iy]=-9999;
        if(!standingPlace(w,zone,x+ix-radius,y+iy-radius,floor,size,possible))continue;
        if(std::any_of(layout.begin(),layout.end(),[&](const auto &o){return overlapsCamper(o,possible,size);}))continue;
        heights[ix][iy]=int(possible[2]-Fixed(size[2]*.5f));
    }
    if(std::abs(heights[initialX][initialY]-floor)>1)return false;
    bool seen[edge][edge]{},reached[CampRoles]{};
    std::pair<int,int> pending[edge*edge]={{initialX,initialY}};
    int begin=0,end=1;seen[initialX][initialY]=true;
    while(begin<end) {
        const auto tile=pending[begin++];const int ix=tile.first,iy=tile.second;
        for(int role=0;role<CampRoles;++role) {
            const auto &p=props[role];
            // Integer walk cells stand at block centers. All eight neighboring
            // centers overlap a 1.2-block keepsake stand for an ordinary traveler.
            // A hand can reach it from the next clear cell. Stay inside the actual
            // five-block station interaction distance and on the same floor.
            const int dx=ix-radius-p.x,dy=iy-radius-p.y;
            if(dx*dx+dy*dy<=9 && std::abs(heights[ix][iy]-camp.elevation[role])<=1)
                reached[role]=true;
        }
        static const int step[][2]={{-1,0},{1,0},{0,-1},{0,1}};
        for(const auto &move:step) {
            const int nx=ix+move[0],ny=iy+move[1];
            if(nx<0 || ny<0 || nx>=edge || ny>=edge || seen[nx][ny] || std::abs(heights[ix][iy]-heights[nx][ny])>1)continue;
            seen[nx][ny]=true;pending[end++]={nx,ny};
        }
    }
    return std::all_of(reached,reached+CampRoles,[](bool value){return value;});
}
bool choosePitch(World &w,Zone &zone,Camp &camp,const Creature &player) {
    static const int choices[][2]={{1,3},{-2,2},{2,-2},{-2,-3},{0,5},{5,1},{-5,-1},{0,-5}};
    for(const auto &step:choices)
        if(fits(w,zone,camp,player,int(player.m_entityData.position[0])+step[0],
                                  int(player.m_entityData.position[1])+step[1]))return true;
    return false;
}
// Remembered camps. A struck camp leaves its fire ring on the ground. The
// world keeps the last sixteen rings (a new key; absent in older worlds) and
// weathers each one as the days pass: fresh charcoal, grey ash, then ash with
// grass coming back, until the ground forgets it. Pitching again on an old
// ring rekindles it and takes it out of the book.
constexpr const char *remainsKey="nova/travel-camp/remains/v1";
constexpr int RemainsSlots=16,RemainsMagic=0x31524d43,RemainsDays=10;
struct Remains { int x=-1,y=-1,floor=0,day=-1; };
struct RemainsBook { int magic=RemainsMagic,count=0; Remains sites[RemainsSlots]; };
bool readRemains(World &w,RemainsBook &book) {
    book=RemainsBook();
    if(!w.m_database.isOpen())return false;
    BytesIO data;bool found=false;
    if(!w.m_database.readOptional(remainsKey,data,found))return false;
    if(!found)return true;
    if(data.size()!=int(sizeof(book)))return false;
    std::memcpy(&book,data.data(),sizeof(book));
    if(book.magic!=RemainsMagic || book.count<0 || book.count>RemainsSlots){book=RemainsBook();return false;}
    return true;
}
bool writeRemains(World &w,const RemainsBook &book) {
    return w.m_database.write(remainsKey,reinterpret_cast<const char*>(&book),sizeof(book));
}
void paintHearth(World &w,const Remains &r,int age,ServerUpdates *out,Zone *only=nullptr) {
    using Color=plasma::Vector<3,unsigned char>;
    for(int dx=-2;dx<=2;++dx)for(int dy=-2;dy<=2;++dy) {
        const bool ring=std::abs(dx)==2 || std::abs(dy)==2;
        if(ring && std::abs(dx)==2 && std::abs(dy)==2)continue;
        const int x=r.x+dx,y=r.y+dy;
        Zone *zone=w.zone(x/256,y/256);
        if(!zone || (only && zone!=only))continue;
        const Block old=w.getBlock(x,y,r.floor,zone);
        const int kind=old.blockType();
        if(old.isInterior() || (kind!=BlockGrass && kind!=BlockGround && kind!=BlockSand && kind!=BlockSnow &&
           !(ring && kind==BlockRock)))continue;
        if(w.getBlock(x,y,r.floor+1,zone).blockType()!=BlockAir)continue;
        const unsigned grain=landHash(unsigned(r.day),x,y);
        Color c;
        if(ring) {
            const int shade=int(grain%14u);
            c=Color(static_cast<unsigned char>(104+shade),static_cast<unsigned char>(101+shade),static_cast<unsigned char>(94+shade));
        } else if(age<=1) {
            c=(dx==0 && dy==0)||(grain&3u)==0?Color(31,27,25):Color(56,51,47);
        } else if(age<=4) {
            c=(grain&3u)==0?Color(72,68,63):Color(101,97,90);
        } else {
            // Grass returns through the ash from the edges inward.
            const bool green=int(grain%6u)<age-4 && !(dx==0 && dy==0);
            c=green?Color(96,128,74):Color(112,110,99);
        }
        Zone::CubeChange change;
        change.day=w.m_day;change.position={x,y,r.floor};
        change.block=Block(c,static_cast<unsigned char>(ring?BlockRock:BlockGround));
        auto &changes=zone->m_blockChanges;
        auto prior=std::find_if(changes.begin(),changes.end(),[&](const Zone::CubeChange &c0){return c0.position==change.position;});
        w.setBlock(x,y,r.floor,change.block,zone);
        if(prior==changes.end())zone->recordBlock(change);else *prior=change;
        zone->m_modified=true;
        if(out)out->blocks.push_back(change);
    }
}
void rememberHearth(World &w,const Remains &hearth,ServerUpdates &out) {
    RemainsBook book;
    if(!readRemains(w,book))return;
    if(book.count==RemainsSlots) {
        int oldest=0;
        for(int i=1;i<book.count;++i)if(book.sites[i].day<book.sites[oldest].day)oldest=i;
        book.sites[oldest]=book.sites[--book.count];
    }
    book.sites[book.count++]=hearth;
    if(writeRemains(w,book))paintHearth(w,hearth,0,&out);
}
void rekindleHearth(World &w,int x,int y) {
    RemainsBook book;
    if(!readRemains(w,book) || !book.count)return;
    bool changed=false;
    for(int i=0;i<book.count;) {
        const auto &r=book.sites[i];
        if(std::abs(r.x-x)<=6 && std::abs(r.y-y)<=6){book.sites[i]=book.sites[--book.count];changed=true;}
        else ++i;
    }
    if(changed)writeRemains(w,book);
}
// Server side, as a zone streams in: weather every remembered ring it holds.
void weatherHearths(World &w,Zone &zone) {
    RemainsBook book;
    if(!readRemains(w,book) || !book.count)return;
    bool forgotten=false;
    for(int i=0;i<book.count;) {
        const auto r=book.sites[i];
        const int age=w.m_day-r.day;
        if(age>=RemainsDays || age<0){book.sites[i]=book.sites[--book.count];forgotten=true;continue;}
        ++i;
        if(std::abs(r.x-(zone.m_position[0]*256+128))<=132 && std::abs(r.y-(zone.m_position[1]*256+128))<=132)
            paintHearth(w,r,age,nullptr,&zone);
    }
    if(forgotten)writeRemains(w,book);
}
void tellCamper(World &w,ServerUpdates &out,const Creature &player,int reply,int role=-1) {
    ServerUpdates::ScarPassage notice{};
    notice.player=player.m_id;notice.worldSeed=w.getSeed();notice.reply=reply;notice.layer=role;
    if(reply==CampCleared) { notice.move=1;notice.position=player.m_entityData.position; }
    out.scarPassages.push_back(notice);
}
void clearArrival(World &w,Creature &player,ServerUpdates &out) {
    auto &entity=player.m_entityData;const auto &size=entity.appearance.size;
    if(size[2]<=0 || entity.currentAbility==AbilitySleep || entity.currentAbility==AbilitySit)return;
    auto *zone=w.zone(int(entity.position[0])/256,int(entity.position[1])/256);
    if(!zone || zone->m_travelCampBase<0 || int(zone->m_objects.size())<zone->m_travelCampBase+CampRoles)return;
    auto first=zone->m_objects.begin()+zone->m_travelCampBase;
    const auto &fire=first[Hearth];
    if(!isTravelCamp(fire) || fire.position[2]<Fixed(0) || Size(entity.position-fire.position).squaredLength()>225.f)return;
    const auto key=(static_cast<unsigned long long>(int(fire.position[0]))<<32) | unsigned(int(fire.position[1]));
    if(player.m_checkedCampArrival==key)return;
    auto embedded=[&](const Point &p) {
        return std::any_of(first,first+CampRoles,[&](const auto &o){return isTravelCamp(o) && overlapsCamper(o,p,size);});
    };
    if(!embedded(entity.position)) { player.m_checkedCampArrival=key;return; }
    // Only correct an actual overlap at this camp, on the same visible floor.
    // Guests keep their normal underground, furniture-top and distant return positions.
    const int floor=int(entity.position[2]-Fixed(size[2]*.5f)+Fixed(.1f));
    float nearest=37.f;Point best;
    for(int dx=-6;dx<=6;++dx)for(int dy=-6;dy<=6;++dy) {
        Point p;
        if(!standingPlace(w,*zone,int(entity.position[0])+dx,int(entity.position[1])+dy,floor,size,p))continue;
        const auto d=Size(p-entity.position);
        if(std::abs(d[2])>1.2f || d.squaredLength()>=nearest || embedded(p) || !w.inRange(entity.position,p,false,6.f))continue;
        nearest=d.squaredLength();best=p;
    }
    if(nearest>=37.f)return;
    entity.position=best;entity.velocity={0,0,0};entity.retreat={0,0,0};
    player.m_checkedCampArrival=key;
    tellCamper(w,out,player,CampCleared);
}
void applyStation(World &w, Zone &zone, int index, const Zone::ObjectState &value, bool indexed)
{
    const int base = zone.m_travelCampBase;
    if (base < 0 || index < base || index >= base+CampRoles) return;
    if (int(zone.m_objects.size()) == base) zone.m_objects.resize(base+CampRoles);
    auto &object = zone.m_objects[index];
    auto cells = [&](const Zone::ObjectState &o) {
        return w.getCellObjects(int(o.position[0])/8, int(o.position[1])/8, &zone);
    };
    if (indexed && isTravelCamp(object) && object.position[2] > Fixed(-3000)) {
        if (auto *list = cells(object)) list->remove_if([&](const Zone::CellRecord &r){ return r.object == &object; });
    }
    static_cast<Zone::ObjectState &>(object) = value;
    if (indexed && value.position[2] > Fixed(-3000)) {
        if (auto *list = cells(value))
            list->emplace_back(&object, plasma::Vector<3,int>(zone.m_position[0],zone.m_position[1],index));
    }
}
// Personal travel mementos have a separate row. The original camp including
// all six stored objects, its dream and its souvenir retains the v1 layout.
bool readTies(World &w,const Camp &camp,unsigned char &ties) {
    const auto key=traveler::key("nova/travel-camp/trail-ties/",camp.owner.data());
    BytesIO raw;bool found=false;
    ties=0;
    if(key.empty() || !w.m_database.readOptional(key,raw,found))return false;
    if(!found)return true;
    if(raw.size()!=1)return false;
    raw.read(&ties,1);
    return (ties&0xf0)==0;
}
bool saveTies(World &w,Zone &zone,const std::vector<Camp> &camps,const Camp &camp,int gained,bool drops) {
    if(!gained)return saveCamps(w,zone,camps,drops);
    return w.m_database.writeAtomically([&] {
        unsigned char ties=0;
        if(!readTies(w,camp,ties))return false;
        if((ties&gained)!=gained) {
            ties|=static_cast<unsigned char>(gained);
            const auto key=traveler::key("nova/travel-camp/trail-ties/",camp.owner.data());
            if(!w.m_database.write(key,reinterpret_cast<const char*>(&ties),1))return false;
        }
        return saveCamps(w,zone,camps,drops);
    });
}
// 2.2.39 camp comforts: a separate optional row per traveller, beside the trail ties, so the v1
// ledger and its fixed camp layout stay exactly as they were. A camp without the row has none.
constexpr int ComfortMagic=0x31464d43; // 'CMF1'
struct Comforts { int magic=ComfortMagic, bits=0, count=0; Item extra[Slots]; };
bool readComforts(World &w,const CampOwnerSeal &owner,Comforts &c) {
    c=Comforts();
    const auto key=traveler::key("nova/travel-camp/comforts/",owner.data());
    BytesIO raw;bool found=false;
    if(key.empty() || !w.m_database.readOptional(key,raw,found))return false;
    if(!found)return true;
    if(raw.size()!=int(sizeof(Comforts)))return false;
    raw.read(&c,int(sizeof(c)));
    bool sound=c.magic==ComfortMagic && c.bits>=0 && c.bits<=7 && c.count>=0 && c.count<=Slots;
    for(const Item &i:c.extra) if(i.spiritCount<0 || i.spiritCount>Item::SpiritCapacity) sound=false;
    if(!sound){c=Comforts();return false;}
    return true;
}
bool writeComforts(World &w,const CampOwnerSeal &owner,const Comforts &c) {
    const auto key=traveler::key("nova/travel-camp/comforts/",owner.data());
    return !key.empty() && w.m_database.write(key,reinterpret_cast<const char*>(&c),int(sizeof(c)));
}
// The comforts on the stations every peer sees: the lantern's crystal steadies it into Alpha's glass
// street lantern, the deep store's overflow goes in a barrel beside it, and the two stations carry
// the bits for the prompts and the fireside rest.
void dressComforts(Zone::ObjectState &o,int role,const Camp &camp,const Comforts &c) {
    if(role==Lamp || role==PetMat) o.occupantId=c.bits;
    if(role==Lamp && (c.bits&ComfortLantern)) o.type=StaticObjectStreetLight;
    if(role==Store || role==Retrieve) o.occupantId=camp.count+c.count;
    if(role==Retrieve && (c.bits&ComfortChest)) o.type=StaticObjectBarrel;
}
bool readPot(World &w,const CampOwnerSeal &owner,stew::Pot &pot) {
    const auto key=traveler::key("nova/travel-camp/stew/v1/",owner.data());
    BytesIO bytes;bool found=false;
    if(key.empty() || !w.m_database.readOptional(key,bytes,found))return false;
    pot=stew::Pot{};
    if(!found)return true;
    if(bytes.size()!=sizeof(pot))return false;
    bytes.read(&pot,sizeof(pot));
    return pot.valid();
}
bool savePot(World &w,const CampOwnerSeal &owner,const stew::Pot &pot) {
    const auto key=traveler::key("nova/travel-camp/stew/v1/",owner.data());
    return pot.valid() && !key.empty() && w.m_database.write(key,reinterpret_cast<const char*>(&pot),sizeof(pot));
}
void showCamp(World &world, Zone &zone, const Camp &camp, ServerUpdates *out)
{
    Comforts comfort;
    if(camp.x<0 || !readComforts(world,camp.owner,comfort)) comfort=Comforts();
    stew::Pot pot;
    const bool havePot=camp.x>=0 && readPot(world,camp.owner,pot);
    unsigned char ties=0;
    zone.m_waitingForCampLedger=camp.x>=0 && !readTies(world,camp,ties);
    if(zone.m_waitingForCampLedger && zone.m_travelCampBase>=0 &&
       zone.m_objects.size()>size_t(zone.m_travelCampBase+Tent)) {
        const auto &before=zone.m_objects[zone.m_travelCampBase+Tent];
        if(isTravelCamp(before) && before.position==station(camp,Tent).position)
            ties=static_cast<unsigned char>(before.occupantId&15);
    }
    zone.m_waitingForCampLedger|=camp.x>=0 && !havePot;
    for (int role=0; role<CampRoles; ++role) {
        auto o = station(camp,role);
        dressComforts(o,role,camp,comfort);
        if(role==Tent)o.occupantId=ties;
        if(role==Kettle)o.occupantId=havePot?pot.display():-1;
        int index = zone.m_travelCampBase+role;
        if (camp.x < 0) {
            o.position = plasma::Vector<3,Fixed>(zone.m_position[0]*256+128,zone.m_position[1]*256+128,-4000);
        } else if (out && (role == FirstBed || role == SecondBed) && index < int(zone.m_objects.size())) {
            const auto &bed=zone.m_objects[index];
            o.occupantId=bed.occupantId;
            if (o.occupantId) o.transitionTime=bed.transitionTime;
        }
        applyStation(world, zone, index, o, out != nullptr);
        if (out) out->objects.emplace_back(plasma::Vector<3,int>(zone.m_position[0],zone.m_position[1],index),o);
    }
}
bool teaHerb(const Item &item) {
    // 2.2.5: the wild heartflowers of grass and snow brew too, so a flower picked on the road
    // has a use at camp besides the life potion.
    return item.category==ItemCategoryMaterial && (item.id==MaterialItemMushroom || item.id==MaterialItemShimmerMushroom ||
           item.id==MaterialItemOnionSlice || item.id==MaterialItemRadishSlice || item.id==omen::PollenMaterial ||
           item.id==MaterialItemHeartflower || item.id==MaterialItemFrozenHeartflower);
}
// Soft enough to line a pet's bed: plant fibre, yarn, a tuft of hair or cobweb silk.
bool softBedding(const Item &item) {
    return item.category==ItemCategoryMaterial && (item.id==MaterialItemFiber || item.id==MaterialItemYarn ||
           item.id==MaterialItemHair || item.id==MaterialItemCobweb);
}
bool accepts(int role,const Item &item,int petRace) {
    switch(role) {
    case Store:return item.category!=0;
    case Kettle:return teaHerb(item) || campSupper(item) ||
        (item.category==ItemCategoryMaterial && angling::caughtSpecies(item.id)>=0);
    case LaunchRack:return item.category==ItemCategoryMaterial && item.id==MaterialItemLog;
    case Keepsake:return item.category==ItemCategoryMaterial;
    case Lamp:return item.category==ItemCategoryMaterial && item.id==MaterialItemCrystal;
    case PetMat:return (item.category==ItemCategoryPetFood && item.id==petRace) || softBedding(item);
    default:return false;
    }
}
bool kettleAccepts(long long state,const Item &item) {
    if(state<0)return false;
    if(campSupper(item))return true;
    if(stew::portions(state))return false;
    if((state&3)!=stew::Pumpkin)return true;
    return item.category==ItemCategoryMaterial && (item.id==MaterialItemOnionSlice || item.id==MaterialItemMushroom);
}
int offering(World &world,const Zone &zone,const Zone::Object &o,const Creature &player,int role,int petRace,bool startPumpkin,
             long long kettleState=0) {
    float closest = 16.f;
    int chosen = -1;
    for (int i=0;i<int(zone.m_items.size());++i) {
        auto &drop = zone.m_items[i];
        if (!drop.item.category || drop.item.spiritCount < 0 || drop.item.spiritCount > Item::SpiritCapacity ||
            drop.dropDay < 0 || drop.hiddenTimeRemaining || drop.flags || !drop.availableTo(player.m_id,player.m_entityData.name)) continue;
        const bool pumpkin=startPumpkin && drop.item.category==ItemCategoryMaterial && drop.item.id==MaterialItemPumpkin;
        if((!pumpkin && !accepts(role,drop.item,petRace)) || Size(drop.position-player.m_entityData.position).squaredLength()>16.f)continue;
        const Point hand=drop.position+Point(0,0,Fixed(.20f));
        if(!world.canTouch(hand,o,4.3f) || !world.interactionLine(player.m_entityData.position,hand,4.5f))continue;
        if(role==Kettle && (!kettleAccepts(kettleState,drop.item) ||
            (drop.reservationMs>0 && drop.spawnKey && stew::label(drop.item))))continue;
        const float d=Size(drop.position-o.position).squaredLength();
        if(d>=16.f)continue;
        if (d<closest) { closest=d; chosen=i; }
    }
    return chosen;
}
struct CampOffer {Zone *zone=nullptr;int slot=-1;};
CampOffer nearestOffering(World &w,const Zone::Object &o,const Creature &p,int role,int pet,bool pumpkin,long long pot) {
    CampOffer found;float best=16.f;
    const int x=toBlock(o.position[0]),y=toBlock(o.position[1]);
    for(int zx=(std::max)(0,x-4)/256;zx<=(x+4)/256;++zx)for(int zy=(std::max)(0,y-4)/256;zy<=(y+4)/256;++zy) {
        auto *zone=w.zone(zx,zy);if(!zone)continue;
        const int slot=offering(w,*zone,o,p,role,pet,pumpkin,pot);
        if(slot<0)continue;
        const float d=Size(zone->m_items[slot].position-o.position).squaredLength();
        if(d<best){found={zone,slot};best=d;}
    }
    return found;
}
bool storeItem(Camp &camp, const Item &item) {
    if (!item.category || camp.count >= Slots || item.spiritCount < 0 || item.spiritCount > Item::SpiritCapacity) return false;
    camp.chest[camp.count++]=item;
    return true;
}
bool takeItem(Camp &camp, Item &item) {
    if (camp.count<=0) return false;
    item=camp.chest[--camp.count];
    camp.chest[camp.count]=Item();
    return true;
}
bool brewTea(const Item &herb, int region, int level, Item &tea) {
    if (!teaHerb(herb) || region<0 || region>=TeaCount) return false;
    tea=Item(); tea.category=ItemCategoryConsumable; tea.id=FirstTea+region; tea.level=level;
    if(herb.id==omen::PollenMaterial)tea.modifier=OrchardCupMark;
    return true;
}
Zone *campDropPlace(World &w,Creature &p,const Zone::Object &station,Point &spot) {
    const auto &at=p.m_entityData.position;
    const int floor=toBlock(at[2]-Fixed(p.m_entityData.appearance.size[2]*.5f+.10f));
    for(const auto &shift:{std::pair<int,int>{0,0},{1,0},{-1,0},{0,1},{0,-1}}) {
        const int x=toBlock(at[0])+shift.first,y=toBlock(at[1])+shift.second;
        if(x<0 || y<0 || x>=BlocksPerWorld || y>=BlocksPerWorld)continue;
        auto *zone=w.zone(x/256,y/256);if(!zone)continue;
        for(int dz:{0,-1,1,-2}) {
            const int h=floor+dz;const auto &bed=w.getBlock(x,y,h,zone);
            if(!bed.isSolid() || bed.blockType()==BlockLeaves || bed.blockType()==BlockTree || bed.blockType()==BlockWet ||
               w.getBlock(x,y,h+1,zone).blockType()!=BlockAir)continue;
            const Point point(Fixed(x)+.5f,Fixed(y)+.5f,Fixed(h+1)+.12f);
            const Point hand=point+Point(0,0,.28f);
            if(w.isBlocked(hand,Size(.4f,.4f,.4f),true) || !w.interactionLine(p.sightPosition(),hand,4.5f) ||
               !w.canTouch(hand,station,5.f))continue;
            spot=point;return zone;
        }
    }
    return nullptr;
}
void release(Zone &zone,const Point &spot,const Zone::ObjectState &o,const Item &item,const Creature &player,int revision,int day) {
    Zone::ZoneItem ground;
    ground.item=item;ground.position=spot;
    ground.rotation=0.f; ground.dropDay=day; ground.reservationMs=15000; ground.reservedId=player.m_id;
    std::memcpy(ground.reservedName,player.m_entityData.name,sizeof(ground.reservedName));
    ground.spawnKey = landHash(unsigned(revision),int(o.position[0]),int(o.position[1]));
    zone.m_items.push_back(ground);
}
void chime(ServerUpdates &out, const Creature &player, float pitch,int voice=SoundMagic02) {
    ServerUpdates::SoundPacket note;
    note.sound=voice; note.position=player.m_entityData.position; note.pitch=pitch; note.volume=.55f;
    out.sounds.push_back(note);
}
// Observe a phrase only after the authority actually applies it to a living animal.
static void heardReed(World &world,const Creature &singer,long long partner,const Creature &animal,
                      float squaredDistance,int formerCalm,size_t formerAggro,long long formerOpponent)
{
    static const wchar_t *survey=_wgetenv(L"NOVA_FIELD_SURVEY");
    if(!survey || !*survey)return;
    static std::ofstream out(std::filesystem::path(std::wstring(survey)+L".reed-calm.tsv"),std::ios::app);
    if(!out)return;
    out.seekp(0,std::ios::end);
    if(out.tellp()==std::streampos(0))out<<"tick_ms\tsim_ms\tseed\tworld\tsinger\tpartner\tmelody\tanimal\trace\tdistance\told_calm_ms\tcalm_ms\told_attention\tattention\told_opponent\topponent\tability\thp\n";
    out<<std::fixed<<std::setprecision(3)<<GetTickCount64()<<'\t'<<world.getClock()<<'\t'<<world.getSeed()<<'\t'
       <<world.getName()<<'\t'<<singer.m_id<<'\t'<<partner<<'\t'<<singer.m_travelMelody<<'\t'<<animal.m_id<<'\t'
       <<int(animal.m_entityData.race)<<'\t'<<std::sqrt(squaredDistance)<<'\t'<<formerCalm<<'\t'<<animal.m_travelCalmMs<<'\t'
       <<formerAggro<<'\t'<<animal.m_aggro.size()<<'\t'<<formerOpponent<<'\t'<<animal.m_opponentId<<'\t'
       <<int(animal.m_entityData.currentAbility)<<'\t'<<animal.m_entityData.hp<<'\n';
    out.flush();
}
bool hearsPhrase(World &w,Creature &listener,Creature &source,float range) {
    return listener.m_entityData.hp>0 && source.m_entityData.hp>0 && !listener.m_awaitingField && !source.m_awaitingField &&
           w.interactionLine(listener.sightPosition(),source.sightPosition(),range);
}
bool playingPhrase(const Creature &c) {
    return c.m_travelHasPlayed && c.m_travelMelody>=0 && c.m_travelMelody<FirstBreath &&
           lifeway::instrument(c.m_entityData.equipment.special)!=lifeway::NoInstrument;
}
void beginPhrase(World &w,Creature &player,ServerUpdates &out,int melody,float pitch) {
    player.m_travelHasPlayed=true;
    player.m_travelSongStart=w.getClock();player.m_travelSongBeat=0;player.m_travelMelody=melody;
    player.m_travelHarmony=1.f;
    journey::Cue cue;cue.actor=player.m_id;cue.worldSeed=w.getSeed();cue.art=ReedGesture;cue.time=1080;
    journey::receive(player,cue,true);out.journeyCues.push_back(cue);
    const int voice=lifeway::voice(lifeway::instrument(player.m_entityData.equipment.special));
    chime(out,player,pitch,voice);
    ecology::soundDeepPhrase(w,player,voice,pitch);
    town_depths::hearLandmark(w,player,lifeway::instrument(player.m_entityData.equipment.special),pitch);
}
int teaRegion(World &world, int x, int y) {
    auto land=landAt(world.m_generationSeed,x,y,world.m_compactSettlements,world.m_livingGeography);
    if (land.biome==Savanna) return 1;
    if (land.biome==DeadLands) return 2;
    if (land.biome==Swamp || land.biome==Mushroom) return 3;
    return 0;
}
} // namespace

int campTeaRegion(World &w, int x, int y) { return teaRegion(w,x,y); }

void prepareCamp(World &w, Zone &zone)
{
    zone.m_travelCampBase=int(zone.m_objects.size());
    zone.m_objects.reserve(zone.m_travelCampBase+CampRoles);
    if (w.m_client) return;
    std::vector<Camp> camps;
    bool absent=false;
    if (readCamps(w,camps,false,&absent)) {
        if (auto *c=placed(camps,zone)) showCamp(w,zone,*c,nullptr);
    } else zone.m_waitingForCampLedger=!absent && w.m_database.isOpen();
    if (w.shownWorld()) weatherHearths(w,zone);
}
void receiveCampObject(World &w, Zone &zone, int index, const Zone::ObjectState &o)
{
    if (isTravelCamp(o) && campRole(o)<CampRoles && index==zone.m_travelCampBase+campRole(o))
        applyStation(w,zone,index,o,true);
}

static bool nearStation(const Creature &a, const Zone::ObjectState &b, float reach)
{
    return plasma::Vector<3,float>(a.m_entityData.position-b.position).squaredLength() <= reach*reach;
}
static int sharedSleep(World &w, Creature &player, Zone *&zone)
{
    if (player.m_entityData.hp<=0 || player.m_entityData.currentAbility!=AbilitySleep) return 0;
    const auto &p=player.m_entityData.position;
    zone=w.zone(int(p[0])/256,int(p[1])/256);
    if (!zone || zone->m_travelCampBase<0 || int(zone->m_objects.size())<zone->m_travelCampBase+CampRoles) return 0;
    auto &a=zone->m_objects[zone->m_travelCampBase+FirstBed];
    auto &b=zone->m_objects[zone->m_travelCampBase+SecondBed];
    if (a.occupantId==b.occupantId || !a.occupantId || !b.occupantId ||
        (a.occupantId!=player.m_id && b.occupantId!=player.m_id)) return 0;
    auto &own=a.occupantId==player.m_id?a:b;
    auto &otherBed=a.occupantId==player.m_id?b:a;
    Creature *other=w.creatureByID(otherBed.occupantId);
    if(!other || other->m_entityData.hostilityType!=HostilityPlayer || other->m_entityData.hp<=0 ||
       other->m_entityData.currentAbility!=AbilitySleep || !nearStation(player,own,4.f) || !nearStation(*other,otherBed,4.f)) return 0;
    // The most recently occupied mat marks the start of this shared rest.
    // Actor ability clocks also include idle travel and unrelated combat.
    return (std::min)(own.transitionTime,otherBed.transitionTime);
}
bool campDream(World &w, Creature &player) {
    Zone *z=nullptr;
    const int time=sharedSleep(w,player,z);
    return time>=1200 && time<=10500;
}
static void dreamScene(const Zone &zone,int time,ServerUpdates &out) {
    using Vec=plasma::Vector<3,float>;
    using Point=plasma::Vector<3,Fixed>;
    const auto hearth=zone.m_objects[zone.m_travelCampBase+Hearth].position;
    const float approach=(std::min)(1.f,time/7200.f);
    for(int side:{-1,1}) {
        const float gait=time<7200?.14f*std::sin(time*.009f):0.f;
        Point base=hearth+Point(side*(4.2f-2.4f*approach),.8f,1.f+std::abs(gait));
        auto mote=[&](float x,float y,float z,float size,bool gold) {
            ServerUpdates::ParticlePacket p; p.type=ParticleGlow;
            p.position=base+Point(-side*x,y,z); p.acceleration=Vec(0,0,.07f); p.size=size;
            p.color=gold?plasma::Vector<4,float>(1,.77f,.38f,.72f):plasma::Vector<4,float>(.56f,.83f,1,.72f);
            p.count=1; p.spread=0; out.particles.push_back(p);
        };
        // Two small foxes follow the crossing songs to the fire, then sit on their haunches.
        mote(0,0,0,.42f,false); mote(.35f,0,.30f,.28f,false);
        mote(.38f,-.12f,.56f,.13f,true); mote(.38f,.12f,.56f,.13f,true);
        mote(.55f,0,.25f,.16f,false); mote(-.44f,0,.12f,.24f,false); mote(-.68f,0,.27f,.13f,true);
        mote(.24f,-.16f,-.29f+gait,.15f,false); mote(-.22f,.16f,-.29f-gait,.15f,false);
        const auto &bed=zone.m_objects[zone.m_travelCampBase+(side<0?FirstBed:SecondBed)];
        const float beat=(time%1600)/1600.f;
        Point song=bed.position+Point(Vec(hearth-bed.position)*beat+Vec(0,0,1.2f+1.7f*std::sin(beat*3.14159f)));
        ServerUpdates::ParticlePacket note; note.type=ParticleGlow; note.position=song;
        note.acceleration=Vec(0,0,.45f); note.size=.17f; note.count=2; note.spread=.1f;
        note.color=plasma::Vector<4,float>(1,.74f,.37f,.86f); out.particles.push_back(note);
    }
}
void launchFromRack(Creature &player) {
    auto &e=player.m_entityData;
    e.currentAbility=AbilityNone;e.velocity[2]=18.f;
    e.setToggles(1<<CreatureToggleGliding,true);
    player.m_fallStartHeight=float(e.position[2]);
    player.m_campLaunchMs=4500;
}
#include "SharedCampDream.inl"

// One unacknowledged pitch per traveler. A world save and its outstanding
// charge commit together. Pending charges survive disconnection or a packed tent.
static bool readRoll(World &w,const Creature &player,camp_roll::Ledger &ledger) {
    auto key=traveler::key("nova/travel-camp/roll/v1/",player.m_legacySeal.data());
    BytesIO data;bool found=false;
    return !key.empty() && w.m_database.readOptional(key,data,found) &&
           (!found || (data.take(ledger) && data.atEnd() && ledger.valid()));
}
static bool writeRoll(World &w,const Creature &player,const camp_roll::Ledger &ledger) {
    auto key=traveler::key("nova/travel-camp/roll/v1/",player.m_legacySeal.data());
    return !key.empty() && ledger.valid() &&
           w.m_database.write(key,reinterpret_cast<const char *>(&ledger),sizeof(ledger));
}
static ServerUpdates::ScarPassage &rollNotice(World &w,const Creature &player,ServerUpdates &out,
                                             camp_roll::Number id,int result) {
    tellCamper(w,out,player,result);
    auto &e=out.scarPassages.back();
    e.depth=id;
    e.discoveries=traveler::stamp(player.m_legacySeal.data());
    return e;
}
void replayCampRoll(World &w,const Creature &player,ServerUpdates &out) {
    camp_roll::Ledger ledger;
    if(readRoll(w,player,ledger) && ledger.pending)rollNotice(w,player,out,ledger.last,CampPitched);
}
void acknowledgeCampRoll(World &w,const Creature &player,const Interaction &a) {
    if(player.m_entityData.hostilityType!=HostilityPlayer || caller(a)!=player.m_legacySeal ||
       a.position[1]!=w.getSeed())return;
    camp_roll::Ledger ledger;
    if(readRoll(w,player,ledger) && ledger.pending && ledger.last==camp_roll::number(a)) {
        ledger.pending=0;
        writeRoll(w,player,ledger);
    }
}
void campTick(World &w, Creature &player, int elapsed, ServerUpdates &out)
{
    if(player.m_reedGestureMs>0)player.m_reedGestureMs=(std::max)(0,player.m_reedGestureMs-elapsed);
    if(player.m_campLaunchMs>0)player.m_campLaunchMs=(std::max)(0,player.m_campLaunchMs-elapsed);
    if(w.m_client || player.m_entityData.hostilityType!=HostilityPlayer)return;
    if(player.m_entityData.hp<=0 || player.m_awaitingField || lifeway::instrument(player.m_entityData.equipment.special)==lifeway::NoInstrument) {
        player.m_travelSongBeat=-1;player.m_travelHasPlayed=false;
    }
    if(player.m_entityData.hp<=0)return;
    const int clock=w.getClock();
    if(clock/2400!=(clock-elapsed)/2400) {
        reopenDreams(w,player,out);
        const auto &p=player.m_entityData.position;
        auto *zone=w.zone(int(p[0])/BlocksPerZone,int(p[1])/BlocksPerZone);
        if(zone && zone->m_waitingForCampLedger) {
            std::vector<Camp> camps;bool absent=false;
            if(readCamps(w,camps,false,&absent)) {
                zone->m_waitingForCampLedger=false;
                if(auto *camp=placed(camps,*zone))showCamp(w,*zone,*camp,&out);
            } else if(absent)zone->m_waitingForCampLedger=false;
        }
    }
    if(clock/350!=(clock-elapsed)/350)clearArrival(w,player,out);
    if (player.m_travelSongBeat>=0) {
        const int beat=(clock-player.m_travelSongStart)/210;
        if (beat>=4) player.m_travelSongBeat=-1;
        else if (beat>player.m_travelSongBeat) {
            static const float scales[][4]={{.75f,.94f,1.12f,.94f},{.8f,1.f,.9f,1.2f},
                {.7f,.84f,.94f,.7f},{.88f,1.05f,.93f,1.18f},{.8f,.9f,1.067f,.8f}};
            chime(out,player,scales[player.m_travelMelody][beat]*player.m_travelHarmony,
                  lifeway::voice(lifeway::instrument(player.m_entityData.equipment.special)));
            player.m_travelSongBeat=beat;
        }
    }
    if (clock/350==(clock-elapsed)/350) return;
    Zone *z=nullptr;
    const int time=sharedSleep(w,player,z);
    if(time<1200) { player.m_finishedCampDreamPartner=0;return; }
    if(time>10500 || z->m_objects[z->m_travelCampBase+FirstBed].occupantId!=player.m_id) return;
    // The shared dream is seen, not scored (2.2.5): the rising four-note chime
    // that played every 1.4 s while two travelers slept is gone. The glowing
    // foxes and the drifting note motes still cross from the mats to the fire.
    dreamScene(*z,time,out);
    if(time<7800) return;
    const auto partner=z->m_objects[z->m_travelCampBase+SecondBed].occupantId;
    if(player.m_finishedCampDreamPartner==partner) return;
    auto *second=w.creatureByID(partner);
    if(second && finishSharedDream(w,*z,player,*second,out)) player.m_finishedCampDreamPartner=partner;
}

void operateCamp(World &w, Creature &player, const Interaction &action, ServerUpdates &out, std::set<Zone *> &changed)
{
    if (w.m_client || !w.m_database.isOpen() || player.m_entityData.hostilityType!=HostilityPlayer ||
        caller(action)==CampOwnerSeal{}) return;
    ServerUpdates::ScarPassage *pitch=nullptr;
    if(action.type==CampPitch) {
        const auto id=camp_roll::number(action);
        camp_roll::Ledger ledger;
        if(action.homeRevision!=camp_roll::Pitch || id<=0 || action.position[1]!=w.getSeed() ||
           caller(action)!=player.m_legacySeal || !readRoll(w,player,ledger))return;
        if(ledger.pending) {
            rollNotice(w,player,out,ledger.last,CampPitched);
            if(id==ledger.last)return;
        }
        // Every refusal releases only this request. The notice is in a list,
        // so later notices cannot invalidate the pointer before the commit.
        pitch=&rollNotice(w,player,out,id,CampDeclined);
        if(!ledger.accepts(id) || !camp_roll::kit(action.item) ||
           action.item!=player.m_entityData.equipment.special)return;
    }
    if(player.m_entityData.hp<=0)return;
    const auto &p=player.m_entityData.position;
    Zone *z=action.type==InteractionUseObject?w.zone(action.position[0],action.position[1]):w.zone(int(p[0])/256,int(p[1])/256);
    if (!z || z->m_travelCampBase<0) return;
    const Item &tool=player.m_entityData.equipment.special;
    std::vector<Camp> camps;
    if (!readCamps(w,camps,true)) return;
    Camp *camp=nullptr;
    for (auto &c:camps) if (c.owner==caller(action)) camp=&c;
    if (action.type==CampPitch || action.type==CampLesson) {
        if ((action.type==CampPitch && !pitch) ||
            (action.type==CampLesson && lifeway::instrument(tool)==lifeway::NoInstrument)) return;
        if (!camp) {
            if (camps.size()>=4096) return;
            camps.emplace_back(); camp=&camps.back(); camp->owner=caller(action);
        }
        if (action.type==CampLesson) {
            for (auto &it:w.m_creatures) {
                auto *singer=it.second;
                if (!singer || singer==&player || singer->m_entityData.hp<=0 ||
                    plasma::Vector<3,float>(singer->m_entityData.position-p).squaredLength()>25.f) continue;
                bool keeper=wardRole(*singer)==Keeper;
                bool musician=singer->m_entityData.hostilityType==HostilityPlayer && playingPhrase(*singer) &&
                    unsigned(w.getClock())-unsigned(singer->m_travelSongStart)<3500u;
                if((!keeper && !musician) || !hearsPhrase(w,player,*singer,5.f))continue;
                int melody=keeper?1+teaRegion(w,int(p[0]),int(p[1])):1+singer->m_travelMelody;
                if (camp->song!=melody) { camp->song=melody; if (!saveCamps(w,*z,camps)) return; }
                beginPhrase(w,player,out,melody-1,.8f);return;
            }
            return;
        }
        if(camp->x>=0) { tellCamper(w,out,player,CampElsewhere);return; }
        if(placed(camps,*z)) { tellCamper(w,out,player,CampNeighbour);return; }
        if(camp->revision>=0xfffff)return;
        if(!choosePitch(w,*z,*camp,player)) { tellCamper(w,out,player,CampGround);return; }
        camp->region=teaRegion(w,camp->x,camp->y);
        rekindleHearth(w,camp->x+props[Hearth].x,camp->y+props[Hearth].y);
        const auto tent=station(*camp,Tent);
        const int x=int(tent.position[0]),y=int(tent.position[1]),floor=int(tent.position[2])-1;
        const auto ground=w.getBlock(x,y,floor,z).blockType();
        int gained=ground==BlockSnow?Snowshoes:0;
        if(ground==BlockSand && floor>2 && w.terrainTemperature(x,y,z)>.75f &&
           w.terrainHumidity(x,y,z)<.2f) gained|=ShadeCloth;
        const auto *guide=player.m_paidGuildCompanion?w.creatureByID(player.m_paidGuildCompanion):nullptr;
        if(guide && guide->m_entityData.ownerId==player.m_id && guide->m_entityData.hp>0 &&
           Size(guide->m_entityData.position-player.m_entityData.position).squaredLength()<=18.f*18.f)
            gained|=GuidePennant;
        ++camp->revision;
        const camp_roll::Ledger pending{pitch->depth,1};
        if (w.m_database.writeAtomically([&] {
            return writeRoll(w,player,pending) && saveTies(w,*z,camps,*camp,gained,false);
        })) {
            pitch->reply=CampPitched;
            showCamp(w,*z,*camp,&out);
        }
        return;
    }
    if (action.type==CampPlay) {
        if (lifeway::instrument(tool)==lifeway::NoInstrument ||
            (player.m_travelHasPlayed && w.getClock()-player.m_travelSongStart<1600)) return;
        // A freshly carved pipe has a plain call. A keeper teaches a regional
        // melody that can calm an animal or be passed to another traveler.
        if(!camp || !camp->song) {beginPhrase(w,player,out,FirstBreath,.8f);return;}
        bool duet=false;
        long long partner=0;
        int joined=0;
        const Creature *lead=nullptr;
        for (auto &it:w.m_creatures) {
            Creature *other=it.second;
            if (!other || other==&player || other->m_entityData.hostilityType!=HostilityPlayer ||
                !playingPhrase(*other) || unsigned(w.getClock())-unsigned(other->m_travelSongStart)>1400u)continue;
            if(hearsPhrase(w,player,*other,10.f)) {
                duet=true;++joined;
                if(!lead || unsigned(w.getClock())-unsigned(other->m_travelSongStart)>unsigned(w.getClock())-unsigned(lead->m_travelSongStart) ||
                   (other->m_travelSongStart==lead->m_travelSongStart && other->m_id<lead->m_id))lead=other;
            }
        }
        // Joining someone who is already playing takes up their tune on the
        // next beat, a third or fifth above or a fourth below, so the pipes
        // sound as one phrase instead of two overlapping calls.
        static constexpr float intervals[]={1.25f,1.5f,.75f};
        if(lead)partner=lead->m_id;
        const float harmony=lead?intervals[(std::min)(joined,3)-1]:1.f;
        const int melody=lead && lead->m_travelMelody>=0 && lead->m_travelMelody<FirstBreath?lead->m_travelMelody:camp->song-1;
        beginPhrase(w,player,out,melody,duet?.8f*harmony:.8f);
        player.m_travelHarmony=harmony;
        if(lead) {
            const int since=w.getClock()-lead->m_travelSongStart;
            if(since>=0 && since<840)player.m_travelSongStart=lead->m_travelSongStart+(since+209)/210*210;
        }
        // Three or more players fill the meadow farther and hold it longer.
        const float calmReach=joined>=2?400.f:duet?225.f:64.f;
        const int calmMs=joined>=2?14000:duet?10000:5000;
        for (auto &it:w.m_creatures) {
            Creature *animal=it.second;
            if (!animal || animal->m_entityData.hostilityType!=HostilityEnemy || animal->isBoss() ||
                animal->m_entityData.hp<=0 || (!isPet(animal->m_entityData.race) && !animal->isPeaceful())) continue;
            const float squaredDistance=plasma::Vector<3,float>(animal->m_entityData.position-p).squaredLength();
            if(squaredDistance>calmReach || !hearsPhrase(w,*animal,player,std::sqrt(calmReach)))continue;
            const int formerCalm=animal->m_travelCalmMs;
            const auto formerAggro=animal->m_aggro.size();
            const auto formerOpponent=animal->m_opponentId;
            animal->m_travelCalmMs=calmMs; animal->m_aggro.clear(); animal->m_opponentId=0;
            heardReed(w,player,partner,*animal,squaredDistance,formerCalm,formerAggro,formerOpponent);
        }
        return;
    }
    if (action.position[0]!=z->m_position[0] || action.position[1]!=z->m_position[1]) return;
    const int index=action.position[2];
    if (index<z->m_travelCampBase || index>=int(z->m_objects.size())) return;
    auto &object=z->m_objects[index];
    Camp *host=placed(camps,*z);
    // The traveler touches the visible canvas or worktop from the same side as the reticle.
    if (!host || !isTravelCamp(object) || !w.canTouch(player.sightPosition(),object,5.f) || host->revision!=action.homeRevision ||
        host->revision>=0xfffff) return;
    const int role=campRole(object);
    if(role==LaunchRack && host->upgrade) {
        if(!campTool(tool,SpecialItemHangGlider)) { tellCamper(w,out,player,CampWings);return; }
        if(player.m_campLaunchMs>0 || !(player.m_entityData.flags&(1<<CreatureFlagOnGround)))return;
        launchFromRack(player);tellCamper(w,out,player,CampLift);
        ServerUpdates::SoundPacket lift;lift.sound=SoundSwingSlow;lift.volume=.6f;lift.pitch=.78f;
        lift.position=player.m_entityData.position;out.sounds.push_back(lift);
        return;
    }
    if (role!=Kettle && role!=PetMat && host!=camp) return;
    // 2.2.39: the camp's comforts (made once, kept by the traveller between pitches).
    Comforts comfort;
    const bool comfortRead=readComforts(w,host->owner,comfort);
    if(!comfortRead) comfort=Comforts();
    bool comfortChanged=false;
    int comfortNotice=0;
    if(role==Lamp && (!comfortRead || (comfort.bits&ComfortLantern))) return;
    stew::Pot pot;
    const bool havePot=role==Kettle && readPot(w,host->owner,pot);
    if(role==Kettle && !havePot)return;
    const auto now=stew::clock(w.m_day,w.m_time);
    const bool serving=havePot && stew::ready(pot.display(),now);
    bool potChanged=false;
    const auto supply=serving?CampOffer{}:nearestOffering(w,object,player,role,player.m_entityData.equipment.pet.id,havePot && pot.recipe==stew::Empty,pot.display());
    Zone *supplyZone=supply.zone?supply.zone:z;
    const int offered=supply.slot;
    const bool needsOffer=role==Store || role==Kettle || role==PetMat || role==Lamp ||
        (role==LaunchRack && !host->upgrade) || (role==Keepsake && !host->souvenir.category);
    if(needsOffer && offered<0 && !serving) {
        const int notice=havePot && pot.recipe==stew::Pumpkin?CampSeasonPot:havePot && pot.portions?CampSimmerPot:CampWrongOffer;
        tellCamper(w,out,player,notice,role);return;
    }
    Item item,packed;
    if (offered>=0) item=supplyZone->m_items[offered].item;
    bool consume=false, picnic=false, petCare=false;
    Remains struck;
    switch(role) {
    case Tent:
        if (z->m_objects[z->m_travelCampBase+FirstBed].occupantId ||
            z->m_objects[z->m_travelCampBase+SecondBed].occupantId) return;
        struck={host->x+props[Hearth].x,host->y+props[Hearth].y,host->elevation[Hearth]-1,w.m_day};
        host->x=host->y=-1; break;
    case Store:
        if (storeItem(*host,item)) { consume=true; break; }
        if (!comfortRead) return;
        // A full crate: a log laid by it deepens the store (a barrel for six more), once.
        if ((comfort.bits&ComfortChest) && comfort.count<Slots && item.category &&
            item.spiritCount>=0 && item.spiritCount<=Item::SpiritCapacity) {
            comfort.extra[comfort.count++]=item; consume=true; comfortChanged=true; break;
        }
        if (!(comfort.bits&ComfortChest) && item.category==ItemCategoryMaterial && item.id==MaterialItemLog) {
            comfort.bits|=ComfortChest; consume=true; comfortChanged=true; comfortNotice=CampChest; break;
        }
        tellCamper(w,out,player,CampFull,(comfort.bits&ComfortChest)?Retrieve:Store);
        return;
    case Retrieve:
        if (comfortRead && comfort.count>0) {
            item=comfort.extra[--comfort.count]; comfort.extra[comfort.count]=Item(); comfortChanged=true;
        } else if (!takeItem(*host,item)) return;
        packed=item;break;
    case Lamp:
        if (item.category!=ItemCategoryMaterial || item.id!=MaterialItemCrystal) return;
        comfort.bits|=ComfortLantern; consume=true; comfortChanged=true; comfortNotice=CampLantern; break;
    case Keepsake:
        if (host->souvenir.category) {
            packed=host->souvenir;host->souvenir=Item();
        } else {
            if (item.category!=ItemCategoryMaterial) return;
            host->souvenir=item; host->souvenirRegion=host->region; consume=true;
        }
        break;
    case LaunchRack:
        if (host->upgrade || item.category!=ItemCategoryMaterial || item.id!=MaterialItemLog) return;
        host->upgrade=1; consume=true; break;
    case Kettle: {
        if(serving) {
            Item bowl;bowl.category=ItemCategoryConsumable;bowl.id=ConsumableGinsengSoup;
            bowl.level=static_cast<short>(pot.level);bowl.modifier=stew::BowlMark+pot.recipe;
            packed=bowl;
            if(--pot.portions==0)pot=stew::Pot{};
            potChanged=true;break;
        }
        if(havePot && item.category==ItemCategoryMaterial) {
            if(pot.recipe==stew::Empty && item.id==MaterialItemPumpkin) {
                pot.recipe=stew::Pumpkin;consume=true;potChanged=true;break;
            }
            if(pot.recipe==stew::Pumpkin && (item.id==MaterialItemOnionSlice || item.id==MaterialItemMushroom)) {
                pot.recipe=item.id==MaterialItemOnionSlice?stew::Onion:stew::Mushroom;
                pot.level=(std::max)(1,int(player.m_entityData.level));pot.portions=2;pot.started=now;
                consume=true;potChanged=true;break;
            }
        }
        Item tea;
        if (brewTea(item,host->region,player.m_entityData.level,tea)) {
            packed=tea;
        } else if(item.category==ItemCategoryMaterial && angling::caughtSpecies(item.id)>=0) {
            Item supper;
            supper.category=ItemCategoryConsumable;
            supper.id=angling::FirstDish+angling::caughtSpecies(item.id);
            supper.level=std::max<short>(1,player.m_entityData.level);
            packed=supper;
        } else if (campSupper(item)) {
            picnic=true;
        } else return;
        consume=true; break;
    }
    case PetMat: {
        if (softBedding(item)) {
            if (!comfortRead || (comfort.bits&ComfortBedding)) return;
            comfort.bits|=ComfortBedding; consume=true; comfortChanged=true; comfortNotice=CampBedding; break;
        }
        Creature *pet=w.creatureByID(player.m_companionId);
        if (!pet || pet->m_entityData.ownerId!=player.m_id || pet->m_entityData.hp<=0 || !nearStation(*pet,object,5.f) ||
            pet->m_entityData.hp>=pet->maxHP() || !w.canTouch(pet->sightPosition(),object,6.f) ||
            item.category!=ItemCategoryPetFood || item.id!=pet->m_entityData.race) return;
        consume=true; petCare=true; break;
    }
    default: return;
    }
    Point dropPoint;Zone *destination=packed.category?campDropPlace(w,player,object,dropPoint):nullptr;
    if(packed.category && !destination)return;
    struct GroundBefore {std::vector<Zone::ZoneItem> items;bool dirty;};
    std::map<Zone*,GroundBefore> before;
    for(auto *touched:{z,consume?supplyZone:nullptr,destination})if(touched && !before.count(touched)) {
        before.emplace(touched,GroundBefore{touched->m_items,touched->m_modified});touched->m_modified=true;
    }
    if(consume)supplyZone->m_items.erase(supplyZone->m_items.begin()+offered);
    if(destination)release(*destination,dropPoint,object,packed,player,host->revision+1,w.m_day);
    ++host->revision;
    // The spare lead is the feeder's own trail tie, even at a friend's pet mat.
    // Ties are keyed only by owner, so a traveler without a camp still keeps it.
    Camp feeder; feeder.owner=caller(action);
    const Camp &tied=camp?*camp:feeder;
    const bool saved=w.m_database.writeAtomically([&] {
        for(const auto &entry:before)if(entry.first!=z && !w.saveZone(entry.first))return false;
        return potChanged ?
        w.m_database.writeAtomically([&]{return savePot(w,host->owner,pot) && saveCamps(w,*z,camps,true);}) :
        comfortChanged ?
        w.m_database.writeAtomically([&]{ return writeComforts(w,host->owner,comfort) && saveCamps(w,*z,camps,true); }) :
        saveTies(w,*z,camps,petCare?tied:*host,petCare?SpareLead:0,true);
    });
    if(!saved) {
        for(auto &entry:before){entry.first->m_items.swap(entry.second.items);entry.first->m_modified=entry.second.dirty;}
        return;
    }
    for(const auto &entry:before)changed.insert(entry.first);
    showCamp(w,*z,*host,&out);
    if(comfortNotice) {
        tellCamper(w,out,player,comfortNotice,role);
        chime(out,player,comfortNotice==CampLantern?1.26f:comfortNotice==CampBedding?.84f:1.f);
    }
    if(struck.day>=0)rememberHearth(w,struck,out);
    if(role==Kettle) {
        ServerUpdates::SoundPacket pour;
        pour.sound=serving?field_sound::Bowl:field_sound::Ladle;pour.position=object.position;
        pour.volume=.30f;pour.pitch=serving?.96f:potChanged?.83f:picnic?.89f:1.10f;
        out.sounds.push_back(pour);
        for(int i=0;i<3;++i) {
            ServerUpdates::ParticlePacket steam;
            steam.type=ParticleLeaf; // world-lit, free to rise without debris gravity
            steam.position=object.position+Point(-.15f+.10f*i,0.f,.84f+.10f*i);
            steam.acceleration={.05f,.03f,.62f};steam.color={.69f,.74f,.71f,.58f};
            steam.size=.085f+.025f*i;steam.count=2;steam.spread=.10f;
            out.particles.push_back(steam);
        }
    }
    if(petCare) {
        auto *pet=w.creatureByID(player.m_companionId);
        if(pet && pet->m_entityData.ownerId==player.m_id) {
            BuffPacket cue{};cue.sourceId=player.m_id;cue.targetId=pet->m_id;
            cue.buff.sourceId=player.m_id;cue.buff.type=EatingAtMat;cue.buff.timeRemaining=MatMealMs;
            pet->setBuff(cue.buff);out.buffs.push_back(cue);
            ServerUpdates::SoundPacket bowl;
            bowl.sound=field_sound::Bowl;bowl.position=object.position;bowl.volume=.33f;
            out.sounds.push_back(bowl);
        }
    }
    if (picnic || petCare) {
        for (auto &it:w.m_creatures) {
            auto *guest=it.second;
            if (!guest || (petCare ? guest->m_id!=player.m_companionId :
                (guest->m_entityData.hostilityType!=HostilityPlayer && guest->m_entityData.hostilityType!=HostilityPet)) ||
                guest->m_entityData.hp<=0 || !nearStation(*guest,object,6.f) || !w.canTouch(guest->sightPosition(),object,7.f)) continue;
            // Sharing a real dish includes healthy companions and visiting parties.
            if (picnic && guest->m_entityData.hostilityType==HostilityPlayer) {
                auto *pet=w.creatureByID(guest->m_companionId);
                const auto &gear=guest->m_entityData.equipment.pet;
                if (pet && pet->m_entityData.hostilityType==HostilityPet && pet->m_entityData.hp>0 &&
                    pet->m_entityData.ownerId==guest->m_id && nearStation(*pet,object,6.f) &&
                    gear.category==ItemCategoryPet && gear.id==pet->m_entityData.race && w.canTouch(pet->sightPosition(),object,7.f)) {
                    ServerUpdates::ScarPassage serving{};
                    serving.player=guest->m_id; serving.worldSeed=w.getSeed(); serving.reply=CampSupper;
                    serving.depth=pet->m_id; serving.deepest=gear.id; serving.layer=item.id;
                    serving.position=pet->m_entityData.position; serving.anchor=w.m_day;
                    out.scarPassages.push_back(serving);
                }
            }
            if (guest->m_entityData.hp>=guest->maxHP()) continue;
            HitPacket heal; heal.attackerId=player.m_id; heal.targetId=guest->m_id; heal.position=guest->m_entityData.position;
            heal.damage=-guest->maxHP()*(petCare?.25f:.12f); w.applyHit(heal,&out,&changed);
        }
        chime(out,player,1.f);
    }
}
// 2.2.39: townsfolk teach their own tune after a good set (Lifeways.cpp); the same ledger field a
// keeper's lesson writes, so the pipe's phrase and star vaults hear the new tune from now on.
bool learnTune(World &w, Creature &player, const Interaction &action, int melody, ServerUpdates &out)
{
    if (w.m_client || !w.m_database.isOpen() || player.m_entityData.hp<=0 || caller(action)==CampOwnerSeal{} ||
        melody<0 || melody>=FirstBreath) return false;
    const auto &p=player.m_entityData.position;
    Zone *z=w.zone(int(p[0])/256,int(p[1])/256);
    if (!z) return false;
    std::vector<Camp> camps;
    if (!readCamps(w,camps,true)) return false;
    Camp *camp=nullptr;
    for (auto &c:camps) if (c.owner==caller(action)) camp=&c;
    if (!camp) {
        if (camps.size()>=4096) return false;
        camps.emplace_back(); camp=&camps.back(); camp->owner=caller(action);
    }
    if (camp->song!=melody+1) { camp->song=melody+1; if (!saveCamps(w,*z,camps)) return false; }
    beginPhrase(w,player,out,melody,.8f);
    return true;
}

bool campGroundAtAim(World &w,const Creature &player,const Point &camera,const Size &direction) {
    const auto &e=player.m_entityData;
    if (direction[2]>-.22f) return false;
    auto *zone=w.zone(int(e.position[0])/BlocksPerZone,int(e.position[1])/BlocksPerZone);
    if (!zone) return false;
    const int where=zone->m_travelCampBase+Hearth;
    if (zone->m_travelCampBase>=0 && where<int(zone->m_objects.size())) {
        const auto &fire=zone->m_objects[where];
        if (isTravelCamp(fire) && fire.position[2]>Fixed(-3000)) return false;
    }
    const float reach=std::sqrt(Size(e.position-camera).squaredLength())+7.f;
    const float hit=w.rayLength(camera,direction,reach,false,true);
    if (hit<0.f || hit>=reach) return false;
    const auto at=camera+Point(direction*(hit+.06f));
    const Size fromFeet=Size(at-e.position)+Size(0,0,e.appearance.size[2]*.5f);
    if (fromFeet[0]*fromFeet[0]+fromFeet[1]*fromFeet[1]>42.25f || std::abs(fromFeet[2])>1.5f) return false;
    const int x=int(at[0]),y=int(at[1]),z=int(at[2]);
    if (!w.getBlock(x,y,z,nullptr).isSolid() || w.getBlock(x,y,z+1,nullptr).blockType()!=BlockAir) return false;
    Camp preview;
    return choosePitch(w,*zone,preview,player);
}

#ifndef CUBE_SERVER
const wchar_t *campNoticeLine(int reply,int role) {
    switch(reply) {
    case CampGround:return L"The tent needs dry footing and a clear path around the fire.";
    case CampElsewhere:return L"My tent is already pitched. I'll pack it before we move.";
    case CampNeighbour:return L"Someone else has pitched here. We'll find a clearing farther along.";
    case CampWings:return L"I need my hang glider in the harness.";
    case CampFull:return role==Retrieve?L"The crate and the barrel are both full.":L"The crate is full. A log laid beside it would make room for more.";
    case CampLantern:return L"The crystal catches the flame. The lantern burns steady now.";
    case CampBedding:return L"A soft bed under the shelter. That will be warm on cold nights.";
    case CampChest:return L"A barrel beside the crate. Room for six more things.";
    case CampSeasonPot:return L"The pumpkin is soft. An onion slice or a woodland mushroom will finish it.";
    case CampSimmerPot:return L"The pot has just come to the boil. Give it another moment.";
    case CampWrongOffer:
        if(role==Kettle)return L"Set down a pumpkin to start a stew for two. The kettle takes fish, tea herbs and cooked dishes for the fire, too.";
        if(role==LaunchRack)return L"I need to lay a log beside the trestle.";
        if(role==PetMat)return L"My companion needs its own food here by the mat. Something soft would make it a bed.";
        if(role==Lamp)return L"A clear crystal hung in the lantern would steady its flame.";
        if(role==Keepsake)return L"I can leave a little piece of the road here.";
        return L"I'll set the item down by the crate.";
    default:return L"";
    }
}
// 2.2.222 (AGENTS.md): the reticle offers one short verb and the key. 2.2.223 (the player: no option card
// on objects): the key does that one thing at once; the host takes the nearest fitting item set down
// by the station, and says what it wants if there is none (campNoticeLine).
const wchar_t *campPrompt(const Zone::ObjectState &o,long long worldSeconds) {
    (void)worldSeconds;
    switch(campRole(o)) {
    case Tent: return L"Pack up";
    case FirstBed: case SecondBed: return L"Rest";
    case Hearth: case Kettle: return L"Cook";
    case Lamp: return L"Light";
    case Store: return L"Stow";
    case Retrieve: return L"Unpack";
    case Keepsake: { Item shown; return campSpecimen(o,shown) ? L"Take" : L"Set out"; }
    case PetMat: return L"Feed";
    case LaunchRack: return o.occupantId ? L"Launch" : L"Load";
    default: return L"Interact";
    }
}
#endif
} }

