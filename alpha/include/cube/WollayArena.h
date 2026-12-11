#pragma once
#include "cube/World.h"
#include <algorithm>
#include <cmath>

namespace cube::wollay {
struct ArenaSite {
    int kind, x, y, floor, halfX, halfY;
};

inline ArenaSite arenaSite(const Zone &zone)
{
    return {zone.m_arenaKind, zone.m_position[0]*256+128, zone.m_position[1]*256+128,
            zone.m_arenaFloor, zone.m_arenaKind == 1 ? 16 : 30, zone.m_arenaKind == 1 ? 12 : 18};
}

inline void generateArena(World &world, Zone &zone)
{
    const int zx=zone.m_position[0], zy=zone.m_position[1];
    const unsigned seed=static_cast<unsigned>(world.getSeed());
    const unsigned key=((seed ^ (unsigned(zx)*73856093u) ^ (unsigned(zy)*19349663u))*1103515245u) & 0x7fffffffu;
    const auto *record=world.getRecord(zx/8, zy/8);
    if (!record || record->kind!=Region::Record::SceneryNone || zone.cell.kind!=Region::Cell::StructureNone ||
        !zone.m_houses.empty() || key%3 == 0 || ((key >> 9) % 3 != 0)) return;
    // Every eligible hidden cave reserves its complete zone, including the blast entrance.
    if (((unsigned(zy)^unsigned(world.m_generationSeed)) & 3u)==0 &&
        ((unsigned(zx)^(unsigned(world.m_generationSeed)>>5)) & 3u)==0) return;
    const int kind=1+((key >> 14) & 1u);
    const int hx=kind==1?16:30, hy=kind==1?12:18;
    // An unrelated camp elsewhere in this 256-square zone can coexist with the venue.
    // Preserve any prop whose footprint could overlap the floor or either approach.
    const int cx=zx*256+128, cy=zy*256+128;
    for (const auto &object : zone.m_objects) {
        const float extent=std::max(std::abs(object.size[0]),std::abs(object.size[1]))+1.0f;
        if (std::abs((int)object.position[0]-cx)<=hx+5+extent &&
            std::abs((int)object.position[1]-cy)<=hy+5+extent) return;
    }
    const int floor=zone.m_fields[128+128*256].m_groundZ+9;
    if (floor<4) return;
    for (int dy=-hy-5;dy<=hy+5;++dy) {
        for(int dx=-hx-5;dx<=hx+5;++dx) {
            auto &field=zone.m_fields[128+dx+(128+dy)*256];
            if (std::abs(field.m_groundZ+9-floor)>5) return;
        }
    }
    const bool reverse=bool(key & 0x400000u);
    const auto earth=plasma::Vector<3,unsigned char>(119,131,107);
    const auto stone=plasma::Vector<3,unsigned char>(137,145,157);
    const auto red=plasma::Vector<3,unsigned char>(207,80,71);
    const auto blue=plasma::Vector<3,unsigned char>(76,132,215);
    const auto gold=plasma::Vector<3,unsigned char>(241,196,79);
    for (int dy=-hy-5;dy<=hy+5;++dy) {
        for(int dx=-hx-5;dx<=hx+5;++dx) {
            auto &field=zone.m_fields[128+dx+(128+dy)*256];
            const int original=field.m_groundZ+9;
            const int margin=std::max(std::abs(dx)-hx,std::abs(dy)-hy);
            const int ground=floor+std::clamp(original-floor,-std::max(0,margin),std::max(0,margin));
            bool rail=kind==1 && ((std::abs(dy)==hy && std::abs(dx)>2) ||
                                   (std::abs(dx)==hx && std::abs(dy)>2));
            const bool pad=std::abs(std::abs(dx)-(hx-4))<=2 && std::abs(dy)<=2;
            const bool centre=std::abs(dx)<=3 && std::abs(dy)<=3;
            const bool tower=std::abs(std::abs(dx)-(hx-4))==2 && std::abs(dy)==3;
            const bool barricade=kind==2 && std::abs(std::abs(dx)-10)<=1 &&
                                 std::abs(dy-(reverse?-1:1)*(dx>0?5:-5))<=3;
            auto color=margin>0 ? earth : (pad ? (dx<0 ? red : blue) :
                       (centre ? gold : (kind==1 ? stone : earth)));
            const int pillarX=6+((key>>20)&3u);
            const bool pillar=kind==1 && std::abs(dx)==pillarX && std::abs(dy)==7;
            const int top=ground+(pillar ? 3 : (tower ? 4 : (rail || barricade ? 2 : 0)));
            const int bottom=std::min(ground,original)-1;
            // Keep contiguous supporting blocks and remove any trees or cliffs above the playing surface.
            for (int z=bottom;z<=top;++z) {
                auto tint = z>ground ? (tower ? (dx<0 ? red : blue) : stone) : color;
                // A warm lamp cap and a narrow metal band mark each of the
                // existing coloured gate posts without enlarging its collision.
                const bool lantern=tower && z==top;
                if(lantern)tint=dx<0 ? plasma::Vector<3,unsigned char>(246,180,104)
                                     : plasma::Vector<3,unsigned char>(155,205,239);
                else if(tower && z==top-1)tint=plasma::Vector<3,unsigned char>(112,102,79);
                field.setBlock(z-field.m_baseZ,Block(tint,lantern?13:BlockBuilding));
            }
            field.resize(top-field.m_baseZ+1,0);
        }
    }
    zone.m_plants.remove_if([=](const Zone::Plant &p) {
        return std::abs((int)p.position[0]-(zx*256+128))<=hx+5 &&
               std::abs((int)p.position[1]-(zy*256+128))<=hy+5;
    });
    zone.m_arenaFloor=floor+1;
    zone.m_arenaKind=kind;
}
}
