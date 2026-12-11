// Standalone host fixture. Reuse the kitchen's existing world, actor and field fixtures.
#define main campRecipeRegression
#include "a_pot_for_two.cpp"
#undef main
#include "cube/CampActionMenu.h"
namespace {
void confirmOffer(World &w) {
    using namespace wollay;
    expect(w.m_database.open(":memory:"),"scratch host");w.m_day=2;
    for(int x=45;x<85;++x)for(int y=45;y<85;++y)patch(w,x,y);
    auto &zone=*w.zone(0,0);Camp c;c.owner[0]=1;c.x=c.y=64;
    for(auto &h:c.elevation)h=3;expect(saveCamps(w,zone,{c}),"legacy camp");
    prepareCamp(w,zone);const int k=zone.m_travelCampBase+Kettle;
    auto &o=zone.m_objects[k];const auto rim=o.position;
    auto &who=person(w,4,rim+P(0,1.2f,1.f));
    Zone::ZoneItem d;d.position=rim+P(.3f,1.f,.25f);d.dropDay=w.m_day;
    d.item.category=ItemCategoryMaterial;d.item.id=MaterialItemMushroom;zone.m_items.push_back(d);
    const auto *offered=campMenuOffering(w,zone,o,who);expect(offered && offered->id==MaterialItemMushroom,"offer shown before commit");
    Interaction a{};a.type=InteractionUseObject;a.position={0,0,k};a.homeOwner[0]=1;
    a.homeRevision=campRevision(o);a.pickupKey=CampMenuOffer;a.item=*offered;
    zone.m_items.front().item.id=MaterialItemPumpkin;
    ServerUpdates out;std::set<Zone*> changed;operateCamp(w,who,a,out,changed);
    expect(zone.m_items.size()==1 && !o.occupantId && a.homeRevision==campRevision(o),"changed offer cannot substitute another action");
    a.item=zone.m_items.front().item;operateCamp(w,who,a,out,changed);
    expect(zone.m_items.empty() && o.occupantId==stew::Pumpkin,"explicit selection commits");
    operateCamp(w,who,a,out,changed);expect(campRevision(o)==a.homeRevision+1,"stale click does not repeat");
    expect(camp_actions::handles(Kettle) && camp_actions::handles(Tent) && !camp_actions::handles(FirstBed),"station choice scope");
}
}
int main() {
    {auto w=std::make_unique<World>(nullptr,false);kitchen(*w);}
    {auto w=std::make_unique<World>(nullptr,false);confirmOffer(*w);}
    std::puts("PASS post-interaction offer matches the displayed item, stale and substituted selections are rejected, ordinary camp recipes still operate.");
    return 0;
}
