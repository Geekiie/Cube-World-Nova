// Standalone math and catalogue checks. No game, audio or window initialization.
#include "cube/AttackPose.h"
#include "cube/CombatCombos.h"
#include <cassert>
#include <cstdio>

using namespace cube;
using namespace cube::attack_motion;

static int samples;
static void check(int id) {
    const Profile m=profile(id);
    assert(m && m.release>0 && m.release+(m.beats-1)*m.period+40 < m.length);
    assert(m.commit()>=m.release && m.commit()<=m.length);
    for (int variant=0; variant<4; ++variant) {
        auto at=[&](int ms) { return sample(m, ms, variant==1, variant==2, variant==3); };
        assert(at(0).weight==0 && at(m.length).weight==0 && at(m.release).weight>.95f);
        for (int ms=0; ms<m.length; ++ms) {
            const Pose p=at(ms);
            for (auto v : {p.right,p.left,p.wrist,p.off})
                for (int axis=0;axis<3;++axis) assert(std::isfinite(v[axis]));
            assert(std::isfinite(p.turn+p.twist+p.bank+p.lean+p.stride+p.dip+p.lift));
            assert(p.weight>=0.f && p.weight<=1.001f);
            if (p.grip) assert(std::fabs((p.right-p.left).length()-1.8f)<.001f);
            if (ms>0) {
                const Pose before=at(ms-1);
                if((p.right-before.right).length()>=.5f || (p.left-before.left).length()>=.5f)
                    std::fprintf(stderr,"Discontinuous hand: ability %d, variant %d at %d ms\n",id,variant,ms);
                assert((p.right-before.right).length()<.5f && (p.left-before.left).length()<.5f);
                assert(std::fabs(p.turn-before.turn)<2.f && std::fabs(p.lean-before.lean)<2.f);
            }
            ++samples;
        }
    }
}
int main() {
    using namespace skill_tree;
    int techniques=0, elemental=0, arts=0;
    for (int i=0;i<TechniqueTotal;++i) {
        const auto &t=technique(i);
        if (t.flags & TkHit) {
            assert(t.sound>=0 || t.hitSound>=0);
            assert(t.look<LkLookCount);
            check(tid(i));
            ++techniques;
        } else assert(!profile(tid(i)));
    }
    for (int i=0;i<=AnimationNovaCombo;++i) assert(!profile(i));
    for (int i=AbilityAssassinate;i<=AbilityShadowBind;++i) { check(i); ++arts; }
    for (int i=element_arts::First;i<=element_arts::Last;++i) {
        if ((i<=3205 || (i>=3220 && i<=3225)) && i!=element_arts::GraniteSkin && i!=element_arts::Overcharge) {
            check(i); ++elemental;
        } else assert(!profile(i));
    }
    int journeys=0;
    for (int art=1;art<=journey::LastArt;++art) {
        int loaded=0, released=0;
        const auto wind=journeyProfile(art,true,500,2000,loaded);
        if (!wind) continue;
        const auto swing=journeyProfile(art,false,0,420,released);
        assert(wind.action==swing.action && loaded==released);
        assert(sample(wind,loaded,true,false,false).weight>.99f);
        assert(sample(swing,released+420,true,false,false).weight==0);
        ++journeys;
    }
    assert(journeys==12);
    const starter::Loadout *gear=nullptr;
    assert(starter::loadouts(ClassWarrior,gear)>0);
    const auto club=starter::piece(gear[0].right);
    assert(club.isTwoHanded() && starter::index(club)==starter::KnottedClub);
    assert(starter::piece(starter::RibGreatblade).isTwoHanded());
    for(int id:{603,627,686,726,745,749,789,790,808,825,868,883}) {
        assert(node(id) && node(id)->kind!=KindActive);
    }
    const Profile volley=profile(tid(TkVolley));
    assert(volley.release<technique(TkVolley).delayMs);
    assert(sample(volley,volley.release-1,true,true,false).arrow);
    assert(!sample(volley,volley.release,true,true,false).arrow);
    for(int id:{TkHamstring,TkReave,TkRuneBlade}) {
        auto m=profile(tid(id));
        assert(std::abs(sample(m,m.release,true,true,false).wrist[1]-90.f)<10.f);
    }
    float distance=0;
    for(int t=0;t<1000;t+=17)distance+=14.f*(chargeFraction(t+17)-chargeFraction(t));
    assert(std::abs(distance-14.f)<.001f);
    using namespace combo;
    for (bool held : {false,true}) {
        const int moves[]={GreatReturn,GreatBreaker,GreatReap,GreatWheel,GreatBackhand,GreatCascade};
        int current=greatStep(0,held);
        assert(current==GreatCross);
        const Move *opener=find(current);
        assert(opener && opener->a+opener->s/2==401 && greatLinkTime(opener->a,opener->s)==554);
        for(int pass=0;pass<12;pass++) {
            int cycle=0;
            float power=0;
            for(int next:moves) {
                if(next==GreatWheel && !held)continue;
                current=greatStep(current,held);
                const Move *m=find(current);
                assert(current==next && m && m->pose==AnimationNovaCombo);
                assert(m->hits==1 && !m->lock && !(m->flags & Finisher));
                const int link=greatLinkTime(m->a,m->s);
                for(int dt:{8,16,33,50})for(int t=dt;t<link;t+=dt)
                    assert(greatQueue(t,link,dt)>link-t+dt);
                assert(link>=394 && link<=630);
                cycle+=link;power+=m->damage;
            }
            assert(cycle==(held?2898:2268));
            assert(std::abs(power-(held?6.60f:5.43f))<.001f);
        }
    }
    std::printf("%d techniques, %d elemental attacks, %d class arts, 12 Journey transitions, %d poses, 12 greatsword loops per input passed\n",
                techniques,elemental,arts,samples);
}
