#pragma once
#include "cube/LandmarkShapes.h"
#if __has_include("cube/FossilShore.h")
#include "cube/FossilShore.h"
#define NOVA_FOSSIL_SHORE 1
#endif
#include "cube/WorldLandmarks.h"

// Close studies use the same pigments as the generator. Only its first visible face
// counts, so a carved lintel behind a wall or a buried bone cannot enter the notebook.
namespace landmark_details {
namespace lm=cube::landmarks;
namespace sh=cube::landmarks::shape;
inline bool pigment(const cube::Block &block,int material) {
    if(block.blockType()!=cube::BlockBuilding) return false;
    const auto mid=sh::color(material,5);
    const int change=int(block.color[0])-int(mid.r);
    return change>=-5 && change<=5 && int(block.color[1])-int(mid.g)==change &&
           int(block.color[2])-int(mid.b)==change;
}
inline bool detail(int kind,int u,int v,int h,int rise,const cube::Block &block) {
    switch(kind) {
    case lm::ElderTree:
        return h>=sh::TreeRing && h<=sh::TreeRing+12 && u*u+v*v>=10*10 &&
               u*u+v*v<=24*24 && pigment(block,sh::Thatch);
    case lm::SkyStair:
        return std::abs(u)<=3 && v==sh::stairFoot(rise)+rise+6 && h>=rise+7 && h<=rise+10 &&
               (pigment(block,sh::StoneDark) || pigment(block,sh::Stone));
    case lm::HangingKeep:
        return std::abs(u)<=4 && v>=7 && v<=11 && h==9 &&
               (pigment(block,sh::WoodDark) || pigment(block,sh::Wood));
    case lm::LongSpan:
        return std::abs(u)==2 && std::abs(v)<=8 && std::abs(h)<=5 && pigment(block,sh::Rope);
    case lm::BoneField:
        return std::abs(u)<=17 && v>=-76 && v<=-45 &&
               (pigment(block,sh::Horn) || pigment(block,sh::Bone) || pigment(block,sh::BoneDark));
    default: return false;
    }
}
// Keep fractions relative to the traveler's block: the world spans millions of blocks.
template<class Sample>
bool study(const cube::Zone &zone,int x,int y,int z,plasma::Vector<3,float> eye,
           plasma::Vector<3,float> forward,Sample sample,int *shore=nullptr,plasma::Vector<3,float> *contact=nullptr) {
    if(shore)*shore=0;
    if(zone.m_landmark<0 || zone.m_landmark>=lm::KindCount || forward.squaredLength()<.01f) return false;
    forward.normalize();
    for(int i=0;i<=48;++i) {
        const auto p=eye+forward*(i*.25f);
        const int wx=x+int(std::floor(p[0])),wy=y+int(std::floor(p[1])),wz=z+int(std::floor(p[2]));
        const auto block=sample(wx,wy,wz);
        if(!block.isSolid()) continue;
        const int dx=wx-zone.m_landmarkX,dy=wy-zone.m_landmarkY;
        int u=dx,v=dy;
        switch(zone.m_landmarkTurn&3) {
        case 1: u=-dy;v=dx;break;
        case 2: u=-dx;v=-dy;break;
        case 3: u=dy;v=-dx;break;
        }
        // A ray may begin outside this particular structure's zone.
        if(std::abs(u)>128 || std::abs(v)>128) return false;
        if(contact)*contact=eye+forward*(std::max)(0.f,(i-1)*.25f);
#ifdef NOVA_FOSSIL_SHORE
        if(shore && zone.m_landmark==lm::BoneField && u>=cube::fossil_shore::West && u<=cube::fossil_shore::East &&
           v>=cube::fossil_shore::South && v<=cube::fossil_shore::North)*shore=cube::fossil_shore::identify(block);
#endif
        return detail(zone.m_landmark,u,v,wz-zone.m_landmarkBase,zone.m_landmarkA,block);
    }
    return false;
}
}
