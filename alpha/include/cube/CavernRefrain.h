#pragma once
#include "cube/World.h"
#include "cube/WorldBlocks.h"
#include "cube/ServerUpdates.h"
#include "cube/StarVault.h"
#include "cube/Lifeways.h"
#include "cube/SoundIds.h"
#include "cube/ParticleIds.h"
#include <array>
#include <cmath>
namespace cube::town_depths {
namespace refrain {
using Point=plasma::Vector<3,Fixed>;
struct Face {
    Point air;
    plasma::Vector<3,int> voxel{};
    Block material;
};
struct Answer {
    Point room;
    unsigned start=0;
    bool crystal=false;
    float pitch=1.f;
    int count=0,next=0;
    std::array<Face,2> faces{};
};
template<class Part>
bool strikeFace(World &w,const Point &eye,const Point &aim,Part belongs,Face &out) {
    const plasma::Vector<3,float> delta(aim-eye);
    const float d=delta.length();if(d<2.f || d>48.f)return false;
    const auto dir=delta/d;
    const float at=w.cameraTerrainRay(eye,dir,d+.6f);
    if(at>=d+.58f || at<.3f)return false;
    const auto within=eye+Point(dir*(at+.12f));
    plasma::Vector<3,int> voxel;
    for(int i=0;i<3;++i)voxel[i]=int(within[i].raw/65536-(within[i].raw%65536<0));
    const auto *zone=w.zone(voxel[0]/256,voxel[1]/256);
    if(!zone || !belongs(voxel))return false;
    const auto material=w.getBlock(voxel[0],voxel[1],voxel[2],nullptr);
    if(!material.isSolid() || material.blockType()==BlockTree || material.blockType()==BlockLeaves)return false;
    const auto air=eye+Point(dir*(at-.20f));
    if(w.getBlock(air[0],air[1],air[2],nullptr).blockType()!=BlockAir)return false;
    out={air,voxel,material};return true;
}
inline bool audible(World &w,const Face &f) {
    auto *zone=w.zone(f.voxel[0]/256,f.voxel[1]/256);if(!zone)return false;
    const auto &now=w.getBlock(f.voxel[0],f.voxel[1],f.voxel[2],zone);
    if(now.type!=f.material.type || now.color!=f.material.color ||
       w.getBlock(f.air[0],f.air[1],f.air[2],nullptr).blockType()!=BlockAir)return false;
    for(auto id:w.m_fieldTravelers) {
        auto *p=w.creatureByID(id);
        if(p && p->m_entityData.hp>0 && w.interactionLine(p->sightPosition(),f.air,52.f))return true;
    }
    return false;
}
}
struct Refrains { std::vector<refrain::Answer> rooms; };
inline void rememberRefrain(World &w,const refrain::Answer &a) {
    if(!a.count || a.count>2 || w.m_client)return;
    if(!w.m_refrains)w.m_refrains=std::make_shared<Refrains>();
    auto &rooms=w.m_refrains->rooms;
    for(const auto &r:rooms)if(r.room==a.room && a.start-r.start<3600u)return;
    rooms.push_back(a);
}
inline void soundRefrains(World &w,ServerUpdates &out) {
    if(w.m_client || !w.m_refrains)return;
    auto &rooms=w.m_refrains->rooms;
    for(auto it=rooms.begin();it!=rooms.end();) {
        auto &r=*it;const unsigned age=unsigned(w.getClock())-r.start;
        if(age>=3600u){it=rooms.erase(it);continue;}
        while(r.next<r.count) {
            const int index=r.next;
            const unsigned delay=r.crystal?(index?1540u:1000u):(index?1790u:1150u);
            if(age<delay)break;
            ++r.next;
            const auto &f=r.faces[index];
            if(age-delay>350u || !refrain::audible(w,f))continue;
            ServerUpdates::SoundPacket note{};note.position=plasma::Vector<3,float>(f.air);
            // 2.2.222 (polish, sound): the stone room answers a drum with the drum's own beat, low and soft;
            // it was Alpha's 5 s smash-hit pitched down to two overlapping 8 s booms (a crash, not an echo).
            note.sound=r.crystal?sky::stars::Chime:lifeway::DrumBeat;
            note.pitch=r.crystal?r.pitch*(index?1.5f:1.25f):(index?.80f:.88f);
            note.volume=r.crystal?(index?.20f:.29f):(index?.12f:.17f);out.sounds.push_back(note);
            ServerUpdates::ParticlePacket dust{};dust.position=f.air;dust.count=r.crystal?2:3;
            dust.type=r.crystal?ParticleGlow:ParticleLitCube;dust.size=r.crystal?.10f:.065f;dust.spread=.22f;
            dust.color={f.material.color[0]/255.f,f.material.color[1]/255.f,f.material.color[2]/255.f,.70f};
            dust.acceleration={0.f,0.f,r.crystal?.14f:-.9f};out.particles.push_back(dust);
        }
        ++it;
    }
    if(rooms.empty())w.m_refrains.reset();
}
void hearLandmark(World &,Creature &,int instrument,float pitch);
}
