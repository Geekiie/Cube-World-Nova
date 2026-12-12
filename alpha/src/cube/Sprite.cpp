// Sprite loads and draws voxel models.
#include <d3d9.h>
#include <algorithm>
#include <atomic>
#include <mutex>
#include <vector>
#include <fstream>
#include <memory>
#include "cube/VoxelPayload.h"
#include "cube/BytesIO.h"
#include "cube/Database.h"
#include <string.h>
#include "cube/Sprite.h"
#include "cube/NovaPerf.h"
#include "cube/NovaPhysicalPath.h"
#ifndef CUBE_SERVER
#include "cube/Vertex.h"
#include "cube/BodyVoxelPose.h"
#include "plasma/D3D9Pool.h"
#endif

namespace cube {

#ifndef CUBE_SERVER
struct Sprite::PendingMesh {
    std::vector<Vertex> vertices;
    std::vector<unsigned short> indices;
};
#else
struct Sprite::PendingMesh {};
#endif

namespace {
// Vertices one 16-bit indexed draw can address: 16384 faces of 4 vertices.
constexpr int MeshBatchVertices = 65536;
// 2.2.16: prepared meshes the game thread uploads per frame (a map tile is 10-60 thousand vertices).
constexpr int UploadsPerFrame = 6;
constexpr int UploadVerticesPerFrame = 240000;
std::mutex &pendingLock() { static std::mutex m; return m; }
// The thread that runs the frame (Sprite::frame); 0 until the first frame.
std::atomic<DWORD> gameThread{0};
bool onGameThread()
{
    const DWORD t = gameThread.load(std::memory_order_relaxed);
    return !t || t == GetCurrentThreadId();
}
// Buffers a worker thread let go of, released by the game thread (Sprite::frame).
std::mutex &retiredLock() { static std::mutex m; return m; }
std::vector<IUnknown *> &retired() { static std::vector<IUnknown *> r; return r; }
void releaseBuffer(IUnknown *buffer)
{
    if (!buffer) return;
    if (onGameThread()) { buffer->Release(); return; }
    std::lock_guard<std::mutex> hold(retiredLock());
    retired().push_back(buffer);
}
}
#ifndef CUBE_SERVER
static void uploadPending(Sprite &s, bool force);
#endif

// Shared fallback values for empty voxel lookups.
int Sprite::s_frame;
plasma::Vector<3, unsigned char> Sprite::s_emptyVoxel;

void Sprite::frame(int now)
{
    s_frame = now;
    gameThread.store(GetCurrentThreadId(), std::memory_order_relaxed);
    std::vector<IUnknown *> done;
    {
        std::lock_guard<std::mutex> hold(retiredLock());
        done.swap(retired());
    }
    for (IUnknown *buffer : done) buffer->Release();
}

void Sprite::releaseOnGameThread(IUnknown *object)
{
    releaseBuffer(object);
}

Sprite::Sprite(IDirect3DDevice9 *device, bool)
    : m_device(device)
{
    m_pending = nullptr;
    m_voxels = nullptr;
    m_vertexBuffer = nullptr;
    m_indexBuffer = nullptr;
    m_vertexCount = 0;
    m_triangleCount = 0;
    m_size = plasma::Vector<3, int>(0, 0, 0);
    m_drawnFrame = 0;
    m_meshDirty = false;
    m_showMarkers = true;
    m_tint[0] = 0;
    m_tint[1] = 0;
    m_tint[2] = 0;
    m_deferMesh = false;
}

Sprite::~Sprite()
{
#ifndef CUBE_SERVER
    // Only the client owns Direct3D vertex/index buffer references. 2.2.16: a worker deleting a
    // sprite hands them to the game thread.
    releaseBuffer(m_vertexBuffer);
    releaseBuffer(m_indexBuffer);
#endif
    delete m_pending;
    if (m_voxels)
        delete[] m_voxels;
}

void Sprite::draw()
{
#ifndef CUBE_SERVER
    if (m_pending)
        uploadPending(*this, false);
#endif
    if (!m_vertexBuffer) {
        if (m_deferMesh && !m_pending)
            m_meshDirty = true;
        return;
    }
    if (m_indexBuffer) {
#ifndef CUBE_SERVER
        if(auto *capture=BodyVoxelPose::Capture::active)
            capture->body->parts.push_back({this,capture->transform,capture->material});
#endif
        m_drawnFrame = s_frame;
        m_device->SetStreamSource(0, m_vertexBuffer, 0, 8);
        m_device->SetIndices(m_indexBuffer);
        // 16-bit indices reach 65536 vertices (16384 faces). A larger model (a steep or wooded
        // zone's map tile has up to ~25000 faces) is drawn in batches of 16384 faces, each
        // offset by its first vertex; the index buffer holds one batch's pattern (updateMesh).
        // Before, the indices wrapped and every face past the 16384th redrew an early one, so
        // the east part of such a model was missing (holes in the map and minimap).
        for (int first = 0; first < m_vertexCount; first += MeshBatchVertices) {
            const int count = (std::min)(MeshBatchVertices, m_vertexCount - first);
            m_device->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, first, 0, count, 0, count / 4 * 2);
            nova_perf::countDraw();
        }
    }
}

