#include "cube/SleepingHill.h"
#include "cube/World.h"
#include "cube/WorldBlocks.h"
#include "cube/ServerUpdates.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;
static void check(bool ok,const char *why){if(!ok){std::fprintf(stderr,"%s\n",why);std::exit(1);}}
int main(){
    auto w=std::make_unique<World>(nullptr,false);w->m_name="Hill";w->m_livingGeography=true;
    check(w->m_database.open("hill.db"),"world");
    auto *r=new Region;w->m_regions[0][0]=r;auto *z=new Zone;r->m_zones[0][0]=z;z->m_position={0,0};
    auto &s=z->m_sleepingHill;s.heart=0;s.x=50;s.y=45;s.surface.assign(43*47,-1);
    Zone::Object heart;heart.type=StaticObjectRuneStone;heart.position={44,46,24};heart.size={2,2,3};z->m_objects.push_back(heart);
    ServerUpdates out;std::set<Zone*> changed;
    const Block turf({97,124,76},BlockGrass);
    Creature walker(7),jumper(8),underBeam(9),roadWalker(10),inCut(11);
    for(auto *c:{&walker,&jumper,&underBeam,&roadWalker,&inCut}){
        int y=35+int(c->m_id-7)*3;
        c->m_entityData.hp=20;c->m_entityData.hostilityType=HostilityPlayer;c->m_entityData.appearance.size={.7f,.7f,2};
        c->m_entityData.position={58.5f,Fixed(y)+.5f,24};w->m_creatures[c->m_id]=c;
        s.surface[8+21+(y-45+23)*43]=22;w->setBlock(58,y,22,turf,z);s.skin.push_back({58,y,22,airCube,turf});
    }
    jumper.m_entityData.position[2]+=Fixed(1);w->setBlock(59,41,25,turf,z);
    Zone::CubeChange edit;edit.position={58,44,22};edit.day=11;edit.block=turf;z->recordBlock(edit);
    w->setBlock(58,47,22,airCube,z);
    s.phase=hill::Stirring;z->m_objects[0].unused38=hill::HeartTag|s.phase;
    hill::tick(*w,*z,2100,out,changed);
    check(s.phase==hill::Rising && out.journeyCues.size()==1 && out.journeyCues.front().actor==7,"only travellers on free, intact turf are carried");
    w->m_creatures.clear();std::puts("PASS: real moving turf, a leap, a low beam, a repaired road and a dug-away shoulder.");
}
