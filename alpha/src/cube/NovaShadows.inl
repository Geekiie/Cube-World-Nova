// Nova's shadow maps (2.2.16, the player: "Can you add better shadow systems for rendering? Leaving the
// current shadow system as an option, but having more complex shadows for other options. I'm at a
// camp fire and it's so bright that I'd expect shadows to be extended from my character and the
// environmental stuff around, but everything is just globally illuminated").
//
// Included by GameControllerRender.cpp inside namespace cube, after FrameLight. Options::shadows:
//   0 Original: Alpha's blob shadows only (nothing here runs);
//   1 Low:  a 1024 x 1024 sun (or moon) map over 112 x 112 blocks around the player, 2 x 2 filter;
//   2 High: a 2048 x 2048 map over 176 x 176 blocks, 3 x 3 filter, and a 256 x 256 cube of distances
//           around the nearest fire or lamp (campfires, fire lamps, street lamps, hearths), so the
//           player, the creatures and the walls cast shadows away from it, and a wall keeps an
//           indoor fire's light inside its room.
// Casters: the meshed chunks (terrain, trees, houses: everything built of blocks) and the creatures.
//
// How: the world vertex shader passes, per vertex, the share of the colour that came from the
// shadowed body (sun by day, moon by night) and from the one shadowed point light, the vertex's
// place in the sun map and its ray from the point light (WorldVertexShader.hlsl TEXCOORD4-7, VS
// constants c77-c83). The world pixel shader looks the place up in the maps (samplers s4, s5,
// constants c10-c11) and takes back the blocked share. The depth pass draws the casters with the same
// vertex shader and ShadowDepthPixelShader into R32F targets with their own depth buffers.
// Everything is zero outside the world pass, so the interface, previews and inventory models are
// untouched. NOVA_SCOPE(ShadowMaps) times the CPU side; NOVA_DISABLE=shadow_maps turns it off.
#include "cube/NovaShadows.h"
#include "cube/shaders/ShadowDepthPixelShader.h"

