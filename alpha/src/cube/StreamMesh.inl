#pragma once
#include "cube/TerrainScreen.h"
#include <chrono>

namespace cube::terrain_screen {
// Only the chunk worker builds this metadata, after releasing the zone lock.
// It follows the buffer through swaps, device loss and eviction.
struct Mesh final : ChunkBuffer {
    Bounds rock,liquid;
    std::vector<Panel> panels;
    void index() {
        static thread_local auto builder=std::make_unique<Builder>();
        for(size_t i=0;i+3<solid.size();i+=4) {
            const auto &p=solid[i].position;
            const int normal=solid[i].normal;
            const int a=normal/2,u=a==0?1:0,v=a==2?1:2;
            // The first corner is not always the lower left.
            const auto &q=solid[i+2].position;
            rock.extend(p[2]);rock.extend(q[2]);
            if(normal>=6)continue; // luminous faces use the high bit of the direction index
            builder->face(normal,p[a],(std::min)(p[u],q[u]),(std::min)(p[v],q[v]));
        }
        for(size_t i=0;i+3<water.size();i+=4) {
            liquid.extend(water[i].position[2]);liquid.extend(water[i+2].position[2]);
        }
        builder->finish(panels);
    }
};
// The render thread detaches retired meshes immediately, then releases the
// resources outside the chunk locks. Cap retained memory after long jumps.
struct Retired {
    std::list<ChunkBuffer *> buffers;
    std::list<Plant> foliage;
    size_t vertices=0;
    void take(std::list<ChunkBuffer *> &old,std::list<Plant> &plants) {
        for(auto *b:old)vertices+=b->vertexCount;
        buffers.splice(buffers.end(),old);
        foliage.splice(foliage.end(),plants);
    }
    void drain(bool all=false) {
        size_t released=0;
        while(!buffers.empty() && (all || released<20 || vertices>2000000 || buffers.size()>256)) {
            auto *old=buffers.front();buffers.pop_front();
            vertices-=old->vertexCount;delete old;++released;
        }
        for(int i=0;!foliage.empty() && (all || i<512 || foliage.size()>16000);++i)foliage.pop_front();
    }
};
inline Retired &retired() { static Retired r;return r; }
}
