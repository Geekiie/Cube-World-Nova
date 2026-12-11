#include "WollayJourney.cpp"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;
static void check(bool ok,const char *why){if(!ok){std::fprintf(stderr,"Failed: %s\n",why);std::exit(1);}}
int main() {
    auto heap=std::make_unique<World>(nullptr,false);auto &w=*heap;w.m_regions[0][0]=new Region;
    auto *zone=new Zone;w.m_regions[0][0]->m_zones[0][0]=zone;zone->m_position={0,0};
    Creature diver(45),lower(2),upper(99),nearest(43),next(42),extra(1),friendPlayer(15);
    using P=plasma::Vector<3,Fixed>;
    auto set=[&](Creature &c,const P &where,bool player) {
        auto &e=c.m_entityData;e.position=where;e.hp=30;e.level=3;e.appearance.size={.8f,.8f,1.6f};
        e.hostilityType=player?HostilityPlayer:HostilityEnemy;w.m_creatures[c.m_id]=&c;
    };
    const P start(Fixed(31)+.5f,Fixed(30)+.5f,Fixed(18)),end(start[0],start[1],Fixed(8));
    set(diver,end,true);set(lower,{start[0],start[1],10},false);set(upper,{start[0],start[1],15},false);
    const auto full=journey::firstTouch(w,diver,start,end,false);
    check(full.foe==&upper && float(full.at[2])>15.5f && float(full.at[2])<16.f,"first body on descent and actual contact");
    P middle(start[0],start[1],Fixed(16));const auto split=journey::firstTouch(w,diver,start,middle,false);
    check(split.foe==full.foe && std::abs(float(split.at[2]-full.at[2]))<.001f,"short and long frames choose same place");
    set(friendPlayer,{start[0],start[1],17},true);check(journey::firstTouch(w,diver,start,end,false).foe==&upper,"friendly traveler");
    set(nearest,{Fixed(32)+.55f,start[1],Fixed(15)+.6f},false);set(next,{Fixed(29)+.95f,start[1],Fixed(15)+.6f},false);
    set(extra,{start[0],Fixed(32)+.35f,Fixed(15)+.6f},false);
    auto follow=journey::diveNeighbors(w,diver,full);
    check(follow.size()==2 && follow[0].second==nearest.m_id && follow[1].second==next.m_id,"only closest two reachable friends of the target");
    for(int x=28;x<=33;++x)for(int y=29;y<=32;++y)w.setBlock(x,y,17,solidCube,zone);
    check(!journey::firstTouch(w,diver,start,end,false).foe,"roof between dive and creature");
    check(!journey::firstTouch(w,diver,{Fixed(36),start[1],17},{Fixed(36),start[1],9},false).foe,"sideways miss");
    check(!journey::plausibleDive(start,end,16) && journey::plausibleDive(start,end,230) &&
          !journey::plausibleDive(start,{104,105,23},600),"packet gaps and unrelated relocation");
    w.m_creatures.clear();
    std::puts("PASS: earliest swept glider contact, body surface, short and long steps, allies, nearby follow-through order and limit, terrain occlusion, clear miss and position discontinuity.");
}
