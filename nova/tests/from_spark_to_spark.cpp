#include "cube/World.h"
#include "cube/WorldBlocks.h"
#include "cube/ElementArts.h"
#include <cstdio>
#include <cstdlib>
#include <memory>

using namespace cube;
using Point=plasma::Vector<3,Fixed>;
static void check(bool value,const char *why) {
    if(!value){std::fprintf(stderr,"Failed: %s\n",why);std::exit(1);}
}
int main() {
    auto heap=std::make_unique<World>(nullptr,false);auto &w=*heap;w.m_regions[0][0]=new Region;
    auto *z=new Zone;w.m_regions[0][0]->m_zones[0][0]=z;z->m_position={0,0};
    Creature mage(1),struck(0x7123456700000002ll),hidden(3),visible(0x5123456700000002ll),overlap(5),friendMage(6);
    auto prepare=[&](Creature &c,int x,int y,bool player) {
        auto &e=c.m_entityData;e.hostilityType=player?HostilityPlayer:HostilityEnemy;e.hp=100;e.mp=1.f;
        e.appearance.size={1,1,2};e.position={Fixed(x)+.5f,Fixed(y)+.5f,Fixed(6)+.5f};
        w.m_creatures[c.m_id]=&c;
    };
    prepare(mage,27,29,true);prepare(struck,30,30,false);prepare(hidden,32,30,false);
    prepare(visible,30,34,false);prepare(overlap,30,30,false);prepare(friendMage,30,31,true);
    struck.m_entityData.appearance.size={18,18,5};
    w.setBlock(31,30,6,solidCube,z);
    BulletPacket cast;cast.projectileType=ProjectileMagic;cast.element=ElementElectric;cast.damage=10.f;
    spellcraft::tag(cast,combo::SpellChain,4);
    BulletPacket jump;
    check(spellcraft::chainOn(w,cast,struck,&mage,jump) && jump.velocity[1]>0 && std::abs(jump.velocity[0])<.01f,
          "nearer foe behind stone, exact overlap and ally do not hide the visible foe");
    check(spellcraft::arcSource(jump,struck.m_id) && !spellcraft::arcSource(jump,visible.m_id) &&
          jump.damage==7.f && spellcraft::jumpsOf(jump)==3 &&
          plasma::Vector<3,float>(jump.position-struck.m_entityData.position).length()<.3f,
          "full source identity, damage falloff and close launch inside a broad creature");
    BulletPacket old=cast;spellcraft::tag(old,combo::SpellJump,1);old.unused34=2;
    check(spellcraft::arcSource(old,struck.m_id) && !spellcraft::arcSource(cast,2),"old jump and untouched initial bolt");
    BulletPacket high=jump;spellcraft::tag(high,combo::SpellJump);spellcraft::rememberArcSource(high,-123456789012345ll);
    check(spellcraft::arcSource(high,-123456789012345ll),"signed entity IDs survive the wire fields");
    w.m_creatures.clear();mage.m_legacySeal[0]=1;ServerUpdates out;
    auto castField=[&](){mage.m_entityData.mp=1.f;mage.m_skillCooldowns.clear();return element_arts::use(w,mage,element_arts::StaticField,1.2f,out);};
    check(castField(),"regular field cast");out.sounds.clear();out.particles.clear();
    for(int i=0;i<40;++i)element_arts::tick(w,mage,100,out);
    check(!w.m_staticField.caster && out.particles.size()==8 && out.sounds.empty(),"eight quiet beats in four seconds");
    check(castField(),"lagged cast");out.particles.clear();
    element_arts::tick(w,mage,1350,out);element_arts::tick(w,mage,1,out);
    check(out.particles.size()==1,"lost frames do not bank shocks");
    element_arts::tick(w,mage,5000,out);check(!w.m_staticField.caster && out.particles.size()==1,"overdue field fades quietly");
    check(castField(),"identity test");Creature replacement(mage.m_id);replacement.m_entityData.hp=100;
    element_arts::tick(w,replacement,20,out);check(!w.m_staticField.caster,"reused id cannot take a field");
    check(castField(),"new trip");w.m_staticField={};out.particles.clear();element_arts::tick(w,mage,20,out);
    check(out.particles.empty(),"world transition leaves no charge");
    ServerUpdates sparks;element_arts::detail::sparkPath(sparks,mage,visible);
    check(sparks.particles.size()==3 && sparks.particles.front().position[1]<sparks.particles.back().position[1],
          "three small sparks follow the real connection");
    std::puts("PASS: reachable chain targets, exact source and legacy packets, co-op allies, independent fields, ordinary cadence, stalled time and discharge traces.");
}
