// Block read, write, clear and lighting helpers use the internal default blocks from
// DefaultBlocks.h. Each translation unit including these helpers gets its own copies.
#pragma once
#include "cube/DefaultBlocks.h"
#include "cube/World.h"
#include <vector>

namespace cube {
// The light of an open (air or water) block is its colour channel, at least MinimumBlockLight;
// GameController::shade gives solid blocks that level.
enum {
    MinimumBlockLight = 5
};

// Revision 7 zone generation (GroundSeat.inl): while a zone's later passes run on this thread,
// every column where a trunk or foliage block is replaced by something else is marked, so the
// final pass checks only trees that a road, pond or builder actually cut. Null otherwise.
struct CanopyWatch {
    unsigned char *cut = nullptr;
    int x = 0, y = 0;
};
inline CanopyWatch &canopyWatch()
{
    thread_local CanopyWatch watch;
    return watch;
}

// Patch 770 (LooseGround.inl): while a zone grows one tree on this thread, every block written is
// logged with what stood there, and a block that falls outside the zone marks the tree clipped, so a
// crown that would stand sliced flat along the zone line can be taken back. Null otherwise.
struct WriteLog {
    struct Entry { int x, y, z; Block old; };
    std::vector<Entry> entries;
    bool clipped = false;
    int clipX = 0, clipY = 0;
};
inline WriteLog *&writeLog()
{
    thread_local WriteLog *log = nullptr;
    return log;
}

inline void World::setBlock(int x, int y, int z, const Block &block, Zone *zone)
{
    Field *field = getField(x, y, zone);
    if (!field) {
        if (WriteLog *log = writeLog(); log && (block.type & BlockTypeMask)) {
            log->clipped = true;log->clipX = x;log->clipY = y;
        }
        return;
    }
    if (block.type == BlockAir && z >= field->m_baseZ + field->m_size)
        return;
    if (WriteLog *log = writeLog())
        log->entries.push_back({x, y, z, field->getBlock(z - field->m_baseZ)});
    {
        const CanopyWatch &watch = canopyWatch();
        if (watch.cut) {
            const unsigned lx = unsigned(x - watch.x), ly = unsigned(y - watch.y);
            if (lx < 256u && ly < 256u && z >= field->m_baseZ && z < field->m_baseZ + field->m_size) {
                const int old = field->getBlock(z - field->m_baseZ).blockType();
                if ((old == BlockTree || old == BlockLeaves) && block.blockType() != old)
                    watch.cut[lx + ly * 256] = 1;
            }
        }
    }
    int oldBaseZ = field->m_baseZ;
    if (z <= 0 && !(block.type & (BlockTypeMask | (1 << BlockFlagInterior))))
        field->setBlock(z - oldBaseZ, waterCube);
    else
        field->setBlock(z - oldBaseZ, block);
    for (int fillZ = z + 1; fillZ < oldBaseZ; fillZ++) {
        plasma::Vector<3, unsigned char> color(rockColor(x, y, fillZ, zone));
        field->setBlock(fillZ - field->m_baseZ, Block(color, BlockBuilding));
    }
#ifndef CUBE_SERVER
    // Every drawing game keeps its far-terrain skyline current (a local host as well as a guest).
    if(m_livingGeography && z>=field->m_groundZ-16) {
#else
    if(m_client && m_livingGeography && z>=field->m_groundZ-16) {
#endif
        auto *owner=zone?zone:this->zone(x/256,y/256);
        if(owner && owner->m_countrySurface) {
            const int i=(x%256)/32+8*((y%256)/32);
            owner->m_countryDirty.fetch_or(1ull<<i,std::memory_order_relaxed);
        }
    }
}

inline const Block &World::getBlock(Fixed x, Fixed y, Fixed z, Zone *zone)
{
    // Subtracts a whole block for every negative coordinate, including negative integers.
    if (x.raw < 0)
        x -= Fixed(1);
    if (y.raw < 0)
        y -= Fixed(1);
    if (z.raw < 0)
        z -= Fixed(1);
    return getBlock((int)x, (int)y, (int)z, zone);
}

inline const Block &World::getBlock(int x, int y, int z, Zone *zone)
{
    Field *field = getField(x, y, zone);
    if (!field)
        return solidCube;
    if (z < field->m_baseZ)
        return solidCube;
    if (z >= field->m_baseZ + field->m_size)
        return z <= 0 ? waterCube : airCube;
    const Block &block = field->getBlock(z - field->m_baseZ);
    if (!(block.type & BlockTypeMask) && z <= 0 && !(block.type & (1 << BlockFlagInterior)))
        return waterCube;
    return block;
}

inline void World::destroyBlock(int x, int y, int z)
{
    Field *field = getField(x, y);
    if (!field)
        return;
    if (z < field->m_baseZ || z >= field->m_baseZ + field->m_size)
        return;
    if (z <= 0)
        field->setBlock(z - field->m_baseZ, waterCube);
    else
        field->setBlock(z - field->m_baseZ, airCube);
}

inline int World::cubeLight(int x, int y, int z, Zone *zone, int channel)
{
    const Block &block = getBlock(x, y, z, zone);
    int type = block.type & ~BlockFlagMask;
    if (type == 13)
        return 255;
    if (type != BlockAir && type != BlockWater)
        return 0;
    if (block.color[channel] < MinimumBlockLight)
        return MinimumBlockLight;
    return block.color[channel];
}

}
