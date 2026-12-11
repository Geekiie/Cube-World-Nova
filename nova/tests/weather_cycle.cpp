#include "cube/WollaySky.h"
#if __has_include("cube/MorningMist.h")
#include "cube/MorningMist.h"
#endif
#if __has_include("cube/StarVault.h")
#include "cube/StarVault.h"
#endif
#include <array>
#include <cassert>
#include <cstdio>

int main()
{
    using namespace cube::sky;
#if __has_include("cube/StarVault.h")
    using namespace stars;
#ifdef NOVA_BARROW_SNOW
    for(unsigned wind=0;wind<32;++wind) {
        int count=0,crown=0,windward=0,leeward=0;
        for(int y=-4;y<=3;++y)for(int x=-4;x<=4;++x)for(int z=0;z<=6;++z) {
            const int shade=winterCap(x,y,z,wind);
            if(shade<0)continue;
            assert(shade<=3 && z>=4 && course(x,y,z+1)==Air);
            const auto stone=course(x,y,z);
            assert(stone==Turf || stone==Moss || stone==Dressed || stone==Slate);
            ++count;crown+=z==6;
            const int across=(wind&1u)?x:-x;
            windward+=across>0;leeward+=across<0;
        }
        assert(count>=30 && count<=65 && crown>=7 && leeward>windward);
    }
#endif
    int gates=0,lamps=0,bezels=0;
    for(int y=-4;y<=3;++y) for(int x=-4;x<=4;++x) {
        assert(course(x,y,0)==Foundation);
        for(int z=1;z<=6;++z) {
            const auto block=course(x,y,z);
            gates+=block==Door;lamps+=block==Lamp;bezels+=block==Bezel;
            if(y>=-4 && y<=2 && std::abs(x)<=1 && z<=3)
                assert(block==(y==-3?Door:Air));
        }
    }
    assert(gates==9 && lamps==4 && bezels==8);
    assert(course(0,0,6)==Turf && course(4,2,5)==Air && course(0,-4,4)==Bronze);
    assert(chamber(0,1,2) && !chamber(0,-4,2) && !chamber(0,1,6));
    std::puts("The two paths keep their nine-cell door, clear approach, 12 lamp settings and layered roof.");
#endif
#if __has_include("cube/MorningMist.h")
    for(unsigned seed:{6618u,6624u,48136u}) {
        Sky front;front.weather=Weather::Mist;front.intensity=1.f;front.day=27;
        float low=1.f,high=0.f,movingLow=1.f,movingHigh=0.f;
        for(int step=0;step<=600;++step) {
            const int time=(396+step/20)*60000+(step%20)*3000;
            float moving=morningMist(front,seed,time,8339271.5,8388964.5);
            float crossing=morningMist(front,seed,396*60000,8339271.5+step,8388964.5);
            float north=morningMist(front,seed,396*60000,8339271.5,8388964.5+step);
            movingLow=std::min(movingLow,moving);movingHigh=std::max(movingHigh,moving);
            low=std::min(low,std::min(crossing,north));high=std::max(high,std::max(crossing,north));
        }
        assert(high-low>.79f && movingHigh-movingLow>.79f);
        const float west=morningMist(front,seed,396*60000,8339455.99,8388964.5);
        const float east=morningMist(front,seed,396*60000,8339456.01,8388964.5);
        assert(std::abs(west-east)<.001f && mistOwlSight(low,low)>mistOwlSight(high,high)+18.f);
        front.weather=Weather::Fair;assert(morningMist(front,seed,396*60000,8339271.5,8388964.5)==0.f);
        std::printf("Mist banks %u, spatial %.3f..%.3f, stationary %.3f..%.3f; zone edge %.5f.\n",seed,low,high,movingLow,movingHigh,std::abs(west-east));
    }
#endif
    for (unsigned seed : {2015u,2017u,763429u}) {
        std::array<int,6> sightings{};
        std::array<int,4> seasons{};
        bool throughMidnight=false, impact=false;
        int flurries=0;
        for (int day=0;day<384;day++) {
            int previous=-1;
            for (int m=0;m<1440;m+=10) {
                auto current=at(seed,day,m*60000);
                auto duplicate=at(seed,day,m*60000);
                assert(current.weather==duplicate.weather && current.intensity==duplicate.intensity);
                assert(current.intensity>=0.f && current.intensity<=1.f);
                seasons[int(current.season)]++;
                if (snowfall(current,seed,2600,3000,.18f)) {
                    ++flurries;
                    assert(current.season==Season::Winter && current.weather==Weather::Fair);
                    assert(m>=360 && m<615 && snowfall(duplicate,seed,3000,3120,.18f));
                    assert(!snowfall(current,seed,2600,3000,.5f));
                }
                if (previous!=int(current.weather)) sightings[int(current.weather)]++;
                previous=int(current.weather);
                assert(present(StormActor,current)==(current.weather==Weather::Thunder && current.intensity>=.35f));
                assert(present(MistWalker,current)==(current.weather==Weather::Mist && current.intensity>=.25f));
                assert(present(SpringBird,current)!=present(AutumnBird,current));
                assert(present(SandFlower,current)==(current.season==Season::Spring));
                assert(shifted(Site::Ford,current)==(current.season==Season::Winter));
                assert(shifted(Site::StarVault,current)==(current.weather==Weather::Aurora && current.intensity>=.30f));
                assert(present(SkyMineral,current)==shifted(Site::FallVault,current));
                if (current.weather==Weather::RedMoon) assert(phaseDay(seed,m<240?day-1:day)==4);
                if (current.weather==Weather::Meteor && m==1200) {
                    assert(!meteorLanded(current));
                    assert(meteorLanded(at(seed,day,1201*60000)));
                    assert(meteorLanded(at(seed,day+1,0)));
                    assert(!meteorLanded(at(seed,day+1,4*Hour)));
                    auto midnight=at(seed,day+1,0);
                    assert(showerDay(midnight)==day && showerMinute(midnight)==1440);
                    for(int part=Cinder;part<Meridian;++part) {
                        int minute=impactMinute(part);
                        assert(minute==(part==Cinder?1201:part==Glass?1209:1217));
                        auto arrival=at(seed,day,minute*60000);
                        assert(showerMinute(arrival)==minute && showerDay(arrival)==day);
                    }
                    impact=true;
                }
                if (current.weather==Weather::Aurora && m==1430)
                    throughMidnight|=shifted(Site::StarVault,at(seed,day+1,0));
            }
        }
        assert(throughMidnight && impact && flurries>0 && flurries<seasons[int(Season::Winter)]/10);
        for (int count:sightings) assert(count>0);
        for (int count:seasons) assert(count>0);
        std::printf("Seed %u, 384 days. Intervals sampled: %d clear, %d thunder, %d red moon, %d mist, %d aurora, %d meteor.\n",
            seed,sightings[0],sightings[1],sightings[2],sightings[3],sightings[4],sightings[5]);
    }
}
