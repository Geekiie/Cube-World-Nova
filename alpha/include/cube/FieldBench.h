#pragma once
#include "cube/Fieldcraft.h"
#include "cube/Creature.h"
#include "cube/Formula.h"
#include "cube/CreatureIds.h"
#include "cube/World.h"

namespace cube { namespace fieldcraft {
inline int benchType(Workstation station) {
    switch(station) {
    case WorkstationAnvil:return StaticObjectAnvil;
    case WorkstationLoom:return StaticObjectLoom;
    case WorkstationSpinningWheel:return StaticObjectSpinningWheel;
    case WorkstationFurnace:return StaticObjectFurnace;
    case WorkstationSaw:return StaticObjectSaw;
    case WorkstationWorkbench:return StaticObjectWorkbench;
    case WorkstationCampfire:return StaticObjectCampfire;
    default:return -1;
    }
}
inline Zone::Object *benchFor(World &w,Creature &player,Workstation station) {
    const int type=benchType(station);if(type<0)return nullptr;
    const auto &body=player.m_entityData.position;
    const int cx=int(body[0])/8,cy=int(body[1])/8;
    float best=16.f;Zone::Object *found=nullptr;
    for(int x=cx-1;x<=cx+1;++x)for(int y=cy-1;y<=cy+1;++y) {
        auto *cell=w.getCellObjects(x,y,nullptr);if(!cell)continue;
        for(const auto &entry:*cell) {
            auto *stationObject=entry.object;
            if(!stationObject || stationObject->type!=type)continue;
            const float d=plasma::Vector<3,float>(stationObject->position-body).squaredLength();
            if(d<best && w.canTouch(player.sightPosition(),*stationObject,4.5f)) {
                best=d;found=stationObject;
            }
        }
    }
    return found;
}
using WorkPoint=plasma::Vector<3,Fixed>;
inline bool waterFor(World &w,Creature &player,WorkPoint &at) {
    const auto &e=player.m_entityData;
    const auto feet=e.position[2]-Fixed(e.appearance.size[2]*.5f);
    if((e.flags&(1<<CreatureFlagInWater)) ||
       w.getBlock(e.position[0],e.position[1],feet-Fixed(.1f),nullptr).blockType()==BlockWet) {
        at={e.position[0],e.position[1],feet};return true;
    }
    const auto eye=player.sightPosition();
    const int cx=int(e.position[0]),cy=int(e.position[1]),cz=int(feet);
    float best=3.25f*3.25f;
    bool found=false;
    for(int x=cx-2;x<=cx+2;++x)for(int y=cy-2;y<=cy+2;++y) {
        if(!w.getField(x,y))continue;
        for(int z=cz-3;z<=cz+1;++z) {
            if(w.getBlock(x,y,z,nullptr).blockType()!=BlockWater ||
               w.getBlock(x,y,z+1,nullptr).blockType()!=BlockAir)continue;
            const WorkPoint surface(Fixed(x)+Fixed(.5f),Fixed(y)+Fixed(.5f),Fixed(z+1)+Fixed(.06f));
            if(std::abs(float(surface[2]-feet))>1.65f)continue;
            const float distance=plasma::Vector<3,float>(surface-eye).squaredLength();
            if(distance>=best || !w.interactionLine(eye,surface,3.25f))continue;
            best=distance;at=surface;found=true;
        }
    }
    return found;
}
inline bool atWork(World &w,Creature &player,const Formula &f,WorkPoint *origin=nullptr) {
    WorkPoint at=player.m_entityData.position;
    if(f.workstationRequired==WorkstationWater) {
        if(!waterFor(w,player,at))return false;
    } else if(f.workstationRequired!=WorkstationNone && f.workstationRequired!=WorkstationType2) {
        const auto *bench=benchFor(w,player,f.workstationRequired);
        if(!bench)return false;
        at=bench->position;
    }
    if(origin)*origin=at;
    return true;
}
} }