bool Sprite::drawRun(bool stillBound)
{
    if (!stillBound || m_pending || !m_vertexBuffer || !m_indexBuffer) {
        draw();
        return m_vertexBuffer && m_indexBuffer;
    }
#ifndef CUBE_SERVER
    if(auto *capture=BodyVoxelPose::Capture::active)
        capture->body->parts.push_back({this,capture->transform,capture->material});
#endif
    m_drawnFrame = s_frame;
    for (int first = 0; first < m_vertexCount; first += MeshBatchVertices) {
        const int count = (std::min)(MeshBatchVertices, m_vertexCount - first);
        m_device->DrawIndexedPrimitive(D3DPT_TRIANGLELIST, first, 0, count, 0, count / 4 * 2);
        nova_perf::countDraw();
    }
    return true;
}

bool Sprite::isEmpty(const plasma::Vector<3, unsigned char> *color, bool showMarkers)
{
    return *color == s_emptyVoxel || (!showMarkers && (*color == plasma::Vector<3, unsigned char>(255, 0, 0) ||
                                                       *color == plasma::Vector<3, unsigned char>(0, 255, 0) ||
                                                       *color == plasma::Vector<3, unsigned char>(0, 0, 255)));
}

namespace {
using Voxel=plasma::Vector<3,unsigned char>;
static_assert(sizeof(Voxel)==3,"A CUB contains three bytes per voxel.");
void installVoxels(Sprite &sprite,int x,int y,int z,std::unique_ptr<Voxel[]> next,bool showMarkers)
{
    delete[] sprite.m_voxels;
    sprite.m_voxels=next.release();
    sprite.m_size={x,y,z};sprite.m_showMarkers=showMarkers;
    sprite.m_positionLists.clear();
    sprite.m_markers[SpriteMarkerRed].clear();
    sprite.m_markers[SpriteMarkerGreen].clear();
    sprite.m_markers[SpriteMarkerBlue].clear();
    if (!showMarkers) {
        for (int x = 0; x < sprite.m_size[0]; x++) {
            for (int y = 0; y < sprite.m_size[1]; y++) {
                for (int z = 0; z < sprite.m_size[2]; z++) {
                    plasma::Vector<3, unsigned char> color = sprite.voxel(x, y, z);
                    if (color == plasma::Vector<3, unsigned char>(255, 0, 0))
                        sprite.m_markers[SpriteMarkerRed].push_back(plasma::Vector<3, int>(x, y, z));
                    if (color == plasma::Vector<3, unsigned char>(0, 255, 0))
                        sprite.m_markers[SpriteMarkerGreen].push_back(plasma::Vector<3, int>(x, y, z));
                    if (color == plasma::Vector<3, unsigned char>(0, 0, 255))
                        sprite.m_markers[SpriteMarkerBlue].push_back(plasma::Vector<3, int>(x, y, z));
                }
            }
        }
    }
#ifndef CUBE_SERVER
    if (!sprite.m_deferMesh)
        sprite.updateMesh();
#endif
}
}
void Sprite::load(const std::string &path, Database *database, bool showMarkers)
{
    int dimensions[3]{};
    std::unique_ptr<Voxel[]> next;
    if(database) {
        BytesIO data;
        if(!database->read(path,data) || data.size()<12)return;
        data.descramble();
        data.read(dimensions,12);
        if(!voxel_payload::matches(dimensions[0],dimensions[1],dimensions[2],data.size()))return;
        const auto n=voxel_payload::count(dimensions[0],dimensions[1],dimensions[2]);
        next.reset(new Voxel[n]);data.read(next.get(),int(n*3));
    } else {
        std::ifstream file(nova::physicalPath(std::filesystem::u8path(path)),std::ios::binary|std::ios::ate);
        if(!file)return;
        const auto bytes=file.tellg();
        if(bytes<std::streamoff(12))return;
        file.seekg(0);
        if(!file.read(reinterpret_cast<char*>(dimensions),12) ||
           !voxel_payload::matches(dimensions[0],dimensions[1],dimensions[2],static_cast<unsigned long long>(std::streamoff(bytes))))return;
        const auto n=voxel_payload::count(dimensions[0],dimensions[1],dimensions[2]);
        next.reset(new Voxel[n]);
        if(!file.read(reinterpret_cast<char*>(next.get()),std::streamsize(n*3)))return;
    }
    installVoxels(*this,dimensions[0],dimensions[1],dimensions[2],std::move(next),showMarkers);
}

