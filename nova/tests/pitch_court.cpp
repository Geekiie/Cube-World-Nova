#include "cube/AshArchive.h"
#include "cube/PitchCourt.h"
#include <cassert>
#include <cstdio>
#if __has_include("cube/BellCasting.h")
#include "cube/BellCasting.h"
#include "cube/WollayScar.h"
#endif

int main() {
    namespace pipes=cube::pitchcourt;
    namespace ash=cube::ash;
    int mouths=0,routes=0;
    for(int seed=0;seed<180;++seed) {
        const auto room=ash::plan(unsigned(seed),-pipes::Sector);
        for(int side=0;side<2;++side) {
            const int x=pipes::x(side),y=pipes::y(side),outer=side?1:-1;
            assert(pipes::nearest(x,y)==side && pipes::audible(x,y,0));
            assert(pipes::ringing(pipes::Singing,side,side));
            assert(!pipes::ringing(pipes::Singing,side,1-side));
            assert(!pipes::ringing(pipes::Quiet,side,side));
            assert(!pipes::ringing(pipes::Stopped,side,side));
            for(int tube=-1;tube<=1;++tube) {
                const auto col=ash::column(room,x+3*tube,y+3*outer);
                assert(col.open && !col.wet && col.roof-col.floor>=13);
                ++mouths;
            }
            const auto start=ash::column(room,x,0);
            int previous=start.floor;
            for(int forward=0;forward<=10;++forward) {
                const auto col=ash::column(room,x,forward*outer);
                assert(col.open && !col.wet && !col.masonry && col.roof-col.floor>=6);
                assert(std::abs(col.floor-previous)<=1);
                previous=col.floor;++routes;
            }
        }
    }
#ifdef NOVA_PIPE_CAST_COMMITMENT
    assert(pipes::keeperCommitted(pipes::Singing) && pipes::keeperCommitted(pipes::Stopped));
    assert(!pipes::keeperCommitted(pipes::Quiet));
#endif
    assert(!pipes::audible(1,0,0) && !pipes::audible(66,8,15));
    assert(pipes::CallMs>=5500 && pipes::HeldMs>=4000 && pipes::RestMs>=2000);
#if __has_include("cube/BellCasting.h")
    namespace bells=cube::bellcasting;
#ifdef NOVA_ARCHIVE_MOULD_CONTROL
    using cube::wollay::ScarMark;using cube::wollay::ScarStation;
    assert(cube::wollay::castingMould(ScarMark|int(ScarStation::TenorMould)));
    assert(cube::wollay::castingMould(ScarMark|int(ScarStation::AltoMould)));
    assert(!cube::wollay::castingMould(0) && !cube::wollay::castingMould(ScarMark|int(ScarStation::QuenchWheel)));
#endif
    int mouldPaths=0;
    for(int seed=0;seed<180;++seed) {
        const auto court=ash::plan(unsigned(seed),-bells::Sector);
        for(int i:{bells::Low,bells::High}) {
            const int x=bells::x(i),y=bells::y(i),wx=bells::x(bells::Trough);
            for(int j=0;j<=36;++j) {
                const auto c=ash::column(court,wx+(x-wx)*j/36,y*j/36);
                assert(c.open && !c.wet && !c.masonry && c.floor==ash::courtFloor(court) && c.roof-c.floor>7);
                ++mouldPaths;
            }
            const auto shell=ash::column(court,x,y+(y<0?-3:3));
            assert(shell.open && shell.roof-shell.floor>8);
            assert(bells::lineGap(x,y,x,y,71,0)<.01f);
            assert(bells::lineGap(wx,0,x,y,71,0)>3.f);
        }
    }
    bells::Pour attempt;
    assert(bells::canStart(attempt,bells::Low) && bells::canStart(attempt,bells::High));
    for(int phase:{bells::Wax,bells::Gold,bells::Pealing}) {
        attempt.phase=phase;
        assert(!bells::canStart(attempt,bells::Low) && !bells::canStart(attempt,bells::High));
        assert(bells::canQuench(attempt)==(phase==bells::Gold));
    }
    attempt.phase=bells::Cooling;attempt.station=bells::Low;
    assert(!bells::canStart(attempt,bells::High));attempt.age=bells::SettleMs;
    assert(!bells::canStart(attempt,bells::Low) && bells::canStart(attempt,bells::High));
    assert(!bells::canQuench(attempt) && !bells::canStart(attempt,bells::Trough));
    std::printf("%d flat dry casting-to-quench steps. Both moulds, fire lane, cooling and early water passed.\n",mouldPaths);
#endif
    std::printf("%d flue columns, %d traversable approach cells, both register pitches, wrong stop and quiet intervals passed.\n",mouths,routes);
}
