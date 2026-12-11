#include "cube/WollayOldVoices.h"
#include "cube/OldCourtPlan.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <set>
using namespace cube::voices;

static void checkBuriedCourts()
{
    std::set<unsigned> layouts[4];
    for(int seed:{2015,2017,763429,1,25}) {
        const auto crown=cube::wollay::crownPlan(seed,true);
        for(int culture=Engine;culture<=Dwarven;++culture) {
            const auto plan=oldCourtPlan(crown,culture);
            unsigned signature=2166136261u;
            int deepest=0, inlays=0, lowered=0;
            for(int x=-30;x<=30;++x)for(int y=-30;y<=24;++y) {
                const auto world=site(crown,culture,x,y);
                const auto local=cube::wollay::crownLocal(crown,world.u,world.v);
                assert(local.u-processionU(crown,culture)==x && local.v-96==y);
                const int cut=courtExcavation(plan,culture,x,y);
                assert(cut>=0 && cut<=2);
                assert(std::abs(cut-courtExcavation(plan,culture,x+1,y))<=1);
                assert(std::abs(cut-courtExcavation(plan,culture,x,y+1))<=1);
                if(std::abs(x)<=21 || y==24 || y==-30)assert(cut==0);
                deepest=std::max(deepest,cut);
                const bool inlaid=courtInlay(plan,culture,x,y);
                const int rib=loweredMeridianRib(plan,culture,x,y);
                inlays+=int(inlaid);lowered+=rib;
                signature=(signature^(unsigned(cut)+4u*unsigned(inlaid)+8u*unsigned(rib)))*16777619u;
            }
            assert(deepest==(culture==Dwarven?0:2) && inlays>0);
            assert((lowered>0)==(culture==Celestial));
            layouts[culture].insert(signature);
            if(culture==Dwarven) {
                assert(weatheredCourtStone(plan,culture,23*plan.bank,plan.offset,3,Blockwork)==Empty);
                assert(weatheredCourtStone(plan,culture,26*plan.bank,plan.offset,3,Blockwork)==Blockwork);
            }
        }
    }
    for(const auto &visible:layouts)assert(visible.size()>=3);
}

int main()
{
    checkBuriedCourts();
    for(int seed:{1,25,936,78125}) {
        auto p=cube::wollay::crownPlan(seed);
        std::set<int> artifacts;std::set<std::pair<int,int>> sites;
        for(int k=Engine;k<=Grove;++k) {
            auto c=site(p,k);
            for(int x:{-48,47})for(int y:{-29,41}){
                auto q=site(p,k,x,y);assert(q.u/256==c.u/256 && q.v/256==c.v/256);
            }
            assert(sites.emplace(c.u/256,c.v/256).second);
            if(k<Grove) assert(artifacts.insert(artifactCode(p,k)).second);
        }
    }
    std::set<int> solids;
    for(int k=0;k<4;++k) {
        int count=0;
        for(int x=-29;x<=29;++x)for(int y=-23;y<=23;++y)for(int h=1;h<=23;++h)
            count+=architecture(k,x,y,h)!=Empty;
        assert(count>100 && solids.insert(count).second);
        for(int y=-30;y<=-5;++y) {
            assert(architecture(k,5,y,1)==Empty || k==Engine || k==Dwarven);
            int dz=depth(k,y+1)-depth(k,y);assert(dz>=-1 && dz<=1);
        }
    }
    assert(architecture(Dwarven,0,-16,1)==Empty && architecture(Dwarven,0,0,11)==Blockwork);
    assert(architecture(Giants,0,-10,22)==Blockwork);
    assert(architecture(Celestial,7,-7,13)==Gold);
    assert(architecture(Engine,20,11,5)==Metal);
    Memory s;assert(valid(s));
    for(int k=0;k<4;++k){
        auto a=visit(s,k,Tablet);assert(a.reply==History && !a.move && s.words==((1<<(k+1))-1));
        Memory loaded;std::memcpy(&loaded,&s,sizeof(s));assert(valid(loaded));s=loaded;
    }
    assert(visit(s,Grove,RootArch).reply==Turn && !s.step);
    assert(visit(s,Grove,ShadeArch).reply==Fold && s.step==1);
    assert(visit(s,Grove,RootArch).reply==Turn && s.step==0);
    assert(visit(s,Grove,ShadeArch).reply==Fold && visit(s,Grove,StarArch).reply==Fold);
    auto gate=visit(s,Grove,RootArch);assert(gate.underground && gate.move && s.step==0);
    assert(visit(s,Grove,Dais).reply==Prayer && s.heard);
    assert(visit(s,Grove,Return).move);
    for(int a=0;a<3;++a) {
        const float x=3.f+13.f*a;
        assert(thresholdCrossed(x,16.f,x,19.f,1.8f)==a);
        assert(thresholdCrossed(x+4.f,16.f,x+4.f,19.f,1.8f)<0);
        assert(thresholdCrossed(x,19.f,x,20.f,1.8f)<0);
        assert(thresholdCrossed(x,16.f,x,19.f,-12.f)<0);
        assert(thresholdCrossed(x,8.f,x,21.f,1.8f)<0);
    }
    assert(inscription(0)==L"SHAD / ASTRA / RAD / UNA");
    assert(inscription(3)==L"shade / star / RAD / UNA");
    assert(inscription(15)==L"shade / star / root / beneath");
    int stormDay=0;
    assert(stormTracks(19,19*3600000,stormDay) && stormDay==19);
    assert(stormTracks(20,5*3600000,stormDay) && stormDay==19);
    assert(!stormTracks(20,6*3600000,stormDay));
    int quiet=0;
    assert(!listening(1900,quiet,false));assert(!listening(500,quiet,true) && quiet==0);
    assert(!listening(2300,quiet,false));assert(listening(100,quiet,false));
    assert(resonance(104,0)==0 && resonance(95,0)==1 && resonance(32,0)==2 && resonance(18,0)==3 && resonance(2,1)==4);
    std::puts("Four distinct civilizations, site bounds, reachable dwarf stair, word persistence, forest listening, relic gradient, folded passage and return passed.");
}
