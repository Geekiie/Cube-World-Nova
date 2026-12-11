#pragma once
#include "cube/WollayArena.h"
#include "cube/Spawn.h"
#include "cube/WorldDimensions.h"
#include "cube/CreatureIds.h"

namespace cube::wollay::beacon_boundary {
using Point = plasma::Vector<3,Fixed>;

inline bool inside(const ArenaSite &site,int x,int y,int margin=0) {
    return std::abs(x-site.x)<=site.halfX+margin && std::abs(y-site.y)<=site.halfY+margin;
}
inline bool playingSurface(World &w,const Creature &visitor) {
    const auto &body=visitor.m_entityData;
    const int x=int(body.position[0]),y=int(body.position[1]);
    const auto *z=w.zone(x/BlocksPerZone,y/BlocksPerZone);
    if(!z || !z->m_arenaKind)return false;
    const auto site=arenaSite(*z);
    const float sole=float(body.position[2])-.5f*body.appearance.size[2];
    return inside(site,x,y) && sole>=site.floor-1.25f && sole<site.floor+14.f;
}
inline bool keepsWildlifeOut(World &w,const Creature *first,const Creature *second) {
    if(!first || !second)return false;
    const int a=first->m_entityData.hostilityType,b=second->m_entityData.hostilityType;
    const bool opposing=(a==HostilityEnemy && (b==HostilityPlayer || b==HostilityPet)) ||
                        (b==HostilityEnemy && (a==HostilityPlayer || a==HostilityPet));
    return opposing && (playingSurface(w,*first) || playingSurface(w,*second));
}

// Search the same side of the same zone before trying a more distant bank.
// The wolves keep their old spawn slots, levels and death records.
inline bool outsideFooting(World &w,Zone &z,const ArenaSite &site,const Point &from,Point &to) {
    const int sx=int(from[0]),sy=int(from[1]),u=sx-site.x,v=sy-site.y;
    const int sxSign=u<0?-1:1,sySign=v<0?-1:1;
    const bool side=site.halfX-std::abs(u)<site.halfY-std::abs(v);
    for(int flank=0;flank<4;++flank) {
        const bool horizontal=(flank&1) ? !side:side;
        const int sign=(flank<2 ? 1:-1)*(horizontal?sxSign:sySign);
        for(int gap=22;gap<=46;gap+=4)for(int sweep=0;sweep<=16;++sweep) {
            const int slide=(sweep&1 ? -1:1)*((sweep+1)/2)*3;
            const int x=horizontal ? site.x+sign*(site.halfX+gap):sx+slide;
            const int y=horizontal ? sy+slide:site.y+sign*(site.halfY+gap);
            if(x/BlocksPerZone!=z.m_position[0] || y/BlocksPerZone!=z.m_position[1])continue;
            Field *f=w.getField(x,y,&z);
            if(!f)continue;
            const int high=(std::min)(site.floor+18,f->m_baseZ+f->m_size-1);
            const int low=(std::max)(site.floor-18,f->m_baseZ);
            for(int ground=high;ground>=low;--ground) {
                const int kind=w.getBlock(x,y,ground,&z).blockType();
                if(kind==BlockAir)continue;
                if(kind==BlockTree || kind==BlockLeaves)continue;
                if(kind!=BlockGrass && kind!=BlockGround && kind!=BlockSand &&
                   kind!=BlockSnow && kind!=BlockRock)break;
                bool clear=true;
                for(int h=1;h<=5;++h)if(w.getBlock(x,y,ground+h,&z).blockType()!=BlockAir)clear=false;
                if(clear) {to=Point(Fixed(x)+.5f,Fixed(y)+.5f,Fixed(ground+1));return true;}
                break;
            }
        }
    }
    return false;
}
inline bool outsideLeg(const ArenaSite &site,int x,int y,int tx,int ty) {
    // A native patrol turns within ten blocks of a waypoint. Sweep that
    // allowance around the complete segment, including the final closing leg.
    const int dx=tx-x,dy=ty-y;
    const int n=(std::max)(1,(std::max)(std::abs(dx),std::abs(dy))/2+1);
    for(int i=0;i<=n;++i)if(inside(site,x+dx*i/n,y+dy*i/n,12))return false;
    return true;
}
inline void moveSurfaceDens(World &w,Zone &z) {
    if(!z.m_arenaKind)return;
    const auto site=arenaSite(z);
    for(auto *spawn:z.m_spawns) {
        if(!spawn || spawn->hostilityType!=HostilityEnemy || spawn->missionResident ||
           spawn->questZone[0]!=-1 || spawn->questZone[1]!=-1 || spawn->questZone[2]!=0 || !spawn->schedule.empty() || spawn->spawnRadius<=0.f)continue;
        const auto from=spawn->position;
        if(!inside(site,int(from[0]),int(from[1]),4) ||
           int(from[2])<site.floor-4 || int(from[2])>site.floor+18)continue;
        Point outside;
        if(outsideFooting(w,z,site,from,outside))spawn->position=outside;
        else spawn->spawnRadius=0.f;
    }
}
}
