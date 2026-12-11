#include "WollayLocal.cpp"
#include <memory>
#include <cstdio>
#include <cstdlib>
using namespace cube;
static void check(bool value,const char *why){if(!value){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    auto w=std::make_unique<World>(nullptr,false);w->m_name="Alder";w->m_day=3;check(w->m_database.open("bath.db"),"open");
    const auto plan=wollay::crownPlan(w->m_generationSeed,false);const auto q=local::spot(plan,-11,1);
    const int zx=q.u/256,zy=q.v/256,h=local::floor(plan);auto *r=new Region;w->m_regions[zx/64][zy/64]=r;
    auto *z=new Zone;z->m_position={zx,zy};r->m_zones[zx%64][zy%64]=z;
    const local::Point feet{Fixed(q.u)+.5f,Fixed(q.v)+.5f,Fixed(h)+.5f};
    auto person=[&](int id){auto *p=new Creature(id);w->m_creatures[id]=p;p->m_entityData.position=feet;p->m_entityData.hp=40;
        p->m_entityData.appearance.size={1,1,1};p->m_entityData.hostilityType=HostilityPlayer;p->m_entityData.currentAbility=AbilityNone;p->m_legacySeal[0]=id;return p;};
    auto *a=person(10),*b=person(11);Zone::Object stone;stone.position=local::at(plan,-11,-1);stone.size={1.8f,1.8f,1.5f};
    stone.type=StaticObjectStoneStool;stone.unused38=local::Marker|local::Bath;z->m_objects.push_back(stone);
    auto water=[&](int type){w->setBlock(q.u,q.v,h,Block({115,177,165},static_cast<unsigned char>(type)),z);};
    w->setBlock(q.u,q.v,h-1,solidCube,z);water(BlockWater);check(local::springWater(*w,*a,plan),"ankles on real shelf");
    ServerUpdates out;w->m_clock=0;auto tick=[&](int t){w->m_clock=t;local::soak(*w,*z,plan,false,out);};
    local::beginBath(*w,*z,*a,0);local::beginBath(*w,*z,*a,0);local::beginBath(*w,*z,*b,0);tick(800);
    check(z->m_alderBathers.size()==2 && out.scarPassages.empty(),"individual bathers, no immediate reward");
    b->m_entityData.hp-=1;tick(1600);tick(2400);check(z->m_alderBathers.size()==1 && z->m_items.empty(),"damage interrupts only that bather");
    tick(3200);check(z->m_alderBathers.empty() && z->m_items.size()==1 && z->m_items[0].reservedId==10 &&
        out.scarPassages.back().reply==local::ReplyBase+local::Bathstone,"first stone beside traveler");
    local::beginBath(*w,*z,*a,0);for(int i=1;i<=4;++i)tick(3200+i*800);
    check(z->m_items.size()==1 && out.scarPassages.back().reply==local::ReplyBase+local::Steam,"second soak left the stone alone");
    local::beginBath(*w,*z,*b,0);water(BlockAir);tick(6500);check(z->m_alderBathers.empty() &&
        !local::springWater(*w,*b,plan),"drained shelf");water(BlockWater);
    local::beginBath(*w,*z,*b,0);b->m_entityData.position[2]+=Fixed(3);tick(6600);check(z->m_alderBathers.empty(),"airborne visitor");
    std::puts("PASS: actual water and footing, independent bathers, interrupted soak, full duration, one stone per traveler, dry shelf and leaving the water.");
}
