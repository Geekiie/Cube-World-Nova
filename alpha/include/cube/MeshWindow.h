// 2.2.222g (the player: "I want it to be able to render faster and further. Optimize it."): what one chunk's
// mesh reads over and over, kept at hand while updateChunk builds it. Every face corner is shaded from up
// to 36 blocks around it, each found again through the world's zone table, and a corner on flat ground
// belongs to four faces. The window keeps the chunk's columns (and the margin the shading reaches into)
// as plain pointers, and remembers each corner's sums, so the same numbers come out with a fraction of
// the lookups. It lives only on the meshing thread, under the zone lock that updateChunk holds; after the
// lock was lent to another thread, refill() looks everything up again.
#pragma once
#include "cube/WorldBlocks.h"
#include <vector>

namespace cube { namespace mesh_window {

struct Sums { float weight, light, open; };

struct Window {
    enum { Margin = 4, Side = 32 + 2 * Margin, Slots = 1 << 16 };
    struct Slot { int x, y, z; unsigned stamp; int normal; Sums sums; };
    Field *fields[Side * Side];
    int x0 = 0, y0 = 0;
    bool live = false;
    std::vector<Slot> slots;
    unsigned stamp = 0;
    int held = 0;

    void refill(World &world, int chunkX0, int chunkY0)
    {
        x0 = chunkX0 - Margin;
        y0 = chunkY0 - Margin;
        for (int j = 0; j < Side; j++)
            for (int i = 0; i < Side; i++)
                fields[j * Side + i] = world.getField(x0 + i, y0 + j);
        if (slots.empty())
            slots.resize(Slots);
        if (!++stamp) { // the stamp wrapped: no old slot may look current
            for (Slot &slot : slots)
                slot.stamp = 0;
            stamp = 1;
        }
        held = 0;
        live = true;
    }
    // World::getBlock, with the column already found.
    const Block &block(World &world, int x, int y, int z) const
    {
        const unsigned i = unsigned(x - x0), j = unsigned(y - y0);
        if (i >= unsigned(Side) || j >= unsigned(Side))
            return world.getBlock(x, y, z, 0);
        Field *field = fields[j * Side + i];
        if (!field)
            return solidCube;
        if (z < field->m_baseZ)
            return solidCube;
        if (z >= field->m_baseZ + field->m_size)
            return z <= 0 ? waterCube : airCube;
        const Block &block = field->m_blocks[z - field->m_baseZ];
        if (!(block.type & BlockTypeMask) && z <= 0 && !(block.type & (1 << BlockFlagInterior)))
            return waterCube;
        return block;
    }
    Field *field(World &world, int x, int y) const
    {
        const unsigned i = unsigned(x - x0), j = unsigned(y - y0);
        return i < unsigned(Side) && j < unsigned(Side) ? fields[j * Side + i] : world.getField(x, y);
    }
    // The slot of a corner's sums: found (true), or free to fill; null when the table is too full.
    Slot *find(int x, int y, int z, int normal, bool &found)
    {
        unsigned h = unsigned(x) * 0x9E3779B1u ^ unsigned(y) * 0x85EBCA77u ^ unsigned(z) * 0xC2B2AE3Du ^ unsigned(normal) * 0x27D4EB2Fu;
        h ^= h >> 15;
        for (int probe = 0; probe < 12; probe++) {
            Slot &slot = slots[(h + probe) & (Slots - 1)];
            if (slot.stamp != stamp) {
                found = false;
                if (held >= Slots * 3 / 4)
                    return nullptr;
                ++held;
                slot.stamp = stamp; slot.x = x; slot.y = y; slot.z = z; slot.normal = normal;
                return &slot;
            }
            if (slot.x == x && slot.y == y && slot.z == z && slot.normal == normal) {
                found = true;
                return &slot;
            }
        }
        found = false;
        return nullptr;
    }
};

inline Window &window() { thread_local Window w; return w; }

// Opened by updateChunk for the length of one chunk's mesh.
struct Open {
    Open(World &world, int x0, int y0) { window().refill(world, x0, y0); }
    ~Open() { window().live = false; }
    Open(const Open &) = delete;
    Open &operator=(const Open &) = delete;
};

}}