void Sprite::resize(int x, int y, int z)
{
    m_size[0] = x;
    m_size[1] = y;
    m_size[2] = z;
    if (m_voxels) {
        delete[] m_voxels;
        m_voxels = nullptr;
    }
    if (m_size[0] > 0 && m_size[1] > 0 && m_size[2] > 0) {
        m_voxels = new plasma::Vector<3, unsigned char>[m_size[0] * m_size[1] * z];
        memset(m_voxels, 0, m_size[0] * m_size[1] * m_size[2] * sizeof(*m_voxels));
    }
}

void Sprite::setVoxels(int sizeX, int sizeY, int sizeZ, const plasma::Vector<3, unsigned char> *voxels,
                       bool showMarkers)
{
    const auto n=voxel_payload::count(sizeX,sizeY,sizeZ);
    if(!n || !voxels) {
        if(sizeX==0 && sizeY==0 && sizeZ==0)installVoxels(*this,0,0,0,nullptr,showMarkers);
        return;
    }
    std::unique_ptr<Voxel[]> copy(new Voxel[n]);
    std::memcpy(copy.get(),voxels,n*sizeof(Voxel));
    installVoxels(*this,sizeX,sizeY,sizeZ,std::move(copy),showMarkers);
}

#ifndef CUBE_SERVER

// 2.2.16 (freezes): the map and land-shape threads built and uploaded their sprites themselves, so
// they took the device lock (D3DCREATE_MULTITHREADED) for each buffer while the game thread drew and
// presented (sampled in the 2.2.15 pass: Present waiting 13.7 s with the map thread in
// Sprite::updateMesh < WorldMap::loadZone). A sprite meshed off the game thread now keeps its mesh in
// memory, and the game thread uploads it when it first draws or checks it, at most a few per frame.
void Sprite::updateMesh()
{
    prepareMesh();
    if (onGameThread()) uploadPending(*this, true);
}

bool Sprite::ready()
{
    if (m_pending) uploadPending(*this, false);
    return m_vertexBuffer && m_vertexCount > 0;
}

