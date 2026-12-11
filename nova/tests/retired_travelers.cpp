// Exercise signed live commands, native service inventory and world ledger reopening.
#include "cube/World.h"
#include "cube/ServerUpdates.h"
#include "cube/Behavior.h"
#include "cube/CreatureIds.h"
#include "cube/RaceIds.h"
#include "cube/WollayResidents.h"
#include "cube/TravelCamp.h"
#include "cube/SpriteIds.h"
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <stdexcept>
#include <type_traits>
using namespace cube;
using namespace cube::legacy;
using Point=plasma::Vector<3,Fixed>;

static void require(bool okay,const char *message) {if(!okay)throw std::runtime_error(message);}

struct Village {
    std::unique_ptr<World> ptr=std::make_unique<World>(nullptr,false);
    World &w=*ptr;
    Region *region=new Region;
    Zone *zone=new Zone;
    ServerUpdates events;
    Village(const char *file) {
        w.m_livingGeography=true;w.m_regions[0][0]=region;region->m_zones[0][0]=zone;
        for(int i=0;i<65536;++i)zone->m_fields[i].m_baseZ=31;
        require(w.m_database.open(file),"open fixture world");
        Zone::Object bunk;bunk.type=StaticObjectBed;bunk.position=Point(128.5f,128.5f,31.f);
        zone->m_objects.push_back(bunk);
        w.getCellObjects(16,16)->emplace_back(&zone->m_objects[0],plasma::Vector<3,int>(0,0,0));
    }
    ~Village(){w.m_regions[0][0]=nullptr;delete region;}
    Creature &person(int id,int type,int role=0) {
        auto *p=new Creature(id);p->reset();w.m_creatures.emplace(id,p);
        auto &e=p->m_entityData;e.hostilityType=type;e.level=19;e.race=RaceHumanMale;e.classType=ClassRanger;
        e.hp=p->maxHP();e.position=Point(130.5f,128.5f,31.05f);e.origin=e.position;
        if(type==HostilityFriendlyNpc)e.questZone={0,0,0x57440000|role};
        else {
            p->m_legacySeal[0]=static_cast<unsigned char>(id);
            fillAppearance(e.race,e.appearance,nullptr);
            e.appearance.hairColor={61,87,97};
            e.equipment.special.category=ItemCategorySpecial;e.equipment.special.id=OathItem;
            e.equipment.pet.category=ItemCategoryPet;e.equipment.pet.id=RaceCollie;
            std::strcpy(e.name,id==1?"Elin":"Rowan");
        }
        return *p;
    }
    void act(Creature &actor,const Creature &other,Command command,int mode=0,int elapsed=400) {
        w.m_clock+=elapsed;
        const auto id=static_cast<unsigned long long>(other.m_id);
        Interaction a;a.type=static_cast<InteractionType>(command);a.position={int(id),int(id>>32),mode};
        std::memcpy(a.homeOwner,actor.m_legacySeal.data(),16);
        legacy::command(w,actor,a,events);
    }
};

template<class Stock>
static void checkTravelersBowl(Stock stock,Creature &innkeeper,Creature &guest) {
    if constexpr (std::is_invocable_r_v<bool,Stock,Creature &,int,Creature *>) {
        innkeeper.m_entityData.level=100;
        const int guestLevel=guest.m_entityData.level;
        require(stock(innkeeper,1,nullptr),"returning cook lost original dish");
        guest.m_inventory.add(innkeeper.m_inventory.m_inventoryTabs[0].front().item);
        const auto guestBag=guest.m_inventory.m_inventoryTabs;
        for(int day=0;day<3;++day) {
            guest.m_entityData.level=100;
            require(stock(innkeeper,day,&guest),"senior supper unavailable");
            const auto seniors=innkeeper.m_inventory.m_inventoryTabs[0];
            require(seniors.size()==4,"changed original senior stock");
            guest.m_entityData.level=1;
            require(stock(innkeeper,day,&guest),"no counter for new traveler");
            const auto &options=innkeeper.m_inventory.m_inventoryTabs[0];
            require(options.size()==5,"missing beginner serving");
            for(size_t i=0;i<seniors.size();++i)
                require(options[i].item==seniors[i].item,"changed original recipe or rank");
            const Item &full=seniors.front().item,&small=options.back().item;
            require(full.category==small.category && full.id==small.id && full.modifier!=small.modifier,
                    "wrong native dish");
            require(!guest.canEquipItem(full) && guest.canEquipItem(small) &&
                    small.price()>0 && small.level==1,"serving cannot be bought and eaten normally");
        }
        guest.m_entityData.level=guestLevel;
        require(guest.m_inventory.m_inventoryTabs.size()==guestBag.size(),"counter altered the guest's bag");
        for(size_t tab=0;tab<guestBag.size();++tab) {
            const auto &now=guest.m_inventory.m_inventoryTabs[tab],&old=guestBag[tab];
            require(now.size()==old.size(),"counter replaced saved items");
            for(size_t n=0;n<now.size();++n)
                require(now[n].quantity==old[n].quantity && now[n].item==old[n].item,"counter rewrote a purchase");
        }
    }
}

