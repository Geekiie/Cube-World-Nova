// A 32 by 32 area. Each mesh owns its vertices and shares the same quad topology.
#pragma once
#include <windows.h>
#include <d3d9.h>
#include <list>
#include <memory>
#include "cube/Vertex.h"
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
    // Each pass emits independent quads with the same winding. A 16-bit
    // template covers 16,384 quads. Larger slices restart at a new base
    // vertex, preserving primitive order and the water/solid split.
    static constexpr int BatchVertices=65536;
    static constexpr int IndexCount=BatchVertices/4*6;
    static void fillQuads(uint16_t *dst) {
        for(int i=0;i<BatchVertices;i+=4) {
            *dst++=uint16_t(i); *dst++=uint16_t(i+1); *dst++=uint16_t(i+2);
            *dst++=uint16_t(i); *dst++=uint16_t(i+2); *dst++=uint16_t(i+3);
        }
    }
    using Indices=std::shared_ptr<IDirect3DIndexBuffer9>;
    static Indices quads(IDirect3DDevice9 *device) {
        // Only the render thread creates buffers. A weak cache cannot keep
        // the device alive after the last chunk goes away.
        static thread_local std::weak_ptr<IDirect3DIndexBuffer9> cached;
        static thread_local IDirect3DDevice9 *owner=nullptr;
        if(device==owner)if(auto existing=cached.lock())return existing;
        IDirect3DIndexBuffer9 *raw=nullptr;
        constexpr UINT bytes=IndexCount*sizeof(uint16_t);
        if(FAILED(device->CreateIndexBuffer(bytes,D3DUSAGE_WRITEONLY | plasma::managedBufferUsage(device),
                  D3DFMT_INDEX16,plasma::managedPool(device),&raw,nullptr)) || !raw)return {};
        Indices result(raw,[](IDirect3DIndexBuffer9 *p){Sprite::releaseOnGameThread(p);});
        void *data=nullptr;
        if(FAILED(raw->Lock(0,bytes,&data,0)) || !data)return {};
        fillQuads(static_cast<uint16_t*>(data));
        if(FAILED(raw->Unlock()))return {};
        owner=device;
        cached=result;
        return result;
    }

    virtual ~ChunkBuffer() { Sprite::releaseOnGameThread(vertexBuffer); }
    IDirect3DVertexBuffer9 *vertexBuffer=nullptr;
    Indices indices;
    int vertexCount=0, solidCount=0, baseZ=0;
    std::vector<Vertex> solid,water;
    void stage(std::vector<Vertex> &rock,std::vector<Vertex> &liquid,int z) {
        solid.swap(rock);
        water.swap(liquid);
        baseZ=z;
        solidCount=int(solid.size());
        vertexCount=solidCount+int(water.size());
    }
    bool uploaded() const { return vertexBuffer!=nullptr; }
    bool upload(IDirect3DDevice9 *device) {
        if(uploaded())return true;
        indices=quads(device);
        if(!indices)return false;
        const UINT bytes=UINT(vertexCount*sizeof(Vertex));
        IDirect3DVertexBuffer9 *vb=nullptr;
        if(FAILED(device->CreateVertexBuffer(bytes,D3DUSAGE_WRITEONLY | plasma::managedBufferUsage(device),
                 0,plasma::managedPool(device),&vb,nullptr)) || !vb)return false;
        void *data=nullptr;
        if(FAILED(vb->Lock(0,bytes,&data,0)) || !data) {vb->Release();return false;}
        if(!solid.empty())std::memcpy(data,solid.data(),solid.size()*sizeof(Vertex));
        if(!water.empty())std::memcpy(static_cast<unsigned char*>(data)+solid.size()*sizeof(Vertex),
                                     water.data(),water.size()*sizeof(Vertex));
        if(FAILED(vb->Unlock())) {vb->Release();return false;}
        vertexBuffer=vb;
        std::vector<Vertex>().swap(solid);
        std::vector<Vertex>().swap(water);
        return true;
    }

    template<class Emit> void batches(bool liquid,Emit emit) const {
        const int end=liquid?vertexCount:solidCount;
        for(int start=liquid?solidCount:0;start<end;start+=BatchVertices)
            emit(start,(std::min)(end-start,BatchVertices));
    }
    template<class Count> void draw(IDirect3DDevice9 *device,bool liquid,Count count) const {
        device->SetStreamSource(0,vertexBuffer,0,sizeof(Vertex));
        device->SetIndices(indices.get());
        batches(liquid,[&](int first,int n){
            device->DrawIndexedPrimitive(D3DPT_TRIANGLELIST,first,0,n,0,n/2);
            count();
        });
    }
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