void Sprite::prepareMesh()
{
    PendingMesh *mesh = new PendingMesh;
    std::vector<Vertex> &vertices = mesh->vertices;
    std::vector<unsigned short> &indices = mesh->indices;
    for (int x = 0; x < m_size[0]; x++) {
        for (int y = 0; y < m_size[1]; y++) {
            for (int z = 0; z < m_size[2]; z++) {
                plasma::Vector<3, unsigned char> *colorVoxel = &voxel(x, y, z);
                if (isEmpty(colorVoxel, m_showMarkers))
                    continue;
                plasma::Vector<3, float> color = plasma::Vector<3, float>(*colorVoxel) / 255.0f;
                if (isEmpty(&voxel(x - 1, y, z), true)) {
                    {
                        float exposure = vertexExposure(x, y, z, plasma::Vector<3, int>(-1, 0, 0));
                        plasma::Vector<3, float> tint = plasma::Vector<3, float>(m_tint) / 255.0f;
                        vertices.push_back(
                            Vertex(plasma::Vector<3, int>(x, y, z), plasma::Vector<3, int>(-1, 0, 0),
                                   plasma::Vector<4, float>(color[0], color[1], color[2], 1.0f) * exposure +
                                       plasma::Vector<4, float>(tint[0], tint[1], tint[2], 1.0f) * (1.0f - exposure)));
                    }
                    {
                        float exposure = vertexExposure(x, y, z + 1, plasma::Vector<3, int>(-1, 0, 0));
                        plasma::Vector<3, float> tint = plasma::Vector<3, float>(m_tint) / 255.0f;
                        vertices.push_back(
                            Vertex(plasma::Vector<3, int>(x, y, z + 1), plasma::Vector<3, int>(-1, 0, 0),
                                   plasma::Vector<4, float>(color[0], color[1], color[2], 1.0f) * exposure +
                                       plasma::Vector<4, float>(tint[0], tint[1], tint[2], 1.0f) * (1.0f - exposure)));
                    }
                    {
                        float exposure = vertexExposure(x, y + 1, z + 1, plasma::Vector<3, int>(-1, 0, 0));
                        plasma::Vector<3, float> tint = plasma::Vector<3, float>(m_tint) / 255.0f;
                        vertices.push_back(
                            Vertex(plasma::Vector<3, int>(x, y + 1, z + 1), plasma::Vector<3, int>(-1, 0, 0),
                                   plasma::Vector<4, float>(color[0], color[1], color[2], 1.0f) * exposure +
                                       plasma::Vector<4, float>(tint[0], tint[1], tint[2], 1.0f) * (1.0f - exposure)));
                    }
                    {
                        float exposure = vertexExposure(x, y + 1, z, plasma::Vector<3, int>(-1, 0, 0));
                        plasma::Vector<3, float> tint = plasma::Vector<3, float>(m_tint) / 255.0f;
                        vertices.push_back(
                            Vertex(plasma::Vector<3, int>(x, y + 1, z), plasma::Vector<3, int>(-1, 0, 0),
                                   plasma::Vector<4, float>(color[0], color[1], color[2], 1.0f) * exposure +
                                       plasma::Vector<4, float>(tint[0], tint[1], tint[2], 1.0f) * (1.0f - exposure)));
                    }
                }
                if (isEmpty(&voxel(x + 1, y, z), true)) {
                    {
                        float exposure = vertexExposure(x + 1, y, z, plasma::Vector<3, int>(1, 0, 0));
                        plasma::Vector<3, float> tint = plasma::Vector<3, float>(m_tint) / 255.0f;
                        vertices.push_back(
                            Vertex(plasma::Vector<3, int>(x + 1, y, z), plasma::Vector<3, int>(1, 0, 0),
                                   plasma::Vector<4, float>(color[0], color[1], color[2], 1.0f) * exposure +
                                       plasma::Vector<4, float>(tint[0], tint[1], tint[2], 1.0f) * (1.0f - exposure)));
                    }
                    {
                        float exposure = vertexExposure(x + 1, y + 1, z, plasma::Vector<3, int>(1, 0, 0));
                        plasma::Vector<3, float> tint = plasma::Vector<3, float>(m_tint) / 255.0f;
                        vertices.push_back(
                            Vertex(plasma::Vector<3, int>(x + 1, y + 1, z), plasma::Vector<3, int>(1, 0, 0),
                                   plasma::Vector<4, float>(color[0], color[1], color[2], 1.0f) * exposure +
                                       plasma::Vector<4, float>(tint[0], tint[1], tint[2], 1.0f) * (1.0f - exposure)));
                    }
                    {
                        float exposure = vertexExposure(x + 1, y + 1, z + 1, plasma::Vector<3, int>(1, 0, 0));
                        plasma::Vector<3, float> tint = plasma::Vector<3, float>(m_tint) / 255.0f;
                        vertices.push_back(
                            Vertex(plasma::Vector<3, int>(x + 1, y + 1, z + 1), plasma::Vector<3, int>(1, 0, 0),
                                   plasma::Vector<4, float>(color[0], color[1], color[2], 1.0f) * exposure +
                                       plasma::Vector<4, float>(tint[0], tint[1], tint[2], 1.0f) * (1.0f - exposure)));
                    }
                    {
                        float exposure = vertexExposure(x + 1, y, z + 1, plasma::Vector<3, int>(1, 0, 0));
                        plasma::Vector<3, float> tint = plasma::Vector<3, float>(m_tint) / 255.0f;
                        vertices.push_back(
                            Vertex(plasma::Vector<3, int>(x + 1, y, z + 1), plasma::Vector<3, int>(1, 0, 0),
                                   plasma::Vector<4, float>(color[0], color[1], color[2], 1.0f) * exposure +
                                       plasma::Vector<4, float>(tint[0], tint[1], tint[2], 1.0f) * (1.0f - exposure)));
                    }
                }
                if (isEmpty(&voxel(x, y - 1, z), true)) {
                    {
                        float exposure = vertexExposure(x, y, z, plasma::Vector<3, int>(0, -1, 0));
                        plasma::Vector<3, float> tint = plasma::Vector<3, float>(m_tint) / 255.0f;
                        vertices.push_back(
                            Vertex(plasma::Vector<3, int>(x, y, z), plasma::Vector<3, int>(0, -1, 0),
                                   plasma::Vector<4, float>(color[0], color[1], color[2], 1.0f) * exposure +
                                       plasma::Vector<4, float>(tint[0], tint[1], tint[2], 1.0f) * (1.0f - exposure)));
                    }
                    {
                        float exposure = vertexExposure(x + 1, y, z, plasma::Vector<3, int>(0, -1, 0));
                        plasma::Vector<3, float> tint = plasma::Vector<3, float>(m_tint) / 255.0f;
                        vertices.push_back(
                            Vertex(plasma::Vector<3, int>(x + 1, y, z), plasma::Vector<3, int>(0, -1, 0),
                                   plasma::Vector<4, float>(color[0], color[1], color[2], 1.0f) * exposure +
                                       plasma::Vector<4, float>(tint[0], tint[1], tint[2], 1.0f) * (1.0f - exposure)));
                    }
                    {
                        float exposure = vertexExposure(x + 1, y, z + 1, plasma::Vector<3, int>(0, -1, 0));
                        plasma::Vector<3, float> tint = plasma::Vector<3, float>(m_tint) / 255.0f;
                        vertices.push_back(
                            Vertex(plasma::Vector<3, int>(x + 1, y, z + 1), plasma::Vector<3, int>(0, -1, 0),
                                   plasma::Vector<4, float>(color[0], color[1], color[2], 1.0f) * exposure +
                                       plasma::Vector<4, float>(tint[0], tint[1], tint[2], 1.0f) * (1.0f - exposure)));
                    }
                    {
                        float exposure = vertexExposure(x, y, z + 1, plasma::Vector<3, int>(0, -1, 0));
                        plasma::Vector<3, float> tint = plasma::Vector<3, float>(m_tint) / 255.0f;
                        vertices.push_back(
                            Vertex(plasma::Vector<3, int>(x, y, z + 1), plasma::Vector<3, int>(0, -1, 0),
                                   plasma::Vector<4, float>(color[0], color[1], color[2], 1.0f) * exposure +
                                       plasma::Vector<4, float>(tint[0], tint[1], tint[2], 1.0f) * (1.0f - exposure)));
                    }
                }
                if (isEmpty(&voxel(x, y + 1, z), true)) {
                    {
                        float exposure = vertexExposure(x, y + 1, z, plasma::Vector<3, int>(0, 1, 0));
                        plasma::Vector<3, float> tint = plasma::Vector<3, float>(m_tint) / 255.0f;
                        vertices.push_back(
                            Vertex(plasma::Vector<3, int>(x, y + 1, z), plasma::Vector<3, int>(0, 1, 0),
                                   plasma::Vector<4, float>(color[0], color[1], color[2], 1.0f) * exposure +
                                       plasma::Vector<4, float>(tint[0], tint[1], tint[2], 1.0f) * (1.0f - exposure)));
                    }
                    {
                        float exposure = vertexExposure(x, y + 1, z + 1, plasma::Vector<3, int>(0, 1, 0));
                        plasma::Vector<3, float> tint = plasma::Vector<3, float>(m_tint) / 255.0f;
                        vertices.push_back(
                            Vertex(plasma::Vector<3, int>(x, y + 1, z + 1), plasma::Vector<3, int>(0, 1, 0),
                                   plasma::Vector<4, float>(color[0], color[1], color[2], 1.0f) * exposure +
                                       plasma::Vector<4, float>(tint[0], tint[1], tint[2], 1.0f) * (1.0f - exposure)));
                    }
                    {
                        float exposure = vertexExposure(x + 1, y + 1, z + 1, plasma::Vector<3, int>(0, 1, 0));
                        plasma::Vector<3, float> tint = plasma::Vector<3, float>(m_tint) / 255.0f;
                        vertices.push_back(
                            Vertex(plasma::Vector<3, int>(x + 1, y + 1, z + 1), plasma::Vector<3, int>(0, 1, 0),
                                   plasma::Vector<4, float>(color[0], color[1], color[2], 1.0f) * exposure +
                                       plasma::Vector<4, float>(tint[0], tint[1], tint[2], 1.0f) * (1.0f - exposure)));
                    }
                    {
                        float exposure = vertexExposure(x + 1, y + 1, z, plasma::Vector<3, int>(0, 1, 0));
                        plasma::Vector<3, float> tint = plasma::Vector<3, float>(m_tint) / 255.0f;
                        vertices.push_back(
                            Vertex(plasma::Vector<3, int>(x + 1, y + 1, z), plasma::Vector<3, int>(0, 1, 0),
                                   plasma::Vector<4, float>(color[0], color[1], color[2], 1.0f) * exposure +
                                       plasma::Vector<4, float>(tint[0], tint[1], tint[2], 1.0f) * (1.0f - exposure)));
                    }
                }
                if (isEmpty(&voxel(x, y, z - 1), true)) {
                    {
                        float exposure = vertexExposure(x, y, z, plasma::Vector<3, int>(0, 0, -1));
                        plasma::Vector<3, float> tint = plasma::Vector<3, float>(m_tint) / 255.0f;
                        vertices.push_back(
                            Vertex(plasma::Vector<3, int>(x, y, z), plasma::Vector<3, int>(0, 0, -1),
                                   plasma::Vector<4, float>(color[0], color[1], color[2], 1.0f) * exposure +
                                       plasma::Vector<4, float>(tint[0], tint[1], tint[2], 1.0f) * (1.0f - exposure)));
                    }
                    {
                        float exposure = vertexExposure(x, y + 1, z, plasma::Vector<3, int>(0, 0, -1));
                        plasma::Vector<3, float> tint = plasma::Vector<3, float>(m_tint) / 255.0f;
                        vertices.push_back(
                            Vertex(plasma::Vector<3, int>(x, y + 1, z), plasma::Vector<3, int>(0, 0, -1),
                                   plasma::Vector<4, float>(color[0], color[1], color[2], 1.0f) * exposure +
                                       plasma::Vector<4, float>(tint[0], tint[1], tint[2], 1.0f) * (1.0f - exposure)));
                    }
                    {
                        float exposure = vertexExposure(x + 1, y + 1, z, plasma::Vector<3, int>(0, 0, -1));
                        plasma::Vector<3, float> tint = plasma::Vector<3, float>(m_tint) / 255.0f;
                        vertices.push_back(
                            Vertex(plasma::Vector<3, int>(x + 1, y + 1, z), plasma::Vector<3, int>(0, 0, -1),
                                   plasma::Vector<4, float>(color[0], color[1], color[2], 1.0f) * exposure +
                                       plasma::Vector<4, float>(tint[0], tint[1], tint[2], 1.0f) * (1.0f - exposure)));
                    }
                    {
                        float exposure = vertexExposure(x + 1, y, z, plasma::Vector<3, int>(0, 0, -1));
                        plasma::Vector<3, float> tint = plasma::Vector<3, float>(m_tint) / 255.0f;
                        vertices.push_back(
                            Vertex(plasma::Vector<3, int>(x + 1, y, z), plasma::Vector<3, int>(0, 0, -1),
                                   plasma::Vector<4, float>(color[0], color[1], color[2], 1.0f) * exposure +
                                       plasma::Vector<4, float>(tint[0], tint[1], tint[2], 1.0f) * (1.0f - exposure)));
                    }
                }
                if (isEmpty(&voxel(x, y, z + 1), true)) {
                    {
                        float exposure = vertexExposure(x, y, z + 1, plasma::Vector<3, int>(0, 0, 1));
                        plasma::Vector<3, float> tint = plasma::Vector<3, float>(m_tint) / 255.0f;
                        vertices.push_back(
                            Vertex(plasma::Vector<3, int>(x, y, z + 1), plasma::Vector<3, int>(0, 0, 1),
                                   plasma::Vector<4, float>(color[0], color[1], color[2], 1.0f) * exposure +
                                       plasma::Vector<4, float>(tint[0], tint[1], tint[2], 1.0f) * (1.0f - exposure)));
                    }
                    {
                        float exposure = vertexExposure(x + 1, y, z + 1, plasma::Vector<3, int>(0, 0, 1));
                        plasma::Vector<3, float> tint = plasma::Vector<3, float>(m_tint) / 255.0f;
                        vertices.push_back(
                            Vertex(plasma::Vector<3, int>(x + 1, y, z + 1), plasma::Vector<3, int>(0, 0, 1),
                                   plasma::Vector<4, float>(color[0], color[1], color[2], 1.0f) * exposure +
                                       plasma::Vector<4, float>(tint[0], tint[1], tint[2], 1.0f) * (1.0f - exposure)));
                    }
                    {
                        float exposure = vertexExposure(x + 1, y + 1, z + 1, plasma::Vector<3, int>(0, 0, 1));
                        plasma::Vector<3, float> tint = plasma::Vector<3, float>(m_tint) / 255.0f;
                        vertices.push_back(
                            Vertex(plasma::Vector<3, int>(x + 1, y + 1, z + 1), plasma::Vector<3, int>(0, 0, 1),
                                   plasma::Vector<4, float>(color[0], color[1], color[2], 1.0f) * exposure +
                                       plasma::Vector<4, float>(tint[0], tint[1], tint[2], 1.0f) * (1.0f - exposure)));
                    }
                    {
                        float exposure = vertexExposure(x, y + 1, z + 1, plasma::Vector<3, int>(0, 0, 1));
                        plasma::Vector<3, float> tint = plasma::Vector<3, float>(m_tint) / 255.0f;
                        vertices.push_back(
                            Vertex(plasma::Vector<3, int>(x, y + 1, z + 1), plasma::Vector<3, int>(0, 0, 1),
                                   plasma::Vector<4, float>(color[0], color[1], color[2], 1.0f) * exposure +
                                       plasma::Vector<4, float>(tint[0], tint[1], tint[2], 1.0f) * (1.0f - exposure)));
                    }
                }
            }
        }
    }
    // One batch's indices (draw offsets each batch of MeshBatchVertices by its first vertex).
    indices.resize((std::min)(vertices.size(), size_t(MeshBatchVertices)) / 4 * 6);
    for (int i = 0; i < (int)indices.size() / 6; i++) {
        indices[i * 6] = i * 4;
        for (int j = 0; j < 2; j++)
            indices[i * 6 + 1 + j] = j + i * 4 + 1;
        indices[i * 6 + 3] = i * 4;
        for (int j = 0; j < 2; j++)
            indices[i * 6 + 4 + j] = j + i * 4 + 2;
    }
    PendingMesh *old = nullptr;
    {
        std::lock_guard<std::mutex> hold(pendingLock());
        old = m_pending;
        m_pending = mesh;
    }
    delete old;
    m_meshDirty = false;
}

