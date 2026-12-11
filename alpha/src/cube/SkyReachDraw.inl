// 2.2.40 the cloud rays of a sky cluster's upper reaches (WollayHeights.h drawReachLife,
// notes2240\sky-islands.md). Included at the end of WollayLegendDraw.cpp (client only).
//
// One wide, flat ray circles each island of the chain on a slow loop clear of its stonework: pale above,
// lilac beneath, its wings beating a few strokes and then holding in a long glide, the tips swept and
// touched with pale gold. They ride lower toward night and lift away from a traveler who comes close.
// Drawn from the unit cube like Alpha's own parts, lit by the world, fogged with the land; nothing is
// spawned, sent or saved. Only while a built cluster's zone is within a zone of the camera.
#include "cube/WollayHeights.h"

namespace cube { namespace heights {
namespace {
struct RayLoop { int reach; float a,b,phase,speed,above; };
constexpr RayLoop rayLoops[]={{HaloSteps,24.f,17.f,0.f,3.4f,11.f},{ChoirCourt,30.f,22.f,2.1f,3.0f,13.f},
                              {HaloCrown,27.f,19.f,4.2f,3.6f,12.f}};
float nightness(int time) {
    const float hour=float(time)/3600000.f;
    if(hour>=21.f || hour<4.f) return 1.f;
    if(hour>=19.f) return (hour-19.f)/2.f;
    if(hour<6.f) return (6.f-hour)/2.f;
    return 0.f;
}
}
void drawReachLife(GameController &g,const plasma::Matrix<float> &view) {
    auto *cube=g.m_cubeSprite;
    if(g.m_drawPlayerOnly || !cube || !cube->sizeX() || !cube->sizeY() || !cube->sizeZ() || !g.m_world.m_livingGeography) return;
    World &w=g.m_world;
    const int camX=int(g.m_cameraPosition[0]),camY=int(g.m_cameraPosition[1]);
    if(camX<256 || camY<256) return;
    const double t=double(w.getClock())/1000.0;
    const float dusk=nightness(w.m_time);
    using Matrix=plasma::Matrix<float>;
    using Color4=plasma::Vector<4,float>;
    auto slab=[&](const Matrix &base,float x,float y,float z,float width,float length,float height,float roll,float lift,
                  const Color4 &colour) {
        Matrix m=base; m.translate(x,y,z); m.rotateY(roll); m.translate(0.f,0.f,lift);
        m.scale(width/cube->sizeX(),length/cube->sizeY(),height/cube->sizeZ());
        m.translate(-.5f*cube->sizeX(),-.5f*cube->sizeY(),-.5f*cube->sizeZ());
        g.m_shader->setMaterialColor(colour); g.m_shader->setMatrices(m,view,g.m_projectionMatrix); cube->draw();
    };
    const Color4 top(.90f,.92f,.96f,1.f),under(.66f,.70f,.88f,1.f),tail(.78f,.81f,.90f,1.f),tip(.93f,.88f,.72f,1.f);
    bool drew=false;
    for(int zx=camX/256-1;zx<=camX/256+1;++zx) for(int zy=camY/256-1;zy<=camY/256+1;++zy) {
        Zone *z=w.zone(zx,zy);
        if(!z || !z->m_skyFloor || !reachesStand(w,*z)) continue;
        for(const auto &L:rayLoops) {
            const auto &r=reaches[L.reach];
            const double turn=double(L.phase)+t*double(L.speed)/double((L.a+L.b)*.5f);
            const float c=float(std::cos(turn)),s=float(std::sin(turn));
            const float ex=L.a*c,ey=L.b*s;
            float height=float(z->m_skyFloor+r.h)+L.above*(1.f-.35f*dusk)+1.6f*float(std::sin(turn*2.0+L.phase));
            const int ox=zx*256+r.u,oy=zy*256+r.v;
            const float dx=float(ox-camX)+ex,dy=float(oy-camY)+ey;
            if(dx*dx+dy*dy>320.f*320.f) continue;
            if(g.m_player) {
                // A traveler gliding close: the ray lifts away, smoothly with the distance.
                const auto &p=g.m_player->m_entityData.position;
                const float px=float(ox-int(p[0]))+ex,py=float(oy-int(p[1]))+ey,pz=height-float(p[2]);
                const float gap=std::sqrt(px*px+py*py+pz*pz);
                if(gap<16.f) height+=(16.f-gap)*.75f;
            }
            const float yaw=std::atan2(L.a*s,L.b*c)*57.29578f; // atan2(-tangent x, tangent y)
            Matrix base; base.identity();
            const plasma::Vector<3,Fixed> at(Fixed(ox)+Fixed(ex),Fixed(oy)+Fixed(ey),Fixed(height));
            base.translate(float(at[0]+g.m_drawOriginX),float(at[1]+g.m_drawOriginY),float(at[2]));
            base.rotateZ(yaw); base.rotateY(-12.f);
            // A few slow strokes, then a long glide with the wings held a little up.
            const float stroke=float(std::sin(t*.45+double(L.phase)))*1.5f;
            const float beat=float(std::sin(t*6.2831853/2.4+double(L.phase)*3.0));
            const float alpha=10.f+std::clamp(stroke,0.f,1.f)*24.f*beat;
            slab(base,0.f,0.f,0.f,1.8f,3.2f,.5f,0.f,0.f,top);
            slab(base,0.f,-.1f,-.28f,1.5f,2.8f,.22f,0.f,0.f,under);
            for(float side:{-1.f,1.f}) slab(base,side*.55f,1.85f,0.f,.32f,.7f,.28f,0.f,0.f,under);
            slab(base,0.f,-3.f,.05f,.2f,2.9f,.18f,0.f,0.f,tail);
            const float a=alpha*.0174533f,b=alpha*1.5f*.0174533f;
            for(float side:{-1.f,1.f}) {
                const float ix=side*(.85f+1.2f*std::cos(a)),iz=1.2f*std::sin(a);
                slab(base,ix,-.25f,iz,2.4f,2.3f,.26f,-side*alpha,0.f,top);
                slab(base,ix,-.25f,iz,2.2f,2.1f,.12f,-side*alpha,-.18f,under);
                const float hx=side*(.85f+2.4f*std::cos(a)),hz=2.4f*std::sin(a);
                slab(base,hx+side*.9f*std::cos(b),-.55f,hz+.9f*std::sin(b),1.8f,1.5f,.22f,-side*alpha*1.5f,0.f,tip);
            }
            drew=true;
        }
    }
    if(drew) g.m_shader->setMaterialColor(Color4(1.f,1.f,1.f,1.f));
}
} }
