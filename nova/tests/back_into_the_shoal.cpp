#include "WollayFishing.cpp"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;
static void check(bool v,const char *m){if(!v){std::fprintf(stderr,"%s\n",m);std::exit(1);}}
int main(){
    auto w=std::make_unique<World>(nullptr,false);w->m_hasMarketWard=true;w->m_day=12;check(w->m_database.open("release.db"),"open");
    auto *r=new Region;w->m_regions[0][0]=r;auto *bank=new Zone;r->m_zones[0][0]=bank;
    Creature p(31);auto *fish=new Creature(839);w->m_creatures[fish->m_id]=fish;
    auto &e=p.m_entityData;e.hp=5;e.hostilityType=HostilityPlayer;e.position={40,45,20};p.m_legacySeal[0]=31;
    fish->m_entityData.hp=7;fish->m_entityData.position={41,45,19};fish->m_entityData.questZone[2]=angling::FishTag|angling::Perch;
    fish->m_behavior=new angling::School;fish->m_fishingOwner=p.m_id;p.m_line.active=p.m_line.longRod=true;p.m_line.hooked=fish->m_id;
    Interaction a;a.type=InteractionFish;a.homeRevision=tackle_menu::OnLine;a.position={1000,0,0};a.pickupKey=angling::MeasureRelease;
    std::set<Zone*> changed;ServerUpdates out;
    a.item.modifier=angling::fishMark(fish->m_id)+1;angling::input(*w,p,a,out,changed);check(!p.m_line.measureRelease,"stale fish");
    a.item.modifier=angling::fishMark(fish->m_id);angling::input(*w,p,a,out,changed);
    check(p.m_line.measureRelease && !out.rods.empty() && angling::cueFish(out.rods.back().flags)==a.item.modifier,"armed by correct angler");
    a.pickupKey=angling::KeepLanding;angling::input(*w,p,a,out,changed);check(!p.m_line.measureRelease,"can keep instead");
    a.pickupKey=angling::MeasureRelease;angling::input(*w,p,a,out,changed);
    check(angling::letFishSwim(*w,p,*fish,angling::Perch,out) && !p.m_line.active && !fish->m_fishingOwner && fish->m_entityData.hp==7 &&
        angling::schoolOf(*fish)->wary() && bank->m_items.empty(),"same live fish swims away");
    check(!out.scarPassages.empty() && out.scarPassages.back().reply==angling::LiveMeasure &&
        angling::validLength(angling::Perch,out.scarPassages.back().deepest),"one real measurement");
    check(!angling::letFishSwim(*w,p,*fish,angling::Perch,out),"no repeat");
    std::puts("PASS: marked hooked fish, reversible choice, signed measured length, live startled return and no duplicate fish.");
}
