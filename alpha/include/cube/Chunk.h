// Chunk holds the meshes of a 32-by-32-block rendering area. ChunkBuffer owns its three Direct3D buffers and releases them on destruction.
#pragma once
#include <windows.h>
#include <d3d9.h>
#include <list>
#include <vector>
#include <cstring>
#include <atomic>
#include <cstdint>
#include "plasma/Vector.h"
#include "cube/Fixed.h"
#include "cube/Zone.h"
#include "cube/Sprite.h"
#include "plasma/D3D9Pool.h"

namespace cube {

struct ChunkBuffer {
    ChunkBuffer()
        : vertexBuffer(0),
          indexBuffer(0),
          waterIndexBuffer(0),
          baseZ(0)
    {}
    virtual ~ChunkBuffer()
    {
        // 2.2.16: released by the game thread when the chunk thread lets go of them (Chunk::reset,
        // a replaced mesh), so the chunk thread never waits for the device lock under chunk->lock.
        Sprite::releaseOnGameThread(vertexBuffer);
        Sprite::releaseOnGameThread(indexBuffer);
        Sprite::releaseOnGameThread(waterIndexBuffer);
    }

    // 2.2.17: the chunk thread fills only these CPU copies (8-byte cube::Vertex records, 32-bit
    // indices); the game thread creates and fills the Direct3D buffers when it publishes the mesh
    // (upload(), GameControllerRender.cpp), a few per frame, and frees the copies. Before, the chunk
    // thread made the device calls itself and held the device lock (D3DCREATE_MULTITHREADED) beside
    // Present, the draws and the map uploads.
    std::vector<unsigned char> pendingVertices;
    std::vector<int> pendingSolid;
    std::vector<int> pendingWater;
    bool uploaded() const { return vertexBuffer != 0 || pendingVertices.empty(); }
    // Game thread only. False when a Direct3D call failed (the caller drops the mesh).
    bool upload(IDirect3DDevice9 *device)
    {
        if (uploaded())
            return true;
        auto fill = [](auto *buffer, const void *source, size_t bytes) {
            void *data = 0;
            if (FAILED(buffer->Lock(0, (UINT)bytes, &data, 0)) || !data)
                return false;
            memcpy(data, source, bytes);
            return SUCCEEDED(buffer->Unlock());
        };
        bool ok = SUCCEEDED(device->CreateVertexBuffer((UINT)pendingVertices.size(), D3DUSAGE_WRITEONLY | plasma::managedBufferUsage(device), 0,
                                                       plasma::managedPool(device), &vertexBuffer, 0)) &&
                  vertexBuffer && fill(vertexBuffer, pendingVertices.data(), pendingVertices.size());
        if (ok && !pendingSolid.empty())
            ok = SUCCEEDED(device->CreateIndexBuffer((UINT)(pendingSolid.size() * sizeof(int)), D3DUSAGE_WRITEONLY | plasma::managedBufferUsage(device),
                                                     D3DFMT_INDEX32, plasma::managedPool(device), &indexBuffer, 0)) &&
                 indexBuffer && fill(indexBuffer, pendingSolid.data(), pendingSolid.size() * sizeof(int));
        if (ok && !pendingWater.empty())
            ok = SUCCEEDED(device->CreateIndexBuffer((UINT)(pendingWater.size() * sizeof(int)), D3DUSAGE_WRITEONLY | plasma::managedBufferUsage(device),
                                                     D3DFMT_INDEX32, plasma::managedPool(device), &waterIndexBuffer, 0)) &&
                 waterIndexBuffer && fill(waterIndexBuffer, pendingWater.data(), pendingWater.size() * sizeof(int));
        std::vector<unsigned char>().swap(pendingVertices);
        std::vector<int>().swap(pendingSolid);
        std::vector<int>().swap(pendingWater);
        return ok;
    }

    IDirect3DVertexBuffer9 *vertexBuffer;
    IDirect3DIndexBuffer9 *indexBuffer;
    IDirect3DIndexBuffer9 *waterIndexBuffer; // Water-face indices, filled by updateChunk and bound by the water pass.
    // Draws indexed triangles using vertexCount and the solid or water primitive count, translated to
    // the chunk corner and base height.
    int vertexCount;
    int primitiveCount;
    int waterPrimitiveCount;
    int baseZ; // zeroed by the constructor
};

// The chunk plant lists contain the zone's plant records.

struct Chunk {
    Chunk();
    virtual ~Chunk();
    // Empties the chunk (its buffers, plants and static entities) under its lock and marks it as
    // holding no zone.
    void reset();

