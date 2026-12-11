#pragma once
#include "cube/BulletPacket.h"
#include "cube/FoeArts.h"
#include "cube/MageSchools.h"

namespace cube { namespace foe { namespace bolt {

// The packet already transmits unused38. Preserve the legacy keeper attack ID,
// spellcraft's kind in unused30 and the spear's unrelated weapon fields.
constexpr int LegacyKeeper = 0x4b42;
constexpr int NativeSchool = 0x57000000;
constexpr int Material = 0x68000000;
constexpr int KeeperBit = 0x04000000;
enum Surface { Magic, Liquid, Mineral };

inline bool colored(int word) { return (unsigned(word) >> 27) == (unsigned(Material) >> 27) && ((unsigned(word)>>24)&3u)!=3u; }
inline bool keeper(int word) { return word==LegacyKeeper || (colored(word) && (word & KeeperBit)); }
inline Surface surface(int word) { return Surface((unsigned(word)>>24)&3u); }

inline int pack(const plasma::Vector<3,float> &rgb, Surface body, bool isKeeper=false)
{
    auto byte=[](float value){return int(std::clamp(value,0.f,1.f)*255.f+.5f);};
    return Material | (isKeeper?KeeperBit:0) | (int(body)<<24) | (byte(rgb[0])<<16) | (byte(rgb[1])<<8) | byte(rgb[2]);
}
inline plasma::Vector<3,float> rgb(int word)
{
    return {float((word>>16)&255)/255.f,float((word>>8)&255)/255.f,float(word&255)/255.f};
}
inline plasma::Vector<4,float> tone(int word,float pigment=1.f,float highlight=0.f,float alpha=1.f)
{
    const auto c=rgb(word);
    return {c[0]*pigment+highlight,c[1]*pigment+highlight,c[2]*pigment+highlight,alpha};
}
inline void tint(int word,plasma::Vector<4,float> &inner,plasma::Vector<4,float> &middle,plasma::Vector<4,float> &outer)
{
    if(!colored(word)) return;
    inner=tone(word,.78f,.22f); middle=tone(word); outer=tone(word,.68f);
}
template<class W> inline int source(const W &world,const Creature &caster)
{
    if(!world.m_livingGeography || world.m_marketTerritories<7 || caster.m_entityData.hostilityType!=HostilityEnemy) return 0;
    const auto c=arts::secretion(caster,{-1.f,-1.f,-1.f});
    if(c[0]<0.f) return 0;
    char name[17]{};
    for(int i=0;i<16 && caster.m_entityData.name[i];++i)
        name[i]=char(std::tolower(static_cast<unsigned char>(caster.m_entityData.name[i])));
    const auto has=[&](const char *s){return std::strstr(name,s)!=nullptr;};
    const bool mineral=has("fossil") || has("bone") || has("geode") || has("stone") || has("quartz") ||
                       has("crystal") || has("chalk") || has("calcite") || has("marrow") || has("brass") ||
                       has("bronze") || has("copper") || has("iron") || has("rockling") || has("clay");
    const bool liquid=has("sap") || has("resin") || has("slime") || has("brine") || has("mud") ||
                      has("sludge") || has("ink") || has("mire") || has("acid") || has("wax") ||
                      has("river") || has("lake") || has("pool") || has("blood") || has("moonmilk") ||
                      caster.m_entityData.race==RaceGreenSlime || caster.m_entityData.race==RacePinkSlime ||
                      caster.m_entityData.race==RaceBlueSlime || caster.m_entityData.race==RaceYellowSlime;
    return pack(c,mineral?Mineral:liquid?Liquid:Magic);
}
inline int visualElement(const BulletPacket &shot)
{
    if(shot.element>=ElementFire && shot.element<=ElementElectric) return shot.element;
    if(shot.unused38==(NativeSchool|ElementWater)) return ElementWater;
    return ElementFire;
}
inline bool waterCast(int a)
{
    return a==AbilityWaterDrop || a==AbilityBraceletWaterDrop || a==AbilityWaterSplash ||
           a==AbilityWandWaterDrop || a==AbilityWaterSalvo || a==AbilityWaterCloud ||
           a==AbilityWaterSwirl || a==AbilityWaterVortex;
}
}}}
