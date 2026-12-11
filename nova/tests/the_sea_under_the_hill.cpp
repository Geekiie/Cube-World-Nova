#include "SleepingHill.cpp"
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
    s.phase=hill::Fallen;z->m_objects[0].unused38=hill::HeartTag|s.phase;s.fossil=1;w->m_day=28;
    Zone::Object face;face.type=StaticObjectRuneStone;face.unused38=hill::ShellTag;face.position={40,39,20};face.size={5,1.28f,3.21f};z->m_objects.push_back(face);
    Creature p(7),friendBody(8),late(9);
    for(auto *c:{&p,&friendBody,&late}){c->m_entityData.hp=20;c->m_entityData.hostilityType=HostilityPlayer;c->m_entityData.position={40,42,22};c->m_legacySeal[0]=int(c->m_id);w->m_creatures[c->m_id]=c;}
    late.m_entityData.position[0]=60;Interaction i;i.position={0,0,1};hill::use(*w,*z,p,i,out);
    check(out.scarPassages.size()==1 && s.shellListeners.size()==2 && out.sounds.size()==1,"first shared note");
    late.m_entityData.position[0]=40;hill::tick(*w,*z,250,out,changed);
    friendBody.m_entityData.position[0]=60;hill::tick(*w,*z,250,out,changed);friendBody.m_entityData.position[0]=40;
    hill::tick(*w,*z,300,out,changed);hill::tick(*w,*z,200,out,changed);
    check(out.sounds.size()==3 && out.scarPassages.size()==2,"only the whole echo");
    const auto &heard=out.scarPassages.back();check(heard.reply==hill::ShellHeard && heard.player==7 && heard.archiveDone==28 &&
        heard.depth==44 && heard.deepest==46 && int(heard.position[0])==40,"signed gallery and same hillside");
    hill::tick(*w,*z,300,out,changed);hill::use(*w,*z,friendBody,i,out);hill::tick(*w,*z,1000,out,changed);
    check(s.shellListeners.empty() && out.scarPassages.size()==3,"missed physical beats");
    w->m_creatures.clear();std::puts("PASS: three actual echoes, shared hearing, late arrival, interrupted witness and matching hillside.");
}
