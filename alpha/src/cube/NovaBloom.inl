// Nova's bloom, light shafts and grade (2.2.9, the player's 2.2.8 note 13: "the glow is good, but
// there's no bloom to anything"). Included by GameControllerRender.cpp inside namespace cube;
// GameController::render runs bloom::apply after the last world draw (the deferred plants and
// stealthy creatures) and before the minimap, ring menu, plasma interface, portraits and Lua HUD,
// so no text or panel blooms and the playtest capture (which reads the back buffer after render)
// sees the finished frame.
//
// The passes, all with the fixed-function vertex pipeline on pre-transformed quads and the ps_2_0
// shaders in src/cube/shaders/Bloom*.hlsl:
//   1. copy the back buffer to a full-size texture (StretchRect, which also resolves MSAA);
//   2. bright pass into a quarter-size target (a 4 x 4 box average, soft threshold), alpha the
//      light-shaft source;
//   3. horizontal and vertical gaussian at quarter size (the near halo);
//   4. horizontal (reading the quarter target) and vertical gaussian at eighth size (the wide halo);
//   5. light shafts: a radial blur of the shaft source toward the sun (open air) or toward the
//      strongest lamp or glowing set-piece in front of the camera (underground), only while one
//      is in view;
//   6. composite into the back buffer: the frame copy graded (saturation, contrast, the shadows
//      lifted toward the place's own light), the halos and shafts screened over it.
// Daylight keeps it subtle (high threshold, luma-weighted, neutral whites held back); night and
// caverns lower the threshold and raise the strength, so lamps, glowcaps, crystals, embers and
// magic bleed soft light into the dark. Every device state the passes touch is saved and
// restored. Cost at 1920 x 1080: one full-size copy, one full-size composite (4 taps) and
// quarter/eighth-size work; NOVA_SCOPE(Bloom) times the CPU side, NOVA_DISABLE=bloom or the
// options' "Bloom: Off" skip it.
#include "cube/NovaBloom.h"
#include "cube/shaders/BloomBrightPixelShader.h"
#include "cube/shaders/BloomBlurPixelShader.h"
#include "cube/shaders/BloomShaftPixelShader.h"
#include "cube/shaders/BloomCompositePixelShader.h"

