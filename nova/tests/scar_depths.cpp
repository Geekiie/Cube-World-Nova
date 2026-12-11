#include "cube/WollayScar.h"
#include <cassert>
#include <cstdio>
#include <initializer_list>

using namespace cube::wollay;
using S=ScarStation; using R=ScarReply;

static void corridor(const ScarFloor &f,int phase,int y)
{
    for(int x=-38;x<=40;++x)
        for(int h=1;h<=4;++h) assert(scarVoxel(f,x,y,h,phase)==ScarBlock::Air);
}
static void milestones(int seed)
{
    auto p=crownPlan(seed);
    for(int slot : {1,10,100,300,1207,ScarSlots,-1,-4,-9}) {
        auto z=scarZoneAt(p,slot);
        assert(scarZoneSlot(p,z.u,z.v)==slot);
        assert(scarZoneSlot(p,z.u+1,z.v)==0);
        auto f=scarFloor(p,slot);
        for(int phase : {0,1}) {
            corridor(f,phase,-10); corridor(f,phase,10);
            for(int y=-10;y<=10;++y) for(int h=1;h<=4;++h) {
                assert(scarVoxel(f,-35,y,h,phase)==ScarBlock::Air);
                assert(scarVoxel(f,40,y,h,phase)==ScarBlock::Air);
            }
            assert(scarVoxel(f,0,0,2,phase)==(phase?ScarBlock::Gate:ScarBlock::Air));
            assert(scarVoxel(f,-46,0,3,phase)!=ScarBlock::Air);
        }
        assert(f.height>=9 && f.height<=15);
        if (slot==1||slot==10||slot==100||slot==300)
            assert(f.layer==(slot==1?0:slot==10?1:slot==100?2:3));
    }
    assert(scarSlot(int64_t(ScarSlots)+301)==301);
    assert(scarSlot(INT64_MAX)>0 && scarSlot(INT64_MAX)<=ScarSlots);
    assert(scarPhase(0,0)!=scarPhase(0,1800000));
}
static void expedition()
{
    ScarLedger s;
    assert(!useScarStation(s,S::Seal,0,true).move);
    assert(useScarStation(s,S::Bell,0,true).reply==R::Wrong);
    useScarStation(s,S::Leaf,0,true);
    assert(!useScarStation(s,S::Seal,0,true).move);
    useScarStation(s,S::Bell,0,true);
    assert(useScarStation(s,S::Seal,0,true).move && s.active==-1);
    for(int n=1;n<ArchiveRooms;++n) {
        assert(useScarStation(s,S::Deeper,-n,true).move);
        assert(s.active==-n-1 && validScarLedger(s));
        if (n==3) {
            assert(s.archiveAnchor==4);
            assert(useScarStation(s,S::Exit,-4,false).move && s.active==0);
            assert(useScarStation(s,S::Seal,0,true).move && s.active==-4);
        }
    }
    assert(!useScarStation(s,S::Deeper,-9,false).move && !s.archiveDone);
    assert(useScarStation(s,S::Deeper,-9,true).reply==R::Finished && s.archiveDone && !s.active);
}
static void descent()
{
    ScarLedger s;
    assert(!useScarStation(s,S::Deeper,1,true).move && s.deepest==0);
    assert(useScarStation(s,S::Mouth,0,true).move && s.active==1);
    for(int n=1;n<=300;++n) {
        if (n%10==0) assert(!useScarStation(s,S::Deeper,n,false).move);
        assert(useScarStation(s,S::Deeper,n,true).move && s.deepest==n+1);
    }
    assert(useScarStation(s,S::Hidden,301,true).reply==R::Secret && s.discoveries);
    assert(useScarStation(s,S::Exit,301,false).move && !s.active && s.anchor==300);
    ScarLedger reloaded=s;
    assert(validScarLedger(reloaded));
    assert(useScarStation(reloaded,S::Mouth,0,true).move && reloaded.active==300);
    assert(!useScarStation(reloaded,S::Deeper,301,true).move);
    assert(useScarStation(reloaded,S::Back,300,true).move && reloaded.active==299);
    assert(reloaded.deepest==301 && reloaded.anchor==300);
    reloaded.active=ScarSlots; reloaded.deepest=ScarSlots;
    assert(useScarStation(reloaded,S::Deeper,ScarSlots,true).move);
    assert(reloaded.active==ScarSlots+1 && scarSlot(reloaded.active)==1);
}
int main()
{
    for(int seed:{2015,2017,763429}) milestones(seed);
    expedition(); descent();
    std::puts("PASS sealed archive, two traversable lanes in both shutter phases, expedition return, boss gates, Scar 1/10/100/300, resume and continuing descent");
}

