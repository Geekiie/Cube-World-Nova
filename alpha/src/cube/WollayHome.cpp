#include "cube/WollayHome.h"
#include "cube/CottageCard.h"
#include "cube/Creature.h"
#include "cube/RaceIds.h"
#include "cube/ServerUpdates.h"
#include "cube/Serializer.h"
#include "cube/World.h"
#include <algorithm>
#include <array>
#include <bitset>
#include <cstdint>
#include <cstring>
#ifndef CUBE_SERVER
#include "cube/GameController.h"
#include <random>
#endif

namespace cube { namespace wollay {
namespace {
const char *const houseKey = "nova/wollay-home/v1";
constexpr int capacity = 24;
using Color = plasma::Vector<3,unsigned char>;
using Proof = std::array<unsigned char,16>;
struct Cottage {
    uint32_t format = 0x4e480001;
    Proof owner{};
    int revision = 0, tier = 0, count = 0;
    Item stored[capacity], trophy, pet;
};
bool load(World &world, Cottage &house)
{
    BytesIO bytes;
    bool found = false;
    if (!world.m_database.readOptional(houseKey, bytes, found)) return false;
    if (!found) return true;
    if (bytes.size() != sizeof(Cottage)) return false;
    bytes.read(&house, sizeof(house));
    if (house.owner == Proof{} || house.pet.spiritCount < 0 || house.trophy.spiritCount < 0 || house.trophy.spiritCount > Item::SpiritCapacity ||
        house.pet.spiritCount > Item::SpiritCapacity) return false;
    for (int i=0; i<house.count && i<capacity; ++i)
        if (!house.stored[i].category || house.stored[i].spiritCount < 0 || house.stored[i].spiritCount > Item::SpiritCapacity) return false;
    return house.format == 0x4e480001 && house.count >= 0 && house.count <= capacity &&
           house.tier >= 1 && house.tier <= 2 && house.revision > 0 && house.revision <= 0xffffff;
}
Proof proof(const Interaction &action)
{
    Proof result{};
    std::memcpy(result.data(),action.homeOwner,result.size());
    return result;
}
void furnish(Zone &zone,const Cottage &house,ServerUpdates *updates)
{
    for (size_t i=0;i<zone.m_objects.size();++i) {
        Zone::Object &o=zone.m_objects[i];
        if (!isHome(o)) continue;
        int role = homeRole(o);
        int display = role == Berth && house.pet.category ? house.pet.id :
                      role == Trophy && house.trophy.category ? house.trophy.material :
                      (role == Deposit || role == Withdraw) ? house.count : 0;
        o.unused38=0x484f0000 | (house.tier << 8) | role;
        const bool onStand=(role==Berth && house.pet.category) || (role==Trophy && house.trophy.category);
        o.occupantId=(static_cast<long long>(house.revision)<<16) | (onStand?0x100:0) | display;
        if (updates) updates->objects.emplace_back(
            plasma::Vector<3,int>(zone.m_position[0],zone.m_position[1],int(i)),o);
    }
}
Zone::Object *deed(Zone &zone)
{
    for (auto &o:zone.m_objects) if (isHome(o) && homeRole(o)==Deed) return &o;
    return nullptr;
}
// A new claim fits out the original five furniture positions. On return the
// zone journal is already applied. Preserve its cells, including an owner's
// later walls, floor and alterations, when reconstructing the unsaved shell.
void cottageShape(World &w,Zone &zone,const Zone::Object &marker,int tier,int previousTier,ServerUpdates *updates)
{
    const int cx=int(marker.position[0]), cy=int(marker.position[1])+10, floor=int(marker.position[2])-1;
    constexpr int width=27,depth=15,height=16;
    const int right=tier==2 ? 19 : 7;
    std::bitset<width*depth*height> worked;
    auto index=[](int x,int y,int z){return (z*15+y+7)*27+x+7;};
    if (previousTier>0) for(const auto &change:zone.m_blockChanges) {
        const int x=change.position[0]-cx,y=change.position[1]-cy,z=change.position[2]-floor;
        if(x>=-7 && x<=right && y>=-7 && y<=7 && z>=0 && z<height)
            worked.set(index(x,y,z));
    }
    const Color frame(102,68,44), oak(133,95,62), oakShade(123,86,57), stone(138,139,130),
        brick(147,100,74),brickShade(130,88,69),plaster(221,205,164),lime(231,216,178),
        slate(75,91,118),slateShade(67,81,106),soot(71,64,57),air(0,0,0);
    auto set = [&](int x,int y,int z,const Color &color,int type) {
        const int dx=x-cx,dy=y-cy,dz=z-floor;
        const bool connectingDoor=previousTier==1 && tier==2 && dx==7 && magnitude(dy)<=2 && dz>=1 && dz<=5;
        if(worked.test(index(dx,dy,dz)) && !connectingDoor)return;
        const Block &old=w.getBlock(x,y,z,&zone);
        if(old.blockType()==type && (type==BlockAir || old.color==color))return;
        Zone::CubeChange edit;
        edit.block=Block(color,static_cast<unsigned char>(type));
        edit.position={x,y,z};edit.day=-1;
        w.setBlock(x,y,z,edit.block,&zone);
        zone.recordBlock(edit);
        if(updates)updates->blocks.push_back(edit);
    };
    for(int dx=-7;dx<=right;++dx) for(int dy=-7;dy<=7;++dy) {
        const bool side=dx==-7 || dx==right;
        const bool wall=side || magnitude(dy)==7;
        const bool doorway=dy==-7 && magnitude(dx)<=2;
        const bool window=(dy==7 && (magnitude(dx+1)<=1 || (tier==2 && magnitude(dx-12)<=1))) ||
            (side && magnitude(dy)<=1) || (dy==-7 && (dx==-5 || dx==5 || (tier==2 && dx>=12 && dx<=14)));
        const bool jamb=side || dx==7 || dx==-3 || dx==3 || (tier==2 && dx==15);
        const bool chimney=dx>=-6 && dx<=-4 && dy>=5 && dy<=6;
        const int roof=8+(7-magnitude(dy))/2;
        const int top=chimney ? 13 : roof;
        const int x=cx+dx,y=cy+dy;
        const bool entry=magnitude(dx)<=2 && dy<=-3;
        set(x,y,floor,entry ? stone : ((dy+7)%3==1 ? oakShade : oak),BlockBuilding);
        for(int dz=1;dz<=top;++dz) {
            Color c=air;int type=BlockAir;
            if (chimney) {
                type=BlockBuilding;c=((dz+(dx+7)/2)&1)?brick:brickShade;
                if(dy==5 && dx==HearthX && dz==HearthHeight)c=cottageEmbers();
                else if(dy==5 && dx==HearthX && dz==3){c=air;type=BlockAir;}
                if(dz>=6 && dx!=HearthX && dy!=6){c=air;type=BlockAir;}
                if(dz==13)c=soot;
            } else if(dz==roof) {
                type=BlockBuilding;c=((dx+dy+24)%5==0)?slateShade:slate;
            } else if(wall && (!doorway || dz>5)) {
                if(!window || dz<=2 || dz>=6) {
                    type=BlockBuilding;
                    c=dz==1?stone:(dz==2 || dz==6 || jamb ? frame : ((dx+dy+30)%7==0 ? lime : plaster));
                }
            } else if(dz==roof-1 && (dx==-3 || dx==3 || (tier==2 && dx==13))) {
                type=BlockBuilding;c=frame;
            } else if(dy==6 && dx>=0 && dx<=4 && (dz==3 || (dz<3 && (dx==0 || dx==4)))) {
                type=BlockBuilding;c=dz==3 ? oak : frame;
            } else if(tier==2 && dy==6 && dx>=10 && dx<=14 && (dz==6 || (dz==5 && (dx==10 || dx==14)))) {
                type=BlockBuilding;c=oak;
            }
            set(x,y,floor+dz,c,type);
        }
    }
}
float offerDistance(World &w,const Zone::Object &o,const Zone::ZoneItem &drop,int category,int id) {
    if(drop.dropDay<0 || drop.hiddenTimeRemaining || drop.flags || drop.reservationMs>0 || !drop.item.category ||
       drop.item.spiritCount<0 || drop.item.spiritCount>Item::SpiritCapacity || (category && drop.item.category!=category) ||
       (id>=0 && drop.item.id!=id))return 25.f;
    using Point=plasma::Vector<3,Fixed>;
    const float d=plasma::Vector<3,float>(drop.position-o.position).squaredLength();
    return d<25.f && w.interactionLine(o.position+Point(0,0,1.f),drop.position+Point(0,0,.18f),6.f,&o)?d:25.f;
}
int closest(World &world,const Zone &zone,const Zone::Object &o,int category,int id,int *available=nullptr) {
    int nearest=-1;float best=25.f;
    for(int i=0;i<int(zone.m_items.size());++i) {
        const float d=offerDistance(world,o,zone.m_items[i],category,id);if(d>=25.f)continue;
        if(available)++*available;
        if(d<best){best=d;nearest=i;}
    }
    return nearest;
}
void readCard(World &w,const Zone &z,const Zone::Object &o,const Creature &p,const Interaction &a,ServerUpdates &out)
{
    Cottage h;
    const bool read=load(w,h);
    ServerUpdates::ScarPassage e{};
    e.reply=cottage_card::Page;e.player=p.m_id;e.worldSeed=w.getSeed();e.position=o.position;e.discoveries=a.pickupKey;
    e.move=homeRole(o);e.layer=h.tier;e.depth=h.revision;e.deepest=h.count;
    e.archiveDone=!read?cottage_card::Unavailable:(!h.tier || h.owner==proof(a))?cottage_card::Keeper:cottage_card::Guest;
    if(e.archiveDone==cottage_card::Keeper) {
        int n=0;
        if(e.move==Deed && h.tier==1)closest(w,z,o,ItemCategoryMaterial,MaterialItemLog,&n);
        if(e.move==Deposit && h.tier && h.count<capacity)closest(w,z,o,0,-1,&n);
        if(e.move==Trophy || e.move==Berth) {
            const bool pet=e.move==Berth;
            if((pet?h.pet:h.trophy).category)n=-1;
            else if(h.tier==2)closest(w,z,o,pet?ItemCategoryPet:ItemCategoryMaterial,pet?-1:MaterialItemSpirit,&n);
        }
        e.anchor=n;
    }
    // 2.2.223: the page alone; the furnishing is used at once on the traveler's side (CottageCardView.inl).
    out.scarPassages.push_back(e);
}
bool receive(World &world,Zone &zone,const Zone::Object &o,int category,int id,Item &item)
{
    const int index=closest(world,zone,o,category,id);
    if (index<0) return false;
    item=zone.m_items[index].item;
    zone.m_items.erase(zone.m_items.begin()+index);
    return true;
}
void deliver(Zone &zone,const Zone::Object &o,const Item &item,int revision)
{
    Zone::ZoneItem release;
    release.item=item;
    release.flags=HomeDeliveryFlag;
    release.position=o.position;
    release.position[1]=release.position[1]-2.f;
    // The vanilla rotation field is also echoed by the owner's pickup interaction.
    release.rotation=float(revision);
    zone.m_items.push_back(release);
}
bool change(World &world,Zone &zone,const Zone::Object &o,Cottage &h,const Proof &owner)
{
    switch(homeRole(o)) {
    case Deed:
        if (!h.tier) { h.owner=owner; h.tier=1; return true; }
        if (h.tier==1) {
            Item log;
            for(int i=0;i<3;++i)
                if (!receive(world,zone,o,ItemCategoryMaterial,MaterialItemLog,log)) return false;
            h.tier=2;
            return true;
        }
        break;
    case Deposit:
        if (h.tier && h.count<capacity && receive(world,zone,o,0,-1,h.stored[h.count])) {
            ++h.count;
            return true;
        }
        break;
    case Withdraw:
        if (h.tier && h.count) {
            deliver(zone,o,h.stored[h.count-1],h.revision+1);
            h.stored[--h.count]=Item();
            return true;
        }
        break;
    case Trophy:
    case Berth: {
        if (h.tier!=2) break;
        const bool isPet=homeRole(o)==Berth;
        Item &display=isPet ? h.pet : h.trophy;
        if (display.category) {
            deliver(zone,o,display,h.revision+1);
            display=Item();
            return true;
        }
        return receive(world,zone,o,isPet ? ItemCategoryPet : ItemCategoryMaterial,
                       isPet ? -1 : MaterialItemSpirit,display);
    }}
    return false;
}
}

void installHome(World &world,Zone &zone,const Region::Record &record)
{
    const TownPlan p=townPlan(record.seed,int(record.center[0]),int(record.center[1]),record.radius);
    if (record.kind!=Region::Record::SceneryCity || !startingCapital(p)) return;
    int x=homeX(p), y=homeY(p);
    if (zone.m_position[0]!=x/256 || zone.m_position[1]!=y/256) return;
    // 2.2.11 (the player: "the 'claim and build cottage' thing has stuff sitting out, looks bad, and
    // building it is just another house"): a new world has no claimable cottage plot. No statue,
    // crate, cupboard, stone table or shelter is set out, the ground is left as the country made
    // it, and nothing offers "Claim and build cottage". A world whose cottage was already claimed
    // (its record is in the world database) keeps it, its walls and everything stored in it; an
    // unreadable record also keeps the plot, so a save is never stripped of a home.
    if (world.m_livingGeography && world.m_marketTerritories >= 7) {
        BytesIO bytes;
        bool found = false;
        if (world.m_database.readOptional(houseKey, bytes, found) && !found) return;
    }
    const int floor=(std::max)(10,int(record.height))+terraceAt(p,47,-innerExtent(p)+62);
    const Color turf(114,150,83), path(185,170,132), rock(142,145,133), air(0,0,0);
    for(int dx=-11;dx<=22;++dx) for(int dy=-13;dy<=10;++dy) {
        const int bx=x+dx, by=y+dy;
        Field *f=world.getField(bx,by,&zone);
        int top=f->m_baseZ+f->m_size-1;
        for(int z=top;z>floor;--z) world.setBlock(bx,by,z,Block(air,BlockAir),&zone);
        for(int z=top+1;z<floor;++z) world.setBlock(bx,by,z,Block(rock,BlockRock),&zone);
        bool paved=dy<=-8 || (magnitude(dx)<=2 && dy<=0);
        world.setBlock(bx,by,floor,Block(paved ? path : turf,paved ? BlockRoad : BlockGrass),&zone);
    }
    const int types[]={StaticObjectStatue,StaticObjectOpenCrate,StaticObjectCupboard,StaticObjectStoneTable,StaticObjectShelter};
    const int ox[]={0,-4,4,12,16}, oy[]={-10,0,1,2,-2};
    for(int i=0;i<5;++i) {
        Zone::Object o;
        o.position=plasma::Vector<3,Fixed>(Fixed(x+ox[i])+0.5f,Fixed(y+oy[i])+0.5f,Fixed(floor+1));
        o.type=types[i]; o.rotation=0;
        o.size=plasma::Vector<3,float>(i==4 ? 4.f : 2.f,2.f,2.4f);
        o.unused38=0x484f0000|(i+1);
        zone.m_objects.push_back(o);
    }
}

void restoreHome(World &w, Zone &zone, ServerUpdates *updates)
{
    if (w.m_client) return;
    auto *marker = deed(zone);
    if (!marker) return;
    Cottage h;
    if (!load(w, h)) {
        // Saved possessions must remain unavailable until we have a definitive
        // read. Never tell a guest that an unreadable occupied lot can be claimed.
        if (!zone.m_homeRestorePending && homeTier(*marker) == 0) {
            for (auto &object : zone.m_objects)
                if (isHome(object)) object.unused38 |= 0xff00;
        }
        zone.m_homeRestorePending = true;
        return;
    }
    if (h.tier)
        cottageShape(w, zone, *marker, h.tier, h.tier, updates);
    if (h.tier || zone.m_homeRestorePending)
        furnish(zone, h, updates);
    zone.m_homeRestorePending = false;
}

void operateHome(World &w,Zone &zone,Creature &player,const Interaction &action,
                 ServerUpdates &updates,std::set<Zone*> &changed)
{
    if (w.m_client || player.m_entityData.hostilityType!=HostilityPlayer || player.m_entityData.hp<=0 ||
        action.position[2]<0 || action.position[2]>=int(zone.m_objects.size())) return;
    const auto &o=zone.m_objects[action.position[2]];
    if (!isHome(o) || plasma::Vector<3,float>(o.position-player.m_entityData.position).squaredLength()>49.f) return;
    const Proof caller=proof(action);
    Cottage h;
    if (caller==Proof{} || (player.m_legacySeal!=Proof{} && player.m_legacySeal!=caller)) return;
    if(!w.canTouch(player.sightPosition(),o,6.f))return;
    if(action.unused12a==cottage_card::Read){readCard(w,zone,o,player,action,updates);return;}
    auto previous = zone.m_items;
    const bool wasDirty = zone.m_modified;
    int oldTier = 0;
    bool committed;
    try {
        committed = w.m_database.writeAtomically([&] {
            if (!load(w,h)) {
                zone.m_homeRestorePending = true;
                return false;
            }
            if (h.revision != action.homeRevision || h.revision == 0xffffff || (h.tier && caller != h.owner))
                return false;
            oldTier = h.tier;
            if (!change(w,zone,o,h,caller)) return false;
            zone.m_modified = true;
            ++h.revision;
            BytesIO houseBytes, worldBytes;
            houseBytes.write(&h, sizeof(h));
            Serializer(&worldBytes).saveZone(&zone);
            const auto key = "zone"+std::to_string(zone.m_position[0])+"_"+std::to_string(zone.m_position[1]);
            return w.m_database.write(houseKey,houseBytes) && w.m_database.write(key,worldBytes);
        });
    } catch (...) {
        zone.m_items.swap(previous);
        zone.m_modified = wasDirty;
        throw;
    }
    if (!committed) {
        zone.m_items.swap(previous);
        zone.m_modified = wasDirty;
        return;
    }
    zone.m_homeRestorePending = false;
    if(h.tier!=oldTier) cottageShape(w,zone,o,h.tier,oldTier,&updates);
    furnish(zone,h,&updates);
    changed.insert(&zone);
}
// The private item stays on the cupboard floor until its removal reaches disk.
bool takeHomeDelivery(World &world,Zone &zone,int index)
{
    if(index<0 || size_t(index)>=zone.m_items.size())return false;
    const auto drop=zone.m_items[index];
    if(!(drop.flags&HomeDeliveryFlag))return false;
    const bool wasModified=zone.m_modified;
    zone.m_items.erase(zone.m_items.begin()+index);
    zone.m_modified=true;
    auto restore=[&] {
        zone.m_items.insert(zone.m_items.begin()+index,drop);
        zone.m_modified=wasModified;
    };
    try {
        if (world.saveZone(&zone))return true;
    } catch (...) {
        restore();
        throw;
    }
    restore();
    return false;
}
bool privateDelivery(World &w,const Interaction &action)
{
    Cottage h;
    return load(w,h) && h.tier && h.owner==proof(action);
}

#ifndef CUBE_SERVER
bool signHomeAction(GameController &g,Interaction &action)
{
    if (!g.m_player || g.m_selectedCharacter<0 || g.m_selectedCharacter>=int(g.m_characters.size())) return false;
    const std::string key="nova/wollay-home/owner/"+std::to_string(g.m_selectedCharacter);
    // 2.2.17 (freezes): every talk with a guild, ward or road person, every rumour asked and every
    // menu choice signs its action; the proof was read from the character file each time on the frame.
    // It never changes for a character, so it is kept for the character in play (slot, name, body).
    struct Signed { const Creature *player=nullptr; int slot=-1; std::string name; Proof proof{}; };
    static Signed last;
    const std::string who(g.m_player->m_entityData.name,strnlen(g.m_player->m_entityData.name,sizeof(g.m_player->m_entityData.name)));
    if (last.player==g.m_player && last.slot==g.m_selectedCharacter && last.name==who && !(last.proof==Proof{})) {
        g.m_player->m_legacySeal=last.proof;
        std::memcpy(action.homeOwner,last.proof.data(),last.proof.size());
        return true;
    }
    Proof result{}; BytesIO bytes; bool found=false;
    if (!g.m_charactersDatabase.readOptional(key,bytes,found)) return false;
    if (!found) {
        std::random_device entropy;
        do { for(auto &b:result)b=static_cast<unsigned char>(entropy()); } while(result==Proof{});
        if (!g.m_charactersDatabase.insertIfMissing(key,reinterpret_cast<const char*>(result.data()),int(result.size())) ||
            !g.m_charactersDatabase.readOptional(key,bytes,found) || !found) return false;
    }
    if(bytes.size()!=int(result.size()))return false;
    bytes.read(result.data(),int(result.size()));
    if(result==Proof{})return false;
    g.m_player->m_legacySeal=result;
    std::memcpy(action.homeOwner,result.data(),result.size());
    last.player=g.m_player;last.slot=g.m_selectedCharacter;last.name=who;last.proof=result;
    return true;
}
std::wstring homeLabel(const Zone::ObjectState &o)
{
    int tier=homeTier(o);
    if (tier==255) return L"Checking the cottage deed";
    switch(homeRole(o)) {
    case Deed: return tier==0 ? L"Claim and build cottage" : tier==1 ?
        L"Expand cottage (drop three logs by the deed)" : L"Expanded cottage";
    case Deposit: return tier ? L"Store nearby dropped item ("+std::to_wstring(exhibited(o))+L"/24)" : L"Unclaimed storage";
    case Withdraw: return tier ? L"Withdraw last item ("+std::to_wstring(exhibited(o))+L"/24)" : L"Unclaimed cupboard";
    case Trophy: return tier<2 ? L"Trophy display (expand cottage)" : exhibited(o) ? L"Collect trophy" : L"Exhibit nearby boss spirit";
    case Berth: return tier<2 ? L"Pet berth (expand cottage)" : exhibited(o) ? L"Collect parked pet" : L"Park nearby dropped pet";
    }
    return L"Cottage";
}
#endif
} }
