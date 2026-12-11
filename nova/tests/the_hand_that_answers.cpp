#include "WollayJourney.cpp"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;
static void check(bool v,const char *why){if(!v){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    auto w=std::make_unique<World>(nullptr,false);auto *r=new Region;w->m_regions[0][0]=r;r->m_zones[0][0]=new Zone;
    Creature c(31);auto &e=c.m_entityData;auto &s=c.m_journey;auto &gear=e.equipment;
    gear.weaponRight=spirits::forge(12,ClassRogue,spirits::FromLegend,2);
    for(int seed=1;seed<100;++seed){gear.weaponLeft=spirits::forge(12,ClassRogue,spirits::FromAbyss,seed);
        if(spirits::spirit(spirits::identity(gear.weaponLeft)).shape==spirits::Wave)break;}
    gear.weaponLeft.flags=spirits::staged(0,3);
    check(spirits::answering(gear)==&gear.weaponLeft && journey::signable(c),"dormant right, answering left");
    const auto &voice=spirits::spirit(spirits::identity(gear.weaponLeft));auto tint=journey::artTone(c,journey::SpiritArt);
    check(tint[0]==voice.r && tint[1]==voice.g && tint[2]==voice.b,"true answering color");
    Item before=gear.weaponLeft;unsigned f=journey::fingerprint(before);gear.weaponLeft.addSpirit(1,2,3,ItemMaterialFireSpirit,4);
    check(journey::grip(gear.weaponLeft)!=journey::grip(before) && journey::fingerprint(gear.weaponLeft)==f,"workpiece changed, legacy record retained");
    e.position={64,60,25};s.direction={1,0,0};ServerUpdates out;std::set<Zone*> zones;
    journey::release(*w,c,journey::SpiritArt,out,zones);check(s.wave.art==journey::SpiritArt && s.wave.weapon==f &&
        s.wave.spirit==spirits::identity(gear.weaponLeft),"off-hand wave carries its own identity");
    out.particles.clear();journey::waveCrest(*w,out,e.position,{1,0,0},journey::AwakenedWave,false,2.f,&tint);
    bool face=false;for(const auto &p:out.particles)if(p.type==journey::BladeFront)face=p.color[0]==voice.r && p.color[2]==voice.b;
    check(face,"colored wave front");
    gear.weaponRight.flags=spirits::staged(0,3);check(spirits::answering(gear)==&gear.weaponRight,"both ready uses main hand");
    std::puts("PASS: dormant main hand, ready off-hand, actual release and front, individual socket level, original fingerprint and two ready weapons.");
}