static void occupationCase(Occupation job) {
    const char *file=job==Mentor?"retired-mentor.db":job==Trader?"retired-trader.db":"retired-inn.db";
    {
        Village v(file);
        auto &founder=v.person(1,HostilityPlayer),&keeper=v.person(10,HostilityFriendlyNpc,wollay::Keeper);
        v.w.m_localPlayer=&founder;
        auto &merchant=v.person(11,HostilityFriendlyNpc,wollay::Merchant);
        auto &second=v.person(12,HostilityFriendlyNpc,job==Trader?wollay::Merchant:wollay::Keeper);
        auto &sponsor=job==Trader?merchant:keeper;
        v.act(founder,keeper,Oath);v.act(founder,keeper,Oath);
        require(phase(founder)==Vowed,"ordinary keeper oath");
        v.act(founder,keeper,Retire,Trader);v.act(founder,keeper,Retire,Trader);
        require(phase(founder)==Vowed,"wrong sponsor accepted");
        v.act(founder,sponsor,Retire,job);v.act(founder,second,Retire,job);
        require(phase(founder)==Vowed,"confirmed with a different witness");
        v.act(founder,sponsor,Retire,job);
        if(job!=Trader) {
            v.act(founder,sponsor,Retire,job==Mentor?Innkeeper:Mentor);
            require(phase(founder)==Vowed,"confirmed with a different occupation");
            v.act(founder,sponsor,Retire,job);
        }
        v.act(founder,sponsor,Retire,job,100);
        require(phase(founder)==Vowed,"accepted an immediate repeat");
        v.act(founder,sponsor,Retire,job);
        require(phase(founder)==Retired && v.w.m_legacy.lives.size()==1,"retirement did not commit once");
        require(v.w.m_legacy.journals.front().profession==profession(ClassRanger,job),"journal lost class or job");
    }
    {
        Village v(file);
        auto &heir=v.person(2,HostilityPlayer);v.w.m_localPlayer=&heir;
        v.act(heir,heir,Sync);
        stream(v.w,*v.zone);stream(v.w,*v.zone);
        auto *host=v.w.creatureByID(0x6200000000000000LL),*pet=v.w.creatureByID(0x6300000000000000LL);
        require(host && memorial(*host)==Retired && livelihood(*host)==job && std::strcmp(host->m_entityData.name,"Elin")==0,"lost retired resident");
        require(host->m_entityData.appearance.hairColor==plasma::Vector<3,unsigned char>(61,87,97),"lost retired portrait");
        require(pet && pet->m_entityData.race==RaceCollie,"lost surviving companion");
        require((host->m_entityData.questZone[0]>>28)==ClassRanger,"lost former class on wire");
        v.act(heir,*host,Visit);v.act(heir,*host,Visit);
        require(v.zone->m_items.size()==1 && v.zone->m_items[0].item.id==Ribbon && (memories(heir)&Mentored),"inheritance did not commit once");
        if(job!=Mentor) {
            require(stockCounter(*host,0),"shop did not open");
            const auto stock=host->m_inventory.m_inventoryTabs[0];
            require(stock.size()>3,"shop was empty");
            for(const auto &s:stock)require(s.item.price()>0 && s.quantity>0,"invalid ordinary ware");
            require(stockCounter(*host,1),"failed next day stock");
            const auto &newStock=host->m_inventory.m_inventoryTabs[0];
            bool rotated=false;
            for(size_t i=0;i<stock.size();++i)rotated|=stock[i].item!=newStock[i].item;
            require(rotated,"identical daily provisions");
            if(job==Innkeeper) {
                checkTravelersBowl(&stockCounter,*host,heir);
                require(host->m_entityData.appearance.chestModel==SpriteInnkeeperChest,"lost work clothes");
                v.act(heir,*host,Visit,1);
                require(heir.m_interactions.size()==1 && heir.m_interactions.front().type==InteractionUseObject &&
                    heir.m_interactions.front().position==plasma::Vector<3,int>(0,0,0),"no actual bunk interaction");
                v.zone->m_objects[0].occupantId=123;
                v.act(heir,*host,Visit,1);require(heir.m_interactions.size()==1,"offered occupied bed");
            } else require(host->m_entityData.appearance.tailModel==SpriteBackpack,"lost trader pack");
        } else require(!stockCounter(*host,0),"mentor acquired a shop");
        std::printf("Career %d: saved class %d, named resident and collie, one inherited ribbon, %zu native stock articles.\n",
            int(job),host->m_entityData.questZone[0]>>28,job==Mentor?size_t(0):host->m_inventory.m_inventoryTabs[0].size());
    }
    {
        Village v(file);auto &heir=v.person(2,HostilityPlayer);v.act(heir,heir,Sync);
        require(v.w.m_legacy.lives.size()==2 && v.w.m_legacy.lives[1].ancestor==1 && (memories(heir)&Mentored),"successor lost inherited journal on reopen");
    }
}
int main(){for(Occupation job:{Mentor,Innkeeper,Trader})occupationCase(job);return 0;}
