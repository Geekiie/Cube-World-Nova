#pragma once
#include "cube/TownRumors.h"
#include "cube/WildCamps.h"
#include "cube/WollayHeights.h"
#include "cube/Spawn.h"
#include "cube/Waterfalls.h"
#include "cube/RegionalFreight.h"

namespace cube::rumors::sight {
using Point=plasma::Vector<3,Fixed>;
inline bool campFitting(int type) {
    switch(type) {
    case StaticObjectCampfire: case StaticObjectTent: case StaticObjectSleepingMat:
    case StaticObjectCrate: case StaticObjectOpenCrate: case StaticObjectSack: case StaticObjectBarrel:return true;
    default:return false;
    }
}
inline bool camp(World &w,Zone &z,Creature &p,int faction,Point &found) {
    const Spawn *chief=nullptr;
    for(const Spawn *s:z.m_spawns) {
        if(!s)continue;
        const int tag=s->questZone[2];
        if(wildcamps::actor(tag) && wildcamps::factionOf(tag)==faction && wildcamps::roleOf(tag)==wildcamps::Chief){chief=s;break;}
    }
    if(!chief)return false;
    const auto eye=p.sightPosition();
    for(const auto &o:z.m_objects) {
        if(!campFitting(o.type) || plasma::Vector<3,float>(o.position-chief->position).squaredLength()>42.f*42.f)continue;
        const auto at=o.position+Point(0,0,Fixed(std::clamp(o.size[2]*.65f,.25f,2.f)));
        if(w.interactionLine(eye,at,42.f,&o)){found=o.position;return true;}
    }
    for(const Spawn *s:z.m_spawns) {
        if(!s || !wildcamps::actor(s->questZone[2]) || wildcamps::factionOf(s->questZone[2])!=faction)continue;
        Creature *actor=w.creatureByID(s->creatureId);
        if(!actor || actor->m_entityData.hp<=0)continue;
        const int tag=actor->m_entityData.questZone[2];
        if(!wildcamps::actor(tag) || wildcamps::factionOf(tag)!=faction || wildcamps::roleOf(tag)!=wildcamps::roleOf(s->questZone[2]) ||
           plasma::Vector<3,float>(actor->m_entityData.position-chief->position).squaredLength()>55.f*55.f)continue;
        const auto at=actor->m_entityData.position+Point(0,0,Fixed(.75f));
        if(w.interactionLine(eye,at,35.f)){found=actor->m_entityData.position;return true;}
    }
    return false;
}
inline bool island(World &w,Zone &z,Creature &p,Point &found) {
    if(!z.m_skyFloor || p.m_entityData.position[2]<Fixed(z.m_skyFloor-3))return false;
    const int bx=z.m_position[0]*BlocksPerZone,by=z.m_position[1]*BlocksPerZone;
    const auto eye=p.sightPosition();
    for(int i=0;i<5;++i) {
        const auto &land=heights::islands[i];
        if(std::abs(int(eye[0])-bx-land.u)>land.r+23 || std::abs(int(eye[1])-by-land.v)>land.r+23 ||
           std::abs(int(eye[2])-z.m_skyFloor-land.h)>25)continue;
        const int half=land.r/2;
        const int probes[][2]={{std::clamp(int(eye[0])-bx-land.u,-half,half),std::clamp(int(eye[1])-by-land.v,-half,half)},
                               {0,0},{half,0},{-half,0},{0,half},{0,-half}};
        for(const auto &q:probes) {
            const int u=land.u+q[0],v=land.v+q[1],h=heights::landingColumn(w,z,i,u,v);
            if(h<=-100000)continue;
            const Point at{Fixed(bx+u)+.5f,Fixed(by+v)+.5f,Fixed(h+1)+.25f};
            if(w.interactionLine(eye,at,24.f)){found=at;return true;}
        }
    }
    return false;
}
inline bool waterfall(World &w,Creature &p,const wollay::falls::Site &s,Point &found) {
    if(!s.valid || s.top-s.low<3)return false;
    const auto eye=p.sightPosition();
    const int h=std::clamp(int(eye[2]),s.low+2,s.top-1);
    // The curtain runs across the lip. Test water above and below the visible voxel.
    for(int side:{0,-3,3}) {
        const int x=s.x+int(std::lround(-s.du-side*s.dv)),y=s.y+int(std::lround(-s.dv+side*s.du));
        auto *z=x>=0 && y>=0?w.zone(x/BlocksPerZone,y/BlocksPerZone):nullptr;
        if(!z)continue;
        for(int level:{h,s.low+2,s.top-1}) {
            if(w.getBlock(x,y,level,z).blockType()!=BlockWater ||
               w.getBlock(x,y,level-1,z).blockType()!=BlockWater || w.getBlock(x,y,level+1,z).blockType()!=BlockWater)continue;
            const Point at{Fixed(x)+.5f,Fixed(y)+.5f,Fixed(level)+.5f};
            if(w.interactionLine(eye,at,48.f)){found=at;return true;}
        }
    }
    return false;
}
inline bool pier(World &w,Creature &p,const freight::Landing &berth,Point &found) {
    if(!berth.surveyed || berth.water!=0 || std::abs(berth.ux)+std::abs(berth.uy)!=1 || berth.span<1)return false;
    const auto eye=p.sightPosition();
    const int dx=int(eye[0])-berth.x,dy=int(eye[1])-berth.y;
    const int nearest=std::clamp(dx*berth.ux+dy*berth.uy,-2,berth.span);
    const int cross=std::clamp(dy*berth.ux-dx*berth.uy,-3,3);
    for(int u:{nearest,0,berth.span/2,berth.span})for(int v:{cross,0,3,-3}) {
        const int x=berth.x+berth.ux*u-berth.uy*v,y=berth.y+berth.uy*u+berth.ux*v;
        auto *z=x>=0 && y>=0?w.zone(x/BlocksPerZone,y/BlocksPerZone):nullptr;
        const int deck=berth.water+2;
        if(!z || w.getBlock(x,y,deck,z).blockType()!=BlockBuilding || w.getBlock(x,y,deck+1,z).isSolid())continue;
        const Point at{Fixed(x)+.5f,Fixed(y)+.5f,Fixed(deck+1)+.15f};
        if(w.interactionLine(eye,at,38.f)){found=at;return true;}
    }
    return false;
}
inline bool find(World &w,Creature &p,const Lead &lead,Point &found) {
    const bool atCamp=lead.kind==Camp;
    const auto &q=p.m_entityData.position;
    if(std::abs(int(q[0])-lead.x)>160 || std::abs(int(q[1])-lead.y)>160)return false;
    if(lead.kind==Falls) {
        if(std::abs(int(q[0])-lead.x)>53 || std::abs(int(q[1])-lead.y)>53)return false;
        const int cx=lead.x/wollay::falls::Cell,cy=lead.y/wollay::falls::Cell;
        wollay::falls::Site s;
        if(!wollay::falls::known(w,cx,cy,s)){wollay::falls::request(cx,cy);return false;}
        return s.x==lead.x && s.y==lead.y && waterfall(w,p,s,found);
    }
    if(lead.kind==Port) {
        freight::Landing berth;
        return freight::knownPier(w,lead.x,lead.y,berth) && pier(w,p,berth,found);
    }
    if(!atCamp && lead.kind!=Sky)return false;
    auto *z=w.zone(lead.x/BlocksPerZone,lead.y/BlocksPerZone);
    return z && (atCamp?camp(w,*z,p,lead.detail,found):island(w,*z,p,found));
}
}