namespace shadows {
namespace {
enum { CubeSize = 256 };
const float CubeReach = 64.f;   // the cube's distances are stored divided by this
const float SunDepth = 160.f;   // the sun map's depth: +- this many blocks along the rays
struct Targets {
    IDirect3DTexture9 *sun=nullptr; IDirect3DSurface9 *sunSurface=nullptr,*sunDepth=nullptr;
    unsigned sunSize=0;
    IDirect3DCubeTexture9 *cube=nullptr; IDirect3DSurface9 *cubeFaces[6]={},*cubeDepth=nullptr;
    IDirect3DPixelShader9 *depthShader=nullptr;
    IDirect3DDevice9 *device=nullptr;
    unsigned long long failedAt=0;   // creation failed: retried after 5 s
};
Targets g_t;
// The point shadow fades in when its light is chosen and out when it is dropped.
float g_pointFade=0.f;
plasma::Vector<3,Fixed> g_pointAt;
bool g_pointKnown=false;
// 2.2.17: the light that takes over once the shadowed one has faded out (hysteresis, below).
bool g_pointLeaving=false;
// 2.2.17 (the player: "Shadows are good but theyre a bit glitchy, they tend to shift about moving back and
// forth a lot especially with clouds and while youre moving"): the sun map's direction is held and
// moves only in steps of about 0.35 degrees, so the map's texel grid stays fixed in the world between
// steps; its strength eases (the cloud bank, a cave mouth or the dusk change it gently).
plasma::Vector<3,float> g_sunToward(0.f,0.f,1.f);
bool g_sunKnown=false,g_sunMoon=false;
float g_sunEased=0.f;
// 2.2.19 (RENDER C, the hangs inside Present): GPU budgets. The sun map is redrawn only when its texel
// grid moved (the traveler walked), its direction stepped, or two frames passed (moving creatures); the
// point light's cube redraws two of its six faces a frame (all six when its light changes). Each pass
// draws only the chunk slices inside its own frustum (2.2.16 drew every slice in an axis-aligned square,
// and the cube's faces every slice 256 blocks down). The map keeps its content between redraws (it is in
// world terms: only its rows are rebuilt for the frame's draw origin).
struct SunStamp { bool valid=false; double r0=0.,u0=0.; plasma::Vector<3,float> toward; unsigned size=0; float half=0.f; double world[3]={}; int age=0; };
SunStamp g_sunStamp;
bool g_cubeValid=false; plasma::Vector<3,Fixed> g_cubeAt; int g_cubeNext=0; float g_cubeLift=0.f;
int g_drawn=0;   // chunk slices drawn into the maps this frame (FlashTrace / the hang note)

template<class T> void drop(T *&p) { if(p) { p->Release(); p=nullptr; } }

void releaseAll()
{
    drop(g_t.sunDepth); drop(g_t.sunSurface); drop(g_t.sun); g_t.sunSize=0;
    for(auto *&face:g_t.cubeFaces) drop(face);
    drop(g_t.cubeDepth); drop(g_t.cube);
    drop(g_t.depthShader);
    g_t.device=nullptr;
    g_sunStamp.valid=false; g_cubeValid=false;
}

bool ensureSun(IDirect3DDevice9 *device,unsigned size)
{
    if(g_t.device && g_t.device!=device) releaseAll();
    if(g_t.sun && g_t.sunSize==size && g_t.depthShader) return true;
    if(g_t.failedAt && GetTickCount64()-g_t.failedAt<5000) return false;
    drop(g_t.sunDepth); drop(g_t.sunSurface); drop(g_t.sun); g_t.sunSize=0;
    g_t.device=device;
    bool ok=g_t.depthShader || device->CreatePixelShader(shadowDepthPixelShader,&g_t.depthShader)==D3D_OK;
    ok=ok && device->CreateTexture(size,size,1,D3DUSAGE_RENDERTARGET,D3DFMT_R32F,D3DPOOL_DEFAULT,&g_t.sun,nullptr)==D3D_OK &&
       g_t.sun->GetSurfaceLevel(0,&g_t.sunSurface)==D3D_OK &&
       device->CreateDepthStencilSurface(size,size,D3DFMT_D24X8,D3DMULTISAMPLE_NONE,0,TRUE,&g_t.sunDepth,nullptr)==D3D_OK;
    if(!ok) { drop(g_t.sunDepth); drop(g_t.sunSurface); drop(g_t.sun); g_t.failedAt=GetTickCount64(); return false; }
    g_t.sunSize=size; g_t.failedAt=0;
    g_sunStamp.valid=false;   // 2.2.19: a new map has no kept content
    return true;
}

bool ensureCube(IDirect3DDevice9 *device)
{
    if(g_t.cube) return true;
    if(g_t.failedAt && GetTickCount64()-g_t.failedAt<5000) return false;
    bool ok=device->CreateCubeTexture(CubeSize,1,D3DUSAGE_RENDERTARGET,D3DFMT_R32F,D3DPOOL_DEFAULT,&g_t.cube,nullptr)==D3D_OK &&
            device->CreateDepthStencilSurface(CubeSize,CubeSize,D3DFMT_D24X8,D3DMULTISAMPLE_NONE,0,TRUE,&g_t.cubeDepth,nullptr)==D3D_OK;
    for(int f=0;f<6 && ok;++f) ok=g_t.cube->GetCubeMapSurface(D3DCUBEMAP_FACES(f),0,&g_t.cubeFaces[f])==D3D_OK;
    if(!ok) {
        for(auto *&face:g_t.cubeFaces) drop(face);
        drop(g_t.cubeDepth); drop(g_t.cube); g_t.failedAt=GetTickCount64(); return false;
    }
    g_cubeValid=false;   // 2.2.19: a new cube has no kept faces
    return true;
}

// Zero shadow terms: the vertex shader's flag (c79.w) and point light (c77.w), the pixel shader's
// strengths (c10), and nothing bound to s4/s5.
void zero(IDirect3DDevice9 *device)
{
    const float none[7][4]={};
    device->SetVertexShaderConstantF(77,none[0],7);
    device->SetPixelShaderConstantF(10,none[0],2);
    // 2.2.17: and no creature rim (WorldVertexShader c103, GameControllerRender.cpp creatureRim).
    device->SetVertexShaderConstantF(103,none[0],1);
    // 2.2.20: and no room light (WorldVertexShader c104, GameControllerRender.cpp roomFill).
    device->SetVertexShaderConstantF(104,none[0],1);
    device->SetTexture(4,nullptr);
    device->SetTexture(5,nullptr);
}

// A row-major 4 x 4 into plasma's column-major Matrix (element (row, column) at column * 4 + row).
plasma::Matrix<float> fromRows(const float r[4][4])
{
    plasma::Matrix<float> m;
    for(int row=0;row<4;++row) for(int column=0;column<4;++column) m(row,column)=r[row][column];
    return m;
}

typedef plasma::Vector<3,float> V3;
float dot3(const V3 &a,const V3 &b) { return a[0]*b[0]+a[1]*b[1]+a[2]*b[2]; }
}

void releaseDevice()
{
    releaseAll();
    g_pointKnown=false; g_pointFade=0.f; g_pointLeaving=false;
    g_sunKnown=false; g_sunEased=0.f;
    g_sunStamp.valid=false; g_cubeValid=false;
}

// 2.2.19: the chunk slices drawn into the maps in the last prepare() (FlashTrace.h, the hang note).
int drawnSlices() { return g_drawn; }
float sunStrength() { return g_sunEased; }
float pointStrength() { return g_pointFade; }

// Patch 715 (the player: "shadows don't stack for some reason. Like we were fighting in shade, but none of us had
// darker shadows, they just got absorbed by the big shadow"): how much of Alpha's round shadow a creature
// inside the sun map's square keeps under it, 0..1. In the open its cast shadow stands alone (0). Where it
// stands in something else's shade (a block between it and the sun or moon, looked for along the held light
// direction) the cast shadow has nothing left to darken, so the round one comes back, eased over about a fifth
// of a second at the shade's edge. Under a cloud bank or a thin moon, where every cast shadow fades, it comes
// back by as much as the cast one has faded.
float roundShadow(World &w,const Creature &c,float ms)
{
    struct Seen { float amount=0.f; bool shaded=false,known=false; unsigned char wait=0; };
    static std::map<long long,Seen> seen;
    if(seen.size()>512) seen.clear();
    Seen &s=seen[c.m_id];
    if(!s.wait) {
        // Looked for every fifth frame; whole blocks from the creature's own block (the world's coordinates
        // are too large for float steps).
        s.wait=4;
        const V3 toward=g_sunToward;
        const plasma::Vector<3,int> foot(c.m_drawnPosition);
        s.shaded=false;
        for(float t=1.5f;t<=46.f && !s.shaded;t+=t<14.f?1.f:2.f) {
            const int x=foot[0]+int(std::floor(.5f+toward[0]*t)),y=foot[1]+int(std::floor(.5f+toward[1]*t));
            const int z=foot[2]+1+int(std::floor(.5f+toward[2]*t));
            s.shaded=w.getBlock(x,y,z,0).isSolid();
        }
    } else --s.wait;
    const float whole=g_sunMoon?.55f:.85f;
    const float faded=1.f-(std::min)(1.f,(std::max)(0.f,g_sunEased)/whole);
    const float want=(std::max)(s.shaded?1.f:0.f,faded);
    if(!s.known) { s.known=true; s.amount=want; }
    else s.amount+=(want-s.amount)*(1.f-std::exp(-(std::max)(0.f,ms)/180.f));
    return s.amount;
}

// What the world pass casts this frame (prepare's result).
struct Cast {
    bool sun=false;     // the sun (or moon) map is live: Alpha's blob shadows can stand down
    bool point=false;
    bool pointBound=false;
    plasma::Vector<4,float> source{0.f,0.f,0.f,0.f};