    std::list<ChunkBuffer *> chunkBuffers;    // owned
    std::list<ChunkBuffer *> newChunkBuffers; // owned
    plasma::Vector<2, int> position;          // Chunk-grid coordinates in 32-block units; (-1, -1) when empty.
    // The worker stages CPU bounds and requests retirement. The game thread alone
    // publishes or retires front buffers, plants, coordinates and bounds at frame boundaries.
    plasma::Vector<2,int> drawPosition{-1,-1};
    plasma::Vector<3,Fixed> nextMin{},nextMax{};
    bool retireFront=false;
    // The mesh bounds determine their midpoint and a radius of 1.5 times the distance to boundsMax.
    plasma::Vector<3, Fixed> boundsMin;
    plasma::Vector<3, Fixed> boundsMax;
    plasma::Vector<3, Fixed> center;
    float radius;
    float squaredCameraDistance;
    int remeshTime;            // 0
    bool needsRemesh;          // false
    unsigned char unused75[3]; // Unused alignment bytes.
    // Point lights reaching this chunk, nearest first and at most sixteen, stored as position/radius
    // and color.
    plasma::Vector<4, float> lightPositions[16];
    plasma::Vector<3, float> lightColors[16];
    int lightCount;  // 0 after reset
    int vertexCount; // the vertices of the new meshes (updateChunk); the chunk thread sums it against its budget
    std::list<Plant> plants;
    // Nova: how many of `plants` can light (PlantFlagEmissive), counted when the list is published.
    // A chunk with none, more than 64 blocks away, has nothing for the per-frame plant scan to do.
    int lampPlants = 0;
    // New plants from meshing replace the current list under the lock when buffers are swapped.
    std::list<Plant> newPlants;
    CRITICAL_SECTION lock;
    // Only the coordinate of a published drawable mesh can be read without
    // the chunk lock. The renderer still protects the buffers themselves.
    std::atomic<uint64_t> publishedMesh{0};
    static uint64_t meshKey(int x,int y) {
        return (uint64_t(uint32_t(x)+1)<<32)|(uint32_t(y)+1);
    }
    bool hasPublishedMesh(int x,int y) const {
        return publishedMesh.load(std::memory_order_relaxed)==meshKey(x,y);
    }
    // Deep interiors (2.2.5): the sealed underground floors (town mines, Scar floors: blocks
    // with BlockFlagInterior more than DeepCut below the chunk's lowest open-ground top) are
    // meshed only while the camera is below that top. Written by the chunk thread only.
    int depthTop=0;          // the lowest topmost solid block of the chunk's columns and border
    bool depthSplit=false;   // some column stores blocks below depthTop - DeepCut
    bool meshedDeep=true;    // the current mesh includes the deep interiors
    enum { DeepCut = 64 };
    // Whether the mesh should include the deep interiors for a camera at eyeZ, with a little
    // hysteresis around depthTop so a camera at that height does not keep remeshing it.
    bool wantsDeep(int eye) const { return meshedDeep ? eye < depthTop + 6 : eye < depthTop - 2; }
    // 2.2.6 mine-floor band: while the camera is under the chunk's ground, only the deep
    // interiors within DeepBand of the eye height the mesh was built for are meshed (the
    // floor the player is on and the rock round it). 2.2.8: rev-7 town floors are 72 apart with
    // roofs up to 62 over their ground, so the band reaches DeepUp above the eye and DeepBand below.
    // The mesh is rebuilt when the eye has moved more than BandSlack from that height.
    enum { DeepBand = 56, DeepUp = 80, BandSlack = 14 };
    int bandEye = 0;
    bool bandStale(int eye) const {
        return meshedDeep && depthSplit && eye < depthTop - 2 && (eye > bandEye + BandSlack || eye < bandEye - BandSlack);
    }
    // The camera's block height, published by the renderer each frame for the chunk thread.
    // Until the first frame it reads as far below everything (full meshes, as before).
    static std::atomic<int> &eyeZ() { static std::atomic<int> z{-(1 << 30)}; return z; }
    // 2.2.12 floor skies (FloorSkyLine.h): the town floor whose rock over its sky line, and over its open
    // cells' roofs, is left out of the mesh (0: none), published by the renderer each frame; skyKey is
    // the state this chunk's mesh was built for (0 where the chunk lies off that town's lands).
    static std::atomic<uint64_t> &skyHide() { static std::atomic<uint64_t> k{0}; return k; }
    uint64_t skyKey = 0;
};

}
