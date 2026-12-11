#include "cube/CrownShop.h"
#include "cube/MerchantBrowse.h"
#include "cube/WorldBlocks.h"
#include <array>
#include <cstdio>
#include <memory>
#include <set>
#include <cstdlib>
using namespace cube;
namespace sh=crownshop;
static void require(bool yes,const char *what) {
    if(!yes) {
        std::fprintf(stderr,"Crown counter: %s\n",what);
        std::abort();
    }
}
int main() {
    constexpr char dbFile[]="native-crown-counter.db";
    std::remove(dbFile);
    auto world=std::make_unique<World>(nullptr,false);
    auto &w=*world;w.m_livingGeography=true;w.m_day=12;
    require(w.m_database.open(dbFile),"open counter book");
    // A missing native column is deliberately solid. Build an isolated, loaded
    // shop floor and a movable shutter. World owns the region, which owns this zone.
    require(!w.getRegion(0,0),"new fixture world already has the origin region");
    auto *region=new Region;
    w.m_regions[0][0]=region;
    auto *zone=new Zone;
    region->m_zones[0][0]=zone;
    const Block paving({110,117,126},BlockRoad);
    for(int x=48;x<=55;++x)for(int y=48;y<=52;++y)
        w.setBlock(x,y,48,paving,zone);
    Zone::Object shutter{};
    shutter.type=StaticObjectDoor;
    shutter.position={Fixed(52),Fixed(50.5f),Fixed(48.f)};
    shutter.size={.5f,3.f,6.f};
    shutter.active=false;
    zone->m_objects.push_back(shutter);
    Creature one(1),two(2);
    for(auto *v:{&one,&two}) {
        v->m_entityData.hp=100;v->m_entityData.hostilityType=HostilityPlayer;
        v->m_entityData.position={Fixed(53.5f),Fixed(50.5f),Fixed(50)};
        v->m_legacySeal[0]=static_cast<unsigned char>(v->m_id);
    }
    ServerUpdates out;
    unsigned quotes=0,accepted=0,returned=0,catalogue=0;
    for(int job:{3,6,8,10}) {
        const auto id=sh::FirstResident+job;auto *seller=new Creature(id);w.m_creatures[id]=seller;
        seller->m_entityData.position={Fixed(50.5f),Fixed(50.5f),Fixed(50)};
        seller->m_entityData.hp=40;seller->m_entityData.hostilityType=HostilityFriendlyNpc;
        seller->m_entityData.classType=ClassItemVendor;seller->m_entityData.questZone[2]=wollay::CrownTravelerTag|(30+job);
        require(sh::jobOf(*seller)==job,"recognize actual occupation");
        for(int day:{12,13}) {
            std::set<std::array<int,4>> seen;
            for(auto line:sh::shelves(job,day,id)) {
                auto item=sh::item(line);
                require(item.price()>0 && item.level==line.level && line.units>0,"ordinary price and usable recipe");
                seen.insert({int(item.category),int(item.id),int(item.material),item.level});++catalogue;
            }
            require(seen.size()==sh::Slots,"distinct shelf");
        }
        auto view=[&] {
            out.scarPassages.clear();sh::view(w,one,*seller,out);
            require(out.scarPassages.size()==1 && out.scarPassages.front().reply==sh::View,"native shelf quote");
            const auto e=out.scarPassages.front();++quotes;return sh::Stock{int(e.anchor),int(e.discoveries)};
        };
        auto order=[&](Creature &v,int seq,int slot,int day,bool expect) {
            auto rq=shopping::browse(id);rq.type=InteractionCrownOrder;rq.position[2]=slot;
            rq.homeOwner[0]=v.m_legacySeal[0];rq.homeRevision=seq;rq.item.modifier=0xab91u;rq.pickupKey=unsigned(day);
            out.scarPassages.clear();sh::fulfill(w,v,rq,out);
            require(!out.scarPassages.empty(),"settled owner ticket");auto e=out.scarPassages.front();
            require(e.reply==sh::Result && e.deepest==id && e.depth==seq && e.player==v.m_id &&
                    e.discoveries==rq.item.modifier && e.move==int(expect),"owner and price authorization");
            expect?++accepted:++returned;
        };
        w.m_day=12;const auto initial=view();int units=sh::count(initial,0);
        for(int i=0;i<units;++i)order(i%2?two:one,100*job+i+1,0,12,true);
        require(sh::count(view(),0)==0,"shared shelf sold out");
        order(two,100*job+30,0,12,false);order(one,100*job+1,0,12,true);
        require(sh::count(view(),0)==0,"replay did not consume twice");
        w.m_database.close();require(w.m_database.open(dbFile),"reopen native stock");
        require(sh::count(view(),0)==0,"cold retained sold-out shelf");
        w.m_day=11;require(view().day==12 && sh::count(view(),0)==0,"rewound host may not replenish");
        w.m_day=13;require(sh::count(view(),0)==sh::shelves(job,13,id)[0].units,"next day restock");
        order(one,100*job+31,0,12,false);
        one.m_entityData.position[0]=Fixed(70);order(one,100*job+32,0,13,false);one.m_entityData.position[0]=Fixed(53.5f);
        zone->m_objects.front().active=true;
        order(two,100*job+33,1,13,false);
        require(sh::count(view(),1)==sh::shelves(job,13,id)[1].units,"shut door prevents purchase");
        zone->m_objects.front().active=false;
        // Replaying the declined ticket cannot claim an item when the shutter opens.
        order(two,100*job+33,1,13,false);
        order(two,100*job+35,1,13,true);
        require(sh::count(view(),1)==sh::shelves(job,13,id)[1].units-1,"second shelf independently committed");
    }
    std::printf("Four native counter types, %u priced products across two days, %u live quotes, %u accepted and %u returned purchase receipts. Duplicate, distance, shared depletion, next day, rewound clock and cold SQLite reopen exercised.\n",catalogue,quotes,accepted,returned);
}
