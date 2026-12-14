#pragma once
#include "MoonGoods.h"
#include "cube/Block.h"
#include "cube/SimulationTime.h"

namespace cube::glade {
// Origin is the saved plot, never a wandering NPC's current position.
// Use offsets until the final fixed-point add to preserve sub-block motion.
struct Deck {
    int site=Wild,x=0,y=0,floor=0;
    float u=0,v=0,h=0,halfX=1.5f,halfY=1.5f;
    void move(int time) {
        // 24 second loop, with a 4 second stop at each end.
        const float phase=float((time+24*NormalWorldClockRate*1000)%(24*NormalWorldClockRate*1000))/(1000*NormalWorldClockRate);
        const float trip=ease(((phase<12?phase:24-phase)-2.f)/8.f);
        switch(site) {
        case Mill:u=9;v=4;h=-15.f+16.f*trip;break;
        case SkyHall: {
            const float angle=phase*(6.2831853f/24);
            u=6.3f*std::cos(angle);v=11.f+6.3f*std::sin(angle);h=-8.f;
            halfX=halfY=1.32f;
            break;
        }
        case Wick:u=9.f*trip-4.5f;v=14;h=2;break;
        case Regatta:case Ferry:u=17.f*trip-8.5f;v=-1;h=2;break;
        }
    }
};
template<class W> bool service(W &w,int x,int y,int z,int color) {
    const auto &b=w.getBlock(x,y,z,nullptr);
    return b.blockType()==BlockBuilding && b.color[0]==((color>>16)&255) &&
           b.color[1]==((color>>8)&255) && b.color[2]==(color&255);
}
template<class W,class Q> bool restored(W &w,const Q &plot) {
    if(landmark(plot[2])!=Wick)return false;
    int x=plot[0],y=plot[1];
    auto *zone=w.zone(x/256,y/256);
    if(!zone)return false;
    for(auto *s:zone->m_lateSpawns) {
        if(!s || kind(s->questZone[2])!=Pella || landmark(s->questZone[2])!=Wick)continue;
        const int z=int(s->position[2])-1;
        switch(kind(plot[2])){
        case Pella:return service(w,x-8,y+5,z+5,0xffbf62);
        case Hobb:return service(w,x+8,y+12,z+6,0xe8b350);
        case Miri:return w.getBlock(x+13,y,z+2,nullptr).blockType()==BlockAir;
        case Nettle:return service(w,x-13,y+19,z+2,0xf2d098);
        }
    }
    return false;
}
template<class W,class Q> const wchar_t *greeting(W &w,const Q &plot){
    int k=kind(plot[2]);
    if(restored(w,plot))switch(k){
    case Pella:return L"See the lamps along the bank? Follow their reflection to the ferry.";
    case Hobb:return L"The ferry runs again. Step aboard at either landing past the bridge.";
    case Miri:return L"The shutters are up! I kept a tray of biscuits for the sheep.";
    case Nettle:return L"The crow got home safely. Mind those inward tracks by the water.";
    }
    return line(k);
}
template<class W> Deck passage(W &w,int x,int y) {
    Deck d;
    if(!w.m_livingGeography || x<0 || y<0 || !at(w.m_generationSeed,x,y))return d;
    auto *zone=w.zone(x/256,y/256);
    if(!zone)return d;
    for(auto *s:zone->m_lateSpawns) {
        if(!s)continue;
        int k=kind(s->questZone[2]);
        int site=landmark(s->questZone[2]);
        if(!((site==Wick && k==Hobb) || (site==SkyHall && k==Starling) ||
             (site==Mill && k==Duke) || ((site==Ferry || site==Regatta) && k==Bill)))continue;
        d.x=s->questZone[0];d.y=s->questZone[1];
        if(std::abs(x-d.x)>65 || std::abs(y-d.y)>65)continue;
        d.floor=int(s->position[2])-(site==Wick?2:site==Mill || site==SkyHall?-15:1);
        if(site==Wick && !service(w,d.x+8,d.y+12,d.floor+6,0xe8b350))return {};
        if(site==Mill && !service(w,d.x+7,d.y+4,d.floor-14,0xf3bb58))return {};
        if(site==Ferry && w.getBlock(d.x+26,d.y,d.floor,nullptr).blockType()!=BlockWater)return {};
        d.site=site;d.move(w.m_time);
        break;
    }
    return d;
}
}
