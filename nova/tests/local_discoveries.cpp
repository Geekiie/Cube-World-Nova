#include "cube/WollayLocal.h"
#include "cube/WollayLocalTrade.h"
#include <cassert>
#include <cstdio>
#include <cstring>
using namespace cube;
using namespace cube::local;
int main()
{
    // The festival belongs to its waterside neighborhood, including its road approach.
    // A remote town or a mine under the spring has its own conversations.
    const wollay::WardPoint spring{8339753,8388696};
    assert(nearDipper(spring,70,spring.u+80,spring.v,72));
    assert(!nearDipper(spring,70,spring.u+80,spring.v+80,72));
    assert(!nearDipper(spring,70,spring.u,spring.v,31));
    assert(!nearDipper(spring,70,8340608,8389760,131));
    for(int seed:{1,987,43216}){
        int holidays=0;
        for(int day=0;day<64;++day) {
            if(festival(seed,day,12*3600000)){
                ++holidays;assert(!festival(seed,day,9*3600000-1) && !festival(seed,day,20*3600000));
                assert(festival(seed,day+32,12*3600000));
            }
        }
        assert(holidays==2);
#ifdef NOVA_REEDWAKE_PROCESSION
        for(int day=0;day<64;++day) {
            const int until=daysToFair(seed,day,6*3600000);
            assert(until>=0 && until<32 && festival(seed,day+until,12*3600000));
            assert(fairWork(seed,day,6*3600000)==FairWork::Rest);
            if(until==0) {
                assert(fairWork(seed,day,7*3600000)==FairWork::Winding);
                assert(fairWork(seed,day,9*3600000)==FairWork::Open);
                assert(fairWork(seed,day,20*3600000)==FairWork::Clearing);
                assert(fairWork(seed,day,22*3600000)==FairWork::Rest);
                assert(daysToFair(seed,day,20*3600000)==32);
            }
            if(until==1)assert(fairWork(seed,day,17*3600000)==FairWork::Winding);
        }
        assert(holdingVerse(Actor|Minstrel|0x200) && !holdingVerse(Actor|Minstrel));
        assert(!holdingVerse(Actor|Cook|0x200));
        assert(showingWork(Actor|WeaverGuest|0x400,WeaverGuest));
#endif
        auto p=wollay::crownPlan(seed);
        auto c=spot(p,0,0);for(int x:{-22,22})for(int y:{-28,15}) {
            auto corner=spot(p,x,y);assert(c.u/256==corner.u/256 && c.v/256==corner.v/256);
        }
        assert(inPool(-12,5) && !inPool(-1,5) && !inPool(-12,13));
        for(int lane:{-2,2})for(int minute=0;minute<180;++minute){
            auto a=wagonLeg(minute,lane,0),b=wagonLeg(minute+1,lane,0);
            assert(wollay::magnitude(a.u-b.u)+wollay::magnitude(a.v-b.v)<=18);
            if(a.v!=lane)assert(a.u==0 || a.u==1024);
        }
        assert(wagonLeg(0,2,0).v==34 && wagonLeg(90,-2,0).u==1024);
    }
    Memory state;int day=18;
    assert(service(state,Pot,false,true,false,false)==MissingFood);
    assert(chat(state,Cook,false,false,day)==Taught);
    assert(service(state,Pot,false,false,false,false)==MissingFood);
    std::vector<Zone::ZoneItem> live;
    auto drop=[](int id,int owner=0) { Zone::ZoneItem a;a.item.category=ItemCategoryMaterial;a.item.id=id;a.dropDay=0;
        a.position={Fixed(1),Fixed(2),Fixed(3)};a.rotation=0;a.reservedId=owner;a.reservationMs=owner?5000:0;return a; };
    live.push_back(drop(MaterialItemMushroom));live.push_back(drop(MaterialItemWaterFlask,77));
    auto eligible=[](const Zone::ZoneItem &d){return d.availableTo(22,"Fia");};
    auto f=ingredients(live,eligible);assert(f.mushroom==0 && f.water<0);
    live.push_back(drop(MaterialItemWaterFlask));live.push_back(drop(MaterialItemFiber));
    f=ingredients(live,eligible);assert(f.water==2 && f.fiber==3);
    auto next=state;assert(service(next,Pot,false,true,false,false)==Dinner);
    auto offered=live;auto meal=drop(MaterialItemNugget);
    meal.item.category=ItemCategoryConsumable;meal.item.id=ConsumableGinsengSoup;
    assert(prepareGoods(offered,Dinner,f,meal) && offered.size()==3);
    assert(!commitGoods(live,offered,[&](){return false;}));
    assert(live.size()==4 && live[0].item.id==MaterialItemMushroom && !(state.bits&Cooked));
    assert(commitGoods(live,offered,[&](){assert(live.size()==3);state=next;return true;}));
    assert(live[0].reservedId==77 && live[2].item.id==ConsumableGinsengSoup && state.bits&Cooked);
    assert(service(state,ReedPipe,false,false,false,true)==NeedSong);
    assert(chat(state,Minstrel,false,false,day)==WaitForSong && !(state.bits&Song));
    assert(chat(state,Minstrel,false,true,day)==Learned);
    assert(service(state,ReedPipe,false,false,false,false)==Music && !(state.bits&Title));
    assert(service(state,ReedPipe,false,false,false,true)==WolfListens && state.bits&Title);
    Memory restarted;std::memcpy(&restarted,&state,sizeof(state));assert(valid(restarted));
    assert(chat(restarted,Cook,false,false,day)==OldStory && restarted.bits&Story);
    assert(chat(restarted,Cook,true,true,day)==FullBowl);
    assert(chat(restarted,Cook,true,true,day)==AlreadyServed);
    assert(chat(restarted,Cook,true,true,day+32)==FullBowl);
    assert(service(restarted,Weaver,false,false,true,false)==OutOfSeason);
    assert(service(restarted,Weaver,true,false,false,false)==NeedFiber);
    assert(service(restarted,Weaver,true,false,true,false)==Thread);
    assert(service(restarted,Bath,false,false,false,false)==Bathstone);
    assert(service(restarted,Bath,false,false,false,false)==Steam);
    std::puts("Alder bath, annual festival, two market docks, authoritative cooking/drop reservation/rollback, tavern song, wolf deed and resident story passed.");
}

