#pragma once
#include "cube/World.h"
#include "cube/WollayLands.h"

namespace cube {
namespace wollay {
struct CaveSite {
    bool valid;
    bool hasTree=true;
    int blastX, blastY, blastZ;
    int treeX, treeY, treeZ;
    int chamberX, chamberY, floorZ;
};

inline bool eastWestGallery(int seed, int zoneY) { return ((zoneY ^ unsigned(seed)) & 3) == 0; }
inline bool northSouthGallery(int seed, int zoneX) { return ((zoneX ^ (unsigned(seed) >> 5)) & 3) == 0; }

// These positions use the immutable terrain datum. Opening a shaft or visiting
// a neighbouring zone cannot move a quest that has already bound to this site.
inline CaveSite caveSite(World &world, Zone &zone)
{
    CaveSite site = {};
    const int zx = zone.m_position[0], zy = zone.m_position[1];
    if (!eastWestGallery(world.m_generationSeed, zy) || !northSouthGallery(world.m_generationSeed, zx) ||
        zone.cell.kind != Region::Cell::StructureNone) return site;
    unsigned key = landHash(world.m_generationSeed, zx, zy);
    int drift = int(key % 19) - 9;
    const int x = zx * 256, y = zy * 256;
    site.blastX = x + 60; site.blastY = y + 96 + drift;
    site.treeX = x + 147; site.treeY = y + 51 + drift;
    site.blastZ = zone.m_fields[60 + (96 + drift) * 256].m_groundZ + 9;
    site.treeZ = zone.m_fields[147 + (51 + drift) * 256].m_groundZ + 9;
    if (world.m_livingGeography) {
        bool found=false;
        for (int shift=0;shift<=54 && !found;shift+=9) for(int side:{1,-1}) {
            const int tx=147+shift*side,ty=51+drift;
            int low=32767,high=-32768;
            bool dry=true;
            for(int yy=ty-7;yy<=ty+7 && dry;++yy) for(int xx=tx-7;xx<=tx+7;++xx) {
                const auto &field=zone.m_fields[yy*256+xx];
                const int top=field.m_groundZ+9;
                if(top<5 || zone.riverWater(x+xx,y+yy)) {dry=false;break;}
                low=(std::min)(low,top);high=(std::max)(high,top);
            }
            if(dry && high-low<=4) {
                site.treeX=x+tx;site.treeZ=zone.m_fields[ty*256+tx].m_groundZ+9;
                found=true;break;
            }
        }
        site.hasTree=found;
    }
    if (site.blastZ < 5 || (site.hasTree && site.treeZ < 5)) return site;
    if(world.m_livingGeography && zone.riverWater(site.blastX,site.blastY))return site;
    int lowest = (site.hasTree ? (std::min)(site.treeZ,site.blastZ) : site.blastZ);
    for (int i = 52; i <= 220; i += 8) {
        for (int j = 43 + drift; j <= 136; j += 8) {
            int ground = zone.m_fields[i + j * 256].m_groundZ + 9;
            if (ground < lowest) lowest = ground;
        }
    }
    if (lowest < -8 || site.blastZ - lowest > 105 || (site.hasTree && site.treeZ - lowest > 105)) return site;
    site.floorZ = lowest - 19;
    site.chamberX = x + 101; site.chamberY = y + 115 + drift;
    site.valid = true;
    return site;
}

inline bool isCaveSeal(const Block &b) {
    return b.blockType() == BlockGround && b.isDestructible() && b.color[2] == 61;
}
inline bool isCaveLava(const Block &b) {
    return b.blockType() == 13 && b.color[0] == 252 && b.color[2] == 7;
}
void generateCaves(World &world, Zone &zone);
constexpr int FoundryPump=0x4650756d,FoundryPumpStroke=0x4650,PumpRunMs=2800;
void furnishGalleries(World &,Zone &);
void stockReservoir(World &,Zone &);
void furnishFoundryPump(World &,Zone &);
void useFoundryPump(World &,Zone &,Creature &,const Interaction &,ServerUpdates &);
void stepFoundryPump(World &,Zone &,const Zone::Object &,ServerUpdates &);
void snapshotFoundryPump(World &,Zone &,ServerUpdates &);
void carveTideSeam(Zone &zone,const CaveSite &site);
}
}
