// Uses the same seeded paths as the authoritative residents and the distant whale renderer.
#include "cube/WollayLegendRoute.h"
#if __has_include("cube/SoundingCoil.h")
#include "cube/SoundingCoil.h"
#endif
#if __has_include("cube/CoilBreach.h")
#include "cube/CoilBreach.h"
#endif
#if __has_include("cube/CoilSpine.h")
#include "cube/CoilSpine.h"
#endif
#include <cassert>
#include <cmath>
#include <cstdio>

int main() {
    using namespace cube::legends;
    const int seeds[]={2015,2017,763429};
    for(int seed:seeds) {
        int whales=0;
        for(int sx=8192;sx<8256;++sx) for(int sy=8192;sy<8256;++sy) {
            int owners=0;
            for(int dx=0;dx<4;++dx) for(int dy=0;dy<4;++dy)
                owners+=whaleZone(seed,4*sx+dx,4*sy+dy);
            assert(owners<=1);
            whales+=owners;
        }
        assert(whales>0 && whales<85);
        std::printf("Seed %d: %d occupied whale ranges in 4096 sectors.\n",seed,whales);
        const auto key=cube::wollay::landHash(seed,32768,32768);
        int passages=0,visibleMinutes=0;
        Route first{},last{};bool wasPresent=false;
        for(int day=0;day<8;++day)for(int minute=0;minute<1440;++minute) {
            const auto pass=whalePassage(key,day,minute*60000);
            if(pass.present()) {
                const auto r=route(Whale,key,day,minute*60000);
                assert(minute>=360 && minute<=1200 && r.z>=116.f && r.z<=128.01f);
                if(!wasPresent){++passages;first=r;}
                last=r;++visibleMinutes;
            }
            wasPresent=pass.present();
        }
        assert(passages==1 && visibleMinutes>=38 && visibleMinutes<=62);
        assert(std::hypot(last.x-first.x,last.y-first.y)>700.f);
        for(int k=0;k<Count;k++) {
            const auto a=route(Species(k),key,2,7*3600000);
            const auto b=route(Species(k),key,2,7*3600000);
            assert(a.x==b.x && a.y==b.y && a.z==b.z && a.yaw==b.yaw);
        }
        assert(!whalePassage(key,2,86400000-1).present() && !whalePassage(key,3,0).present());
        const auto nightBefore=route(Dragon,key,2,86400000-1),nightAfter=route(Dragon,key,3,0);
        assert(std::hypot(nightBefore.x-nightAfter.x,nightBefore.y-nightAfter.y)<.001f);
        assert(route(Titan,key,2,6*3600000).x>7 && route(Titan,key,2,12*3600000).x==0);
        assert(route(Dragon,key,2,12*3600000).z==0 && route(Dragon,key,2,22*3600000).z>0);
        assert(route(Fox,key,2,12*3600000).x==-25 && night(23*3600000));
#ifdef NOVA_DRAGON_AIR_WEIGHT
        int perSpecies[2]={};
        for(int px=2032;px<2040;++px)for(int py=2045;py<2053;++py) {
            int owners=0;
            for(int dx=0;dx<16;++dx)for(int dy=0;dy<16;++dy)for(int species=0;species<2;++species) {
                const int zx=16*px+dx,zy=16*py+dy;
                if(!dragonTerritory(seed,zx,zy,species!=0))continue;
                assert(dx>=2 && dx<14 && dy>=2 && dy<14);
                const auto slot=cube::wollay::landHash(species?unsigned(seed)+191:unsigned(seed)^0x4d6771u,zx,zy);
                assert(species?slot%103==3:slot%12==0);
                ++owners;++perSpecies[species];
            }
            assert(owners<=1);
        }
        assert(perSpecies[0]>0 && perSpecies[1]>0);
        assert(!clearOfTown(350,160,0,0,200) && !clearOfTown(968,0,0,0,200));
        assert(clearOfTown(969,0,0,0,200));
        const RoadReach hillside{20.,-35.,20.,105.,4.};
        assert(hillside.close(100,60) && !hillside.close(109,60));
        for(int edge:{298,300,1140,1142}) {
            const auto before=route(Dragon,key,2,edge*60000-1),after=route(Dragon,key,2,edge*60000+1);
            assert(std::hypot(after.x-before.x,after.y-before.y)<.005f && std::abs(after.z-before.z)<.005f);
        }
        assert(dragonAirWeight(299*60000)==.5f && dragonAirWeight(1141*60000)==.5f);
#endif
    }
#if __has_include("cube/SoundingCoil.h")
    // The real Setar vessel crossed the stationary crest while the original
    // center was 4.316 blocks in the air. Reconstructed centers stay in water.
    assert(route(Serpent,938332153u,1,37227600).z<0);
    const auto swimming=route(Serpent,938332153u,1,37227600);
    const auto spawnFoot=swimming.z-sounding::BodyHeight*.5f;
    assert(std::abs(spawnFoot+sounding::BodyHeight*.5f-swimming.z)<.0001f);
    assert(sounding::swept(1.5f,.8f,1.08f,3,0));   // A boat left in the traveled mouth sweep.
    assert(!sounding::swept(1.5f,3.f,1.08f,3,0)); // A helmswoman steered clear during the tell.
    assert(!sounding::swept(1.5f,.8f,8.f,3,0));   // A glider passing over the swell.
    assert(!sounding::swept(10.f,.1f,1.08f,3,0)); // Future path has not yet been struck.
    assert(sounding::ease(-.2f)==0.f && sounding::ease(1.5f)==1.f);
    assert(sounding::WarningSeconds>2.f && sounding::RestSeconds>35.f);
#endif
#if __has_include("cube/CoilBreach.h")
    const float raised=sounding::breach(-.56f);
    assert(raised>.999f && sounding::breach(-5.65f)==0.f);
#if __has_include("cube/CoilSpine.h")
    for(int time=0;time<64000;time+=1000) {
        const sounding::Swell surface(-.56f,time,751),deep(-5.65f,time,751);
        assert(-.56f+surface.headLift()>1.f);
        bool waterBetween=false,farCrest=false;
        auto previous=surface.at(0);
        for(int j=1;j<=sounding::SpineLinks;++j) {
            const auto n=surface.at(j),low=deep.at(j);
            assert(n.y<previous.y && n.width<previous.width);
            assert(-5.65f+low.z+low.width*.5f<1.f);
            const float top=-.56f+n.z+n.width*.38f;
            if(top<.80f)waterBetween=true;
            else if(top>1.05f && waterBetween)farCrest=true;
            previous=n;
        }
        assert(waterBetween && farCrest);
    }
#else
    assert(-.56f+3.15f*raised>2.4f && -.56f+sounding::neck(raised,0)>1.7f);
    for(int joint=1;joint<8;++joint)
        assert(sounding::neck(raised,joint)<sounding::neck(raised,joint-1));
    assert(-.56f+sounding::neck(raised,7)<-1.f);
#endif
    int count=0,left=0,right=0;double front=-20.,back=20.;
    sounding::splitWake({0,0},{0,1},.4,[&](const cube::shore::Point (&quad)[4],double fade) {
        assert(fade>0. && fade<1.);
        for(auto p:quad) {
            if(p.x<0.)++left;else ++right;
            front=(std::max)(front,p.y);back=(std::min)(back,p.y);
        }
        ++count;
    });
    assert(count==12 && left==right && left==24 && front>1.5 && back< -4.);
    std::puts("The surfaced head, connected articulated spine and two clipped banks of foam passed.");
#endif
    std::puts("PASS whale region ownership, flight and descent, clock restart, midnight continuity, titan and nocturnal routes");
}
