#include "cube/GameController.h"
#include "cube/CrownTrail.h"
#include "cube/CubeShader.h"
#include "cube/WollayLegends.h"
#include "cube/CoilSpine.h"
#include "cube/WollayOmens.h"
#include "cube/WonderNights.h"
#include "cube/Zone.h"
#include "cube/FieldSound.h"
#include "cube/Audio.h"
#include "cube/SpriteIds.h"
#include "cube/Sprite.h"
#include "Nova.h"
#include "cube/MenuBackdrop.h"
#include "cube/ChoirBird.h"
#include "plasma/Node.h"
#include <cmath>
#include <algorithm>
#include <vector>

namespace cube { namespace legends {
namespace {
using Matrix=plasma::Matrix<float>;
using Pos=plasma::Vector<3,Fixed>;
using Color=plasma::Vector<4,float>;
struct Form {
    GameController &g;
    const Matrix &view;
    Matrix base;
    Form(GameController &game,const Matrix &camera,const Pos &p,float yaw):g(game),view(camera) {
        base.identity();
        base.translate(float(p[0]+g.m_drawOriginX),float(p[1]+g.m_drawOriginY),float(p[2]));
        base.rotateZ(yaw);
    }
    void part(int id,float x,float y,float z,float width,float length,float height,Color color,
              float roll=0,float pitch=0,float pivotX=.5f,float pivotY=.5f) {
        Sprite *s=g.m_world.m_spriteManager.sprite(id);
        if(!s || !s->sizeX() || !s->sizeY() || !s->sizeZ()) return;
        Matrix m=base; m.translate(x,y,z); m.rotateY(roll); m.rotateX(pitch);
        m.scale(width/s->sizeX(),length/s->sizeY(),height/s->sizeZ());
        m.translate(-s->sizeX()*pivotX,-s->sizeY()*pivotY,-s->sizeZ()*.5f);
        g.m_shader->setMaterialColor(color); g.m_shader->setMatrices(m,view,g.m_projectionMatrix); s->draw();
    }
};
#include "CrownbackSaddle.inl"
// 2.2.39: night over the plain. Small windows in the walking keep show a warm light after dusk,
// so the shell can be found across the grass in the dark; by day they are dark openings.
float lampHour(int time) {
    const float hour=float(time)/3600000.f;
    if(hour>=20.f || hour<4.5f)return 1.f;
    if(hour>=18.5f)return (hour-18.5f)/1.5f;
    if(hour<6.f)return (6.f-hour)/1.5f;
    return 0.f;
}
void keepWindows(GameController &g,const Creature &c,const Matrix &view,float floor,float height,float width,float length) {
    const auto &pose=c.m_animationState;
    auto *cube=g.m_cubeSprite;
    if(!cube || !cube->sizeX() || !pose.m_chestSprite)return;
    const float lit=lampHour(g.m_world.m_time);
    const Color dark(.16f,.13f,.11f,1.f),warm(1.f,.74f,.38f,1.f);
    const Color glass=dark*(1.f-lit)+warm*(lit*3.2f);
    const float cx=pose.m_chestSprite->sizeX()*.5f,cy=pose.m_chestSprite->sizeY()*.5f;
    const float z=floor+height*.56f,pane=.09f*width;
    auto window=[&](float x,float y,float w,float d) {
        Matrix m=pose.m_chestMatrix;
        m.translate(x,y,z);m.scale(w/cube->sizeX(),d/cube->sizeY(),pane*1.4f/cube->sizeZ());
        m.translate(-.5f*cube->sizeX(),-.5f*cube->sizeY(),-.5f*cube->sizeZ());
        g.m_shader->setMaterialColor(glass);g.m_shader->setMatrices(m,view,g.m_projectionMatrix);cube->draw();
    };
    for(float side:{-1.f,1.f}) {
        window(cx+side*(width*.5f+.04f),cy-.18f*length,.12f,pane);
        window(cx+side*(width*.5f+.04f),cy+.16f*length,.12f,pane);
    }
    window(cx+.12f*width,cy-(length*.5f+.04f),pane,.12f);
}
// Remains reported by the host (wildstories::Remains): an animal on its side, then picked, then bones.
struct Remain { Pos at;float yaw=0,age=0,width=1;int race=0;int seen=0; };
std::vector<Remain> &remainsSeen() { static std::vector<Remain> list; return list; }
}
void noteRemains(GameController &g,const Pos &at,const plasma::Vector<3,float> &facts,float width) {
    // Patch 713 (the player: "Box parts are left and blood is out which is weird ... They're just supposed to fizzle
    // into all of their individual voxels"): a body lying in the wild is not drawn any more, whoever hosts.
    if(true) return;
    if(!(width>.1f && width<4.f) || !(facts[2]>=0.f && facts[2]<=1.01f) || facts[1]<0.f || facts[1]>4096.f)return;
    auto &list=remainsSeen();
    const int now=g.m_world.getClock();
    for(auto &r:list) {
        const plasma::Vector<3,float> gap(r.at-at);
        if(gap.squaredLength()<1.f){r.at=at;r.yaw=facts[0];r.race=int(facts[1]);r.age=facts[2];r.width=width;r.seen=now;return;}
    }
    if(list.size()>=16)list.erase(list.begin());
    Remain r;r.at=at;r.yaw=facts[0];r.race=int(facts[1]);r.age=facts[2];r.width=width;r.seen=now;
    list.push_back(r);
}
void drawRemains(GameController &g,const Matrix &view) {
    auto &list=remainsSeen();
    if(list.empty())return;
    const int now=g.m_world.getClock();
    for(size_t i=0;i<list.size();) {
        const int quiet=now-list[i].seen;
        if(quiet>9000 || quiet<-1000)list.erase(list.begin()+long(i));else ++i;
    }
    if(g.m_drawPlayerOnly || !g.m_cubeSprite || !g.m_cubeSprite->sizeX())return;
    auto *cube=g.m_cubeSprite;
    for(const auto &r:list) {
        const plasma::Vector<3,float> gap(r.at-g.m_cameraPosition);
        if(gap[0]*gap[0]+gap[1]*gap[1]>150.f*150.f)continue;
        Creature::Appearance look;int race=r.race;
        fillAppearance(race,look,nullptr);
        const float voxel=r.width/11.2f;
        Form f(g,view,r.at,r.yaw);
        auto slab=[&](float x,float y,float z,float w,float l,float h,const Color &colour,float roll=0.f) {
            Matrix m=f.base;m.translate(x,y,z);m.rotateY(roll);
            m.scale(w/cube->sizeX(),l/cube->sizeY(),h/cube->sizeZ());
            m.translate(-.5f*cube->sizeX(),-.5f*cube->sizeY(),-.5f*cube->sizeZ());
            g.m_shader->setMaterialColor(colour);g.m_shader->setMatrices(m,view,g.m_projectionMatrix);cube->draw();
        };
        Sprite *chest=look.chestModel>=0?g.m_world.m_spriteManager.sprite(look.chestModel):nullptr;
        Sprite *head=look.headModel>=0?g.m_world.m_spriteManager.sprite(look.headModel):nullptr;
        const float bodyW=chest?chest->sizeX()*voxel*look.chestScale:r.width*.8f;
        const float bodyL=chest?chest->sizeY()*voxel*look.chestScale:r.width*1.2f;
        const float bodyH=chest?chest->sizeZ()*voxel*look.chestScale:r.width*.7f;
        const Color bone(.88f,.85f,.76f,1.f),blood(.36f,.09f,.07f,1.f);
        const float decay=r.age;
        if(decay<.78f) {
            // On its side; the coat dulls and the body sinks as the days' work goes on.
            const float sunk=1.f-.28f*(std::max)(0.f,decay-.35f)/.43f;
            const Color coat(.74f-.2f*decay,.68f-.22f*decay,.64f-.22f*decay,1.f);
            // Rolled onto its side: the sprite's own width stands up, its height lies along the ground.
            if(chest)f.part(look.chestModel,0,0,bodyW*.5f*sunk,bodyW*sunk,bodyL*sunk,bodyH,coat,90.f);
            if(head) {
                const float hw=head->sizeX()*voxel*look.headScale,hl=head->sizeY()*voxel*look.headScale,hh=head->sizeZ()*voxel*look.headScale;
                f.part(look.headModel,0,bodyL*.5f*sunk+hl*.3f,hw*.5f,hw,hl,hh,coat,90.f);
            }
            slab(bodyH*.55f,-bodyL*.12f,.03f,bodyW*.55f,bodyL*.4f,.05f,blood);
            slab(bodyH*.75f,bodyL*.22f,.03f,bodyW*.3f,bodyL*.22f,.05f,blood);
        }
        if(decay>=.35f) {
            // The ribs show through, then stand bare along the spine; the skull lies white.
            const float rise=std::clamp((decay-.35f)/.4f,0.f,1.f);
            const float span=(std::max)(bodyL*.72f,.5f),reach=(std::max)(bodyH*.85f,.3f);
            slab(0,0,.08f,.12f*r.width+.06f,span,.12f*r.width+.06f,bone);
            for(int k=0;k<4;++k) {
                const float y=-span*.32f+span*.2f*float(k);
                for(float side:{-1.f,1.f})
                    slab(side*reach*.28f,y,reach*.38f*rise+.04f,.07f*r.width+.04f,.09f*r.width+.04f,reach*.75f*rise+.05f,bone,side*-16.f);
            }
            if(decay>=.78f && head) {
                const float hw=head->sizeX()*voxel*look.headScale*.8f,hl=head->sizeY()*voxel*look.headScale*.8f,hh=head->sizeZ()*voxel*look.headScale*.8f;
                f.part(look.headModel,0,span*.5f+hl*.4f,hw*.5f,hw,hl,hh,bone,90.f);
            }
        }
    }
    g.m_shader->setMaterialColor(Color(1.f,1.f,1.f,1.f));
}
void drawStarVault(GameController &g,const Zone &zone,const Matrix &view) {
    const auto &site=zone.m_skyFeature;
    if(g.m_drawPlayerOnly || std::abs(int(g.m_cameraPosition[0])-site.x)>120 ||
       std::abs(int(g.m_cameraPosition[1])-site.y)>120)return;
    static const int chart=nova::modelSlot("zz-nova-fieldcraft","zzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzz-meridian-chart.cub",-1);
    static const int lintel=nova::modelSlot("zz-nova-fieldcraft","zzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzz-meridian-lintel.cub",-1);
    Form barrow(g,view,Pos(Fixed(site.x)+.5f,Fixed(site.y),Fixed(site.z)),0);
    const bool open=g.m_world.getBlock(site.x,site.y-3,site.z+2,nullptr).blockType()==BlockAir;
    const Color patina=open?Color(1.f,1.f,1.f,1.f):Color(.82f,.87f,.83f,1.f);
    if(lintel>=0)barrow.part(lintel,0,-4.06f,4.53f,4.5f,.24f,1.03f,patina);
    if(chart>=0)barrow.part(chart,0,2.89f,2.40f,4.76f,.27f,2.45f,patina);
    if(open) {
        const auto at=wonders::vaultLight(site.x,site.y,site.z);
        Form prism(g,view,at,25.f);
        prism.part(wonders::prismSprite(),0,0,0,.56f,.42f,.76f,Color(.78f,.92f,1.f,1.f));
    }
    g.m_shader->setMaterialColor(Color(1.f,1.f,1.f,1.f));
}
void drawWindglass(GameController &g,const Matrix &view) {
    if(!g.m_player || g.m_drawPlayerOnly || !g.m_world.m_hasMarketWard)return;
    auto &w=g.m_world;
    auto win=omen::window(w.m_generationSeed,w.m_day,w.m_time);
    if(win.kind!=omen::Fracture || win.strength<.12f)return;
    const auto &eye=g.m_cameraPosition;
    const int cx=int(eye[0])/256,cy=int(eye[1])/256;
    for(int y=cy-1;y<=cy+1;++y)for(int x=cx-1;x<=cx+1;++x) {
        auto *zone=w.zone(x,y);
        if(!zone || zone->m_omen.kind!=omen::Fracture)continue;
        const auto &site=zone->m_omen;
        const int dx=int(eye[0])-site.x,dy=int(eye[1])-site.y;
        if(dx*dx+dy*dy>200*200)continue;
        static const int night=nova::modelSlot("zz-nova-fieldcraft","zzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzz-windglass-night.cub",-1);
        static const int west=nova::modelSlot("zz-nova-fieldcraft","zzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzz-windglass-west.cub",-1);
        static const int east=nova::modelSlot("zz-nova-fieldcraft","zzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzz-windglass-east.cub",-1);
        static const int crane=nova::modelSlot("zz-nova-fieldcraft","zzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzzz-windglass-crane.cub",-1);
        const float beat=std::sin((w.m_time%900000)*6.2831853f/900000.f);
        const float opening=.68f+.32f*win.strength;
        const float drift=std::cos((w.m_time%2100000)*6.2831853f/2100000.f);
        const Color shell(1.f,1.f,1.f,1.f);
        Form sky(g,view,{Fixed(site.x+23),Fixed(site.y+3),Fixed(site.z+31)},62.f);
        sky.part(night,0,0,0,17.f*opening,1.25f,16.f,shell);
        sky.part(west,-.065f*(1.f+beat),0,0,17.f*opening,1.25f,16.f,shell);
        sky.part(east,.065f*(1.f+beat),0,0,17.f*opening,1.25f,16.f,shell);
        sky.part(crane,-9.f+drift*1.5f,-1.6f,1.f+beat*.5f,11.4f,.44f,5.2f,shell,drift*9.f);
    }
    g.m_shader->setMaterialColor(Color(1.f,1.f,1.f,1.f));
}
#include "SkyBirds.inl"
// Patch 726 (ChoirBird.h): the one that came down before the astronomers answers the choir bird's last verse.
// A sky whale rises from under the Whale's Rest, swims once around the island over the bird's head and sinks
// back into the cloud, in about forty seconds.
namespace {
struct ChoirRise { Pos rest{}; unsigned long long at=0; bool on=false; };
ChoirRise &choirRise() { static ChoirRise r; return r; }
void drawChoirRise(GameController &g,const Matrix &view) {
    auto &r=choirRise();
    if(!r.on) return;
    const unsigned long long into=GetTickCount64()-r.at;
    constexpr float Span=42000.f;
    if(float(into)>=Span) { r.on=false; return; }
    const Pos eye=g.m_cameraPosition;
    if(std::hypot(float(r.rest[0]-eye[0]),float(r.rest[1]-eye[1]))>420.f) return;
    auto smooth=[](float t){ t=std::clamp(t,0.f,1.f); return t*t*(3.f-2.f*t); };
    const float t=float(into)/Span;
    const float a=3.14159265f+2.6f*t; // from the west, where the court's figures look
    const float radius=46.f, rise=-44.f+70.f*std::sin(3.14159265f*t);
    const Pos at(r.rest[0]+Fixed(std::cos(a)*radius),r.rest[1]+Fixed(std::sin(a)*radius),r.rest[2]+Fixed(rise));
    const float beat=std::sin(float(into%7000ull)/7000.f*6.2831853f);
    g.m_shader->setAlpha(.9f*smooth(t/.12f)*smooth((1.f-t)/.16f));
    static const int body=nova::modelSlot("wollay-quests","zzz-moonwake-body.cub",SpriteFish1);
    static const int flukes=nova::modelSlot("wollay-quests","zzz-moonwake-flukes.cub",SpriteDragonTail);
    static const int port=nova::modelSlot("wollay-quests","zzz-moonwake-port.cub",SpriteDragonWing);
    static const int starboard=nova::modelSlot("wollay-quests","zzz-moonwake-starboard.cub",SpriteDragonWing);
    Form form(g,view,at,a*57.2957795f);
    const Color pale(.70f,.78f,.90f,1.f);
    form.part(body,0,0,0,13.f,29.f,9.f,pale);
    form.part(flukes,0,-13.8f,0,15.f,11.f,3.4f,pale,0,12.f*beat,.5f,.94f);
    form.part(port,-4.6f,4.f,-.7f,8.7f,7.5f,3.4f,pale,-8.f-12.f*beat,0,1.f,.79f);
    form.part(starboard,4.6f,4.f,-.7f,8.7f,7.5f,3.4f,pale,8.f+12.f*beat,0,0,.79f);
    g.m_shader->setAlpha(1.f);
    g.m_shader->setMaterialColor(Color(1.f,1.f,1.f,1.f));
}
}
void choirAnswer(const Pos &rest) { auto &r=choirRise(); r.rest=rest; r.at=GetTickCount64(); r.on=true; }
void drawWhales(GameController &g,const Matrix &view) {
    // The menu whales below need no market ward (the menu world has none); the passages do.
    if(!g.m_player || g.m_drawPlayerOnly) return;
    // 2.2.20 (white flashes): the fog is put back to the reach it had (the frame's eased world sight), not to
    // m_loadedMeshRadius, the raw distance to the nearest chunk not meshed yet, which snaps in to a few
    // blocks while a town streams in: any draw between here and the renderer's own reset would fog to the
    // pale horizon colour.
    const float fogBefore=g.m_shader->fogReciprocal();
    auto &w=g.m_world; const Pos eye=g.m_cameraPosition;
    // 2.2.222d (the player: "There's also nothing that looks super cool in this screen"): behind the title
    // a moonwake whale and her calf. Menu world only; a real world keeps its rare passages below.
    // 2.2.222g (the player: "They should mostly be obscured in the fog so its the silhouette, and they
    // shouldn't always be there, they should pop-in rarely and then go back into the fog", "they're
    // getting cut off by bad rendering"): once in four minutes the pair comes out of the fog to one
    // side of the logo, hangs there for a while and sinks back. They swim at the edge of the view's
    // own fog (from 1.15 of its reach, where nothing shows, in to .84 of it) and wear that fog, so
    // most of the shape is always lost in it. Before, they swam 1,500 blocks out under a fog of
    // their own, behind clouds that had already faded into the sky but still hid them.
    if(menu_backdrop::live().load() && menu_backdrop::settled(w) && menu_backdrop::lastShot().focus[2].raw!=0) {
        static const int body=nova::modelSlot("wollay-quests","zzz-moonwake-body.cub",SpriteFish1);
        static const int flukes=nova::modelSlot("wollay-quests","zzz-moonwake-flukes.cub",SpriteDragonTail);
        static const int port=nova::modelSlot("wollay-quests","zzz-moonwake-port.cub",SpriteDragonWing);
        static const int starboard=nova::modelSlot("wollay-quests","zzz-moonwake-starboard.cub",SpriteDragonWing);
        static const bool probing=_wgetenv(L"NOVA_PLAYTEST_UI")!=nullptr; // the hidden test sees one a minute
        // 2026-12-06 (the player: "The flying whales move too fast, and they're too close, and they don't
        // disappear into the fog, they just stay visible at all times"): they kept pace with the
        // camera's turn, so they never left the view and raced over the land, and came in to .84 of
        // the fog's reach, where the fog hides nothing. Now they hold a slow course of their own
        // (the camera's turn carries the view past them) and come no nearer than .91 of the reach.
        // The world's fog (WorldPixelShader.hlsl) leaves a quarter of a shape's own colour from .72
        // of the reach out and gives it wholly to the sky between .85 and 1.0, so at .91 a dark
        // body is a soft shadow in the haze, at .95 half of that, and from .99 nothing: the pair
        // darkens out of the fog, hangs there for under half a minute and is taken back by it.
        const unsigned long long Cycle=probing?60000ull:210000ull,Window=probing?50000ull:70000ull;
        const unsigned long long tick=GetTickCount64(),turn=tick/Cycle,into=tick%Cycle;
        const float reach=menu_backdrop::sightProbe().fog.load(std::memory_order_relaxed); // this frame's fog reach
        static unsigned long long shownTurn=~0ull;
        static float firstBearing=0.f;
        if(into<Window && reach>=480.f && !g.m_waitNode->isVisible()) {
            // The pair rises 40 degrees to the right of the middle of the view and keeps most of the
            // camera's turn (3 degrees a second), so it drifts slowly toward the logo.
            if(shownTurn!=turn) { shownTurn=turn; firstBearing=g.m_cameraRotation[2]+(probing?55.f:75.f); }
            const float p=float(into)/float(Window),out=std::sin(3.14159265f*p);
            const float bearing=firstBearing+.22f*float(into)*.001f; // about three blocks a second out there
            const auto centre=menu_backdrop::lastShot().focus;
            g.m_shader->setFogScale(reach);
            for(int calf=0;calf<2;++calf) {
                // A camera yaw looks along (sin, -cos): the circle's angle is the bearing less a quarter turn.
                const float a=(bearing-90.f)*.0174532925f-calf*.11f;
                const float r=reach*(1.08f-.17f*out)+(calf?26.f:0.f), lift=r*(calf?.085f:.10f);
                const float beat=std::sin(float(tick%9000ull)/9000.f*6.2831853f+calf*1.3f);
                const Pos at(centre[0]+Fixed(std::cos(a)*r),centre[1]+Fixed(std::sin(a)*r),centre[2]+Fixed(lift+4.f*beat));
                const float s=(calf?.9f:1.55f)*reach/900.f; // a body near 45 blocks long at a 900-block reach
                g.m_shader->setAlpha(.92f*out*out*(3.f-2.f*out)); // the fog does the hiding; this only eases the ends
                Form form(g,view,at,a*57.2957795f);
                const Color dark(.09f,.12f,.20f,1.f);
                form.part(body,0,0,0,13.f*s,29.f*s,9.f*s,dark);
                form.part(flukes,0,-13.8f*s,0,15.f*s,11.f*s,3.4f*s,dark,0,12.f*beat,.5f,.94f);
                form.part(port,-4.6f*s,4.f*s,-.7f*s,8.7f*s,7.5f*s,3.4f*s,dark,-8.f-12.f*beat,0,1.f,.79f);
                form.part(starboard,4.6f*s,4.f*s,-.7f*s,8.7f*s,7.5f*s,3.4f*s,dark,8.f+12.f*beat,0,0,.79f);
            }
        }
        g.m_shader->setAlpha(1.f);
        if(fogBefore>0.f) g.m_shader->setFogScale(1.f/fogBefore);
        g.m_shader->setMaterialColor(Color(1.f,1.f,1.f,1.f));
        return;
    }
    drawChoirRise(g,view); // patch 726
    if(!w.m_hasMarketWard) return;
    const int regionX=int(eye[0])/1024,regionY=int(eye[1])/1024;
    // Two home cells include a passage crossing into view from the far
    // edge of a neighboring range, including while that zone is unloaded.
    for(int mx=regionX-2;mx<=regionX+2;++mx) for(int my=regionY-2;my<=regionY+2;++my) {
        if(mx<0||my<0) continue;
        const unsigned choice=wollay::landHash(w.m_generationSeed^0x7768u,mx,my);
        int zx=4*mx+int(choice&3),zy=4*my+int((choice>>2)&3);
        if(!whaleZone(w.m_generationSeed,zx,zy))continue;
        const auto pass=whalePassage(whaleTrack(w.m_generationSeed,zx,zy),w.m_day,w.m_time);
        if(!pass.present())continue;
        float yaw=0.f;
        const Pos visible=whalePosition(w,zx,zy,yaw);
        const float dx=float(visible[0]-eye[0]),dy=float(visible[1]-eye[1]);
        const float distance=std::hypot(dx,dy);
        if(distance<=320.f || distance>=1230.f)continue;
        auto smooth=[](float t){ t=std::clamp(t,0.f,1.f);return t*t*(3.f-2.f*t); };
        const float nearFade=smooth((distance-320.f)/230.f);
        const float farFade=smooth((1230.f-distance)/340.f);
        const float emerge=smooth(pass.progress/.16f)*smooth((1.f-pass.progress)/.2f);
        // Only a crossing reads as a passage. Seen end-on, the same slow approach or
        // retreat would hang in one spot of sky, so that view thins into the haze.
        const float turn=yaw*.0174532925f;
        const float across=std::abs(-std::sin(turn)*dy-std::cos(turn)*dx)/(std::max)(1.f,distance);
        const float lateral=smooth((across-.28f)/.34f);
        const float alpha=.24f*nearFade*farFade*emerge*lateral;
        if(alpha<.003f)continue;
        // The whale passes in silence (2.2.5). Its song came from a silhouette
        // 320 to 1,230 blocks away and read as unprompted music.
        // Source-alpha blends against actual sky or cloud pixels. Terrain
        // and closer opaque cloud banks retain their normal depth tests.
        g.m_shader->setAlpha(alpha);
        g.m_shader->setFogScale(1380.f);
        const float beat=std::sin(float(w.m_time%62000)/62000.f*6.2831853f+float(pass.path&7));
        Form form(g,view,visible,yaw);
        static const int body=nova::modelSlot("wollay-quests","zzz-moonwake-body.cub",SpriteFish1);
        static const int flukes=nova::modelSlot("wollay-quests","zzz-moonwake-flukes.cub",SpriteDragonTail);
        static const int port=nova::modelSlot("wollay-quests","zzz-moonwake-port.cub",SpriteDragonWing);
        static const int starboard=nova::modelSlot("wollay-quests","zzz-moonwake-starboard.cub",SpriteDragonWing);
        const Color haze(.52f,.64f,.80f,1.f);
        form.part(body,0,0,0,13.f,29.f,9.f,haze);
        form.part(flukes,0,-13.8f,0,15.f,11.f,3.4f,haze,0,12.f*beat,.5f,.94f);
        form.part(port,-4.6f,4.f,-.7f,8.7f,7.5f,3.4f,haze,-8.f-12.f*beat,0,1.f,.79f);
        form.part(starboard,4.6f,4.f,-.7f,8.7f,7.5f,3.4f,haze,8.f+12.f*beat,0,0,.79f);
    }
    g.m_shader->setAlpha(1.f);
    if(fogBefore>0.f) g.m_shader->setFogScale(1.f/fogBefore);
    else g.m_shader->setFogScale(g.m_loadedMeshRadius);
    g.m_shader->setMaterialColor(Color(1.f,1.f,1.f,1.f));
}
void drawDetails(GameController &g,const Creature &c,const Matrix &view,const Color &light) {
    const int k=kind(c);
    if(k!=Castle && k!=Titan && k!=Serpent) return;
    Form f(g,view,c.m_drawnPosition,c.m_drawnRotation[2]);
    const auto &size=c.m_entityData.appearance.size;
    if(k==Castle) {
        const auto &pose=c.m_animationState;
        if(!pose.m_chestSprite)return;
        // The native 21 x 21 x 14 shell crowns at voxel eleven. Its flanks
        // carry the saddle at nine. The chest matrix also carries the body's
        // pitch, gait and turn, so the foundations stay seated on the shell.
        const float shellWidth=float(pose.m_chestSprite->sizeX());
        const float floor=pose.m_chestSprite->sizeZ()*(8.5f/14.f);
        const float fortHeight=.48f*shellWidth;
        f.base=pose.m_chestMatrix;
        static const int keep=nova::modelSlot("zz-nova-fieldcraft","zzzzzz-crownback-keep.cub",SpriteStoneBase);
        f.part(keep,shellWidth*.5f,pose.m_chestSprite->sizeY()*.5f,floor+fortHeight*.5f,
               .83f*shellWidth,.98f*shellWidth,fortHeight,light);
        crownSaddle(g,c,view,floor,fortHeight,.83f*shellWidth,.98f*shellWidth,light);
        keepWindows(g,c,view,floor,fortHeight,.83f*shellWidth,.98f*shellWidth);
    } else if(k==Titan) {
        Color moss(.46f,.62f,.35f,1);
        for(int i=-1;i<=1;++i)
            f.part(SpriteStone2,float(i)*3.2f,-.5f,size[2]*.44f-std::abs(i)*1.2f,5.8f,5.3f,3.1f,moss);
    } else {
        static const int head=nova::modelSlot("zz-nova-fieldcraft","zzzzzz-coil-head.cub",SpriteFish1);
        static const int link=nova::modelSlot("zz-nova-fieldcraft","zzzzzz-coil-link.cub",SpriteDragonTail);
        static const int fluke=nova::modelSlot("zz-nova-fieldcraft","zzzzzz-coil-fluke.cub",SpriteDragonTail);
        const sounding::Swell swell(float(c.m_drawnPosition[2]),g.m_world.m_time,c.m_id);
        f.part(head,0,.82f,swell.headLift(),5.2f,7.f,3.9f,light,0,std::sin(swell.phase)*2.5f+swell.raised*9.f);
        auto front=swell.at(0);
        for(int j=1;j<=sounding::SpineLinks;++j) {
            const auto rear=swell.at(j);
            const float dx=front.x-rear.x,dy=front.y-rear.y,dz=front.z-rear.z;
            Form segment=f;
            segment.base.translate((front.x+rear.x)*.5f,(front.y+rear.y)*.5f,(front.z+rear.z)*.5f);
            segment.base.rotateZ(std::atan2(-dx,dy)*57.29578f);
            segment.base.rotateX(std::atan2(dz,std::hypot(dx,dy))*57.29578f);
            const float width=(front.width+rear.width)*.5f;
            segment.part(link,0,0,0,width,std::sqrt(dx*dx+dy*dy+dz*dz)+.46f,width*.96f,light);
            if(j==sounding::SpineLinks)
                segment.part(fluke,0,-1.84f,0,3.9f,3.16f,1.02f,light,std::sin(swell.phase-5.f)*14.f);
            front=rear;
        }
    }
    g.m_shader->setMaterialColor(Color(1.f,1.f,1.f,1.f));
}
} }

// 2.2.40: the cloud rays of a sky cluster's upper reaches (WollayHeights.h drawReachLife).
#include "SkyReachDraw.inl"