    // A crowded chunk can omit the shadow caster from its sixteen lights.
    // Subtracting its hypothetical contribution would darken other lamps'
    // light in that chunk, then flash back when its light list changes.
    void matchLights(IDirect3DDevice9 *device, const plasma::Vector<4,float> (&positions)[16]) {
        if (!point) return;
        const bool found=std::find(std::begin(positions),std::end(positions),source)!=std::end(positions);
        if (found==pointBound) return;
        pointBound=found;
        const float none[4]={};
        device->SetVertexShaderConstantF(77,found ? &source[0] : none,1);
    }
};

// The frame's inputs, from GameController::render's own locals.
struct Frame {
    plasma::Vector<3,float> lightDirection;   // toward the sun (z < 0: the sun is down, the moon is up)
    plasma::Vector<4,float> frontLight,backLight;
    float daylight=1.f,cloudBank=0.f,moonLit=1.f;
    bool cavern=false,underwater=false,skyHidden=false;
    const std::vector<FrameLight> *lights=nullptr;   // shaped, nearest first not required
    float frameMilliseconds=16.f;
};

// Called with the world shader applied (CubeShader::apply) before the terrain pass. Renders the
// maps the options ask for and leaves the constants set for the world pass; off() ends them.
Cast prepare(GameController &g,const Frame &f)
{
    Cast cast;
    IDirect3DDevice9 *device=g.m_device;
    zero(device);
    g_drawn=0;
    const int mode=g.m_options.shadows;
    if(mode<=0 || g.m_drawPlayerOnly || g.m_mapOpen || !g.m_player || !NOVA_ON(ShadowMaps)) {
        g_pointFade=0.f; g_pointKnown=false; g_pointLeaving=false; g_sunEased=0.f;
        g_sunStamp.valid=false; g_cubeValid=false; return cast;
    }
    NOVA_SCOPE(ShadowMaps);
    const bool high=mode>=2;
    const plasma::Vector<3,Fixed> origin(g.m_drawOriginX,g.m_drawOriginY,Fixed(0));
    const V3 camera(g.m_cameraPosition+origin);
    const float ms=(std::min)(50.f,(std::max)(0.f,f.frameMilliseconds));

    // The body that casts: the sun while it is up, else the moon opposite it.
    const V3 sky=f.lightDirection.normalized();
    bool moon=false;
    float sunTarget=0.f;
    if(!f.cavern && !f.underwater && !f.skyHidden) {
        if(sky[2]>.05f) {
            sunTarget=.85f*(std::min)(1.f,(sky[2]-.05f)/.20f)*(1.f-.80f*(std::min)(1.f,(std::max)(0.f,f.cloudBank)));
        } else if(sky[2]<-.05f) {
            moon=true;
            sunTarget=.55f*(std::min)(1.f,(-sky[2]-.05f)/.20f)*
                (.35f+.65f*f.moonLit)*(1.f-.90f*(std::min)(1.f,(std::max)(0.f,f.cloudBank)));
        }
    }
    // 2.2.17: the direction is held and steps on by about 0.35 degrees at a time (cos .99998), so
    // between steps the map's grid does not turn; the strength eases over about 0.6 s, and while it
    // fades out (a cave mouth, the cloud bank) the held direction keeps casting.
    if(sunTarget>0.f) {
        const V3 want=moon?sky*-1.f:sky;
        {
            if(g_sunKnown && g_sunMoon!=moon) g_sunEased=0.f;   // the sun hands over to the moon at dusk
            g_sunToward=want; g_sunMoon=moon; g_sunKnown=true;
        }
    }
    if(!g_sunKnown) sunTarget=0.f;
    g_sunEased+=(sunTarget-g_sunEased)*(1.f-std::exp(-ms/600.f));
    if(std::fabs(sunTarget-g_sunEased)<.002f) g_sunEased=sunTarget;
    const V3 toward=g_sunToward;
    const plasma::Vector<4,float> bodyColor=g_sunMoon?f.backLight:f.frontLight;
    const float sunStrength=g_sunKnown?g_sunEased:0.f;

    // The point light: the nearest steady fire or lamp within 30 blocks of the camera (High only).
    // 2.2.17 (the player: "Walking through the town gate made lights at the gate flash briefly"): with two
    // lamps either side of a gate the choice flipped between them as the traveler walked (and with the
    // flames' flicker, back and forth), and each flip dropped the old shadow at once, so for a moment
    // everything it had shadowed lit up. Now the shadowed light is kept until another scores clearly
    // better (60% of its score) or it leaves 34 blocks, and then it fades out before the next one
    // fades in. The score counts the light's radius, not its flickering colour.
    const FrameLight *chosen=nullptr;
    if(high && f.lights) {
        const FrameLight *best=nullptr,*current=nullptr;
        float bestScore=1e9f,currentScore=1e9f;
        for(const auto &light:*f.lights) {
            if(!light.steady || light.flash || light.radius<5.f) continue;
            if(f.cavern && g.m_world.getBlock(int(std::floor(float(light.position[0]))),
                    int(std::floor(float(light.position[1]))),int(std::floor(float(light.position[2]))),nullptr).isSolid())continue;
            const float strength=(std::max)(light.color[0],(std::max)(light.color[1],light.color[2]));
            if(strength<.10f || light.distanceSquared>34.f*34.f) continue;
            const float score=light.distanceSquared/(light.radius*light.radius);
            if(g_pointKnown && plasma::Vector<3,float>(light.position-g_pointAt).squaredLength()<1.f) {
                current=&light; currentScore=score;
            }
            if(light.distanceSquared>30.f*30.f) continue;
            if(score<bestScore) { bestScore=score; best=&light; }
        }
        if(current && !g_pointLeaving && best && best!=current && bestScore<.60f*currentScore)
            g_pointLeaving=true;
        if(current && !best) g_pointLeaving=true;
        if(g_pointLeaving && best==current) g_pointLeaving=false;   // it is the best again: it stays
        if(current) {
            chosen=current;
            g_pointFade=g_pointLeaving?(std::max)(0.f,g_pointFade-ms/250.f):(std::min)(1.f,g_pointFade+ms/350.f);
            if(g_pointLeaving && g_pointFade<=0.f) {
                // Faded out: the better light takes over and fades in.
                g_pointLeaving=false;
                chosen=best;
                if(best) { g_pointAt=best->position; g_pointKnown=true; }
                else g_pointKnown=false;
            }
        } else {
            // The shadowed light is gone (out of range, put out): the best one fades in.
            g_pointLeaving=false; g_pointFade=0.f;
            chosen=best;
            if(best) { g_pointAt=best->position; g_pointKnown=true; }
            else g_pointKnown=false;
        }
    } else {
        g_pointKnown=false; g_pointFade=0.f; g_pointLeaving=false;
    }
    const bool wantSun=sunStrength>.01f;
    const bool wantPoint=chosen!=nullptr;
    if(!wantSun) g_sunStamp.valid=false;   // 2.2.19: a map not drawn this frame is not kept
    if(!wantPoint) g_cubeValid=false;
    if(!wantSun && !wantPoint) return cast;
    const unsigned size=high?2048u:1024u;
    if(!ensureSun(device,size)) return cast;
    if(wantPoint && !ensureCube(device)) chosen=nullptr;
    if(!wantSun && !chosen) return cast;

    // Save what the passes change.
    IDirect3DSurface9 *savedTarget=nullptr,*savedDepth=nullptr;
    if(FAILED(device->GetRenderTarget(0,&savedTarget)) || !savedTarget)return cast;
    device->GetDepthStencilSurface(&savedDepth);
    D3DVIEWPORT9 savedViewport; device->GetViewport(&savedViewport);
    auto beginMap=[&](IDirect3DSurface9 *surface,IDirect3DSurface9 *depth,UINT extent) {
        D3DVIEWPORT9 viewport={0,0,extent,extent,0.f,1.f};
        return SUCCEEDED(device->SetDepthStencilSurface(nullptr)) && SUCCEEDED(device->SetRenderTarget(0,surface)) &&
               SUCCEEDED(device->SetDepthStencilSurface(depth)) && SUCCEEDED(device->SetViewport(&viewport)) &&
               SUCCEEDED(device->Clear(0,nullptr,D3DCLEAR_TARGET|D3DCLEAR_ZBUFFER,0xffffffff,1.f,0));
    };
    const D3DRENDERSTATETYPE states[]={D3DRS_ZENABLE,D3DRS_ZWRITEENABLE,D3DRS_ZFUNC,D3DRS_CULLMODE,
        D3DRS_ALPHABLENDENABLE,D3DRS_ALPHATESTENABLE,D3DRS_COLORWRITEENABLE,D3DRS_CLIPPLANEENABLE,
        D3DRS_STENCILENABLE,D3DRS_SCISSORTESTENABLE};
    DWORD saved[sizeof(states)/sizeof(states[0])];
    for(size_t i=0;i<sizeof(states)/sizeof(states[0]);++i) device->GetRenderState(states[i],&saved[i]);
    device->SetRenderState(D3DRS_ZENABLE,TRUE);
    device->SetRenderState(D3DRS_ZWRITEENABLE,TRUE);
    device->SetRenderState(D3DRS_ZFUNC,D3DCMP_LESSEQUAL);
    device->SetRenderState(D3DRS_CULLMODE,D3DCULL_NONE);
    device->SetRenderState(D3DRS_ALPHABLENDENABLE,FALSE);
    device->SetRenderState(D3DRS_ALPHATESTENABLE,FALSE);
    device->SetRenderState(D3DRS_COLORWRITEENABLE,0xf);
    device->SetRenderState(D3DRS_CLIPPLANEENABLE,0);
    device->SetRenderState(D3DRS_STENCILENABLE,FALSE);
    device->SetRenderState(D3DRS_SCISSORTESTENABLE,FALSE);
    device->SetTexture(4,nullptr); device->SetTexture(5,nullptr);
    device->SetPixelShader(g_t.depthShader);
    plasma::Matrix<float> identity; identity.identity();
    const plasma::Vector<4,float> white(1.f,1.f,1.f,1.f);

    // 2.2.19: true when a box (draw space) lies wholly outside a pass's clip volume (rows: the pass's
    // row-major clip matrix; x and y within -w..w, z within 0..w, as the hardware clips).
    auto boxOutside=[](const float (*rows)[4],const V3 &lo,const V3 &hi) {
        int out[6]={};
        for(int c=0;c<8;++c) {
            const float p[3]={(c&1)?hi[0]:lo[0],(c&2)?hi[1]:lo[1],(c&4)?hi[2]:lo[2]};
            float q[4];
            for(int r=0;r<4;++r) q[r]=rows[r][0]*p[0]+rows[r][1]*p[1]+rows[r][2]*p[2]+rows[r][3];
            out[0]+=q[0]>q[3]; out[1]+=q[0]<-q[3]; out[2]+=q[1]>q[3]; out[3]+=q[1]<-q[3];
            out[4]+=q[2]<0.f; out[5]+=q[2]>q[3];
        }
        for(int k=0;k<6;++k) if(out[k]==8) return true;
        return false;
    };
    // Draws the meshed chunks that overlap a square (draw space) and the living creatures within a
    // sphere, through clip (projection times view, draw space to clip space).
    // 2.2.19: each chunk slice only when its box meets the pass's frustum (rows) and, for a point
    // light, its reach (a sphere round at, radius reach; reach 0: no sphere).
    auto drawChunks=[&](const plasma::Matrix<float> &clip,const float (*rows)[4],float x0,float y0,float x1,float y1,
                        float zLow,float zHigh,const V3 &at,float reach) {
        const float ox=float(g.m_drawOriginX),oy=float(g.m_drawOriginY);
        const int cx0=(int)std::floor((x0-ox)/BlocksPerChunk),cy0=(int)std::floor((y0-oy)/BlocksPerChunk);
        const int cx1=(int)std::floor((x1-ox)/BlocksPerChunk),cy1=(int)std::floor((y1-oy)/BlocksPerChunk);
        for(int y=(std::max)(cy0,g.m_chunkOrigin[1]);y<=cy1 && y<g.m_chunkOrigin[1]+g.m_viewDistance;++y)
        for(int x=(std::max)(cx0,g.m_chunkOrigin[0]);x<=cx1 && x<g.m_chunkOrigin[0]+g.m_viewDistance;++x) {
            if(x<0 || y<0 || x>=ChunksPerWorld || y>=ChunksPerWorld) continue;
            Chunk *chunk=&g.m_chunks[(y%g.m_viewDistance)*g.m_viewDistance+x%g.m_viewDistance];
            EnterCriticalSection(&chunk->lock);
            if(chunk->drawPosition==plasma::Vector<2,int>(x,y)) {
                const float bx=(float)(Fixed(chunk->drawPosition[0]<<5)+g.m_drawOriginX);
                const float by=(float)(Fixed(chunk->drawPosition[1]<<5)+g.m_drawOriginY);
                for(ChunkBuffer *buffer:chunk->chunkBuffers) {
                    if(!buffer->indexBuffer || !buffer->vertexBuffer) continue;
                    // A buffer is a band of 250 rows from baseZ (GameController::updateChunk).
                    if(float(buffer->baseZ)>zHigh || float(buffer->baseZ)+256.f<zLow) continue;
                    const V3 lo(bx,by,float(buffer->baseZ)),hi(bx+BlocksPerChunk+1.f,by+BlocksPerChunk+1.f,float(buffer->baseZ)+256.f);
                    if(boxOutside(rows,lo,hi)) continue;
                    if(reach>0.f) {
                        float d2=0.f;
                        for(int k=0;k<3;++k) {
                            const float e=at[k]<lo[k]?lo[k]-at[k]:at[k]>hi[k]?at[k]-hi[k]:0.f;
                            d2+=e*e;
                        }
                        if(d2>reach*reach) continue;
                    }
                    plasma::Matrix<float> model; model.identity();
                    model.translate(bx,by,(float)buffer->baseZ);
                    g.m_shader->setMatrices(model,clip,identity);
                    device->SetStreamSource(0,buffer->vertexBuffer,0,sizeof(Vertex));
                    device->SetIndices(buffer->indexBuffer);
                    device->DrawIndexedPrimitive(D3DPT_TRIANGLELIST,0,0,buffer->vertexCount,0,buffer->primitiveCount);
                    ::cube::nova_perf::countDraw();
                    ++g_drawn;
                }
            }
            LeaveCriticalSection(&chunk->lock);
        }
    };
    auto drawCreatures=[&](const plasma::Matrix<float> &clip,const V3 &center,float reach,int most,
                           const V3 *faceLook) {
        int drawn=0;
        for(auto &entry:g.m_world.m_creatures) {
            Creature *creature=entry.second;
            if(!creature || !(creature->m_entityData.hp>0.f) || creature->m_stealth>.5f) continue;
            const V3 at(creature->m_drawnPosition+origin);
            const V3 ray=at-center;
            const float size=(std::max)(1.f,creature->m_entityData.appearance.size[2]);
            if(ray.squaredLength()>(reach+size)*(reach+size)) continue;
            // A cube face only draws the creatures in its quarter of the sky (with their size as margin).
            if(faceLook && dot3(ray,*faceLook)<-size) continue;
            // 2.2.39: a mimic casts the shadow of what it really is (MawDraw.inl), feet and jaw and all.
            if(!drawWaysideMaw(g.m_world,*creature,g.m_shader,g.m_cubeSprite,clip,identity,g.m_drawOriginX,g.m_drawOriginY,
                               white,true))
            creature->m_animationState.addSprites(g.m_shader,clip,identity,&g.m_world.m_spriteManager,0,white,
                g.m_drawOriginX,g.m_drawOriginY,0,g.m_world.creatureByID(creature->m_companionId));
            if(++drawn>=most) break;
        }
    };

    // The sun (or moon) map.
    float sunRows[3][4]={};
    float texel=0.f,sunBias=0.f;
    if(wantSun) {
        const float half=high?88.f:56.f;
        const V3 F=toward*-1.f;   // along the rays, away from the body
        V3 helper(1.f,0.f,0.f);
        if(std::fabs(F[0])>.9f) helper=V3(0.f,1.f,0.f);
        const V3 R=helper.cross(F).normalized();
        const V3 U=F.cross(R).normalized();
        // The centre: the player, a little ahead of the camera's look, snapped to whole texels
        // along R and U so the map does not shimmer as it follows.
        // 2.2.17: snapped in world coordinates. The draw space is centred on the camera's focus
        // (m_drawOrigin = -focus, GameController.cpp), so 2.2.16's snap in draw space moved the
        // texel grid with every step the traveler took and the shadow edges swam while walking.
        const float yaw=g.m_cameraRotation[2]*.0174533f;
        const auto &feet=g.m_player->m_entityData.position;
        const double world[3]={double(feet[0].raw)/65536.-std::sin(yaw)*(half*.25f),
                               double(feet[1].raw)/65536.+std::cos(yaw)*(half*.25f),double(feet[2].raw)/65536.};
        const double shift[2]={double(g.m_drawOriginX.raw)/65536.,double(g.m_drawOriginY.raw)/65536.};
        const float step=2.f*half/float(size);
        // Patch 724 (the player: "Shadows are being a bit glitchy right now. They're just moving a round a bit like
        // noise even though I'm standing still"): the texel grid was laid out from the world's own origin,
        // eight million blocks away, so the sun's turn in a single frame (a hundred-thousandth of a radian)
        // slid the whole grid a hundred blocks along R: every frame the map sampled the world at a new
        // sub-texel place, and every shadow edge and every grazing slope flickered by up to a texel. The
        // grid is now laid out from a held point near the traveler (moved only when they have gone 64
        // blocks from it), so a frame's turn moves a texel there by a thousandth of a block.
        static double anchor[3]={0.,0.,0.};
        static bool anchored=false;
        if(!anchored || std::fabs(world[0]-anchor[0])>64. || std::fabs(world[1]-anchor[1])>64. || std::fabs(world[2]-anchor[2])>64.) {
            for(int k=0;k<3;++k) anchor[k]=std::floor(world[k]);
            anchored=true;
        }
        auto along=[&](const V3 &axis){return (world[0]-anchor[0])*axis[0]+(world[1]-anchor[1])*axis[1]+(world[2]-anchor[2])*axis[2];};
        const double rAt=along(R),uAt=along(U);
        const double r0=std::floor(rAt/step)*step,u0=std::floor(uAt/step)*step;
        double snapped[3];
        for(int k=0;k<3;++k) snapped[k]=world[k]+R[k]*(r0-rAt)+U[k]*(u0-uAt);
        // 2.2.19: the map is kept while its grid (r0, u0 along the held direction) and height stay put,
        // for at most two frames; the centre then comes from the kept world point, so the rows below
        // match the kept content for this frame's draw origin.
        auto &stamp=g_sunStamp;
        const bool same=stamp.valid && stamp.size==size && stamp.half==half && stamp.r0==r0 && stamp.u0==u0 &&
            stamp.toward[0]==toward[0] && stamp.toward[1]==toward[1] && stamp.toward[2]==toward[2] &&
            std::fabs(stamp.world[2]-snapped[2])<step;
        const bool redraw=!same || stamp.age>=1;
        if(same) for(int k=0;k<3;++k) snapped[k]=stamp.world[k];
        V3 center(float(snapped[0]+shift[0]),float(snapped[1]+shift[1]),float(snapped[2]));
        const float clipRows[4][4]={
            {R[0]/half,R[1]/half,R[2]/half,-dot3(R,center)/half},
            {U[0]/half,U[1]/half,U[2]/half,-dot3(U,center)/half},
            {F[0]/(2.f*SunDepth),F[1]/(2.f*SunDepth),F[2]/(2.f*SunDepth),.5f-dot3(F,center)/(2.f*SunDepth)},
            {0.f,0.f,0.f,1.f}};
        if(redraw)stamp.valid=false;
        if(redraw && beginMap(g_t.sunSurface,g_t.sunDepth,size)) {
            const plasma::Matrix<float> clip=fromRows(clipRows);
            g.m_shader->setCameraPosition(center);
            const float axis[2][4]={{toward[0],toward[1],toward[2],1.f/(2.f*SunDepth)},{0.f,.5f,0.f,0.f}};
            device->SetPixelShaderConstantF(12,axis[0],2);
            const float margin=24.f;
            drawChunks(clip,clipRows,center[0]-half-margin,center[1]-half-margin,center[0]+half+margin,center[1]+half+margin,
                       center[2]-SunDepth,center[2]+SunDepth,center,0.f);
            // 2.2.19: at most 32 creatures at High (was 48).
            drawCreatures(clip,center,half*1.15f,high?32:24,nullptr);
            stamp.valid=true; stamp.size=size; stamp.half=half; stamp.r0=r0; stamp.u0=u0; stamp.toward=toward;
            for(int k=0;k<3;++k) stamp.world[k]=snapped[k];
            stamp.age=0;
        } else {
            ++stamp.age;
        }
        // The world pass: u = .5 + .5 x, v = .5 - .5 y, depth as stored.
        // The stored depth, .5 + dot(centre - p, toward) / 2D, equals the clip z, so the receiver's
        // depth row is the clip's z row.
        for(int k=0;k<4;++k) {
            sunRows[0][k]=.5f*clipRows[0][k]+(k==3?.5f:0.f);
            sunRows[1][k]=-.5f*clipRows[1][k]+(k==3?.5f:0.f);
            sunRows[2][k]=clipRows[2][k];
        }
        texel=1.f/float(size);
        sunBias=(.18f+2.5f*step)/(2.f*SunDepth);
        cast.sun=stamp.valid;
    }

    // The point light's cube (High).
    plasma::Vector<4,float> pointPosition(0,0,0,0);
    plasma::Vector<4,float> pointColor(0,0,0,0);
    float lift=0.f;
    if(chosen) {
        // Patch 764 (the player: "There's this weird large square of shadow in the dungeon"): a campfire's light stands
        // half a block over its hearth, and its cube was drawn from there, so every one-block step of floor in its
        // reach hid all the ground beyond it, and a lamp post a few blocks off threw a wedge as wide as a room. The
        // cube is now drawn from two blocks over the floor under the light (never into the rock over it); the
        // light itself stays where it is, and the world pass looks the cube up from the same raised point (the
        // lift rides in the light colour's spare w, WorldVertexShader).
        const float lz=float(chosen->position[2]);
        const int x=int(std::floor(float(chosen->position[0]))),y=int(std::floor(float(chosen->position[1])));
        const int z=int(std::floor(lz));
        if(!g.m_world.getBlock(x,y,z,nullptr).isSolid()) {
            for(int k=1;k<=3;++k) {
                if(!g.m_world.getBlock(x,y,z-k,nullptr).isSolid()) continue;
                float want=float(z-k+1)+2.f-lz;
                for(int up=1;up<=3 && want>0.f;++up)
                    if(g.m_world.getBlock(x,y,z+up,nullptr).isSolid()) want=(std::min)(want,float(z+up)-.4f-lz);
                lift=(std::max)(0.f,want);
                break;
            }
        }
    }
    if(chosen) {
        const V3 at(chosen->position+origin);   // the light, exactly as the chunks hold it (Cast::matchLights)
        const V3 L(at[0],at[1],at[2]+lift);
        const float reach=(std::min)(CubeReach-2.f,chosen->radius+2.f+lift);
        const float zn=.15f,zf=reach+2.f;
        const float A=zf/(zf-zn),B=-zn*zf/(zf-zn);
        // D3D's cube faces: +x, -x, +y, -y, +z, -z, each with its look, up and right.
        const V3 looks[6]={V3(1,0,0),V3(-1,0,0),V3(0,1,0),V3(0,-1,0),V3(0,0,1),V3(0,0,-1)};
        const V3 ups[6]={V3(0,1,0),V3(0,1,0),V3(0,0,-1),V3(0,0,1),V3(0,1,0),V3(0,1,0)};
        g.m_shader->setCameraPosition(L);
        const float axis[2][4]={{0.f,0.f,0.f,1.f/CubeReach},{1.f,0.f,0.f,0.f}};
        device->SetPixelShaderConstantF(12,axis[0],2);
        // 2.2.19: the same light as the last frame redraws two faces in turn (each face every third
        // frame; the walls never move and a creature's shadow lags at most two frames); a new light, or a
        // new cube, draws all six.
        // In caves moving silhouettes cross face boundaries at very short range.
        const bool keep=!f.cavern && g_cubeValid && plasma::Vector<3,float>(chosen->position-g_cubeAt).squaredLength()<.01f &&
                        std::fabs(lift-g_cubeLift)<.01f;
        int firstFace=0,faceCount=6;
        if(keep) { firstFace=g_cubeNext; faceCount=2; g_cubeNext=(g_cubeNext+2)%6; }
        else { g_cubeAt=chosen->position; g_cubeLift=lift; g_cubeValid=true; g_cubeNext=0; }
        for(int n=0;n<faceCount;++n) {
            const int face=(firstFace+n)%6;
            const V3 &look=looks[face],&up=ups[face];
            const V3 right=up.cross(look);
            const float rows[4][4]={
                {right[0],right[1],right[2],-dot3(right,L)},
                {up[0],up[1],up[2],-dot3(up,L)},
                {A*look[0],A*look[1],A*look[2],-A*dot3(look,L)+B},
                {look[0],look[1],look[2],-dot3(look,L)}};
            const plasma::Matrix<float> clip=fromRows(rows);
            if(!beginMap(g_t.cubeFaces[face],g_t.cubeDepth,CubeSize)) {g_cubeValid=false; break;}
            // Chunks: only those the face looks toward.
            float x0=L[0]-reach,x1=L[0]+reach,y0=L[1]-reach,y1=L[1]+reach;
            if(face==0) x0=L[0]-1.f; else if(face==1) x1=L[0]+1.f;
            else if(face==2) y0=L[1]-1.f; else if(face==3) y1=L[1]+1.f;
            const float zLow=face==4?L[2]-1.f:L[2]-reach,zHigh=face==5?L[2]+1.f:L[2]+reach;
            drawChunks(clip,rows,x0,y0,x1,y1,zLow-256.f,zHigh,L,reach);
            drawCreatures(clip,L,reach,8,&look);
        }
        pointPosition=plasma::Vector<4,float>(at[0],at[1],at[2],chosen->radius);
        pointColor=plasma::Vector<4,float>(chosen->color[0],chosen->color[1],chosen->color[2],0.f);
        cast.source=pointPosition;
        cast.point=cast.pointBound=g_cubeValid;
        if(!g_cubeValid)pointPosition[3]=0.f;
    }

    // Restore, then set the world pass's constants.
    device->SetDepthStencilSurface(nullptr);
    device->SetRenderTarget(0,savedTarget);
    device->SetDepthStencilSurface(savedDepth);
    device->SetViewport(&savedViewport);
    drop(savedTarget); drop(savedDepth);
    for(size_t i=0;i<sizeof(states)/sizeof(states[0]);++i) device->SetRenderState(states[i],saved[i]);
    g.m_shader->apply();
    g.m_shader->setCameraPosition(camera);

    const float vs[7][4]={
        {pointPosition[0],pointPosition[1],pointPosition[2],cast.point?pointPosition[3]:0.f},
        {pointColor[0],pointColor[1],pointColor[2],cast.point?lift:0.f},
        {toward[0],toward[1],toward[2],1.f},
        {cast.sun?bodyColor[0]:0.f,cast.sun?bodyColor[1]:0.f,cast.sun?bodyColor[2]:0.f,0.f},
        {sunRows[0][0],sunRows[0][1],sunRows[0][2],sunRows[0][3]},
        {sunRows[1][0],sunRows[1][1],sunRows[1][2],sunRows[1][3]},
        {sunRows[2][0],sunRows[2][1],sunRows[2][2],sunRows[2][3]}};
    device->SetVertexShaderConstantF(77,vs[0],7);
    const float ps[2][4]={
        // 2.2.17 (the player: the fires' shadows "are really hard to see"): the point shadow takes back 92%
        // of its light (was 80%), now exactly the share it gave (WorldVertexShader).
        {cast.sun?sunStrength:0.f,cast.point?(f.cavern?.47f:.81f)*g_pointFade:0.f,texel,sunBias},
        {high?1.f:0.f,.25f/CubeReach,12.f,1.f/CubeReach}};
    device->SetPixelShaderConstantF(10,ps[0],2);
    for(int s=4;s<=5;++s) {
        device->SetSamplerState(s,D3DSAMP_MINFILTER,D3DTEXF_POINT);
        device->SetSamplerState(s,D3DSAMP_MAGFILTER,D3DTEXF_POINT);
        device->SetSamplerState(s,D3DSAMP_MIPFILTER,D3DTEXF_NONE);
        device->SetSamplerState(s,D3DSAMP_ADDRESSU,D3DTADDRESS_CLAMP);
        device->SetSamplerState(s,D3DSAMP_ADDRESSV,D3DTADDRESS_CLAMP);
        device->SetSamplerState(s,D3DSAMP_ADDRESSW,D3DTADDRESS_CLAMP);
        device->SetSamplerState(s,D3DSAMP_SRGBTEXTURE,FALSE);
    }
    device->SetTexture(4,cast.sun?g_t.sun:nullptr);
    device->SetTexture(5,cast.point?g_t.cube:nullptr);
    return cast;
}

// The end of the world pass: no shadow terms for the bloom, the interface and the models after it.
void off(IDirect3DDevice9 *device)
{
    zero(device);
}
}
