#include "cube/VigilRuntime.h"
#include "cube/WollayAtlas.h"
#include "cube/MineCorner.h"
#include "cube/GameController.h"
#include "cube/LivingLegacy.h"
#include "cube/PartyDowned.h"
#include "cube/WollayControls.h"
#include "cube/widgets/ChatWidget.h"
#include "plasma/Node.h"
#include "cube/TownDepths.h"
#include "cube/VigilLand.h"
#include "plasma/Engine.h"
#include "plasma/FontEngine.h"
#include "plasma/ScalableFont.h"
#include "cube/NovaFrame.h"
#include "cube/CubeShader.h"
#include "cube/WorldMap.h"
#include <d3d9.h>
#include <algorithm>
#include <cmath>
#include <climits>
#include <limits>
#include <iterator>
#include <set>
#include <tuple>
#include <unordered_map>
#include <vector>

namespace cube {
namespace wollay {
namespace {
std::pair<int,std::string> worldKey(GameController &g)
{
    std::string name = g.m_world.getName();
    if (g.m_connected) name = "remote/"+g.m_serverAddress+"/"+name;
    return {g.m_world.getSeed(),name};
}
struct TrailReading {
    town_depths::JourneyWay way{};
    std::pair<int,std::string> realm;
    int lastX=0,lastY=0,lastZ=0;
    unsigned sampled=0;
    bool available=false;
};
TrailReading trail;
struct Pixel { float x,y,z,w; D3DCOLOR color; };
struct XY { float x,y; };
struct Paint {
    float cx,cy,scale,co,si;
    int x,y,z;
    XY project(int bx,int by,int bz) const {
        float dx=float(bx-x),dy=float(by-y);
        return {cx+(dx*co-dy*si)*scale,cy+(dx*si+dy*co)*scale*0.65f-float(bz-z)*scale*0.40f};
    }
};
void quad(std::vector<Pixel> &v,XY a,XY b,XY c,XY d,D3DCOLOR color) {
    for (auto p:{a,b,c,a,c,d}) v.push_back({p.x,p.y,0,1,color});
}
void draw(GameController &g,const std::vector<Pixel> &v,const RECT &clip,bool blend=false) {
    if(v.empty()) return;
    IDirect3DStateBlock9 *state=nullptr;
    if(FAILED(g.m_device->CreateStateBlock(D3DSBT_ALL,&state))) return;
    state->Capture();
    g.m_device->SetVertexShader(nullptr); g.m_device->SetPixelShader(nullptr);
    g.m_device->SetTexture(0,nullptr);
    g.m_device->SetFVF(D3DFVF_XYZRHW|D3DFVF_DIFFUSE);
    g.m_device->SetTextureStageState(0,D3DTSS_COLOROP,D3DTOP_SELECTARG1);
    g.m_device->SetTextureStageState(0,D3DTSS_COLORARG1,D3DTA_DIFFUSE);
    g.m_device->SetTextureStageState(1,D3DTSS_COLOROP,D3DTOP_DISABLE);
    g.m_device->SetRenderState(D3DRS_ZENABLE,FALSE);
    g.m_device->SetRenderState(D3DRS_ALPHABLENDENABLE,blend?TRUE:FALSE);
    if(blend) {
        g.m_device->SetTextureStageState(0,D3DTSS_ALPHAOP,D3DTOP_SELECTARG1);
        g.m_device->SetTextureStageState(0,D3DTSS_ALPHAARG1,D3DTA_DIFFUSE);
        g.m_device->SetRenderState(D3DRS_SRCBLEND,D3DBLEND_SRCALPHA);
        g.m_device->SetRenderState(D3DRS_DESTBLEND,D3DBLEND_INVSRCALPHA);
        g.m_device->SetRenderState(D3DRS_ALPHATESTENABLE,FALSE);
    }
    g.m_device->SetRenderState(D3DRS_LIGHTING,FALSE);
    g.m_device->SetRenderState(D3DRS_CULLMODE,D3DCULL_NONE);
    g.m_device->SetScissorRect(&clip);
    g.m_device->SetRenderState(D3DRS_SCISSORTESTENABLE,TRUE);
    for(size_t first=0;first<v.size();first+=24000) {
        int count=(int)(std::min)(size_t(24000),v.size()-first);
        g.m_device->DrawPrimitiveUP(D3DPT_TRIANGLELIST,count/3,&v[first],sizeof(Pixel));
    }
    state->Apply(); state->Release();
}
void slab(std::vector<Pixel> &pixels,float x,float y,float w,float h,D3DCOLOR color)
{
    quad(pixels,{x,y},{x+w,y},{x+w,y+h},{x,y+h},color);
}
// The surface chart and the floor chart project differently. Remember just
// the visible full-map silhouette, in the pixels used for this frame.
struct GraveTarget {
    struct Box {float left,top,right,bottom;};
    Box outline[3]{};
    RECT clip{};
    const Survey *sheet=nullptr;
    int x=0,y=0,z=0;
    unsigned epoch=0;
    unsigned long long shown=0;
    bool erase(Survey &s,unsigned traveler,unsigned long long now,float px,float py) {
        if(sheet!=&s || epoch!=traveler || now-shown>=400 || !s.hasDeath ||
           x!=s.deathX || y!=s.deathY || z!=s.deathZ ||
           px<clip.left || py<clip.top || px>=clip.right || py>=clip.bottom)return false;
        for(const auto &r:outline)if(px>=r.left && px<r.right && py>=r.top && py<r.bottom) {
            // Leave fallMarked latched until revival, just as for a visible
            // grave. An update while still dead must not replace this mark.
            s.hasDeath=false;s.graveArmed=true;s.deathX=s.deathY=s.deathZ=0;
            ++s.revision;
            sheet=nullptr;
            return true;
        }
        return false;
    }
};
GraveTarget graveTarget;
// 2.2.9 (the player: the death marker is hard to see and does not read as one): a red-tinted
// gravestone with a dark cross on a black outline, about 2.3 times the old 8 x 11 pixels,
// that swells and brightens gently once every 1.4 s. Pixel units: one size at every zoom.
void grave(std::vector<Pixel> &v,XY p,const RECT &clip,const Survey *sheet,unsigned epoch) {
    const float beat=.5f-.5f*std::cos(float(GetTickCount()%1400u)*(6.2831853f/1400.f));
    const float s=2.1f+.35f*beat;
    const float x=std::round(p.x),y=std::round(p.y);
    auto box=[&](float l,float t,float w,float h,D3DCOLOR c){slab(v,x+l*s,y+t*s,w*s,h*s,c);};
    auto lit=[&](int r,int g,int b){
        const float f=1.f+.22f*beat;
        return D3DCOLOR_XRGB((std::min)(255,int(r*f)),(std::min)(255,int(g*f)),(std::min)(255,int(b*f)));
    };
    const D3DCOLOR ink=D3DCOLOR_XRGB(8,6,8);
    if(sheet) {
        graveTarget.sheet=sheet;graveTarget.clip=clip;graveTarget.epoch=epoch;
        graveTarget.x=sheet->deathX;graveTarget.y=sheet->deathY;graveTarget.z=sheet->deathZ;
        graveTarget.shown=GetTickCount64();
    }
    auto outline=[&](int i,float l,float t,float w,float h) {
        box(l,t,w,h,ink);
        if(sheet)graveTarget.outline[i]={x+l*s,y+t*s,x+l*s+w*s,y+t*s+h*s};
    };
    outline(0,-4.6f,-12.6f,9.2f,13.6f);               // shaft
    outline(1,-3.6f,-13.6f,7.2f,1.2f);                // rounded head
    outline(2,-5.6f,-1.6f,11.2f,3.2f);                // plinth
    box(-3.6f,-11.6f,7.2f,11.6f,lit(184,72,66));      // red-tinted stone
    box(-2.6f,-12.6f,5.2f,1.2f,lit(184,72,66));
    box(-3.6f,-11.6f,1.2f,11.6f,lit(214,108,98));     // lit edge
    box(-4.6f,-.8f,9.2f,1.6f,lit(150,142,138));       // plinth
    box(-.8f,-10.4f,1.6f,7.6f,D3DCOLOR_XRGB(48,14,16)); // cross
    box(-2.6f,-8.8f,5.2f,1.6f,D3DCOLOR_XRGB(48,14,16));
}
}
void paintChartGround(GameController &g) {
    const float w=float(g.m_windowWidth),h=float(g.m_windowHeight);
    const RECT area={0,0,g.m_windowWidth,g.m_windowHeight};
    std::vector<Pixel> pixels;
    const D3DCOLOR top=D3DCOLOR_XRGB(60,82,104),bottom=D3DCOLOR_XRGB(47,66,84);
    pixels={{0,0,0,1,top},{w,0,0,1,top},{w,h,0,1,bottom},
            {0,0,0,1,top},{w,h,0,1,bottom},{0,h,0,1,bottom}};
    draw(g,pixels,area);
}
void markDeath(GameController &g) {
    if(!g.m_player || !g.m_player->m_playerData) return;
    auto &s=g.m_player->m_playerData->atlas[worldKey(g)];
    const auto &p=g.m_player->m_entityData.position;
    recordFall(s,(int)p[0],(int)p[1],(int)p[2]);
}
bool eraseGrave(GameController &g,float px,float py) {
    if(!g.m_mapOpen || !graveTarget.sheet || !g.m_player || !g.m_player->m_playerData ||
       g.m_startScreen->isVisible() || g.m_waitNode->isVisible() || g.m_systemPanel->isVisible() ||
       g.m_optionsPanel->isVisible())return false;
    auto &atlas=g.m_player->m_playerData->atlas;
    const auto it=atlas.find(worldKey(g));
    return it!=atlas.end() && graveTarget.erase(it->second,g.m_travelerEpoch.load(),GetTickCount64(),px,py);
}
void markWay(GameController &g,int x,int y,int z) {
    if(!g.m_player || !g.m_player->m_playerData) return;
    auto &s=g.m_player->m_playerData->atlas[worldKey(g)];
    s.tiles[{x&~1,y&~1,z}]=StairMark;
    ++s.revision;
}
namespace {
bool pencilAvailable(GameController &g) {
    return g.m_mapOpen && !g.m_worldMap.m_canTeleport && !g.m_ringMenuOpen && !controls::editing() &&
        !g.m_drawPlayerOnly && g.m_gameScreen->isVisible() && !g.m_startScreen->isVisible() &&
        !g.m_systemPanel->isVisible() && !g.m_optionsPanel->isVisible() && !g.m_inventoryNode->isVisible() &&
        !g.m_waitNode->isVisible() && !(g.m_chatWidget && g.m_chatWidget->m_typeboxActive) &&
        g.m_player->m_entityData.hp>0 && !downed::holds(*g.m_player);
}
double standingFeet(const Creature &c) {
    return double(c.m_entityData.position[2])-c.m_entityData.appearance.size[2]*.5;
}
}
// Render-thread observations of the last completed chart, including the
// result of height culling. No second exploration pass in diagnostics.
namespace { int chartKind=0; size_t chartKnown=0,chartPainted=0; }
void chartObservation(int &kind,size_t &known,size_t &painted) {
    kind=chartKind;known=chartKnown;painted=chartPainted;
}
bool updateMap(GameController &g)
{
    graveTarget.sheet=nullptr; // Re-arm only when a full map draws this grave again.
    chartKind=0;chartKnown=chartPainted=0;
    const bool pencilPressed=controls::takeMapPencil();
    // An arch or a hole in a roof is part of the same walk. Keep this
    // chart even for the frame in which the next district is streaming.
    const bool campaign=g.m_player && (vigil::inside(g.m_world,g.m_player->m_entityData.position));
    if(!g.m_player || !g.m_player->m_playerData || !g.m_world.m_localPlayer ||
       (g.m_world.getName().empty() && !g.m_connected)) return campaign;
    const auto &p=g.m_player->m_entityData.position;
    int x=(int)p[0],y=(int)p[1],z=int(std::floor(p[2].raw/65536.));
    const auto key=worldKey(g);
    auto &actor=*g.m_player;
    const auto phase=legacy::phase(actor);
    if(!downed::holds(actor) && phase!=legacy::Wounded && phase!=legacy::Retired){
        if(actor.m_entityData.hp<=0.f) {
            if((phase==legacy::Regular || phase==legacy::Dead) &&
               (downed::state(actor)==downed::Out || !downed::wouldDown(g.m_world,actor)))markDeath(g);
        } else {
            auto grave=actor.m_playerData->atlas.find(key);
            if(grave!=actor.m_playerData->atlas.end())revisitGrave(grave->second,double(p[0]),double(p[1]),double(p[2]));
        }
    }
    if(!campaign && !underRoof(g.m_world,x,y,z)) {trail.available=false;trail.sampled=0;return false;}
    const unsigned sample=GetTickCount();
    if(campaign) {
        trail.available=false;
    } else if(!trail.sampled || unsigned(sample-trail.sampled)>=800 || trail.realm!=key || std::abs(x-trail.lastX)>24 || std::abs(y-trail.lastY)>24 || std::abs(z-trail.lastZ)>14) {
        trail.sampled=sample;trail.realm=key;trail.lastX=x;trail.lastY=y;trail.lastZ=z;
        trail.available=town_depths::journeyWay(g.m_world,p,trail.way);
    }
    // 2.2.8: one interleaved quarter of a 32-block reveal every 90 ms (a full sweep per
    // 360 ms), and a sighting of the floor's keeper once a second.
    static DWORD next=0,nextSighting=0;
    static int pass=0;
    DWORD now=GetTickCount();
    auto &survey=actor.m_playerData->atlas[key];
    if(campaign && (!trail.sampled || trail.realm!=key || std::abs(x-trail.lastX)>20 ||
                   std::abs(y-trail.lastY)>20 || std::abs(z-trail.lastZ)>14) && g.m_world.zone(x/256,y/256)) {
        // Seed the immediate sight circle on arrival. Distant columns
        // still require the usual four interleaved line-of-sight passes.
        recordVisible(g.m_world,survey,x,y,z,-1);
        trail.realm=key;trail.lastX=x;trail.lastY=y;trail.lastZ=z;
        trail.sampled=sample;
    }
    Survey::Tile standing;
    // 2.2.223 (no option card): the pencil draws the arrow the way the traveler faces, turns the floor's
    // arrow that way, or rubs it out when it already points there. A full page takes no new arrow.
    if(pencilPressed && pencilAvailable(g) && pencilFooting(g.m_world,x,y,standingFeet(actor),standing) &&
       pencil(survey,standing,compassBearing(actor.m_entityData.rotation[2]))!=PencilResult::Full)
        ++survey.revision;
    if(static_cast<LONG>(now-next)>=0 || next==0) {
        // 2.2.225 (the player: the dungeon minimap revealed too much at once): back to the sight sweep alone, the
        // 32-block line-of-sight reveal round the traveler; 2.2.222's whole 32-block cells out to 128 are gone.
        recordVisible(g.m_world,survey,x,y,z,pass);
        pass=(pass+1)&3;
        next=now+90;
    }
    if(!campaign && (static_cast<LONG>(now-nextSighting)>=0 || nextSighting==0)) {
        nextSighting=now+1000;
        for(const auto &entry:g.m_world.m_creatures) {
            const Creature *c=entry.second;
            if(!c || c==g.m_player || c->m_entityData.hp<=0.f ||
               !town_depths::townSentinel(c->m_entityData.questZone[2])) continue;
            const auto &at=c->m_entityData.position;
            const int cx=(int)at[0],cy=(int)at[1],cz=int(std::floor(at[2].raw/65536.));
            if(std::abs(cx-x)>48 || std::abs(cy-y)>48 || std::abs(cz-z)>24) continue;
            recordSighting(g.m_world,survey,x,y,z,cx,cy,cz-1,KeeperMark);
        }
    }
    return true;
}
namespace {
D3DCOLOR shaded(int r,int g,int b,float f) {
    auto c=[f](int v){return (std::min)(255,(std::max)(0,int(v*f+.5f)));};
    return D3DCOLOR_XRGB(c(r),c(g),c(b));
}
// The tiles near the view, copied out of the survey's map when it changes or the view moves
// far, so a frame walks one flat array instead of the sparse map.
// 2.2.17 (the player: the underground map has gaps where the ground's height changes): each tile also
// carries how far each of its four sides falls to the next charted ground beside it (+x, +y, -x,
// -y), found once when the cache is built. The chart draws those sides as walls, as the surface
// map's zone models are solid columns, so steps, ledges and stairs close up.
// 2.2.225 (the player: draw the dungeon's walls on its map along the edges of explored floor, so a dead end reads as a
// wall): rock, a bit per side (+x, +y, -x, -y) whose next column is solid rock where the traveler would stand,
// read from the loaded world when the cache is built. Such a side stands up as a low wall of dark rock; a side
// with nothing charted beside it and no rock there (ground not yet seen) keeps the short skirt.
struct ChartTile { int x,y,z; unsigned char code; unsigned char drop[4]; D3DCOLOR pigment=0; unsigned char rock=0; };
constexpr int SideX[4]={2,0,-2,0},SideY[4]={0,2,0,-2};
constexpr int SkirtDepth=3;   // a side with no charted ground beside it (rock, the unexplored)
constexpr int WallReach=40;   // ground further above or below than this is another level
// 2.2.11 (the player: the dungeon map is "stuck at a fixed angle, only zoom and rotate"): the big cave
// chart is drawn through the overworld map's own camera (WorldMap::render): a 45 degree
// perspective, the view 300 out, tilted by min(-camera pitch, -110) and turned by -camera yaw,
// centred on the traveler plus the dragged m_mapOffset. So the camera drag tilts and turns it, the
// middle-drag pans it and the wheel zooms it exactly as on the surface. The zoom keeps the cave
// chart's own scale (m_mapZoom * 4 pixels a block at the centre, 1.25..10).
// 2.2.17: the small chart uses the same camera as the surface minimap (tilted 120, turned with the
// camera, centred 240 in from the right edge and 170 down, WorldMap::miniView's size).
struct ChartView {
    plasma::Matrix<float> view,projection;
    double cx=0,cy=0,cz=0;
    float w=1,h=1;
    // A block point to the window; false behind the eye. depth is the view distance.
    bool at(double bx,double by,double bz,XY &out,float *depth=nullptr) const {
        const plasma::Vector<3,float> v=view*plasma::Vector<3,float>(float(bx-cx),float(by-cy),float(bz-cz));
        if(v[2]<=1.f) return false;
        const plasma::Vector<3,float> s=projection*v;
        out={(s[0]+1.f)*w*.5f,(1.f-s[1])*h*.5f};
        if(depth)*depth=v[2];
        return true;
    }
    // Whether a wall at block point (bx,by,bz) whose face looks along (nx,ny) turns toward the eye.
    bool facing(double bx,double by,double bz,float nx,float ny) const {
        const plasma::Vector<3,float> a=view*plasma::Vector<3,float>(float(bx-cx),float(by-cy),float(bz-cz));
        const plasma::Vector<3,float> b=view*plasma::Vector<3,float>(float(bx-cx)+nx,float(by-cy)+ny,float(bz-cz));
        return (b[0]-a[0])*a[0]+(b[1]-a[1])*a[1]+(b[2]-a[2])*a[2]<0.f;
    }
};
const float ChartFocal=1.0f/std::tan(0.39269909f);
// The render zoom (WorldMap::render's) that gives pixelsPerBlock at the view's centre: at the
// view's 300 a block of offset spans 0.125 * zoom * focal * h/2 / 300 pixels.
float zoomForPixels(float pixelsPerBlock,float h) { return pixelsPerBlock/(0.125f*ChartFocal*h*.5f/300.f); }
// (px, py): the chart's centre in window pixels from the top left; panned adds m_mapOffset.
ChartView chartView(GameController &g,float zoom,float tilt,float px,float py,bool panned)
{
    ChartView c;
    c.w=float(g.m_windowWidth);c.h=float((std::max)(1,g.m_windowHeight));
    // WorldMap::render's projection, placed as render places it.
    plasma::Matrix<float> projection;
    for(int i=0;i<16;++i) projection.m_elements[i]=0.f;
    projection.m_elements[0]=-(ChartFocal/(c.w/c.h));
    projection.m_elements[5]=ChartFocal;
    projection.m_elements[10]=1.0001f;
    projection.m_elements[11]=1.0f;
    projection.m_elements[14]=-0.10001f;
    plasma::Matrix<float> placement;
    placement.identity();
    placement.translate((px-c.w*.5f)/c.w*2.f,(c.h*.5f-py)/c.h*2.f,-0.1f);
    c.projection=placement*projection;
    c.view.identity();
    c.view.translate(0.0f,0.0f,300.0f);
    c.view.scale(zoom,zoom,zoom);
    c.view.rotateZ(0.0f);
    c.view.rotateX(tilt);
    c.view.rotateZ(-g.m_cameraRotation[2]);
    c.view.scale(0.125f,0.125f,0.125f);
    const auto &p=g.m_player->m_entityData.position;
    c.cx=double(p[0].raw)/65536.+(panned?g.m_mapOffset[0]:0.f);
    c.cy=double(p[1].raw)/65536.+(panned?g.m_mapOffset[1]:0.f);
    c.cz=double(p[2].raw)/65536.+(panned?g.m_mapOffset[2]:0.f);
    return c;
}
// The small chart uses the surface minimap's fixed half size over
// the cave's own reach (72 blocks round the traveler at zoom 1, narrowing a little as it zooms in
// like the surface's; zoomed out below 0.35 the floor around, 220 to 400 blocks, no dots).
struct SmallChart { float zoom,reach; bool distant; };
SmallChart smallChart(float mapZoom)
{
    const WorldMap::MiniView mini=WorldMap::miniView(mapZoom);
    const float z=(std::clamp)(mapZoom,0.01f,10.f);
    SmallChart c;
    c.distant=mini.distant;
    // Patch 756 (the player: zoomed in, the minimap should look closer in, not only bigger): past the
    // default zoom the cave's reach narrows as the surface's does (zoom^-0.75; 36 blocks at the
    // cave chart's last step, 2.5).
    c.reach=c.distant ? (std::clamp)(220.f*std::sqrt(0.35f/z),220.f,400.f)
                      : z<=1.f ? 72.f*std::pow(z,-0.2f) : 72.f*std::pow(z,-0.75f);
    c.zoom=8.f*mini.extent/c.reach;
    return c;
}
D3DCOLOR dimmed(D3DCOLOR c,float f) {
    auto k=[f](unsigned v){return (std::min)(255,int(float(v)*f+.5f));};
    return D3DCOLOR_XRGB(k((c>>16)&255),k((c>>8)&255),k(c&255));
}
struct ChartCache {
    const Survey *survey=nullptr;
    std::pair<int,std::string> realm;
    unsigned revision=0;
    int x=0,y=0,z=0,radius=0;
    DWORD built=0;
    bool growthReady=false;
    std::vector<ChartTile> tiles;
};
// Each tile's four side drops (ChartTile): the charted ground in the next column whose height is
// nearest; none within WallReach is a short skirt, higher ground none (it draws its own wall).
void findDrops(std::vector<ChartTile> &tiles)
{
    // The survey's map is ordered by (x, y, z), so a column's tiles lie together.
    std::unordered_map<long long,std::pair<unsigned,unsigned>> columns;
    columns.reserve(tiles.size());
    auto key=[](int x,int y){return (static_cast<long long>(x)<<32)^static_cast<long long>(static_cast<unsigned>(y));};
    for(unsigned i=0;i<tiles.size();) {
        unsigned j=i;
        while(j<tiles.size() && tiles[j].x==tiles[i].x && tiles[j].y==tiles[i].y) ++j;
        columns[key(tiles[i].x,tiles[i].y)]={i,j};
        i=j;
    }
    for(auto &t:tiles) for(int d=0;d<4;++d) {
        int nearest=INT_MAX;
        auto c=columns.find(key(t.x+SideX[d],t.y+SideY[d]));
        if(c!=columns.end())
            for(unsigned k=c->second.first;k<c->second.second;++k) {
                const int dz=tiles[k].z-t.z;
                if(std::abs(dz)<std::abs(nearest)) nearest=dz;
            }
        if(nearest==INT_MAX || std::abs(nearest)>WallReach) t.drop[d]=SkirtDepth;
        else t.drop[d]=static_cast<unsigned char>(nearest>=0?0:-nearest);
    }
}
// The traveler's head (and any creature signs) over the chart through WorldMap::render's own
// sign pass, as on the surface map and minimap.
void chartSigns(GameController &g,float zoom,float tilt,float px,float py,bool large,float reach)
{
    g.m_device->Clear(0,0,D3DCLEAR_ZBUFFER,0,1.0f,0);
    plasma::Vector<3,Fixed> centre=g.m_player->m_entityData.position;
    if(large) centre=centre+plasma::Vector<3,Fixed>(g.m_mapOffset);
    g.m_worldMap.render(centre,int(px),g.m_windowHeight-int(py),g.m_windowWidth,g.m_windowHeight,
                        plasma::Vector<3,float>(tilt,0.0f,-g.m_cameraRotation[2]),zoom,g.m_frameMilliseconds,
                        large?1:0,large,large?0.f:reach,false);
    // The interface's portrait light and plain material again, for what is drawn after the chart.
    g.m_shader->setMaterialColor(plasma::Vector<4,float>(1.0f,1.0f,1.0f,1.0f));
    g.m_shader->setLight(plasma::Vector<4,float>(1.0f,1.0f,1.0f,1.0f),plasma::Vector<4,float>(0.2f,0.3f,0.4f,1.0f),
                         plasma::Vector<3,float>(0.0f,0.5f,-1.0f).normalized(),plasma::Vector<4,float>(0.4f,0.4f,0.4f,1.0f));
}
}
void paintMap(GameController &g,bool large)
{
    if(!g.m_player || !g.m_player->m_playerData || !g.m_world.m_localPlayer) return;
    const bool campaign=g.m_player && (vigil::inside(g.m_world,g.m_player->m_entityData.position));
    auto &maps=g.m_player->m_playerData->atlas;
    const auto realm=worldKey(g);
    auto it=maps.find(realm);
    if(it==maps.end()) return;
    auto &s=it->second;
    const auto &p=g.m_player->m_entityData.position;
    // 2.2.17 (the player: the underground map should work exactly like the overworld map, and the
    // underground minimap look like the overworld minimap, not a faded circle): both charts are
    // drawn through the surface map's camera. The big one is as 2.2.11 made it; the small one
    // stands where the surface minimap stands, at the same fixed size (smallChart), turned
    // and tilted the same, a solid floating piece of charted ground (no fade, no panel), with the
    // traveler's head over it as on the surface.
    const SmallChart chart=smallChart(g.m_mapZoom); // patch 722: follows the big map's zoom again
    const bool farChart=!large && chart.distant;
    const float pixels=(std::clamp)(g.m_mapZoom*4.f,1.25f,10.f);
    // Patch 722: the small chart stands where the surface minimap stands, uncut (as before patch 487).
    const float zoom=large ? zoomForPixels(pixels,float((std::max)(1,g.m_windowHeight))) : chart.zoom;
    const float tilt=large ? (std::min)(-g.m_cameraRotation[0],-110.0f) : -120.0f;
    const float px=large ? g.m_windowWidth*.5f : float(g.m_windowWidth-240);
    const float py=large ? g.m_windowHeight*.5f : 170.f;
    int ox=large?(int)g.m_mapOffset[0]:0,oy=large?(int)g.m_mapOffset[1]:0;
    struct { int x,y,z; } pen{(int)p[0]+ox,(int)p[1]+oy,(int)p[2]};
    RECT clip=large?RECT{16,28,g.m_windowWidth-16,g.m_windowHeight-38}:RECT{0,0,g.m_windowWidth,g.m_windowHeight};
    // The big map tilts, so it reaches further into the distance; the small one is a disc of reach.
    const int radius=large?int(float((std::max)(g.m_windowWidth,g.m_windowHeight))*1.6f/pixels)+16:int(chart.reach)+2;
    const ChartView view=chartView(g,zoom,tilt,px,py,large);
    // The big map: unexplored rock is a dark, slightly see-through ground; only charted floor
    // is drawn on it, within this floor's height band (the overworld and other floors stay out).
    if(large) {
        std::vector<Pixel> back;
        const float l=float(clip.left),t=float(clip.top),r=float(clip.right),b=float(clip.bottom);
        const D3DCOLOR edge=D3DCOLOR_ARGB(200,58,52,44),fill=D3DCOLOR_ARGB(185,13,14,19);
        slab(back,l,t,r-l,b-t,edge);
        slab(back,l+1,t+1,r-l-2,b-t-2,fill);
        draw(g,back,clip,true);
    }
    static ChartCache cache[2];
    auto &cached=cache[large?1:0];
    const int margin=48;
    const DWORD tick=GetTickCount();
    // New tiles are taken in at most four times a second; a move or zoom rebuilds at once.
    if(cached.survey!=&s || cached.realm!=realm || (!cached.growthReady && tick-cached.built>=1000) || (cached.revision!=s.revision && tick-cached.built>=250) || cached.radius<radius+margin/2 ||
       std::abs(cached.x-pen.x)>margin/2 || std::abs(cached.y-pen.y)>margin/2 || std::abs(cached.z-pen.z)>(campaign?2:6)) {
        cached.realm=realm;
        cached.survey=&s;cached.revision=s.revision;cached.built=tick;cached.x=pen.x;cached.y=pen.y;cached.z=pen.z;
        cached.radius=radius+margin;cached.tiles.clear();
        const int reach=cached.radius;
        Survey ground;
        for(auto t=s.tiles.lower_bound({pen.x-reach,INT_MIN,INT_MIN});t!=s.tiles.end();++t) {
            auto [x,y,z]=t->first;
            if(x>pen.x+reach) break;
            if(abs(y-pen.y)>reach || abs(z-pen.z)>46) continue;
            if(campaign) {
                // A bridge and its underpass can both be known. Keep
                // the floor closest to the traveler in each column.
                if(z>pen.z+28) continue;
                if(!ground.tiles.empty()) {
                    auto prev=std::prev(ground.tiles.end());
                    auto [ax,ay,az]=prev->first;
                    if(ax==x && ay==y) {
                        if(abs(az+2-pen.z)<=abs(z+2-pen.z))continue;
                        ground.tiles.erase(prev);
                    }
                }
            }
            ground.tiles.emplace_hint(ground.tiles.end(),t->first,t->second);
        }
        std::vector<ChartBough> foliage;
        cached.growthReady=campaign || town_depths::chartCanopies(g.m_world,p,s,pen.x,pen.y,reach,ground,foliage);
        for(const auto &[point,code]:ground.tiles) {
            const auto [x,y,z]=point;
            cached.tiles.push_back({x,y,z,code,{0,0,0,0}});
        }
        findDrops(cached.tiles);
        for(auto &t:cached.tiles) for(int d=0;d<4;++d) {
            if(t.drop[d]!=SkirtDepth) continue;
            // The two columns just past this side of the 2x2 tile, at the traveler's chest over its ground.
            const int ax=d==0?t.x+2:d==2?t.x-1:t.x, ay=d==1?t.y+2:d==3?t.y-1:t.y;
            const int bx=d==1||d==3?ax+1:ax, by=d==0||d==2?ay+1:ay;
            if(g.m_world.getBlock(ax,ay,t.z+2,nullptr).isSolid() || g.m_world.getBlock(bx,by,t.z+2,nullptr).isSolid())
                t.rock|=static_cast<unsigned char>(1u<<d);
        }
        for(const auto &b:foliage) {
            const auto depth=static_cast<unsigned char>((std::min)(255,b.top-b.low+1));
            cached.tiles.push_back({b.x,b.y,b.top,0,{depth,depth,depth,depth},0xff000000u|b.rgb});
        }
    }
    std::vector<Pixel> pixelsOut,marks;
    pixelsOut.reserve(cached.tiles.size()*9);
    // Drawn far to near, so raised ground and walls in front cover what lies behind them.
    std::vector<std::pair<float,const ChartTile*>> order;
    order.reserve(cached.tiles.size());
    const float reachSq=chart.reach*chart.reach;
    for(const auto &t:cached.tiles) {
        if(abs(t.x-pen.x)>radius || abs(t.y-pen.y)>radius || abs(t.z-pen.z)>40) continue;
        if(!large) {
            const float dx=float(t.x+1-pen.x),dy=float(t.y+1-pen.y);
            if(dx*dx+dy*dy>reachSq) continue;
        }
        float depth=0.f;
        XY at;
        if(!view.at(t.x+1,t.y+1,t.z+1,at,&depth)) continue;
        order.push_back({depth,&t});
    }
    std::sort(order.begin(),order.end(),[](const auto &a,const auto &b){return a.first>b.first;});
    chartKind=large?2:1;chartKnown=s.tiles.size();chartPainted=order.size();
    // Side shades by the face's direction (+x, +y, -x, -y), lit from the south-west as the
    // surface map's models read.
    const float sideShade[4]={.70f,.58f,.80f,.88f};
    for(const auto &entry:order) {
        const ChartTile &t=*entry.second;
        const int x=t.x,y=t.y,z=t.z;
        // Higher ground is lighter, lower darker; tiles far above or below the
        // traveler's footing fade toward the unexplored rock.
        const int dz=z-pen.z;
        float f=(std::clamp)(1.f+dz*.022f,.62f,1.28f);
        if(abs(dz)>18) f*=(std::max)(.35f,1.f-(abs(dz)-18)*.03f);
        D3DCOLOR color;
        const unsigned char v=t.code;
        if(t.pigment)color=t.pigment;
        else if(v==BlueWater) color=shaded(58,104,196,f);
        else if(v==OrangeLava) color=D3DCOLOR_XRGB(249,91,29);
        else if(paletteTile(v)) {
            int r,gr,bl;paletteRgb(v-PaletteFirst,r,gr,bl);
            color=shaded(r,gr,bl,f*1.08f);
        } else if(litTile(v)) {
            const int k=v-LitFirst;
            auto level=[](int q){return q==0?96:q==1?176:255;};
            color=D3DCOLOR_XRGB(level(k/9),level(k/3%3),level(k%3));
        } else if(v==StairMark) color=shaded(196,170,124,f); // a tread: the walls make it a step
        else if(v==KeeperMark) color=shaded(120,108,96,f);
        else {
            const int gray=std::clamp(125+dz*2,60,188);
            color=D3DCOLOR_XRGB(gray,gray-1,gray+9);
        }
        // A tile lies on its ground's top face (z + 1), as the surface map's models do.
        const int face=z+1;
        XY a,b,c,d,m;
        if(!view.at(x,y,face,a) || !view.at(x+2,y,face,b) || !view.at(x+2,y+2,face,c) || !view.at(x,y+2,face,d) ||
           !view.at(x+1,y+1,face,m)) continue;
        // The sides first (they hang below the top), each only where it turns toward the eye.
        for(int side=0;side<4;++side) {
            const int drop=t.drop[side];
            if(!drop) continue;
            // The side's edge on the top face, from (ex0, ey0) to (ex1, ey1).
            const int ex0=side==0?x+2:x, ey0=side==1?y+2:y;
            const int ex1=side==2?x:x+2, ey1=side==3?y:y+2;
            const float nx=float(SideX[side]/2),ny=float(SideY[side]/2);
            if(!view.facing((ex0+ex1)*.5,(ey0+ey1)*.5,face-drop*.5,nx,ny)) continue;
            XY ta,tb,bb,ba;
            if(!view.at(ex0,ey0,face,ta) || !view.at(ex1,ey1,face,tb) ||
               !view.at(ex1,ey1,face-drop,bb) || !view.at(ex0,ey0,face-drop,ba)) continue;
            quad(pixelsOut,ta,tb,bb,ba,dimmed(color,sideShade[side]));
        }
        quad(pixelsOut,a,b,c,d,color);
        // The rock beside a tile's open sides: a wall three blocks high on the tile's edge, its inner or outer face
        // (whichever turns toward the eye) and a lighter cap, so the chamber's outline and its dead ends read.
        if(t.rock && !t.pigment) for(int side=0;side<4;++side) {
            if(!(t.rock&(1u<<side))) continue;
            constexpr int Rise=3;
            const int ex0=side==0?x+2:x, ey0=side==1?y+2:y;
            const int ex1=side==2?x:x+2, ey1=side==3?y:y+2;
            const float nx=float(SideX[side]/2),ny=float(SideY[side]/2);
            const double in=.45;   // the wall's thickness, inside the tile's edge
            const double ix0=ex0-nx*in,iy0=ey0-ny*in,ix1=ex1-nx*in,iy1=ey1-ny*in;
            const D3DCOLOR rock=shaded(64,58,52,(std::max)(.7f,f)),top=shaded(104,96,86,(std::max)(.7f,f));
            XY p0,p1,q0,q1,r0,r1;
            const bool outer=view.facing((ex0+ex1)*.5,(ey0+ey1)*.5,face+Rise*.5,nx,ny);
            const double fx0=outer?ex0:ix0,fy0=outer?ey0:iy0,fx1=outer?ex1:ix1,fy1=outer?ey1:iy1;
            if(view.at(fx0,fy0,face,p0) && view.at(fx1,fy1,face,p1) && view.at(fx1,fy1,face+Rise,q1) && view.at(fx0,fy0,face+Rise,q0))
                quad(pixelsOut,p0,p1,q1,q0,dimmed(rock,sideShade[outer?side:(side+2)&3]));
            if(view.at(ex0,ey0,face+Rise,q0) && view.at(ex1,ey1,face+Rise,q1) && view.at(ix1,iy1,face+Rise,r1) && view.at(ix0,iy0,face+Rise,r0))
                quad(pixelsOut,q0,q1,r1,r0,top);
        }
        if(!farChart && v==KeeperMark) {
            const float mx=std::round(m.x),my=std::round(m.y);
            quad(marks,{mx,my-6},{mx+6,my},{mx,my+6},{mx-6,my},D3DCOLOR_XRGB(30,8,8));
            quad(marks,{mx,my-4},{mx+4,my},{mx,my+4},{mx-4,my},D3DCOLOR_XRGB(222,52,44));
        }
    }
    pixelsOut.insert(pixelsOut.end(),marks.begin(),marks.end());
    const int floor=int(std::floor(standingFeet(*g.m_player)+.2))-1;
    for(auto mark=s.arrows.lower_bound({pen.x-radius,INT_MIN,INT_MIN});mark!=s.arrows.end();++mark){
        const auto [x,y,z]=mark->first;
        if(x>pen.x+radius)break;
        const int dx=x-pen.x,dy=y-pen.y;
        if(std::abs(z-floor)>1 || std::abs(dy)>radius || (!large && double(dx)*dx+double(dy)*dy>reachSq))continue;
        XY mid,along;
        const double angle=mark->second*.7853981633974483;
        if(!view.at(x+1.,y+1.,z+1.1,mid) ||
           !view.at(x+1.-std::sin(angle)*2.,y+1.+std::cos(angle)*2.,z+1.1,along))continue;
        const float length=std::hypot(along.x-mid.x,along.y-mid.y);
        if(length<.001f)continue;
        const float ux=(along.x-mid.x)/length,uy=(along.y-mid.y)/length,scale=large?1.f:.72f;
        auto point=[&](float forward,float right){return XY{mid.x+scale*(forward*ux-right*uy),mid.y+scale*(forward*uy+right*ux)};};
        auto arrow=[&](float edge,D3DCOLOR ink){
            quad(pixelsOut,point(-5-edge,-1-edge),point(1,-1-edge),point(1,1+edge),point(-5-edge,1+edge),ink);
            auto tip=point(7+edge,0);
            quad(pixelsOut,point(0,-4-edge),tip,point(0,4+edge),point(0,0),ink);
        };
        arrow(1.3f,D3DCOLOR_XRGB(40,34,31));arrow(0.f,D3DCOLOR_XRGB(236,222,184));
    }
    if(large && trail.available) {
        const auto &goal=trail.way.target;
        XY dot;
        if(view.at(double(goal[0]),double(goal[1]),double(goal[2])+2.,dot)) {
            const float ix=std::round(dot.x),iy=std::round(dot.y);
            const D3DCOLOR ink=D3DCOLOR_XRGB(47,33,22);
            // Trail lantern, keeper, and open vault share the chart's physical destination.
            const auto fill=trail.way.cleared?D3DCOLOR_XRGB(105,216,184):
                trail.way.step>=trail.way.count?D3DCOLOR_XRGB(245,118,73):D3DCOLOR_XRGB(255,195,77);
            slab(pixelsOut,ix-3,iy-9,6,3,ink);slab(pixelsOut,ix-5,iy-6,10,8,ink);
            slab(pixelsOut,ix-3,iy-5,6,5,fill);slab(pixelsOut,ix-1,iy-4,2,3,D3DCOLOR_XRGB(255,243,196));
        }
    }
    XY tomb;
    const float tdx=float(s.deathX-pen.x),tdy=float(s.deathY-pen.y);
    if(s.hasDeath && abs(s.deathZ-pen.z)<50 && (large || tdx*tdx+tdy*tdy<=reachSq) &&
       view.at(s.deathX,s.deathY,s.deathZ,tomb))
        grave(pixelsOut,tomb,clip,large?&s:nullptr,g.m_travelerEpoch.load());
    draw(g,pixelsOut,clip,false);
    chartSigns(g,large?zoom:chart.zoom,tilt,px,py,large,chart.reach);
    if(large) {
        // The title on a crimson ribbon, lettered with Alpha's stroke pass
        // under the fill so it reads over any rock below.
        const float cream[]={1,.93f,.74f,1},black[]={0,0,0,.9f},clear[]={0,0,0,0};
        auto *fonts=g.m_engine->getFontEngine();
        std::wstring title=L"Underground map";
        if(campaign) {
            const int site=g.m_world.m_vigil?vigil::district(int(p[0])/256,int(p[1])/256):-1;
            if(unsigned(site)<vigil::Count) {
                const std::string name=vigil::sites[site].name;
                title.assign(name.begin(),name.end());
            } else title=L"Map";
        }
        if(trail.available) {
            const auto &way=trail.way;
            title=way.cleared?(way.last?L"Open vault":L"Open vault and stair"):
                way.step>=way.count?L"Keeper's hollow":
                L"Following the trail lanterns"; // 2.2.222: no "3 / 7" tally on the map's title
        }
        float width=150.f;
        if(auto *font=fonts->getFont(L"resource1.dat")) {
            plasma::Matrix<float> identity;identity.identity();
            plasma::Vector<2,float> lo,hi;
            font->measure(title,identity,14.f,0.f,0.f,0.f,-1.f,lo,hi,0,true,-1,false);
            width=(std::max)(40.f,hi[0]-(std::min)(0.f,lo[0]));
        }
        Survey::Tile at;
        if(g.m_player->m_playerData && pencilAvailable(g) && pencilFooting(g.m_world,int(p[0]),int(p[1]),standingFeet(*g.m_player),at)) {
            const auto &atlas=g.m_player->m_playerData->atlas;
            const auto sheet=atlas.find(worldKey(g));
            const int facing=compassBearing(g.m_player->m_entityData.rotation[2]);
            const wchar_t *verb=L"Mark map";
            if(sheet!=atlas.end()) {
                const auto mark=sheet->second.arrows.find(at);
                if(mark!=sheet->second.arrows.end() && int(mark->second)==facing)verb=L"Erase mark";
                else if(mark==sheet->second.arrows.end() && sheet->second.arrows.size()>=PencilLimit)verb=L"Page full";
            }
            const auto hint=controls::interactionPrompt("pencil",verb);
            fonts->renderText(L"resource1.dat",hint,0,0,40,54,12,3,clear,black,clear,0,-1,true);
            fonts->renderText(L"resource1.dat",hint,0,0,40,54,12,0,cream,clear,clear,0,-1,true);
        }
        frame::ribbon(30.f,14.f,width+24.f,25.f);
        frame::flush(g.m_device);
        fonts->renderText(L"resource1.dat",title,0,0,42,32,14,3,clear,black,clear,0,-1,true);
        fonts->renderText(L"resource1.dat",title,0,0,42,32,14,0,cream,clear,clear,0,-1,true);
    }
}
void paintGrave(GameController &g,bool full)
{
    if(!g.m_player || !g.m_player->m_playerData) return;
    const auto &maps=g.m_player->m_playerData->atlas;
    auto it=maps.find(worldKey(g));
    if(it==maps.end() || !it->second.hasDeath) return;
    const Survey &s=it->second;
    const auto &p=g.m_player->m_entityData.position;
    plasma::Vector<3,float> offset(float(Fixed(s.deathX)-p[0]),float(Fixed(s.deathY)-p[1]),float(Fixed(s.deathZ+5)-p[2]));
    if(full) offset-=g.m_mapOffset;
    // The visible distance changes with the shared zoom.
    if(!full && g.m_world.m_livingGeography) {
        const float reach=WorldMap::miniView(g.m_mapZoom).reach;
        if(offset[0]*offset[0]+offset[1]*offset[1]>reach*reach) return;
    }
    auto view=g.m_worldMap.m_view*offset;
    if(view[2]<=0.f) return;
    auto screen=g.m_worldMap.m_projection*view;
    XY point{(screen[0]+1)*g.m_windowWidth*0.5f,(1-screen[1])*g.m_windowHeight*.5f};
    RECT clip=full || g.m_world.m_livingGeography ? RECT{0,0,g.m_windowWidth,g.m_windowHeight}:
                   RECT{(std::max)(0,g.m_windowWidth-321),12,g.m_windowWidth,320};
    if(point.x<clip.left || point.x>clip.right || point.y<clip.top || point.y>clip.bottom) return;
    std::vector<Pixel> v;
    grave(v,point,clip,full?&s:nullptr,g.m_travelerEpoch.load()); draw(g,v,clip);
}
}
}