// Game thread: creates the buffers of a prepared mesh. Without force, at most UploadsPerFrame meshes
// (and UploadVerticesPerFrame vertices after the first) go up per frame; a sprite that already has
// buffers keeps drawing them meanwhile.
static void uploadPending(Sprite &s, bool force)
{
    if (!s.m_pending) return;
    static int stamp = 0, uploads = 0, vertexBudget = 0;
    if (stamp != Sprite::s_frame) { stamp = Sprite::s_frame; uploads = 0; vertexBudget = UploadVerticesPerFrame; }
    if (!force && uploads > 0 && (uploads >= UploadsPerFrame || vertexBudget <= 0)) return;
    Sprite::PendingMesh *mesh = nullptr;
    {
        std::lock_guard<std::mutex> hold(pendingLock());
        mesh = s.m_pending;
        s.m_pending = nullptr;
    }
    if (!mesh) return;
    ++uploads;
    vertexBudget -= (int)mesh->vertices.size();
    const std::vector<Vertex> &vertices = mesh->vertices;
    const std::vector<unsigned short> &indices = mesh->indices;
    s.m_vertexCount = (int)vertices.size();
    s.m_triangleCount = (int)(vertices.size() / 4 * 2);
    if (!indices.empty() && !vertices.empty()) {
        IDirect3DVertexBuffer9 *vertexBuffer = nullptr;
        IDirect3DIndexBuffer9 *indexBuffer = nullptr;
        s.m_device->CreateVertexBuffer((UINT)(s.m_vertexCount * sizeof(Vertex)), D3DUSAGE_WRITEONLY | plasma::managedBufferUsage(s.m_device), 0, plasma::managedPool(s.m_device),
                                       &vertexBuffer, 0);
        s.m_device->CreateIndexBuffer((UINT)(indices.size() * sizeof(unsigned short)), D3DUSAGE_WRITEONLY | plasma::managedBufferUsage(s.m_device), D3DFMT_INDEX16,
                                      plasma::managedPool(s.m_device), &indexBuffer, 0);
        void *data = nullptr;
        if (!vertexBuffer || !indexBuffer || FAILED(vertexBuffer->Lock(0, (UINT)(vertices.size() * sizeof(Vertex)), &data, 0))) {
            if (vertexBuffer) vertexBuffer->Release();
            if (indexBuffer) indexBuffer->Release();
            s.m_vertexCount = 0;
            s.m_triangleCount = 0;
            delete mesh;
            return;
        }
        memcpy(data, &vertices[0], vertices.size() * sizeof(Vertex));
        vertexBuffer->Unlock();
        if (FAILED(indexBuffer->Lock(0, (UINT)(indices.size() * sizeof(unsigned short)), &data, 0))) {
            vertexBuffer->Release();
            indexBuffer->Release();
            s.m_vertexCount = 0;
            s.m_triangleCount = 0;
            delete mesh;
            return;
        }
        memcpy(data, &indices[0], indices.size() * sizeof(unsigned short));
        indexBuffer->Unlock();
        IDirect3DVertexBuffer9 *oldVertexBuffer = s.m_vertexBuffer;
        IDirect3DIndexBuffer9 *oldIndexBuffer = s.m_indexBuffer;
        s.m_indexBuffer = indexBuffer;
        s.m_vertexBuffer = vertexBuffer;
        if (oldVertexBuffer)
            oldVertexBuffer->Release();
        if (oldIndexBuffer)
            oldIndexBuffer->Release();
    }
    delete mesh;
}
#endif

