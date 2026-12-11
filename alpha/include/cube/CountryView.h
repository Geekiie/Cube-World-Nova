#pragma once
#include "cube/CountrySurface.h"
#include "cube/Vertex.h"
#include <array>
#include <map>
#include <memory>
#include <utility>
#include <vector>

namespace cube {class Sprite;}
namespace cube::country_view {
struct DropBuffer {
    void operator()(IDirect3DVertexBuffer9 *buffer) const { if(buffer)buffer->Release(); }
};
struct Mesh {
    std::unique_ptr<IDirect3DVertexBuffer9,DropBuffer> buffer;
    unsigned count=0;
    int low=0, zScale=1;
    std::array<unsigned,65> offset{};
};
struct Tile {
    Mesh ground, cover;
    std::shared_ptr<Surface> surface,drawnSurface;
    std::array<int,81> heights{};
    std::array<plasma::Vector<3,unsigned char>,81> paints{};
    unsigned prepared=0;
    unsigned revision=0;
    bool refined=false;
    std::array<int,9> roughHeights{};
    std::array<plasma::Vector<3,unsigned char>,9> roughPaints{};
    unsigned long long nativeFrame=0,nativeMask=0,coverFrame=0,groundFrame=0;
    unsigned long long appeared=0;
};
struct View {
    std::map<std::pair<int,int>,Tile> tiles;
    std::array<std::shared_ptr<Sprite>,4> towers;
    unsigned long long nextSweep=0,frame=0,paintedAt=0;
    float drawnReach=0,chartSight=0;
    unsigned terrainTiles=0,voxelTiles=0,outlinedTowns=0;
    void reset() {
        tiles.clear();towers={};nextSweep=frame=paintedAt=0;
        drawnReach=chartSight=0;terrainTiles=voxelTiles=outlinedTowns=0;
    }
};
}
