#include "cube/CavernRefrain.h"
#include "cube/CavernRelief.h"
#include <cstdio>
#include <cstdlib>
#include <memory>
using namespace cube;
namespace cr=cube::town_depths::refrain;
namespace L=cube::caverns::landscape;
static void check(bool ok,const char *why){if(!ok){std::fprintf(stderr,"Failed: %s\n",why);std::exit(1);}}
int main(){
    auto heap=std::make_unique<World>(nullptr,false);auto &w=*heap;w.m_livingGeography=true;
    w.m_regions[0][0]=new Region;auto *z=new Zone;w.m_regions[0][0]->m_zones[0][0]=z;z->m_position={0,0};
    Creature a(1),b(2);for(auto p:{&a,&b}) {
        p->m_entityData.position={Fixed(35)+.5f,Fixed(40)+.5f,7};p->m_entityData.hp=10;
        p->m_entityData.hostilityType=HostilityPlayer;p->m_entityData.appearance.size={1,1,2};w.m_creatures[p->m_id]=p;
    }
    w.m_fieldTravelers={1,2};
    const auto eye=a.sightPosition();L::Mark m;m.kind=L::Spire;m.x=48;m.y=40;m.ground=2;m.top=21;m.radius=3;m.light=true;
    const Block crystal({136,123,166},BlockRock);
    auto install=[&](const L::Mark &s){
        for(int dx=-4;dx<=4;++dx)for(int dy=-4;dy<=4;++dy)for(int height=s.ground+1;height<=s.top;++height) {
            const auto part=L::markPart(s,s.x+dx,s.y+dy,height);
            if(part==L::Part::Crystal || part==L::Part::Glow)w.setBlock(s.x+dx,s.y+dy,height,crystal,z);
        }
    };
    auto face=[&](const L::Mark &s,cr::Face &out){
        return cr::strikeFace(w,eye,cr::Point(Fixed(s.x)+.5f,Fixed(s.y)+.5f,9),[&](const plasma::Vector<3,int> &v){
            return L::markPart(s,v[0],v[1],v[2])==L::Part::Crystal;
        },out);
    };
    install(m);cr::Answer r;r.room={48,40,0};r.crystal=true;r.pitch=.90f;r.start=1000;
    check(face(m,r.faces[0]),"actual Alpha-style crystal contour");m.y=53;install(m);check(face(m,r.faces[1]),"second separate face");r.count=2;
    town_depths::rememberRefrain(w,r);town_depths::rememberRefrain(w,r);check(w.m_refrains->rooms.size()==1,"one room response for a duet");
    ServerUpdates out;w.m_clock=1930;town_depths::soundRefrains(w,out);check(out.sounds.empty(),"quiet before phrase ends");
    w.m_clock=2020;town_depths::soundRefrains(w,out);town_depths::soundRefrains(w,out);
    check(out.sounds.size()==1 && out.particles.size()==1 && std::abs(out.sounds.back().pitch-1.125f)<.001f,"first crystal pitch once");
    w.m_clock=2560;town_depths::soundRefrains(w,out);
    check(out.sounds.size()==2 && out.sounds.back().position!=out.sounds.front().position &&
          out.sounds.back().volume<out.sounds.front().volume,"separate softer spatial answer");
    r.start=6000;r.crystal=false;town_depths::rememberRefrain(w,r);w.m_clock=7170;town_depths::soundRefrains(w,out);
    check(out.sounds.size()==3 && out.sounds.back().sound==SoundSmashHit2 && out.particles.back().acceleration[2]<0,"drum brings a low knock and falling grit");
    auto v=r.faces[1].voxel;w.setBlock(v[0],v[1],v[2],airCube,z);w.m_clock=7810;town_depths::soundRefrains(w,out);
    check(out.sounds.size()==3,"removed face cannot sound");
    r.start=11000;town_depths::rememberRefrain(w,r);w.m_clock=38000;town_depths::soundRefrains(w,out);
    check(out.sounds.size()==3 && !w.m_refrains,"time jump leaves no late echoes");
    for(int y=30;y<=55;++y)for(int h=2;h<18;++h)w.setBlock(39,y,h,solidCube,z);
    cr::Face blocked;check(!face(m,blocked) && !cr::audible(w,r.faces[0]),"intervening wall silences both paths");
    w.m_creatures.clear();
    std::puts("PASS: original crystal geometry, clear face, room duet, timed pitches and gains, physical glints, drum response, blocked and removed stone, time jump.");
}
