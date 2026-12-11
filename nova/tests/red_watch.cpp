// Verify successive waves, the saved road light and twice-visited towns using
// actual settlements and ordinary host generation on a disposable seed.
#include "src/server/ExpeditionSurvey.h"
#include "cube/RedWatch.h"
#include "cube/ServerUpdates.h"
#include "cube/Serializer.h"
#include <cassert>
#include <cstdio>
#include <memory>

using namespace cube;
using expedition_survey::Location;
using Point=plasma::Vector<3,Fixed>;

int main() {
    auto world=std::make_unique<World>(nullptr,false);
    auto &w=*world;
    w.m_spriteManager.loadSprites("");
    w.setup(2015,"red-watch-crossroads",LayoutSource::RegionalHost);
    assert(w.m_database.open("red-watch-crossroads.db"));
    const int options[][2]={{32579,32764},{32588,32771},{32596,32773},{32589,32788},{32597,32780},{32588,32747},{32604,32763}};
    w.generateZone(32580,32772);
    assert(!w.zone(32580,32772)->m_redWatch.count);
    Zone *post=nullptr;
    Location arrival{},beacon{};
    for(auto &candidate:options) {
        w.generateZone(candidate[0],candidate[1]);auto *z=w.zone(candidate[0],candidate[1]);
        if(expedition_survey::inspect(w,*z,"red-watch",{},arrival,beacon)) {post=z;break;}
        w.removeZone(candidate[0],candidate[1]);
    }
    if(!post) {
        // Fresh layouts and returning atlases can have different regional seats.
        // Follow the generated record in the former case rather than invent a post.
        const int sx=int(w.m_spawnPoint[0])/2048,sy=int(w.m_spawnPoint[1])/2048;
        for(int ring=1;ring<=6 && !post;++ring)for(int dy=-ring;dy<=ring && !post;++dy)
            for(int dx=-ring;dx<=ring && !post;++dx) {
                if((std::max)(std::abs(dx),std::abs(dy))!=ring)continue;
                int rx=sx+dx,ry=sy+dy;
                if(!w.getRegion(rx/8,ry/8))w.generateRegion(rx/8,ry/8);
                auto *r=w.getRecord(rx,ry);
                if(!r || r->kind!=Region::Record::SceneryCity || r->radius<400)continue;
                const auto p=wollay::townPlan(r->seed,int(r->center[0]),int(r->center[1]),r->radius);
                for(int sign:{-1,1}) {
                    wollay::WardPoint q{sign*(p.extent+8),6};
                    int zx=wollay::wardX(p,q)/256,zy=wollay::wardY(p,q)/256;
                    w.generateZone(zx,zy);auto *z=w.zone(zx,zy);
                    if(expedition_survey::inspect(w,*z,"red-watch",{},arrival,beacon)){post=z;break;}
                    w.removeZone(zx,zy);
                }
            }
    }
    assert(post && expedition_survey::standing(w,*post,arrival));
    auto &a=post->m_redWatch;
    Creature traveler(1);
    traveler.m_entityData.hp=25;
    traveler.m_entityData.position={Fixed(arrival.x)+.5f,Fixed(arrival.y)+.5f,Fixed(arrival.z)};
    std::list<Creature*> party{&traveler};
    std::list<Creature*> empty;
    ServerUpdates out;
    int day=0;
    while(day<600 && sky::night(w.m_generationSeed,day)!=sky::Weather::RedMoon)++day;
    assert(day<600);
    auto red=sky::at(w.m_generationSeed,day,20*sky::Hour);
    auto fair=sky::at(w.m_generationSeed,day+1,10*sky::Hour);
    redwatch::tick(w,*post,party,fair,out);
    assert(!a.open && !redwatch::lit(w,*post));
    redwatch::tick(w,*post,empty,red,out);
    assert(!a.open && a.book.night==redwatch::NoNight);
    redwatch::tick(w,*post,party,red,out);
    assert(a.open && a.book.night==day && redwatch::called(a,0) && redwatch::called(a,1) && !redwatch::called(a,2));
    int savedX=post->m_position[0],savedY=post->m_position[1];
    const auto firstId=post->m_spawns[a.first]->creatureId;
    auto defeat=[&](Zone &z,int i) {
        auto *s=z.m_spawns[z.m_redWatch.first+i];
        Creature foe(s->creatureId);foe.m_entityData.questZone=s->questZone;
        return redwatch::finish(w,foe,out);
    };
    assert(!defeat(*post,2));
    assert(defeat(*post,0) && !defeat(*post,0));
    assert(!redwatch::called(a,0) && redwatch::called(a,1) && !redwatch::called(a,2));
    w.removeZone(savedX,savedY);w.generateZone(savedX,savedY);post=w.zone(savedX,savedY);
    redwatch::tick(w,*post,party,red,out);
    auto &b=post->m_redWatch;
    assert(b.book.defeated==1 && post->m_spawns[b.first]->creatureId==firstId);
    assert(defeat(*post,1) && redwatch::called(b,2));
    assert(defeat(*post,2) && !defeat(*post,2) && redwatch::lit(w,*post));
    // The three stable enemy identities do not change old native timer slots.
    const int slot=b.first-1;
    assert(slot>=0);
    post->m_spawns[slot]->respawnTimeRemaining=4567;
    post->m_spawns[slot]->deathDay=day;
    BytesIO bytes;Serializer(&bytes).saveZone(post);bytes.m_offset=0;
    post->m_spawns[slot]->respawnTimeRemaining=0;
    Serializer(&bytes).loadZone(&w,post);
    assert(post->m_spawns[slot]->respawnTimeRemaining==4567);
    w.removeZone(savedX,savedY);w.generateZone(savedX,savedY);post=w.zone(savedX,savedY);
    redwatch::tick(w,*post,party,fair,out);
    assert(post->m_redWatch.book.defenses==1 && post->m_redWatch.book.defeated==7);
    assert(redwatch::lit(w,*post) && !post->m_redWatch.open);
    std::printf("Seed 2015, day %d, beacon %d %d %d. Two scouts, bell keeper, one light and intact native timers after two returns.\n",
                day,beacon.x,beacon.y,beacon.z);
}