// The share of open voxels around a vertex: those within 3 voxels, on the normal's open side only
// along each axis it points along.
float Sprite::vertexExposure(int x, int y, int z, const plasma::Vector<3, int> &normal)
{
    int minX = -3, maxX = 3;
    int minY = -3, maxY = 3;
    int minZ = -3, maxZ = 3;
    if (normal[0] > 0) {
        minX = 0;
        maxX = 1;
    }
    if (normal[0] < 0) {
        minX = -1;
        maxX = 0;
    }
    if (normal[1] > 0) {
        minY = 0;
        maxY = 1;
    }
    if (normal[1] < 0) {
        minY = -1;
        maxY = 0;
    }
    if (normal[2] > 0) {
        minZ = 0;
        maxZ = 1;
    }
    if (normal[2] < 0) {
        minZ = -1;
        maxZ = 0;
    }
    int total = 0;
    int open = 0;
    for (int dx = minX; dx < maxX; dx++) {
        for (int dy = minY; dy < maxY; dy++) {
            for (int dz = minZ; dz < maxZ; dz++) {
                if (voxel(x + dx, y + dy, z + dz) == s_emptyVoxel)
                    open++;
                total++;
            }
        }
    }
    if (total > 0)
        return (float)open / (float)total;
    return 0.0f;
}

}
