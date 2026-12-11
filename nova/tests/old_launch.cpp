#include "Nova.h"
#include "cube/Creature.h"
#include "cube/Serializer.h"
#include "cube/World.h"
#include <cmath>
#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>

using namespace cube;
static void expect(bool result,const char *message) {
    if (!result) throw std::runtime_error(message);
}
static std::unique_ptr<Creature> traveler(const char *file) {
    Database db;
    BytesIO bytes;
    expect(db.open(file) && db.read("0",bytes),"Could not read original traveler");
    bytes.decompress();
    auto c=std::make_unique<Creature>(1);
    Serializer(&bytes).loadCreature(c.get());
    return c;
}

// Runs with a disposable copy of the three native input databases and actual
// game asset files. It creates no window, socket, listener or gameplay loop.
int wmain() {
    try {
        expect(nova::start(),"The staged pack could not initialize");
        auto w=std::make_unique<World>(nullptr,false);
        w->setup(2015,"alder");
        w->m_spriteManager.loadSprites("");
        expect(w->m_compactSettlements && !w->m_livingGeography,"Expected original 2.1.1 layout 03");
        auto ash=traveler("Save/characters.db");
        const auto key=std::make_pair(2015,std::string("alder"));
        auto &player=*ash->m_playerData;
        const auto original=player.worldPositions.at(key);
        const float height=ash->m_entityData.appearance.size[2];
        expect(original[0].raw==Fixed(8396928).raw && original[1].raw==Fixed(8396928).raw &&
               original[2].raw==3675258 && std::abs(height-2.16f)<.001f,"Wrong original character");
        w->prepareArrival();
        expect(w->m_obstructedLegacyRoad==54 && w->atObstructedLegacyLaunch(original,height),"Enclosed launch was missed");
        auto failed=traveler("Save/intermediate.db");
        expect(!failed->m_playerData->repairedLegacyArrivals.count(key),"A previous failed ARV1 check suppressed recovery");
        expect(!w->atObstructedLegacyLaunch(failed->m_playerData->worldPositions.at(key),height),
               "Ordinary movement from the original anchor must be preserved");
        expect(!player.repairedLegacyArrivals.count(key),"Original character already recorded a repair");
        auto point=original;
        point[0]+=.5f;
        expect(!w->atObstructedLegacyLaunch(point,height),"A neighboring return point was moved");
        point=original;point[2]-=17;
        expect(!w->atObstructedLegacyLaunch(point,height),"A subterranean traveler was moved");
        point=original;point[2]+=1;
        expect(!w->atObstructedLegacyLaunch(point,height),"A different floor or vertical travel was moved");
        const auto destination=w->m_arrivalPosition;
        expect(destination[0].raw==Fixed(8397844.5).raw && destination[1].raw==Fixed(8397952.5).raw &&
               destination[2].raw==Fixed(74).raw,"Unexpected native village approach");
        int prev=int(destination[2])-1;
        for(int dx=-8;dx<=8;++dx) {
            int center=-1;
            for(int dy=-2;dy<=2;++dy) {
                int x=int(destination[0])+dx,y=int(destination[1])+dy;
                auto f=w->getField(x,y);
                expect(f!=nullptr,"Landing column missing");
                int z=f->m_baseZ+f->m_size-1;
                while(z>=f->m_baseZ && w->getBlock(x,y,z,nullptr).blockType()==BlockAir) --z;
                expect(w->getBlock(x,y,z,nullptr).blockType()==BlockRoad && std::abs(z-prev)<=1,"The approach is roofed, rough or off-road");
                if(dy==0) center=z;
            }
            prev=center;
        }
        player.worldPositions[key]=destination;
        player.worldPositions[key][2]+=Fixed(height*.5f+.05f);
        player.repairedLegacyArrivals.insert(key);
        BytesIO round;
        Serializer(&round).saveCreature(ash.get());
        expect(round.size()>=12 && !std::memcmp(round.data()+round.size()-12,"ARV2",4),"New receipt tag is missing");
        round.m_offset=0;
        auto read=std::make_unique<Creature>(2);
        Serializer(&round).loadCreature(read.get());
        expect(read->m_playerData->repairedLegacyArrivals.count(key)!=0 &&
               read->m_playerData->worldPositions.at(key)[0].raw==destination[0].raw,"Repaired save did not round-trip");
        auto remote=std::make_unique<World>(nullptr,true);
        remote->setup(2015,"online_2015",LayoutSource::CompactHost);
        remote->m_arrivalPosition=destination;
        remote->m_obstructedLegacyRoad=w->m_obstructedLegacyRoad;
        expect(remote->atObstructedLegacyLaunch(original,height),"Matching compact host/client classification differs");
        remote->setup(2015,"online_2015",LayoutSource::LivingHost);
        expect(!remote->atObstructedLegacyLaunch(original,height),"Fresh living layout was marked for repair");
        std::cout<<"PASS seed 2015 native saved corner, intermediate ARV1, 85 open road columns, alternative returns, persisted ARV2 and compact host."<<std::endl;
        return 0;
    } catch(const std::exception &e) {std::cerr<<e.what()<<std::endl;return 1;}
}
