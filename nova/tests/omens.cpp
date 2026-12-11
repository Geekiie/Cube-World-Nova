#include "cube/WollayOmens.h"
#include <array>
#include <cassert>
#include <cstdio>

int main()
{
    using namespace cube::omen;
    // The walkable stone cores lie outside the updraft. The two marked
    // currents have different effects and both finish below the summit.
    for(int tread=0;tread<12;++tread) {
        const float x=tread*2+.5f,y=(tread/3)%3+.5f,h=tread*2+3.f;
        assert(windglassCurrent(x,y,h,1.f)==0.f);
        assert(windglassCurrent(x,-2.f,h,1.f)<0.f);
        assert(windglassCurrent(12.f+.19f*h,6.f,h,1.f)>35.f);
    }
    assert(windglassCurrent(23.f,6.f,31.f,1.f)==0.f);
    assert(windglassCurrent(19.f,6.f,20.f,0.f)==0.f);
    assert(windglassCurrent(19.f,-8.f,20.f,1.f)==0.f);
    for (auto seed:{2015,2017,763429}) {
        std::array<int,8> sampled{},days{};
        for (int day=0;day<768;day++) {
            std::array<bool,8> seen{};
            for (int m=0;m<1440;m+=5) {
                auto w=window(seed,day,m*60000);
                auto peer=window(seed,day,m*60000);
                assert(w.kind==peer.kind && w.strength==peer.strength && w.key==peer.key);
                sampled[w.kind]++;seen[w.kind]=true;
                if (w.kind!=Quiet) {
                    assert(cube::sky::at(seed,day,m*60000).weather==cube::sky::Weather::Fair);
                    assert(w.strength>0 && w.strength<=1);
                }
                assert(actors(Spirit,w.kind)==(w.kind==Veil));
                assert(actors(Pollen,w.kind)==(w.kind==Bloom));
                assert(actors(OrchardGuest,w.kind)==(w.kind==Bloom));
                if (w.kind==Phantom) {
                    assert(shipRun(w)>=0.f && shipRun(w)<=1.f);
                    if (m==0) {
                        auto last=window(seed,day-1,1439*60000);
                        assert(last.kind==Phantom && std::abs(shipRun(last)-shipRun(w))<.06f);
                    }
                } else assert(shipRun(w)==0);
                if (w.kind==Flowers && w.minute%10==0) {
                    Window later=w;later.minute+=1;
                    assert(flowerFront(later,5)-flowerFront(w,5)==5);
                    assert(flowerFront(w,6)-flowerFront(w,5)==1024);
                }
            }
            for(int k=0;k<8;k++) if(seen[k]) days[k]++;
        }
        for(int k=1;k<8;k++) assert(days[k]>0 && days[k]<105);
        assert(sampled[Quiet]>768*288*.88);
        std::printf("Seed %d over 768 days: %d veil, %d fractures, %d phantom, %d flowers, %d hollow, %d bloom, %d eclipses.\n",
                    seed,days[1],days[2],days[3],days[4],days[5],days[6],days[7]);
    }
}
