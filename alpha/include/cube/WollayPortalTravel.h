#pragma once
#include "cube/WorldBlocks.h"
#include "cube/Creature.h"
#include "cube/WorldDimensions.h"
#include <algorithm>

namespace cube { namespace wollay {

inline bool finishRuneTravel(World &world, Creature &player, plasma::Vector<2,int> &pending)
{
    if (pending[0]<0) return false;
    Zone *zone=world.zone(pending[0],pending[1]);
    if (!zone) return false;
    const int cx=pending[0]*BlocksPerZone+BlocksPerZone/2;
    const int cy=pending[1]*BlocksPerZone+BlocksPerZone/2;
    int x=cx,y=cy;
    for (const auto &object:zone->m_objects) {
        if (object.type==StaticObjectRuneStone) {
            x=int(object.position[0])+4;
            y=int(object.position[1]);
            break;
        }
    }
    Field *column=world.getField(x,y,zone);
    int z=column->m_baseZ+column->m_size;
    while(z>column->m_baseZ && !world.getBlock(x,y,z-1,zone).isSolid()) --z;
    auto &a=player.m_entityData;
    a.position=plasma::Vector<3,Fixed>(Fixed(x+0.5),Fixed(y+0.5),Fixed(z+0.1+a.appearance.size[2]*0.5));
    a.velocity={0.f,0.f,0.f};
    player.m_drawnPosition=a.position;
    player.m_fallStartHeight=float(a.position[2]);
    pending={-1,-1};
    return true;
}

inline bool startRuneTravel(World &world, Creature &player, plasma::Vector<2,int> &pending,
                            const plasma::Vector<2,int> &destination, int structure, bool discovered)
{
    if (!discovered || structure!=Region::Cell::StructurePortal ||
        destination[0]<0 || destination[1]<0 || destination[0]>=ZonesPerWorld || destination[1]>=ZonesPerWorld)
        return false;
    pending=destination;
    if (!finishRuneTravel(world,player,pending)) {
        // Relocation makes the existing streaming worker request this zone. It
        // supplies the exact floor on arrival, including modifications in saves.
        int x=destination[0]*BlocksPerZone+BlocksPerZone/2;
        int y=destination[1]*BlocksPerZone+BlocksPerZone/2;
        float elevation=(std::max)(8.f,world.terrainHeight(x,y,nullptr)+5.f);
        auto &a=player.m_entityData;
        a.position={Fixed(x+0.5),Fixed(y+0.5),Fixed(elevation)};
        a.velocity={0.f,0.f,0.f};
        player.m_drawnPosition=a.position;
        player.m_fallStartHeight=elevation;
    }
    return true;
}
} }

