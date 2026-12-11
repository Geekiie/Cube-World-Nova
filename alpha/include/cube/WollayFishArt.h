#pragma once
#include "cube/WollaySwim.h"
#include "cube/Creature.h"
#include "cube/CreatureIds.h"
#include "cube/SpriteIds.h"
#include "Nova.h"
namespace cube { namespace angling {
inline int fishPart(int kind,const char *part,int fallback) {
    const auto name=std::string("zzzzzzzzzz-angling-")+fishBodies[kind].name+"-"+part+".cub";
    return nova::modelSlot("zz-nova-fieldcraft",name,fallback);
}
inline void dressSchool(Creature &fish) {
    auto &entity=fish.m_entityData;
    const int kind=schoolKind(entity.questZone[2]);
    if(kind<0) return;
    const auto &shape=fishBodies[kind];
    auto &a=entity.appearance;
    const int fallback[]={SpriteFish1,SpriteFish2,SpriteMawfish,SpriteFish2,SpriteShark,SpriteFish1,SpritePiranha};
    a.size={shape.girth,shape.length,shape.height};
    a.chestModel=fishPart(kind,"body",fallback[kind]);
    a.tailModel=fishPart(kind,"tail",-1);
    a.headModel=a.hairModel=-1;
    a.chestPosition={0,0,0}; a.chestScale=1.f;
    a.tailPosition={0,-shape.voxels*.5f,0}; a.tailScale=1.f; a.tailRotation=0;
    if(kind==Sky) {
        a.appearanceFlags&=~(1<<AppearanceFlagFish);
        a.appearanceFlags|=1<<AppearanceFlagFlying;
    }
}
// On a Veil night (WollayFishing.cpp spectralNight) the koi that rise are the Spectral Koi: a pale blue-white
// ghost body and tail of their own (tools/field_bodies_more.py), not the plain koi.
inline void dressSpectral(Creature &fish,bool veil) {
    if(!veil || schoolKind(fish.m_entityData.questZone[2])!=Lantern) return;
    static const int body=nova::modelSlot("zz-nova-fieldcraft","body-spectral-koi-body.cub",-1);
    static const int tail=nova::modelSlot("zz-nova-fieldcraft","body-spectral-koi-tail.cub",-1);
    if(body>=0) fish.m_entityData.appearance.chestModel=body;
    if(tail>=0) fish.m_entityData.appearance.tailModel=tail;
}
} }