namespace bloom {
namespace {
struct Targets {
    IDirect3DTexture9 *frame=nullptr; IDirect3DSurface9 *frameSurface=nullptr;
    IDirect3DTexture9 *quarter[2]={}; IDirect3DSurface9 *quarterSurface[2]={};
    IDirect3DTexture9 *eighth[2]={}; IDirect3DSurface9 *eighthSurface[2]={};
    unsigned width=0,height=0; D3DFORMAT format=D3DFMT_UNKNOWN;
    bool failed=false; // creation failed at this size: not retried until the size changes
};
Targets g_targets;
IDirect3DDevice9 *g_shaderDevice=nullptr;
IDirect3DPixelShader9 *g_bright=nullptr,*g_blur=nullptr,*g_shaft=nullptr,*g_composite=nullptr;
bool g_shadersFailed=false;
// Smoothed across frames so a cave mouth, dusk or a change of shaft light never pops.
float g_dark=-1.f;
float g_shaftStrength=0.f;
float g_shaftU=.5f,g_shaftV=.5f;
float g_shaftColor[3]={1.f,1.f,1.f};
// 2.2.16: 0 right after a long frame (a freeze), rising back to 1 over 400 ms: the halos come back
// gently instead of the first frames after a hitch (new bright geometry, a changed place) blooming
// at full strength.
// 2.2.17: it starts at 0, so the first frames of a world (the loading screen just gone, meshes and
// light still arriving) also come in gently.
float g_settle=0.f;

template<class T> void drop(T *&p) { if(p) { p->Release(); p=nullptr; } }

void releaseTargets()
{
    drop(g_targets.frameSurface); drop(g_targets.frame);
    for(int i=0;i<2;++i) {
        drop(g_targets.quarterSurface[i]); drop(g_targets.quarter[i]);
        drop(g_targets.eighthSurface[i]); drop(g_targets.eighth[i]);
    }
    g_targets.width=g_targets.height=0; g_targets.format=D3DFMT_UNKNOWN; g_targets.failed=false;
}

bool makeTarget(IDirect3DDevice9 *device,unsigned w,unsigned h,D3DFORMAT format,
                IDirect3DTexture9 *&texture,IDirect3DSurface9 *&surface)
{
    if(device->CreateTexture(w,h,1,D3DUSAGE_RENDERTARGET,format,D3DPOOL_DEFAULT,&texture,nullptr)!=D3D_OK) {
        texture=nullptr; return false;
    }
    if(texture->GetSurfaceLevel(0,&surface)!=D3D_OK) { surface=nullptr; return false; }
    return true;
}

bool ensureShaders(IDirect3DDevice9 *device)
{
    if(g_shaderDevice==device && g_bright) return true;
    if(g_shadersFailed && g_shaderDevice==device) return false;
    drop(g_bright); drop(g_blur); drop(g_shaft); drop(g_composite);
    g_shaderDevice=device;
    const bool ok=device->CreatePixelShader(bloomBrightPixelShader,&g_bright)==D3D_OK &&
        device->CreatePixelShader(bloomBlurPixelShader,&g_blur)==D3D_OK &&
        device->CreatePixelShader(bloomShaftPixelShader,&g_shaft)==D3D_OK &&
        device->CreatePixelShader(bloomCompositePixelShader,&g_composite)==D3D_OK;
    if(!ok) { drop(g_bright); drop(g_blur); drop(g_shaft); drop(g_composite); g_shadersFailed=true; }
    return ok;
}

bool ensureTargets(IDirect3DDevice9 *device,unsigned w,unsigned h,D3DFORMAT format)
{
    if(g_targets.width==w && g_targets.height==h && g_targets.format==format)
        return !g_targets.failed;
    releaseTargets();
    const unsigned qw=(std::max)(1u,(w+3)/4),qh=(std::max)(1u,(h+3)/4);
    const unsigned ew=(std::max)(1u,(w+7)/8),eh=(std::max)(1u,(h+7)/8);
    bool ok=makeTarget(device,w,h,format,g_targets.frame,g_targets.frameSurface);
    for(int i=0;i<2 && ok;++i)
        ok=makeTarget(device,qw,qh,D3DFMT_A8R8G8B8,g_targets.quarter[i],g_targets.quarterSurface[i]) &&
           makeTarget(device,ew,eh,D3DFMT_A8R8G8B8,g_targets.eighth[i],g_targets.eighthSurface[i]);
    if(!ok) releaseTargets();
    g_targets.width=w; g_targets.height=h; g_targets.format=format; g_targets.failed=!ok;
    return ok;
}

struct QuadVertex { float x,y,z,rhw,u,v; };
bool quad(IDirect3DDevice9 *device,unsigned w,unsigned h)
{
    // Pixel centres land on texel centres: the D3D9 half-pixel shift.
    const float x1=float(w)-.5f,y1=float(h)-.5f;
    const QuadVertex v[4]={{-.5f,-.5f,0.f,1.f,0.f,0.f},{x1,-.5f,0.f,1.f,1.f,0.f},
                           {x1,y1,0.f,1.f,1.f,1.f},{-.5f,y1,0.f,1.f,0.f,1.f}};
    return SUCCEEDED(device->DrawPrimitiveUP(D3DPT_TRIANGLEFAN,2,v,sizeof(QuadVertex)));
}

bool target(IDirect3DDevice9 *device,IDirect3DSurface9 *surface,IDirect3DTexture9 *source)
{
    // A ping-pong destination can still occupy sampler zero from the preceding pass.
    return SUCCEEDED(device->SetTexture(0,nullptr)) && SUCCEEDED(device->SetRenderTarget(0,surface)) &&
           SUCCEEDED(device->SetTexture(0,source));
}

void constants(IDirect3DDevice9 *device,const float (*values)[4],unsigned count)
{
    device->SetPixelShaderConstantF(24,values[0],count);
}

// The device state the passes change, read before them and put back after.
enum { SavedStages=4, SavedRegisters=6, SavedSamplerCount=6, SavedRenderCount=14 };
const D3DSAMPLERSTATETYPE SavedSamplers[SavedSamplerCount]={D3DSAMP_MINFILTER,D3DSAMP_MAGFILTER,
    D3DSAMP_MIPFILTER,D3DSAMP_ADDRESSU,D3DSAMP_ADDRESSV,D3DSAMP_SRGBTEXTURE};
const D3DRENDERSTATETYPE SavedRenders[SavedRenderCount]={D3DRS_ZENABLE,D3DRS_ZWRITEENABLE,
    D3DRS_ALPHABLENDENABLE,D3DRS_SEPARATEALPHABLENDENABLE,D3DRS_SRCBLEND,D3DRS_DESTBLEND,D3DRS_CULLMODE,
    D3DRS_ALPHATESTENABLE,D3DRS_COLORWRITEENABLE,D3DRS_STENCILENABLE,D3DRS_SCISSORTESTENABLE,
    D3DRS_FOGENABLE,D3DRS_SRGBWRITEENABLE,D3DRS_LIGHTING};
struct SavedState {
    IDirect3DSurface9 *renderTarget=nullptr,*depth=nullptr;
    D3DVIEWPORT9 viewport{};
    IDirect3DVertexShader9 *vertexShader=nullptr;
    IDirect3DPixelShader9 *pixelShader=nullptr;
    IDirect3DVertexDeclaration9 *declaration=nullptr;
    DWORD fvf=0;
    IDirect3DBaseTexture9 *textures[SavedStages]={};
    DWORD samplers[SavedStages][SavedSamplerCount]={};
    float registers[SavedRegisters][4]={};
    DWORD renders[SavedRenderCount]={};
};

void save(IDirect3DDevice9 *device,SavedState &s)
{
    device->GetDepthStencilSurface(&s.depth);
    device->GetViewport(&s.viewport);
    device->GetVertexShader(&s.vertexShader);
    device->GetPixelShader(&s.pixelShader);
    device->GetVertexDeclaration(&s.declaration);
    device->GetFVF(&s.fvf);
    for(int i=0;i<SavedStages;++i) {
        device->GetTexture(i,&s.textures[i]);
        for(int k=0;k<SavedSamplerCount;++k) device->GetSamplerState(i,SavedSamplers[k],&s.samplers[i][k]);
    }
    device->GetPixelShaderConstantF(24,s.registers[0],SavedRegisters);
    for(int k=0;k<SavedRenderCount;++k) device->GetRenderState(SavedRenders[k],&s.renders[k]);
}

void restore(IDirect3DDevice9 *device,SavedState &s)
{
    device->SetRenderTarget(0,s.renderTarget);
    device->SetDepthStencilSurface(s.depth); drop(s.depth);
    device->SetViewport(&s.viewport);
    for(int k=0;k<SavedRenderCount;++k) device->SetRenderState(SavedRenders[k],s.renders[k]);
    device->SetPixelShaderConstantF(24,s.registers[0],SavedRegisters);
    for(int i=0;i<SavedStages;++i) {
        device->SetTexture(i,s.textures[i]);
        for(int k=0;k<SavedSamplerCount;++k) device->SetSamplerState(i,SavedSamplers[k],s.samplers[i][k]);
        drop(s.textures[i]);
    }
    if(s.declaration) device->SetVertexDeclaration(s.declaration);
    else device->SetFVF(s.fvf);
    device->SetVertexShader(s.vertexShader);
    device->SetPixelShader(s.pixelShader);
    drop(s.declaration); drop(s.vertexShader); drop(s.pixelShader);
}

float lerpf(float a,float b,float t) { return a+(b-a)*t; }
float clamp01(float v) { return v<0.f?0.f:v>1.f?1.f:v; }

// A colour's hue at full strength (its brightest channel raised to one).
void hueOf(float r,float g,float b,float out[3])
{
    const float peak=(std::max)(.02f,(std::max)(r,(std::max)(g,b)));
    out[0]=clamp01(r/peak); out[1]=clamp01(g/peak); out[2]=clamp01(b/peak);
}

// A point's place on screen (texture space) through a projection; false behind the camera or
// well off screen. edge is 1 inside the screen, falling to 0 half a screen beyond its edge.
bool onScreen(const plasma::Matrix<float> &m,const plasma::Vector<3,float> &p,float &u,float &v,float &edge)
{
    const float w=m(3,0)*p[0]+m(3,1)*p[1]+m(3,2)*p[2]+m(3,3);
    if(w<=.001f) return false;
    const float x=(m(0,0)*p[0]+m(0,1)*p[1]+m(0,2)*p[2]+m(0,3))/w;
    const float y=(m(1,0)*p[0]+m(1,1)*p[1]+m(1,2)*p[2]+m(1,3))/w;
    u=.5f+.5f*x; v=.5f-.5f*y;
    edge=clamp01((1.5f-(std::max)(std::fabs(x),std::fabs(y)))*2.f);
    return edge>0.f;
}
}

void releaseDevice()
{
    releaseTargets();
}

// The frame's light, from GameController::render's own locals.
struct Frame {
    float daylight=1.f;          // 1 at noon, 0 at midnight
    bool cavern=false;           // cavernAir: under the ground's own palette
    bool underwater=false;
    float cloudBank=0.f,drizzle=0.f;
    plasma::Vector<4,float> fogColor,backLight;
    // The sun quad's centre in view space and the sky projection it was drawn with.
    plasma::Vector<3,float> sunView;
    const plasma::Matrix<float> *skyProjection=nullptr;
    // The world's projection times view (draw space), the draw origin and the frame's lamps
    // (nearest first), for an underground shaft light.
    const plasma::Matrix<float> *worldClip=nullptr;
    plasma::Vector<3,Fixed> drawOrigin;
    const std::vector<FrameLight> *lights=nullptr;
    float frameMilliseconds=16.f;
    // 2.2.12 (FloorSky.inl): a themed floor under its own sky: its light source's colour for the shafts
    // and their strength (0..1), in place of Alpha's sun by the daylight. Null: Alpha's sun.
    const float *sunTint=nullptr;
    float sunShaft=0.f;
    // 2.2.16: the graphics preset's light-shaft (god ray) strength, 1 at Medium, more at High.
    float shaftGain=1.f;
    // 2.2.39 (NovaUiFeel.h edgeGrey): low life greys the frame toward its edges, 0..1; the middle
    // of the screen keeps its colour.
    float edgeGrey=0.f;
};

void apply(IDirect3DDevice9 *device,const Frame &f)
{
    if(!ensureShaders(device)) return;
    SavedState state;
    if(device->GetRenderTarget(0,&state.renderTarget)!=D3D_OK || !state.renderTarget) return;
    D3DSURFACE_DESC desc;
    if(state.renderTarget->GetDesc(&desc)!=D3D_OK || desc.Width<16 || desc.Height<16 ||
       !ensureTargets(device,desc.Width,desc.Height,desc.Format)) {
        drop(state.renderTarget); return;
    }
    const unsigned W=desc.Width,H=desc.Height;
    const unsigned qw=(std::max)(1u,(W+3)/4),qh=(std::max)(1u,(H+3)/4);
    const unsigned ew=(std::max)(1u,(W+7)/8),eh=(std::max)(1u,(H+7)/8);
    const float ms=(std::min)(100.f,(std::max)(0.f,f.frameMilliseconds));
    if(f.frameMilliseconds>200.f) g_settle=0.f;
    else g_settle=(std::min)(1.f,g_settle+ms/400.f);
    const float settle=.35f+.65f*g_settle;

    // How dark the place is: 0 in open noon air, 1 at midnight and in caverns.
    float dark=f.cavern?1.f:f.underwater?.6f:1.f-f.daylight;
    if(!f.cavern) dark=(std::max)(dark,.35f*clamp01(f.cloudBank));
    if(g_dark<0.f) g_dark=dark;
    g_dark+=(dark-g_dark)*(std::min)(1.f,ms/700.f);
    const float d=clamp01(g_dark);

    // The shaft light: the sun in open air, else the strongest lamp or glow in front of the camera
    // underground. Strength fades in and out; a new light takes over only once the old has faded.
    float shaftTarget=0.f,su=g_shaftU,sv=g_shaftV,shaftRadius=.45f,shaftThreshold=.80f,shaftPeak=.10f;
    float shaftColor[3]={g_shaftColor[0],g_shaftColor[1],g_shaftColor[2]};
    if(!f.cavern && !f.underwater && f.skyProjection) {
        float u,v,edge;
        if(onScreen(*f.skyProjection,f.sunView,u,v,edge)) {
            const float open=1.f-clamp01(f.cloudBank);
            shaftTarget=.30f*clamp01((f.daylight-.45f)/.30f)*open*open*(1.f-clamp01(f.drizzle))*edge;
            su=u; sv=v;
            // Alpha's sun colour (render's sunColor without the overcast), half toward white.
            const float g=(std::min)(f.daylight*250.f+50.f,255.f)/255.f,b=200.f*f.daylight*f.daylight/255.f;
            // 2.2.18: a little nearer white at noon (blue .5 + .5 b was .89 of red, now .92).
            // 2.2.19 (the player: the sun "still way too yellow"): .96 at noon (blue .80 + .20 b); dawn and dusk
            // keep a warmer shaft (b falls with the daylight).
            shaftColor[0]=1.f; shaftColor[1]=.5f+.5f*g; shaftColor[2]=.80f+.20f*b;
            if(f.sunTint) {
                shaftTarget=.30f*clamp01(f.sunShaft)*edge;
                for(int k=0;k<3;++k) shaftColor[k]=.4f+.6f*f.sunTint[k];
            }
        }
    } else if(f.cavern && f.worldClip && f.lights) {
        float best=0.f;
        const int count=(std::min)(16,int(f.lights->size()));
        for(int i=0;i<count;++i) {
            const FrameLight &light=(*f.lights)[i];
            const float distance=std::sqrt((std::max)(0.f,light.distanceSquared));
            if(distance>48.f || light.radius<4.f) continue;
            const float strength=(std::max)(light.color[0],(std::max)(light.color[1],light.color[2]));
            float u,v,edge;
            const plasma::Vector<3,float> drawn(light.position+f.drawOrigin);
            if(!onScreen(*f.worldClip,drawn,u,v,edge) || edge<.99f) continue;
            const float score=strength*light.radius/(8.f+distance)*(1.f-distance/48.f);
            if(score>best) {
                best=score; su=u; sv=v;
                float hue[3];
                hueOf(light.color[0],light.color[1],light.color[2],hue);
                for(int k=0;k<3;++k) shaftColor[k]=.3f+.7f*hue[k];
            }
        }
        if(best>0.f) shaftTarget=.22f*clamp01(best*.6f);
        shaftRadius=.28f; shaftThreshold=.60f; shaftPeak=.85f;
    }
    const float jump=std::fabs(su-g_shaftU)+std::fabs(sv-g_shaftV);
    if(g_shaftStrength>.01f && jump>.12f) {
        shaftTarget=0.f; // the old light fades out before the new one takes over
    } else {
        g_shaftU=su; g_shaftV=sv;
        for(int k=0;k<3;++k) g_shaftColor[k]=shaftColor[k];
    }
    g_shaftStrength+=(shaftTarget-g_shaftStrength)*(std::min)(1.f,ms/400.f);
    const bool shafts=g_shaftStrength>.004f;

    // The bloom: by day a high, luma-weighted threshold that holds back neutral whites; in the
    // dark a low, channel-weighted one and stronger halos.
    // 2.2.17 (the player: "The game overall is super bright during the day. its hard to see whats going on"):
    // by day the halos washed the sunlit land into a bright haze. The day threshold is .88 (was .80),
    // neutral whites are held back harder and the halos are about half as strong; night and caverns
    // are unchanged.
    const float threshold=lerpf(.88f,.56f,d);
    const float knee=1.f/(1.f-threshold);
    const float neutralHold=lerpf(.85f,.15f,d);
    const float channelShare=lerpf(.35f,.80f,d);
    const float nearStrength=lerpf(.15f,.62f,d)*settle,wideStrength=lerpf(.08f,.46f,d)*settle;
    // The wide halo and the shadow lift take the place's own light: the cavern habitat's back
    // light underground (region_light::depthAir / the gallery palettes), the fog in the open.
    float place[3];
    if(f.cavern) hueOf(f.backLight[0],f.backLight[1],f.backLight[2],place);
    else hueOf(f.fogColor[0],f.fogColor[1],f.fogColor[2],place);
    // 2.2.17: the open day's grade separates the colours and the light from the shade a little more
    // (saturation 1.08, contrast 1.06 at noon; 1.04 and 1.015 at night as before).
    // 2.2.18 (the player: midday's "yellow filter ... ruins the vibrancy of the environment"): with the day light
    // white-balanced (GameControllerRender.cpp) the noon saturation is 1.10 (2.2.17 1.08).
    // 2.2.19: 1.06 at noon (2.2.18 1.10). The boost deepened the cream of Alpha's whitewash and plaster
    // (b/r .74) as much as the greens: part of the "yellow" whites.
    const float saturation=f.underwater?1.f:f.cavern?1.06f:lerpf(1.06f,1.04f,d);
    const float contrast=f.underwater?1.f:f.cavern?1.03f:lerpf(1.06f,1.015f,d);
    const float lift=f.underwater?0.f:f.cavern?.028f:.012f*d;

    save(device,state);
    // StretchRect is kept outside the scene.
    device->EndScene();
    const bool copied=device->StretchRect(state.renderTarget,nullptr,g_targets.frameSurface,nullptr,D3DTEXF_NONE)==D3D_OK;
    device->BeginScene();
    if(!copied) { restore(device,state); drop(state.renderTarget); return; }

    // Work only on isolated targets. On a failed pass the untouched scene is still in the back buffer.
    auto composite=[&]() {
        if(FAILED(device->SetDepthStencilSurface(nullptr)))return;
        device->SetVertexShader(nullptr);
        device->SetFVF(D3DFVF_XYZRHW|D3DFVF_TEX1);
        const D3DRENDERSTATETYPE off[]={D3DRS_ZENABLE,D3DRS_ZWRITEENABLE,D3DRS_ALPHABLENDENABLE,
            D3DRS_SEPARATEALPHABLENDENABLE,D3DRS_ALPHATESTENABLE,D3DRS_STENCILENABLE,D3DRS_SCISSORTESTENABLE,
            D3DRS_FOGENABLE,D3DRS_SRGBWRITEENABLE,D3DRS_LIGHTING};
        for(D3DRENDERSTATETYPE rs:off) device->SetRenderState(rs,FALSE);
        device->SetRenderState(D3DRS_CULLMODE,D3DCULL_NONE);
        device->SetRenderState(D3DRS_COLORWRITEENABLE,D3DCOLORWRITEENABLE_RED|D3DCOLORWRITEENABLE_GREEN|
                                                      D3DCOLORWRITEENABLE_BLUE|D3DCOLORWRITEENABLE_ALPHA);
        for(int i=0;i<SavedStages;++i) {
            device->SetSamplerState(i,D3DSAMP_MINFILTER,D3DTEXF_LINEAR);
            device->SetSamplerState(i,D3DSAMP_MAGFILTER,D3DTEXF_LINEAR);
            device->SetSamplerState(i,D3DSAMP_MIPFILTER,D3DTEXF_NONE);
            device->SetSamplerState(i,D3DSAMP_ADDRESSU,D3DTADDRESS_CLAMP);
            device->SetSamplerState(i,D3DSAMP_ADDRESSV,D3DTADDRESS_CLAMP);
            device->SetSamplerState(i,D3DSAMP_SRGBTEXTURE,FALSE);
            if(i) device->SetTexture(i,nullptr);
        }

        // 2. The bright pass.
        device->SetPixelShader(g_bright);
        if(!target(device,g_targets.quarterSurface[0],g_targets.frame))return;
        {
            const float c[4][4]={{1.f/W,1.f/H,0.f,0.f},{threshold,knee,neutralHold,1.f},
                {g_shaftU,g_shaftV,1.f/(shaftRadius*shaftRadius),shafts?shaftThreshold:2.f},
                {float(W)/float(H),channelShare,shaftPeak,0.f}};
            constants(device,c,4);
        }
        if(!quad(device,qw,qh))return;
        // 3. The near halo.
        device->SetPixelShader(g_blur);
        auto blur=[&](IDirect3DSurface9 *to,IDirect3DTexture9 *from,unsigned w,unsigned h,float x,float y) {
            if(!target(device,to,from))return false;
            const float c[1][4]={{x,y,0.f,0.f}};
            constants(device,c,1);
            return quad(device,w,h);
        };
        if(!blur(g_targets.quarterSurface[1],g_targets.quarter[0],qw,qh,1.f/qw,0.f))return;
        if(!blur(g_targets.quarterSurface[0],g_targets.quarter[1],qw,qh,0.f,1.f/qh))return;
        // 4. The wide halo: its first pass also halves the size.
        if(!blur(g_targets.eighthSurface[0],g_targets.quarter[0],ew,eh,1.5f/ew,0.f))return;
        if(!blur(g_targets.eighthSurface[1],g_targets.eighth[0],ew,eh,0.f,1.5f/eh))return;
        // 5. The light shafts, into the spare quarter target.
        if(shafts) {
            device->SetPixelShader(g_shaft);
            if(!target(device,g_targets.quarterSurface[1],g_targets.quarter[0]))return;
            const float c[1][4]={{g_shaftU,g_shaftV,f.cavern?.55f:.70f,0.f}};
            constants(device,c,1);
            if(!quad(device,qw,qh))return;
        }
        // 6. The composite into the back buffer.
        device->SetPixelShader(g_composite);
        if(!target(device,state.renderTarget,g_targets.frame))return;
        device->SetTexture(1,g_targets.quarter[0]);
        device->SetTexture(2,g_targets.eighth[1]);
        device->SetTexture(3,g_targets.quarter[1]);
        {
            const float s=shafts?(std::min)(.6f,g_shaftStrength*f.shaftGain)*settle:0.f;
            // 2.2.18: by day the halos are white. The near halo's warm cast (.97 green, .93 blue) and the wide
            // halo's share of the place's hue (the fog: Alpha's yellow (.6, .6, .4) by day) come in with the
            // dark, so a sunlit white wall's glow no longer yellows it; night and caverns are as before.
            const float hueShare=f.cavern?1.f:d;
            const float wide[3]={1.f-.35f*hueShare*(1.f-place[0]),1.f-.35f*hueShare*(1.f-place[1]),1.f-.35f*hueShare*(1.f-place[2])};
            const float c[6][4]={
                {nearStrength,nearStrength*(1.f-.03f*hueShare),nearStrength*(1.f-.07f*hueShare),0.f},
                {wideStrength*wide[0],wideStrength*wide[1],wideStrength*wide[2],0.f},
                {s*g_shaftColor[0],s*g_shaftColor[1],s*g_shaftColor[2],0.f},
                {saturation,contrast,clamp01(f.edgeGrey),float(W)/float(H)},
                {lift*place[0],lift*place[1],lift*place[2],0.f},
                {1.f,1.f,1.f,1.f}};
            constants(device,c,6);
        }
        quad(device,W,H);
    };
    composite();
    restore(device,state);
    drop(state.renderTarget);
}
}
