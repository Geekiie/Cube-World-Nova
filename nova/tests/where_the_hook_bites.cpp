#include "WollayJourney.cpp"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;
static void check(bool ok,const char *why){if(!ok){std::fprintf(stderr,"Failed: %s\n",why);std::exit(1);}}
int main() {
    auto owner=std::make_unique<World>(nullptr,false);auto &w=*owner;w.m_regions[0][0]=new Region;
    auto *z=new Zone;w.m_regions[0][0]->m_zones[0][0]=z;z->m_position={0,0};
    Creature c(18);auto &e=c.m_entityData;e.hp=100;e.hostilityType=HostilityPlayer;e.appearance.size={.8f,.8f,1.8f};
    e.equipment.special.category=ItemCategorySpecial;e.equipment.special.id=journey::Hook;
    using Point=cliff_hook::Point;using Vec=cliff_hook::Vec;
    const Point from(Fixed(24)+.5f,Fixed(30)+.5f,Fixed(8)+.5f);e.position=from;
    const Vec forward(1,0,0);const Block stone({103,106,117},BlockRock),wood({98,76,55},BlockTree),leaf({61,145,76},BlockLeaves);
    for(int x=23;x<64;++x)w.setBlock(x,30,3,stone,z);
    auto place=[&](int x,int level,const Block &b){w.setBlock(x,30,level,b,z);};
    cliff_hook::Seat seat{};check(!cliff_hook::find(w,c,from,{0,0,0},seat),"no aim");
    place(55,8,stone);check(!cliff_hook::find(w,c,from,forward,seat),"past throw length");
    place(31,8,leaf);check(!cliff_hook::find(w,c,from,forward,seat),"foliage");
    place(31,8,wood);check(cliff_hook::find(w,c,from,forward,seat) && seat.rim && int(seat.top[2])==9,"actual trunk lip");
    float distance=0;Vec force;check(journey::aimHook(w,c,from,forward,force,distance) && c.m_journey.hookPoint==seat.point &&
        c.m_journey.hookLedge && !journey::aimHook(w,c,from,forward,force,distance),"prompt and cast share the seat");
    place(31,10,stone);const Point under(Fixed(30)+.5f,Fixed(30)+.5f,Fixed(8)+.5f);e.position=under;
    ServerUpdates out;check(!journey::mantle(w,c,out) && !c.m_journey.hookLedge && out.journeyCues.empty(),"new head obstruction does not launch into ceiling");
    c.m_journey.hookTime=0;c.m_journey.hookRest=0;
    check(cliff_hook::find(w,c,from,forward,seat) && !seat.rim && cliff_hook::holds(w,seat.point,seat.normal),"wall pull under a shelf");
    place(31,8,Block());check(!cliff_hook::holds(w,seat.point,seat.normal),"removed anchor");
    place(31,10,Block());place(31,8,wood);Zone::Object cabinet;cabinet.type=StaticObjectChest;cabinet.size={2,2,4};
    cabinet.position={Fixed(28)+.5f,Fixed(30)+.5f,7};z->m_objects.push_back(cabinet);
    check(!cliff_hook::find(w,c,from,forward,seat),"furniture between hand and cliff");
    z->m_objects.clear();place(31,8,Block({36,84,124},BlockWater));
    check(!cliff_hook::find(w,c,from,forward,seat),"water and empty air");
    std::puts("PASS: full and short hook rays, foliage and water, true wood lip, repeated cast, matching prompt seat, low roof, removed rock, ordinary face pull and furniture occlusion.");
}
