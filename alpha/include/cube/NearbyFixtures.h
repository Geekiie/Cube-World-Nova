#pragma once
#include "cube/StaticFit.h"
#include "cube/VigilRuntime.h"
#include "cube/WardStations.h"
#include "cube/GuildHearth.h"
#include "cube/TownGuild.h"
#include <vector>

namespace cube::fixtures {
using Point=plasma::Vector<3,Fixed>;
using Size=plasma::Vector<3,float>;

// Collect from the same live slots that render, once per player step or pick.
// A streamed slot can have moved to another cell since local generation.
// Keep the owning zone and ordinal for host interactions even at a seam.
template<class World,class Visit>
inline void visitZones(World &w,const Point &at,int reach,Visit visit) {
    const int px=int(at[0]),py=int(at[1]);
    for(int y=(py-reach)/256;y<=(py+reach)/256;++y)
        for(int x=(px-reach)/256;x<=(px+reach)/256;++x)
            if(auto *z=w.zone(x,y))visit(*z);
}
inline bool nearPoint(const Point &p,const Point &at,int radius) {
    return std::abs(int(p[0])-int(at[0]))<=radius && std::abs(int(p[1])-int(at[1]))<=radius;
}
template<class World>
inline void nearby(World &w,const Point &at,int reach,std::vector<Zone::CellRecord> &out) {
    out.clear();
    visitZones(w,at,reach,[&](Zone &z) {
        for(int i=0;i<int(z.m_objects.size());++i) {
            auto &o=z.m_objects[i];
            if(nearPoint(o.position,at,reach) && std::abs(float(o.position[2]-at[2]))<=reach+o.size[2])
                out.emplace_back(&o,plasma::Vector<3,int>{z.m_position[0],z.m_position[1],i});
        }
    });
}

inline bool solid(const Zone::ObjectState &o,bool campaign=false) {
    // Ritual and fire volumes are interaction targets even while invisible.
    // They do not impede movement. A portcullis keeps its native active bit.
    if(campaign && o.type!=StaticObjectGate && vigil::fixture(o.unused38))return false;
    if(wollay::wardStation(o.unused38))return false;
    switch(o.type) {
    case StaticObjectSpikeTrap:case StaticObjectFireTrap:case StaticObjectLever:return false;
    case StaticObjectDoor:case StaticObjectBigDoor:case StaticObjectWindow:
    case StaticObjectStompTrap:case StaticObjectGate:return o.active!=0;
    default:return true;
    }
}
struct Box {Point foot;Size span;};
inline Box bounds(const Zone::ObjectState &o) {
    Size s=static_fit::fitted(o);
    if(o.rotation%2)std::swap(s[0],s[1]);
    return {o.position,s};
}
// Return true on entry. For old saves inside furniture, allow the shorter way
// out. Do the subtraction in fixed point before rounding to local floats.
inline bool enters(const Box &box,const Point &after,const Size &body,int axis,float delta) {
    if(!delta)return false;
    for(int k=0;k<3;++k) {
        const float d=float(after[k]-box.foot[k])-(k==2?box.span[k]*.5f:0.f);
        const float limit=(body[k]+box.span[k])*.5f;
        if(k!=axis) {
            if(std::abs(d)>=limit-.00005f)return false;
        } else if(delta>0.f ? (d<=-limit || d-delta>=0.f) : (d>=limit || d-delta<=0.f))return false;
    }
    return true;
}

// Collision dimensions in voxels for the occupied stone cores, by cave
// model slot. Soft cover, flat chips, mushrooms and trailing plants stay open.
struct Core { unsigned char width,height; };
inline bool rock(const Zone::Plant &p,Box &box) {
    static constexpr Core cores[40][6]={
        {{}, {}, {}, {}, {}, {}}, // 00
        {{}, {}, {7,19}, {}, {}, {8,15}}, // 04
        {{}, {}, {}, {}, {}, {}}, // 08
        {{}, {}, {}, {}, {}, {}}, // 09
        {{}, {}, {9,9}, {}, {8,15}, {}}, // 10
        {{}, {}, {}, {}, {}, {}}, // 11
        {{}, {}, {}, {}, {}, {}}, // 12
        {{}, {}, {8,20}, {}, {}, {8,25}}, // 13
        {{}, {}, {7,9}, {}, {9,19}, {10,15}}, // 17
        {{}, {}, {}, {}, {}, {}}, // 18
        {{}, {}, {}, {}, {}, {}}, // 24
        {{}, {}, {}, {}, {}, {}}, // 25
        {{}, {}, {}, {}, {}, {}}, // 26
        {{}, {}, {7,9}, {}, {}, {7,14}}, // 27
        {{}, {}, {}, {}, {}, {}}, // 28
        {{}, {}, {}, {}, {}, {}}, // 33
        {{}, {}, {8,20}, {}, {8,17}, {8,25}}, // 34
        {{}, {}, {}, {}, {}, {8,15}}, // 35
        {{}, {}, {8,19}, {}, {10,15}, {8,19}}, // 44
        {{}, {}, {8,20}, {}, {8,15}, {8,25}}, // 45
        {{}, {}, {}, {}, {}, {}}, // 47
        {{}, {}, {}, {}, {}, {}}, // 49
        {{}, {}, {7,9}, {}, {}, {}}, // 52
        {{}, {}, {8,17}, {}, {}, {8,25}}, // 53
        {{}, {}, {}, {}, {}, {}}, // 64
        {{}, {}, {}, {}, {}, {}}, // 65
        {{}, {}, {}, {}, {}, {}}, // 67
        {{}, {}, {}, {}, {}, {8,15}}, // 68
        {{}, {}, {}, {}, {}, {}}, // 71
        {{}, {}, {8,17}, {}, {}, {8,17}}, // 72
        {{}, {}, {8,21}, {}, {8,17}, {8,25}}, // 76
        {{}, {}, {8,20}, {}, {8,19}, {10,15}}, // 77
        {{}, {}, {}, {}, {}, {8,15}}, // 78
        {{}, {}, {}, {}, {}, {7,14}}, // 81
        {{}, {}, {}, {}, {}, {}}, // 85
        {{}, {}, {}, {}, {}, {}}, // 87
        {{}, {}, {8,20}, {}, {7,14}, {8,25}}, // 95
        {{}, {}, {}, {}, {}, {}}, // 96
        {{}, {}, {8,17}, {}, {8,15}, {8,17}}, // 98
        {{}, {}, {}, {}, {}, {}}, // 99
    };
    const int slot=p.type-PlantCaveGrowth;
    if(slot<0 || slot>=240)return false;
    const Core core=cores[slot/6][slot%6];
    if(!core.width || core.height*p.scale<.38f)return false;
    const float width=std::clamp(core.width*p.scale,.28f,1.02f);
    box={p.position,{width,width,core.height*p.scale}};
    return true;
}
template<class World>
inline void collect(World &w,const Point &at,int reach,std::vector<Box> &out) {
    out.clear();
    static thread_local std::vector<Zone::CellRecord> objects;
    nearby(w,at,reach,objects);
    for(const auto &record:objects)if(solid(*record.object,w.m_vigil!=nullptr))out.push_back(bounds(*record.object));
    visitZones(w,at,reach,[&](Zone &z) {
        for(const auto &o:z.m_guildDisplays) {
            if(!nearPoint(o.position,at,reach))continue;
            // Wares, signs, and papers have a supporting piece of their own.
            if(o.unused38!=guild_hearth::Tag && o.type!=StaticObjectOpenCrate &&
               !(guild::isDeskDisplay(o.unused38) && o.unused38!=guild::DispatchCradle) &&
               !(o.type==StaticObjectTable && !o.unused38))continue;
            Box b{o.position,o.size};
            if(o.rotation%2)std::swap(b.span[0],b.span[1]);
            out.push_back(b);
        }
        if(z.m_depthTownX<0 || int(at[2])>z.m_depthGrade) return;
        for(const auto &p:z.m_plants) {
            if(p.type<PlantCaveGrowth || std::abs(float(p.position[2]-at[2]))>reach ||
               !nearPoint(p.position,at,reach))continue;
            Box b;
            if(rock(p,b))out.push_back(b);
        }
    });
}
}
