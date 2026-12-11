#pragma once
#include "cube/Creature.h"
#include "cube/SmithTempers.h"
#include "cube/BytesIO.h"
#include <cmath>
#include <cstring>

namespace cube::smithy::orders {
// Preserve the exact original on-disk base, including native layout.
struct OldSlip {
    unsigned signature=0x314f4d53u, owner=0;
    int seed=0,day=-1;
    long long seller=0;
    int zoneX=0,zoneY=0;
    unsigned realm=0;
    Item item;
};
struct Maker {
    int role=0,x=0,y=0,z=0;
    int spawn[3]={-1,-1,-1};
    char name[17]{};
};
struct Slip:OldSlip {Maker maker;};
inline Maker identify(const Creature &c) {
    const auto &b=c.m_entityData;Maker m;m.role=b.classType;
    m.x=int(b.position[0]);m.y=int(b.position[1]);m.z=int(b.position[2]);
    for(int i=0;i<3;++i)m.spawn[i]=b.spawnSlot[i];
    std::memcpy(m.name,b.name,sizeof(b.name));return m;
}
inline bool read(BytesIO &bytes,Slip &saved) {
    saved=Slip{};
    if(bytes.size()==int(sizeof(OldSlip)))bytes.read(static_cast<OldSlip*>(&saved),sizeof(OldSlip));
    else if(bytes.size()==int(sizeof(Slip)))bytes.read(&saved,sizeof(Slip));
    else return false;
    const auto &m=saved.maker;
    return saved.signature==OldSlip{}.signature && saved.item.spiritCount>=0 && saved.item.spiritCount<=Item::SpiritCapacity &&
        (!saved.seller || gear(saved.item)) && (!m.role || ((m.role==ClassWeaponVendor || m.role==ClassArmorVendor) &&
        m.x>=0 && m.y>=0 && m.x<16777216 && m.y<16777216 && !m.name[16]));
}
inline bool belongs(const Slip &s,const Creature &c) {
    const auto &b=c.m_entityData;const auto &m=s.maker;
    if(b.hostilityType!=HostilityFriendlyNpc || (b.classType!=ClassWeaponVendor && b.classType!=ClassArmorVendor && b.classType!=ClassSmith))return false;
    if(!m.role)return std::abs(int(b.position[0])/256-s.zoneX)<=1 && std::abs(int(b.position[1])/256-s.zoneY)<=1;
    if(b.classType!=m.role)return false;
    if(m.spawn[0]>=0 && m.spawn[1]>=0 && m.spawn[2]>=0)
        return b.spawnSlot[0]==m.spawn[0] && b.spawnSlot[1]==m.spawn[1] && b.spawnSlot[2]==m.spawn[2];
    if(c.m_id==s.seller && std::strncmp(m.name,b.name,16)==0)return true;
    // Some older custom vendors have no generated spawn slot. Their named
    // workstation can still be recognized after streaming assigns a new ID.
    if(!m.name[0] || std::strncmp(m.name,b.name,16)!=0)return false;
    const auto d=plasma::Vector<3,float>(b.position-plasma::Vector<3,Fixed>(m.x,m.y,m.z));
    return d.squaredLength()<=10.f*10.f;
}
}
