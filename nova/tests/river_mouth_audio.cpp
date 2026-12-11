#include "cube/World.h"
#include "cube/Zone.h"
#include "cube/Region.h"
#include "cube/Field.h"
#include "cube/Creature.h"
#include "cube/FieldAcoustics.h"
#include "cube/FieldSound.h"
#include "cube/Waterfalls.h"
#include "cube/SeaCountry.h"
#include "cube/Tidewatch.h"
#include "cube/TownDepths.h"
#include "cube/ReefFauna.h"
#include <cstdio>
#include <memory>
#include <map>
#include <string>
#include <vector>
using namespace cube;
namespace listener {
struct Output {
 std::map<std::string,int> ids;std::map<int,float> beds,pan;std::vector<int> notes;
 int soundId(const std::string &name){auto [i,added]=ids.emplace(name,int(ids.size()+1));return i->second;}
 void positionedAmbience(int i,int,float gain,float side){beds[i]=gain;pan[i]=side;}
 void play(int id,float,float,float,bool){notes.push_back(id);}
};
struct Screen {bool isVisible()const{return true;}};
struct GameController {
 World &m_world;Creature *m_player;Output *m_audio;Screen *m_gameScreen;
 struct {int soundVolume=100;} m_options;
 acoustics::Soundscape m_fieldSoundscape;plasma::Vector<3,float> m_cameraRotation{0,0,0};
};
#include "FieldAcoustics.inl"
}
void must(bool yes,const char *msg){if(!yes){puts(msg);fflush(stdout);_Exit(25);}}
int main(){
 auto w=std::make_unique<World>(nullptr,false);w->m_generationSeed=722;w->m_livingGeography=true;w->m_marketTerritories=0;
 float cx,cy;sea::homeBay(722,0,0,&cx,&cy);const int zx=int(cx)/256,zy=int(cy)/256;
 Region *region=new Region;w->m_regions[zx/64][zy/64]=region;
 auto *z=new Zone;region->m_zones[zx%64][zy%64]=z;z->m_position={zx,zy};int x=zx*256+128,y=zy*256+128;
 for(int i=0;i<65536;i++){auto &f=z->m_fields[i];f.resize(1,0);f.m_baseZ=-24;f.m_groundZ=-24;f.m_blocks[0]=Block({60,60,60},BlockRock);}
 Creature p(120);p.m_entityData.hp=100;p.m_entityData.position={Fixed(x),Fixed(y),Fixed(-8)};
 listener::Output audio;listener::Screen screen;listener::GameController g{*w,&p,&audio,&screen};
 auto &s=g.m_fieldSoundscape;
 p.m_entityData.position[2]=Fixed(2);
 z->markRiverWater(x,y);
 listener::field_audio::survey(g,s);
 must(s.brook.strength>.8f && s.falls.strength==0,"sea-level river mouth has brook bed");
 Field &lip=z->m_fields[128+128*256];
 lip.resize(8,0); lip.m_baseZ=0;
 for(int k=0;k<8;++k)lip.m_blocks[k]=Block({0,50,100},BlockWater);
 must(listener::field_audio::openDrop(*w,x,y,7)==7,"implicit receiving pool");
 for(const auto side:{std::pair<int,int>{-1,0},{1,0},{0,-1},{0,1}}) {
    Field &bank=z->m_fields[(128+side.second)*256+128+side.first];
    bank.resize(8,0); bank.m_baseZ=0;
    for(int j=0;j<8;++j)bank.m_blocks[j]=Block({0,0,0},BlockAir|(1<<BlockFlagInterior));
 }
 must(listener::field_audio::openDrop(*w,x,y,7)==0,"dry sealed chamber does not roar");
 w->m_name="audition"; w->m_marketTerritories=7; wollay::townRevision()=7;
 wollay::falls::Site site;site.valid=true;site.x=x+160;site.y=y;site.top=100;site.low=0;
 wollay::falls::remember(*w,x/wollay::falls::Cell,y/wollay::falls::Cell,site);
 listener::field_audio::survey(g,s);
 must(s.falls.strength>0 && s.falls.dx>145,"large fall audible from across a valley");
 site.top=12;wollay::falls::remember(*w,x/wollay::falls::Cell,y/wollay::falls::Cell,site);
 listener::field_audio::survey(g,s);
 must(s.falls.strength==0,"shorter falls carry less far");
 puts("PASS sea-level river bed, seven-block plunge into implicit water, silent sealed chamber and height-dependent waterfall range.");
}
